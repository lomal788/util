"""Local fallback for the boot task while the repository runner is absent."""
import argparse
import concurrent.futures
import os
from pathlib import Path
import re
import shutil
import subprocess
import time

root = Path(__file__).resolve().parents[1]
os.chdir(root)
out = root / "build/boot_compare"
out.mkdir(parents=True, exist_ok=True)
pio = shutil.which("pio") or str(Path.home() / ".platformio/penv/Scripts/pio.exe")
env = {k: v for k, v in os.environ.items() if not k.startswith("VS_")}
env["PLATFORMIO_BUILD_FLAGS"] = "-O2"
env["PATH"] = r"C:\msys64\mingw64\bin;" + env["PATH"]
exe = root / ".pio/build/native/program.exe"


def run(args, tag, **extra):
    start = time.monotonic()
    log = out / (tag + ".log")
    with log.open("wb") as dst:
        r = subprocess.run(args, stdout=dst, stderr=subprocess.STDOUT, env={**env, **extra})
    result = log.read_text(encoding="utf8", errors="replace")
    print(f"{tag} {time.monotonic()-start:.1f}s exit={r.returncode}", flush=True)
    if r.returncode:
        print(result[-2000:], flush=True)
        raise RuntimeError(log)
    return result


def build(suite):
    run([pio, "test", "-e", "native", "-f", suite, "--without-testing"], "build_" + suite)
    dest = out / (suite + ".exe")
    shutil.copyfile(exe, dest)
    return dest


def passed(log):
    names = re.findall(r":(test_\w+):PASS\s*$", log, re.M)
    if not names or "FAIL" in log or ":IGNORE" in log:
        raise RuntimeError(log[-1500:])
    return names


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--changed", action="store_true", help="boot changes only")
    opts = parser.parse_args()
    start = time.monotonic()
    vs = build("test_vs_emu")
    names = run([vs], "vs_list", VS_LIST="1").splitlines()
    if not names or len(set(names)) != len(names) or not all(n.startswith("test_") for n in names):
        raise RuntimeError("invalid test list")
    other = []
    if opts.changed:
        names = [n for n in names if n.startswith("test_boot_")]
        actual = passed(run([vs], "boot", VS_ONLY="test_boot_"))
        print((out / "boot.log").read_text(encoding="utf8", errors="replace")[-1800:])
    else:
        def check(name):
            return passed(run([vs], name, VS_EXACT=name))
        with concurrent.futures.ThreadPoolExecutor(max_workers=min(12, os.cpu_count() or 1)) as pool:
            results = [pool.submit(check, name) for name in names]
            for suite in ("test_core", "test_emu"):
                other += passed(run([build(suite)], suite))
            actual = [n for job in results for n in job.result()]
    if sorted(actual) != sorted(names):
        raise RuntimeError("executed names do not match VS_LIST selection")
    print(f"PASS {len(actual)} vs + {len(other)} other = {len(actual)+len(other)}; "
          f"elapsed {time.monotonic()-start:.1f}s")


if __name__ == "__main__":
    main()
