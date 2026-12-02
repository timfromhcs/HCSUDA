"""Crash-recovery and corrupt-temp-settings test harness for hcsbridge-rest.exe.

Uses only Python stdlib. Isolates settings state via LOCALAPPDATA in a temporary
directory so user settings are never touched.
"""

from __future__ import annotations

import argparse
import json
import os
import secrets
import socket
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path


DEFAULT_SERVER = Path("build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe")

SEED_SETTINGS = {
    "backend_policy": 0,
    "memory_cap_mib": 1024,
    "cpu_threads": 4,
    "api_port": 8710,
    "log_verbosity": 2,
    "model_dir": "",
    "staging_dir": "",
    "shader_cache_dir": "",
    "prefetch_policy": "conservative",
    "theme": "light",
    "start_with_windows": False,
    "update_check": False,
    "auto_rsi_after_task": False,
}

SAMPLE_CUDA = (
    "__global__ void vadd(const float* a, const float* b, float* c, int n) {\n"
    "  int i = blockIdx.x * blockDim.x + threadIdx.x;\n"
    "  if (i < n) c[i] = a[i] + b[i];\n"
    "}\n"
)


def pick_free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
        sock.bind(("127.0.0.1", 0))
        return int(sock.getsockname()[1])


def http_request(
    port: int,
    method: str,
    path: str,
    token: str | None = None,
    body: bytes | None = None,
    content_type: str = "application/json",
    timeout_s: float = 5.0,
) -> tuple[int, str]:
    url = f"http://127.0.0.1:{port}{path}"
    headers: dict[str, str] = {}
    if token:
        headers["Authorization"] = f"Bearer {token}"
    if body is not None:
        headers["Content-Type"] = content_type
    req = urllib.request.Request(url, data=body, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout_s) as resp:
            return int(resp.status), resp.read().decode("utf-8", errors="replace")
    except urllib.error.HTTPError as err:
        return int(err.code), err.read().decode("utf-8", errors="replace")


def wait_health(port: int, proc: subprocess.Popen, timeout_s: float = 10.0) -> None:
    deadline = time.monotonic() + timeout_s
    last_err = ""
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            stderr = proc.stderr.read() if proc.stderr else ""
            raise RuntimeError(f"server exited early rc={proc.returncode}: {stderr.strip()}")
        try:
            code, text = http_request(port, "GET", "/api/v1/health", timeout_s=1.0)
            if code == 200 and json.loads(text).get("status") == "ok":
                return
            last_err = f"http={code} body={text}"
        except Exception as exc:
            last_err = f"{type(exc).__name__}:{exc}"
        time.sleep(0.1)
    raise RuntimeError(f"server health check timed out on port {port}: {last_err}")


def process_alive(pid: int) -> bool:
    if os.name == "nt":
        proc = subprocess.run(
            ["tasklist", "/FI", f"PID eq {pid}", "/FO", "CSV", "/NH"],
            capture_output=True,
            text=True,
            check=False,
        )
        out = (proc.stdout or "").strip()
        if not out or out.startswith("INFO:"):
            return False
        return f'"{pid}"' in out
    try:
        os.kill(pid, 0)
        return True
    except OSError:
        return False


def stop_cleanly(proc: subprocess.Popen | None) -> None:
    if proc is None:
        return
    if proc.poll() is None:
        proc.terminate()
        try:
            proc.wait(timeout=5.0)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5.0)
    for stream in (proc.stdout, proc.stderr):
        if stream is not None:
            try:
                stream.close()
            except Exception:
                pass


