"""Fixed-size, local-only capture for UnoR3FlashBackup. Python 3.9+ / pyserial."""
import argparse
import binascii
import hashlib
import json
from pathlib import Path
import sys
import time
from datetime import datetime

BLOCK = 256
SIZES = {"P": 393216, "D": 32768}
SIGNATURE = b"UNO_R3_SPAS_BACKUP_V1"
ROOT = Path(__file__).resolve().parent
class BackupError(Exception):
    pass

def location(area, offset):
    if area == "D":
        return 0x100000 + offset
    return (0x780000 if offset < 131072 else 0x7A0000) + offset

def digest(data):
    return hashlib.sha256(data).hexdigest()

def exact(dev, count):
    data = dev.read(count)
    if len(data) != count:
        raise BackupError(f"응답 길이 오류 또는 시간 초과 ({len(data)}/{count})")
    return data

def command(dev, data):
    packet = data + b"\n"
    if dev.write(packet) != len(packet):
        raise BackupError("USB 송신 실패")

def get_line(dev):
    line = dev.readline(150)
    if not line.endswith(b"\n"):
        raise BackupError("응답 지연 또는 줄 끝 누락. 시리얼 모니터와 업로드 상태를 확인하세요.")
    return line.rstrip(b"\r\n")

def confirm_device(dev):
    command(dev, b"INFO")
    if get_line(dev) != SIGNATURE:
        raise BackupError("UnoR3FlashBackup 스케치가 아닙니다. 백업을 시작하지 않았습니다.")

def get_block(dev, index, addr):
    command(dev, b"NEXT")
    code = exact(dev, 1)
    if code == b'E':
        raise BackupError((code + get_line(dev)).decode("ascii","replace"))
    if code != b'B':
        raise BackupError(f"블록 시작 표시 오류 #{index}")
    frame = code + exact(dev, 5+BLOCK)
    crc = int.from_bytes(exact(dev,2),"big")
    if binascii.crc_hqx(frame, 0) != crc:
        raise BackupError(f"USB CRC 오류 #{index}")
    if frame[1:6] != index.to_bytes(2,"big") + addr.to_bytes(3,"big"):
        raise BackupError(f"순번 또는 주소 불일치 #{index} (예상 0x{addr:06X})")
    return frame[6:]

def store_json(folder, meta):
    dest = folder / "report.json"
    tmp = folder / "report.json.tmp"
    tmp.write_text(json.dumps(meta, ensure_ascii=False, indent=2)+"\n",encoding="utf-8")
    tmp.replace(dest)

def save_exclusive(path, data):
    with path.open("xb") as f:
        f.write(data)
    if path.read_bytes() != data:
        raise BackupError("저장된 파일이 입력과 다릅니다.")

def compare(folder, area, a, b, report):
    if len(a)!=SIZES[area] or len(b)!=len(a):
        raise BackupError("파일 길이 오류")
    report["pass_sha256"] = [digest(a),digest(b)]
    if a != b:
        diff = [i for i, (x,y) in enumerate(zip(a,b)) if x!=y]
        report.update(result="MISMATCH",different_bytes=len(diff),
                      first_offsets=[f"0x{i:06X}" for i in diff[:16]],
                      first_addresses=[f"0x{location(area,i):06X}" for i in diff[:16]])
        return False
    if a == bytes(len(a)) or a == b'\xff'*len(a):
        report["result"]="BLANK_OR_UNREADABLE"
        return False
    if area == "P":
        if a[-241] != 0xFE or a[-2:] in (b"\0\0",b"\xff\xff"):
            report["result"]="INVALID_ANCHOR"
            return False
        # A repeated non-blank 64 KiB page suggests aliasing or a stuck latch.
        pages=[a[i:i+65536] for i in range(0,len(a),65536)]
        pages=[p for p in pages if len(set(p))>1]
        if len(pages) != len(set(pages)):
            report["result"]="REPEATED_PAGE"
            return False
    output=area+"-Flash.bin"
    save_exclusive(folder/output,a)
    report.update(result="MATCH",size=len(a),file=output,sha256=digest(a))
    return True

