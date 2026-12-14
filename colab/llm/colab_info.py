# cllm helper: prints this account's Colab compute info as JSON, using the installed Colab CLI's client.
# `colab usage` only shows balance/rate; the same endpoint (/tun/m/ccu-info) also lists which
# GPUs/TPUs the account may request. Run with the .venv python: .venv\Scripts\python.exe colab_info.py
import json
import sys
from urllib.parse import urljoin

try:
    from colab_cli.client import TUN_ENDPOINT
    from colab_cli.common import state
except ImportError as e:
    print(json.dumps({"error": f"Colab CLI not importable: {e}"}))
    sys.exit(1)

try:
    client = state.client
    info = client._issue_request(urljoin(client.colab_domain, f"{TUN_ENDPOINT}/ccu-info"), schema=dict)
    assignments = [
        {"endpoint": a.endpoint, "accelerator": getattr(a.accelerator, "value", str(a.accelerator))}
        for a in client.list_assignments()
    ]
except Exception as e:
    print(json.dumps({"error": str(e)}))
    sys.exit(1)

print(json.dumps({"ccu": info, "assignments": assignments}, default=str))
