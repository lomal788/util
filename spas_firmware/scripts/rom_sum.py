# 앱 이미지(firmware.bin) 바로 뒤에 ROM 검사 기대값을 붙인다 (platformio.ini extra_scripts, 형식은 lib/hal/hal_rom_img.h).
# 합은 원본 FF:CFE7 과 같다: 바이트마다 왼쪽으로 1비트 돌리고 XOR.
# 이미지 자체(헤더·세그먼트·체크섬·SHA-256)는 바꾸지 않으므로 부트로더 확인에 영향이 없다.
# 따로 쓰기: python scripts/rom_sum.py <firmware.bin>
import struct
import sys

TAIL = 16


def rom_sum(data):
    s = 0
    for b in data:
        s = ((s << 1 | s >> 7) & 0xFF) ^ b
    return s


def add_tail(path):
    with open(path, "rb") as f:
        d = f.read()
    t = d[-TAIL:]
    if t[:4] == b"SPAS" and struct.unpack("<I", t[4:8])[0] == len(d) - TAIL:
        d = d[:-TAIL]                      # 이미 붙어 있으면 다시 계산한다
    if d[:1] != b"\xe9" or len(d) % 16:
        raise SystemExit("rom_sum: not an ESP32 app image: %s" % path)
    s = rom_sum(d)
    with open(path, "wb") as f:
        f.write(d + b"SPAS" + struct.pack("<IBB", len(d), s, s ^ 0xFF) + bytes(6))
    print("rom_sum: image %d bytes, sum %02X" % (len(d), s))


try:
    Import("env")  # noqa: F821  (PlatformIO)
except NameError:
    if __name__ == "__main__":
        add_tail(sys.argv[1])
else:
    env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", lambda target, source, env: add_tail(str(target[0])))  # noqa: F821
