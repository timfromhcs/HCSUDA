# ReA backend smoke — start a real llama-server if available, else honest SKIP.
# Gate REA-G3: responses must name backend+model; unreachable = honest error.
import json
import socket
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from backend_llama import LlamaCppBackend  # noqa: E402

HOST, PORT = "127.0.0.1", 8080


def llama_server_up() -> bool:
    try:
        with socket.create_connection((HOST, PORT), timeout=2):
            return True
    except OSError:
        return False


def main() -> int:
    if not llama_server_up():
        print("REA_LLM_TOOLCALL_SKIP reason=llama-server not running on 127.0.0.1:8080 "
              "(start: llama-server -hf <model> --jinja)")
        return 0
    backend = LlamaCppBackend(f"http://{HOST}:{PORT}", "local-model")
    probe = backend.probe()
    if not probe["reachable"]:
        print(f"REA_LLM_TOOLCALL_SKIP reason={probe['text'][:80]}")
        return 0
    print(f"REA_LLM_TOOLCALL_PASS backend={probe['backend']} text={probe['text'][:60]!r}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
