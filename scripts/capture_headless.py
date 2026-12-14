#!/usr/bin/env python3
"""V40-002: deterministic headless viewport screenshots (Edge) for Studio + web demo.

Studio is served by the locally built hcsbridge-rest (loopback); the demo by a
throwaway python http.server. Each shot gets a fresh Edge profile dir.
Light-theme/reduced-motion variants are captured via the interactive browser.
"""

import hashlib
import os
import pathlib
import subprocess
import sys
import tempfile
import time
import urllib.request

REPO = pathlib.Path(__file__).resolve().parent.parent
OUT = REPO / "docs" / "screenshots" / "v40"
OUT.mkdir(parents=True, exist_ok=True)
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
STUDIO_PORT, DEMO_PORT = 18765, 18767


def wait_ok(url, tries=20):
    for _ in range(tries):
        try:
            with urllib.request.urlopen(url, timeout=3) as r:
                if r.status == 200:
                    return True
        except Exception:
            time.sleep(0.5)
    return False


def main() -> int:
    env = dict(os.environ, HCSUDA_NO_BROWSER="1")
    studio = subprocess.Popen(
        [str(REPO / "build/windows-release/Release/hcsbridge-rest.exe"),
         "--port", str(STUDIO_PORT)],
        cwd=REPO, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    demo = subprocess.Popen(
        [sys.executable, "-m", "http.server", str(DEMO_PORT), "--bind", "127.0.0.1"],
        cwd=REPO / "webgpu-demo", stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        if not wait_ok(f"http://127.0.0.1:{STUDIO_PORT}/api/v1/health"):
            print("CAPTURE_FAIL studio server not healthy")
            return 1
        if not wait_ok(f"http://127.0.0.1:{DEMO_PORT}/"):
            print("CAPTURE_FAIL demo server not healthy")
            return 1
        shots = [
            (f"http://127.0.0.1:{STUDIO_PORT}/ui/", "1440,900", "studio-1440x900.png"),
            (f"http://127.0.0.1:{STUDIO_PORT}/ui/", "1280,800", "studio-1280x800.png"),
            (f"http://127.0.0.1:{STUDIO_PORT}/ui/", "820,1180", "studio-tablet-820x1180.png"),
            (f"http://127.0.0.1:{STUDIO_PORT}/ui/", "390,844", "studio-mobile-390x844.png"),
            (f"http://127.0.0.1:{DEMO_PORT}/", "1280,800", "webdemo-1280x800.png"),
            (f"http://127.0.0.1:{DEMO_PORT}/", "390,844", "webdemo-mobile-390x844.png"),
        ]
        for url, size, name in shots:
            out = OUT / name
            with tempfile.TemporaryDirectory() as profile:
                r = subprocess.run(
                    [EDGE, "--headless=new", "--disable-gpu", "--disable-extensions",
                     "--hide-scrollbars", f"--user-data-dir={profile}",
                     f"--window-size={size}", f"--screenshot={out}", url],
                    capture_output=True, text=True, timeout=90)
            if not out.is_file() or out.stat().st_size == 0:
                print(f"CAPTURE_FAIL {name} rc={r.returncode} err={r.stderr[-300:]}")
                return 1
            h = hashlib.sha256(out.read_bytes()).hexdigest()[:16]
            print(f"CAPTURE_PASS {name} {size} sha256={h} bytes={out.stat().st_size}")
    finally:
        studio.kill()
        demo.kill()
    print("HEADLESS_CAPTURE_PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