def capture(dev,folder,log=print):
    meta={"created":datetime.now().astimezone().isoformat(), "state":"INCOMPLETE",
          "ranges_inclusive":{"P":["780000-79FFFF","7C0000-7FFFFF"],"D":["100000-107FFF"]},
          "scope":"Raw P and D reads, not an atomic snapshot or logical EEE export."}
    store_json(folder,meta)
    try:
        command(dev,b"BACKUP")
        ready=get_line(dev).decode("ascii","replace")
        fields=ready.split()
        if len(fields)!=4 or fields[:3]!=["READY","C483","FE"] or not fields[3].isdigit() or not 470<=int(fields[3])<=560:
            raise BackupError("시작 검사 실패 · "+ready)
        meta["probe"]=ready
        log(ready)
        index=0
        for area,size in SIZES.items():
            rec=meta[area]={"result":"INCOMPLETE"}
            paths=[]
            for turn in (1,2):
                path=folder/f"{area}-pass{turn}.raw"
                part=path.with_suffix(".part")
                with part.open("xb") as file:
                    for offset in range(0,size,BLOCK):
                        file.write(get_block(dev,index,location(area,offset)))
                        index+=1
                        done=offset+BLOCK
                        if done % (size//8) == 0:
                            log(f"{area}-Flash  {turn}/2    {done/size:>6.1%}   {done//1024} KiB")
                if part.stat().st_size!=size:
                    raise BackupError("저장 길이 오류")
                part.rename(path)
                paths.append(path)
            matched=compare(folder,area,paths[0].read_bytes(),paths[1].read_bytes(),rec)
            store_json(folder,meta)
            if matched:
                log(f"{area}-Flash.bin  두 번 일치  SHA-256 {rec['sha256']}")
            else:
                log(f"{area} 검증 보류 · {rec['result']} · 원시 파일 2개 보존")
                if "first_addresses" in rec:
                    log(f"차이 {rec['different_bytes']}바이트 · 첫 위치 {rec['first_addresses'][0]}")
                if area=="P":
                    raise BackupError("P 검증 실패. 후속 읽기를 중단했습니다.")
        meta["state"]="MATCH" if all(meta[r]["result"]=="MATCH" for r in SIZES) else "REVIEW"
        return meta["state"]=="MATCH"
    except (Exception,KeyboardInterrupt) as err:
        meta["error"]=str(err) or "CANCELLED"
        raise
    finally:
        store_json(folder,meta)

def main():
    parser=argparse.ArgumentParser(description="R3 · SPAS 벤치 전용, 리셋 없는 원시 백업")
    parser.add_argument("--port",default="COM3")
    opts=parser.parse_args()
    import serial
    from serial.tools import list_ports
    matches=[p for p in list_ports.comports() if p.device.casefold()==opts.port.casefold()]
    if len(matches)!=1 or (matches[0].vid,matches[0].pid)!=(0x2341,0x0043):
        raise BackupError(f"{opts.port}에서 확인했던 Arduino Uno(2341:0043)를 찾지 못했습니다.")
    print("차량에서 분리한 SPAS 전용. 시리얼 모니터를 닫으세요.")
    print("D3·RESET, 홀 2, 보드 간 5V는 미연결. UNO 전원과 ECU 전원이 안정적인지 확인하세요.")
    print(f"{opts.port} 열기 시 UNO가 재시작할 수 있습니다. ECU 리셋을 요청하지 않습니다.")
    if input("백업을 시작하려면 BACKUP 입력, 취소는 Enter > ").strip()!="BACKUP":
        print("취소했습니다.")
        return 1
    with serial.Serial(opts.port,115200,timeout=3,write_timeout=2) as dev:
        time.sleep(2.5)
        dev.reset_input_buffer()
        confirm_device(dev)
        folder=ROOT / "backups" / datetime.now().strftime("%Y%m%d_%H%M%S_%f")
        folder.mkdir(parents=True,exist_ok=False)
        print("저장 위치",folder)
        ok=capture(dev,folder)
    print("두 파일 모두 두 번의 판독이 일치합니다." if ok else "검증 보류. report.json을 확인하세요.")
    return 0 if ok else 2

if __name__=="__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        print("\n취소했습니다. 부분 파일을 완료본으로 사용하지 마세요.")
        sys.exit(130)
    except Exception as err:
        print("중단 ·",err)
        sys.exit(1)

