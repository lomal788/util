# cllm remote bootstrap: runs inside the Colab kernel via `colab exec -f serve.py`.
# Installs vLLM, starts an OpenAI/Anthropic-compatible server, opens a cloudflared quick tunnel,
# starts an idle watchdog, then prints "CLLM_URL=<url>" for the local launcher.
# Settings arrive as environment variables set with `colab exec --env KEY=VALUE`.
import base64
import os
import re
import shlex
import shutil
import subprocess
import threading
import time
import urllib.request

WORK = "/content/cllm"
PORT = 8000
VLLM_LOG = f"{WORK}/vllm.log"
CF_LOG = f"{WORK}/cloudflared.log"
URL_FILE = f"{WORK}/url.txt"
CF_BIN = f"{WORK}/cloudflared"
CF_DOWNLOAD = "https://github.com/cloudflare/cloudflared/releases/latest/download/cloudflared-linux-amd64"


T0 = time.time()


def elapsed():
    s = int(time.time() - T0)
    return f"{s // 60:02d}:{s % 60:02d}"


def say(msg):
    print(f"[cllm +{elapsed()}] {msg}", flush=True)


def dir_gb(path):
    total = 0
    for root, _, files in os.walk(path):
        for f in files:
            try:
                total += os.path.getsize(os.path.join(root, f))
            except OSError:
                pass
    return total / 1e9


def show_hardware(accel):
    if shutil.which("nvidia-smi"):
        out = subprocess.run(["nvidia-smi", "--query-gpu=name,memory.total", "--format=csv,noheader"],
                             capture_output=True, text=True).stdout.strip()
        say(f"GPU: {out or 'unknown'}")
    else:
        say(f"accelerator: {accel} (no nvidia-smi, TPU runtime)")
    du = shutil.disk_usage("/content")
    say(f"disk free: {du.free / 1e9:.0f} GB")


def run_streamed(cmd):
    """Run a command and echo its output, so `colab exec` sees steady progress."""
    say("$ " + " ".join(cmd))
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in p.stdout:
        line = line.rstrip()
        if line:
            print("    " + line[-200:], flush=True)
    return p.wait()


def tail(path, n=40):
    try:
        with open(path, errors="replace") as f:
            return f.readlines()[-n:]
    except OSError:
        return []


def http_ok(url, timeout=5):
    try:
        with urllib.request.urlopen(url, timeout=timeout) as r:
            return r.status == 200
    except Exception:
        return False


def pid_alive(pid):
    try:
        os.kill(pid, 0)
        return True
    except (OSError, TypeError):
        return False


def install_vllm(accel, pip_spec):
    """pip_spec: preset's install arguments (e.g. a nightly index); empty = latest stable."""
    if shutil.which("vllm"):
        say("vLLM already installed.")
        return
    args = shlex.split(pip_spec) if pip_spec else ["vllm-tpu" if accel.upper().startswith("V") else "vllm"]
    say(f"Installing {' '.join(args)} (first start on a fresh runtime takes a few minutes)...")
    if shutil.which("uv"):
        rc = run_streamed(["uv", "pip", "install", "--system"] + args)
    else:
        rc = run_streamed(["pip", "install", "-q"] + [a for a in args if not a.startswith("--torch-backend")])
    if rc != 0 or not shutil.which("vllm"):
        raise RuntimeError(f"installing vLLM failed (exit {rc})")


def install_cloudflared():
    if os.path.exists(CF_BIN):
        return
    say("Downloading cloudflared...")
    urllib.request.urlretrieve(CF_DOWNLOAD, CF_BIN)
    os.chmod(CF_BIN, 0o755)


def start_vllm(cfg):
    cmd = [
        "vllm", "serve", cfg["model"],
        "--served-model-name", cfg["name"],
        "--api-key", cfg["key"],
        "--host", "127.0.0.1", "--port", str(PORT),
        "--max-model-len", cfg["maxlen"],
    ]
    if cfg["parser"]:
        cmd += ["--enable-auto-tool-choice", "--tool-call-parser", cfg["parser"]]
    cmd += shlex.split(cfg["extra"])
    say("Starting vLLM: " + " ".join(c if c != cfg["key"] else "***" for c in cmd))
    env = dict(os.environ)
    env.update(cfg["env"])
    if cfg["env"]:
        say("vLLM env: " + " ".join(f"{k}={v}" for k, v in cfg["env"].items()))
    log = open(VLLM_LOG, "w")
    p = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT, start_new_session=True, env=env)
    return p.pid


PHASES = [  # (log keyword, user-facing phase), later entries win
    ("Starting vLLM", "vLLM starting"),
    ("Resolved architecture", "reading model config"),
    ("Starting to load model", "downloading / loading weights"),
    ("Loading weights took", "weights loaded"),
    ("Memory profiling", "measuring GPU memory"),
    ("KV cache", "allocating KV cache"),
    ("Capturing CUDA graph", "capturing CUDA graphs"),
    ("torch.compile", "compiling (torch.compile)"),
    ("Starting vLLM API server", "starting API server"),
]