def run_check(server_exe: Path) -> None:
    if not server_exe.is_file():
        raise FileNotFoundError(f"server binary not found: {server_exe}")

    token = secrets.token_hex(32)
    spawned_pids: list[int] = []
    proc1: subprocess.Popen | None = None
    proc2: subprocess.Popen | None = None

    with tempfile.TemporaryDirectory(prefix="hcs_crash_recovery_") as tmp_dir:
        tmp_root = Path(tmp_dir)
        state_dir = tmp_root / "HCSUDA"
        state_dir.mkdir(parents=True, exist_ok=True)
        settings_file = state_dir / "settings.json"
        tmp_corrupt_file = state_dir / "settings.json.tmp"

        settings_file.write_text(json.dumps(SEED_SETTINGS, indent=2) + "\n", encoding="utf-8")
        tmp_corrupt_file.write_text('{"backend_policy": 999, "theme": "BROKEN_TRUNCATED', encoding="utf-8")

        env = os.environ.copy()
        env["LOCALAPPDATA"] = str(tmp_root)
        env["APPDATA"] = str(tmp_root)

        try:
            # --- Phase 1: Start server alongside corrupt .tmp, submit job, then abruptly kill ---
            port1 = pick_free_port()
            proc1 = subprocess.Popen(
                [
                    str(server_exe),
                    "--port", str(port1),
                    "--token", token,
                    "--experimental-jobs",
                ],
                env=env,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
            )
            spawned_pids.append(proc1.pid)
            wait_health(port1, proc1)

            code, body = http_request(port1, "GET", "/api/v1/settings", token=token)
            if code != 200:
                raise AssertionError(f"run1 GET /api/v1/settings failed: {code} {body}")
            s1 = json.loads(body)
            if s1.get("theme") != "light" or s1.get("log_verbosity") != 2 or s1.get("prefetch_policy") != "conservative":
                raise AssertionError(f"corrupt .tmp affected initial settings load: {s1}")

            code_job, body_job = http_request(
                port1,
                "POST",
                "/api/v1/jobs/translation-scan",
                token=token,
                body=SAMPLE_CUDA.encode("utf-8"),
                content_type="text/plain",
            )
            if code_job != 202 or "id" not in json.loads(body_job):
                raise AssertionError(f"run1 translation job submit failed: {code_job} {body_job}")

            # Abrupt crash simulation (TerminateProcess / SIGKILL)
            proc1.kill()
            proc1.wait(timeout=5.0)
            for stream in (proc1.stdout, proc1.stderr):
                if stream is not None:
                    stream.close()
            proc1 = None

            # --- Phase 2: Restart on fresh port with same isolated state dir ---
            port2 = pick_free_port()
            proc2 = subprocess.Popen(
                [
                    str(server_exe),
                    "--port", str(port2),
                    "--token", token,
                    "--experimental-jobs",
                ],
                env=env,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
            )
            spawned_pids.append(proc2.pid)
            wait_health(port2, proc2)

            code2, body2 = http_request(port2, "GET", "/api/v1/settings", token=token)
            if code2 != 200:
                raise AssertionError(f"run2 GET /api/v1/settings failed: {code2} {body2}")
            s2 = json.loads(body2)
            if s2.get("theme") != "light" or s2.get("memory_cap_mib") != 1024 or s2.get("prefetch_policy") != "conservative":
                raise AssertionError(f"persisted settings lost after crash: {s2}")

            code_dev, body_dev = http_request(port2, "GET", "/api/v1/devices", token=token)
            if code_dev != 200 or not json.loads(body_dev).get("devices"):
                raise AssertionError(f"run2 GET /api/v1/devices failed: {code_dev} {body_dev}")

            code_upd, body_upd = http_request(
                port2,
                "POST",
                "/api/v1/settings",
                token=token,
                body=json.dumps({"theme": "dark", "log_verbosity": 1}).encode("utf-8"),
            )
            if code_upd != 200 or json.loads(body_upd).get("theme") != "dark":
                raise AssertionError(f"run2 POST /api/v1/settings failed: {code_upd} {body_upd}")

            persisted = json.loads(settings_file.read_text(encoding="utf-8"))
            if persisted.get("theme") != "dark" or persisted.get("log_verbosity") != 1:
                raise AssertionError(f"settings.json did not persist update cleanly: {persisted}")
        finally:
            stop_cleanly(proc1)
            stop_cleanly(proc2)

    # Verify zero orphan processes remain from our spawned PIDs
    time.sleep(0.15)
    orphans = [pid for pid in spawned_pids if process_alive(pid)]
    if orphans:
        raise AssertionError(f"orphan hcsbridge-rest PIDs survived shutdown: {orphans}")

    print(
        f"CRASH_RECOVERY_PASS server={server_exe} pids={spawned_pids} "
        f"ports=[{port1},{port2}] orphans=0"
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="Crash recovery test for hcsbridge-rest.exe")
    ap.add_argument(
        "--server",
        default=str(DEFAULT_SERVER),
        help="Path to hcsbridge-rest.exe",
    )
    args = ap.parse_args()
    try:
        run_check(Path(args.server))
        return 0
    except Exception as exc:
        print(f"CRASH_RECOVERY_FAIL: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
