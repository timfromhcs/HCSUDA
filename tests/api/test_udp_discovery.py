"""Verify opt-in UDP LAN discovery: replies only with --lan, and only to the magic probe."""

import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import urllib.request


TOKEN = "0123456789abcdef" * 4
HOST = "127.0.0.1"


def free_port(kind=socket.SOCK_STREAM) -> int:
    with socket.socket(socket.AF_INET, kind) as probe:
        probe.bind((HOST, 0))
        return probe.getsockname()[1]


def wait_health(port: int, deadline: float = 10.0) -> None:
    end = time.time() + deadline
    while time.time() < end:
        try:
            with urllib.request.urlopen(f"http://{HOST}:{port}/api/v1/health", timeout=1) as reply:
                if reply.status == 200:
                    return
        except Exception:
            time.sleep(0.05)
    raise RuntimeError("server did not start")


def probe(discovery_port: int, payload: bytes, timeout: float = 1.5) -> bytes | None:
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.settimeout(timeout)
        sock.sendto(payload, (HOST, discovery_port))
        try:
            return sock.recvfrom(256)[0]
        except (socket.timeout, ConnectionResetError):
            return None


def run_case(exe: str, lan: bool) -> None:
    http_port = free_port()
    discovery_port = free_port(socket.SOCK_DGRAM)
    sandbox = tempfile.mkdtemp(prefix="hcsuda-udp-")
    env = os.environ.copy()
    env["LOCALAPPDATA"] = sandbox
    env["APPDATA"] = sandbox
    flags = ["--port", str(http_port), "--token", TOKEN, "--bind", HOST,
             "--discovery-port", str(discovery_port)]
    if lan:
        flags += ["--lan", "--pairing-code", "135790"]
    with subprocess.Popen([exe, *flags], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                          env=env, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)) as server:
        try:
            wait_health(http_port)
            if lan:
                reply = probe(discovery_port, b"HCSUDA-DISCOVER")
                assert reply is not None, "LAN mode did not answer discovery"
                payload = json.loads(reply.decode("utf-8"))
                assert payload["service"] == "hcsuda", payload
                assert payload["http_port"] == http_port, payload
                # A non-magic datagram must be ignored.
                assert probe(discovery_port, b"GET / HTTP/1.1") is None, "answered a non-magic probe"
            else:
                assert probe(discovery_port, b"HCSUDA-DISCOVER") is None, \
                    "discovery answered without --lan"
        finally:
            server.terminate()
            server.wait(timeout=5)
            shutil.rmtree(sandbox, ignore_errors=True)


def main() -> int:
    exe = sys.argv[1] if len(sys.argv) > 1 else "build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe"
    if not os.path.isfile(exe):
        print(f"missing bridge executable: {exe}")
        return 1
    run_case(exe, lan=True)
    run_case(exe, lan=False)
    print("UDP_DISCOVERY_PASS lan_reply=1 silent_without_lan=1 ignores_non_magic=1")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())