def wait_vllm(pid, limit_s=60 * 60):
    start = time.time()
    hf_cache = os.path.expanduser("~/.cache/huggingface")
    seen = 0
    last_status = 0
    while time.time() - start < limit_s:
        if http_ok(f"http://127.0.0.1:{PORT}/health"):
            return
        if not pid_alive(pid):
            print("".join(tail(VLLM_LOG, 60)), flush=True)
            raise RuntimeError("vLLM exited before it became ready (log above)")
        lines = tail(VLLM_LOG, 2000)
        # show new warnings/errors right away
        for line in lines[seen:] if len(lines) >= seen else lines:
            if "ERROR" in line or "WARNING" in line:
                print("    " + line.rstrip()[-180:], flush=True)
        seen = len(lines)
        if time.time() - last_status >= 30:
            text = "".join(lines)
            phase = "starting"
            for key, name in PHASES:
                if key in text:
                    phase = name
            say(f"waiting for vLLM: {phase} | model files downloaded {dir_gb(hf_cache):.1f} GB")
            last_status = time.time()
        time.sleep(5)
    raise RuntimeError("vLLM did not become ready in time")


def start_tunnel():
    say("Opening cloudflared quick tunnel...")
    log = open(CF_LOG, "w")
    p = subprocess.Popen(
        [CF_BIN, "tunnel", "--no-autoupdate", "--url", f"http://127.0.0.1:{PORT}"],
        stdout=log, stderr=subprocess.STDOUT, start_new_session=True,
    )
    for _ in range(90):
        m = re.search(r"https://[a-z0-9-]+\.trycloudflare\.com", "".join(tail(CF_LOG, 200)))
        if m:
            return p.pid, m.group(0)
        if not pid_alive(p.pid):
            break
        time.sleep(2)
    print("".join(tail(CF_LOG, 40)), flush=True)
    raise RuntimeError("cloudflared did not report a tunnel URL")


def request_counter():
    """Total finished requests + running requests from vLLM's Prometheus metrics."""
    try:
        with urllib.request.urlopen(f"http://127.0.0.1:{PORT}/metrics", timeout=5) as r:
            text = r.read().decode(errors="replace")
    except Exception:
        return None
    done = running = 0.0
    for line in text.splitlines():
        if line.startswith("vllm:request_success_total"):
            done += float(line.rsplit(" ", 1)[1])
        elif line.startswith("vllm:num_requests_running"):
            running += float(line.rsplit(" ", 1)[1])
    return done, running


def watchdog(idle_min, pids):
    """Release the runtime after idle_min minutes without requests (stops compute-unit use)."""
    last_seen = None
    last_active = time.time()
    while True:
        time.sleep(60)
        c = request_counter()
        if c is not None and (c[1] > 0 or c[0] != last_seen):
            last_seen = c[0]
            last_active = time.time()
        if time.time() - last_active < idle_min * 60:
            continue
        print(f"[cllm] idle for {idle_min} min: releasing the runtime.", flush=True)
        for pid in pids:
            try:
                os.killpg(pid, 15)
            except OSError:
                pass
        try:
            from google.colab import runtime
            runtime.unassign()
        except Exception as e:
            print(f"[cllm] runtime.unassign() failed: {e}", flush=True)
        return


def b64(name):
    """Values that contain quotes/JSON come base64-encoded so no shell or PowerShell quoting can mangle them."""
    v = os.environ.get(name, "")
    return base64.b64decode(v).decode("utf-8") if v else ""


def main():
    e = os.environ
    cfg = {
        "accel": e.get("CLLM_ACCEL", "G4"),
        "model": e["CLLM_MODEL"],
        "name": e.get("CLLM_NAME") or e["CLLM_MODEL"],
        "key": e["CLLM_KEY"],
        "maxlen": e.get("CLLM_MAXLEN", "32768"),
        "parser": e.get("CLLM_PARSER", ""),
        "extra": b64("CLLM_EXTRA_B64"),
        "pip": b64("CLLM_PIP_B64"),
        "env": dict(kv.split("=", 1) for kv in shlex.split(b64("CLLM_ENV_B64")) if "=" in kv),
        "idle": int(e.get("CLLM_IDLE_MIN", "20") or 0),
    }
    os.makedirs(WORK, exist_ok=True)

    # Re-attach: the server from an earlier start on this runtime is still up.
    if os.path.exists(URL_FILE) and http_ok(f"http://127.0.0.1:{PORT}/health"):
        url = open(URL_FILE).read().strip()
        say("Server already running on this runtime.")
        print(f"CLLM_URL={url}", flush=True)
        return

    say(f"step 1/4 runtime check (model {cfg['model']})")
    show_hardware(cfg["accel"])
    say("step 2/4 install vLLM + cloudflared")
    install_vllm(cfg["accel"], cfg["pip"])
    install_cloudflared()
    say("step 3/4 start vLLM (download + load model, the longest step)")
    vpid = start_vllm(cfg)
    wait_vllm(vpid)
    say("vLLM is ready.")
    say("step 4/4 open tunnel")
    cpid, url = start_tunnel()
    with open(URL_FILE, "w") as f:
        f.write(url)

    if cfg["idle"] > 0 and not any(t.name == "cllm-watchdog" for t in threading.enumerate()):
        threading.Thread(target=watchdog, args=(cfg["idle"], [vpid, cpid]),
                         name="cllm-watchdog", daemon=True).start()
        say(f"Idle watchdog: runtime is released after {cfg['idle']} min without requests.")
    print(f"CLLM_URL={url}", flush=True)


try:
    main()
except Exception as exc:
    print(f"CLLM_ERROR={exc}", flush=True)
