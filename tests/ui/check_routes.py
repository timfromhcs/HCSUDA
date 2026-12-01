"""Bounded CDP route sweep: click every Studio tab, verify panels and capture screenshots."""

import base64
import json
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import urllib.request
from pathlib import Path

import websocket

TOKEN = "0123456789abcdef" * 4
EXPECTED_TABS = ["all", "ide-tab", "visuals-tab", "studio", "train-tab", "models", "migrate", "mcp-tab", "settings-tab"]


def free_port():
    listener = socket.socket()
    listener.bind(("127.0.0.1", 0))
    port = listener.getsockname()[1]
    listener.close()
    return port


def wait_port(port, timeout=10.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=0.5):
                return
        except OSError:
            time.sleep(0.1)
    raise RuntimeError(f"port {port} did not open")


def stop_tree(pid):
    subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"],
                   capture_output=True, text=True, errors="ignore")


def main(rest_exe, chrome_exe, screenshot_dir):
    rest_port = free_port()
    cdp_port = free_port()
    profile = tempfile.mkdtemp(prefix="hcsuda-routes-")
    rest = subprocess.Popen([rest_exe, "--port", str(rest_port), "--token", TOKEN],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    browser = None
    try:
        wait_port(rest_port)
        browser = subprocess.Popen([
            chrome_exe, "--headless=new", "--disable-gpu", "--no-first-run",
            "--hide-scrollbars", "--remote-allow-origins=*",
            f"--remote-debugging-port={cdp_port}", f"--user-data-dir={profile}",
            "--window-size=1280,800", f"http://127.0.0.1:{rest_port}/ui/",
        ], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        wait_port(cdp_port)
        targets = json.loads(urllib.request.urlopen(
            f"http://127.0.0.1:{cdp_port}/json/list", timeout=8).read())
        page = next(t for t in targets if t.get("type") == "page" and "/ui/" in t.get("url", ""))
        ws = websocket.create_connection(page["webSocketDebuggerUrl"], timeout=8)
        message_id = 0

        def cdp(method, params=None):
            nonlocal message_id
            message_id += 1
            current = message_id
            ws.send(json.dumps({"id": current, "method": method, "params": params or {}}))
            deadline = time.time() + 8
            while time.time() < deadline:
                reply = json.loads(ws.recv())
                if reply.get("id") == current:
                    if "error" in reply:
                        raise RuntimeError(f"{method}: {reply['error']}")
                    return reply.get("result", {})
            raise TimeoutError(method)

        def evaluate(expression):
            result = cdp("Runtime.evaluate", {"expression": expression, "returnByValue": True})
            return result.get("result", {}).get("value")

        deadline = time.time() + 10
        while time.time() < deadline and evaluate("document.readyState") != "complete":
            time.sleep(0.1)
        if evaluate("document.readyState") != "complete":
            raise RuntimeError("UI did not finish loading")

        # Wait briefly for initial live API telemetry hydration so screenshots show live data.
        hydrate_deadline = time.time() + 5
        while time.time() < hydrate_deadline:
            status_text = evaluate("document.getElementById('status')?.textContent || ''")
            if status_text and "Loading" not in status_text:
                break
            time.sleep(0.1)
        err_text = evaluate("document.getElementById('error')?.textContent || ''")
        if err_text:
            raise RuntimeError(f"UI reported runtime error on load: {err_text}")

        buttons = evaluate("""Array.from(document.querySelectorAll('#tabs .tab-btn')).map(b => {
            const r = b.getBoundingClientRect();
            return {tab: b.dataset.tab, name: b.textContent.trim(),
                    x: r.left + r.width / 2, y: r.top + r.height / 2};
        })""")
        discovered = [item["tab"] for item in buttons]
        if discovered != EXPECTED_TABS:
            raise RuntimeError(f"unexpected tab set: {discovered}")

        routes = []
        for button in buttons:
            cdp("Input.dispatchMouseEvent", {"type": "mousePressed", "x": button["x"],
                "y": button["y"], "button": "left", "buttons": 1, "clickCount": 1})
            cdp("Input.dispatchMouseEvent", {"type": "mouseReleased", "x": button["x"],
                "y": button["y"], "button": "left", "buttons": 0, "clickCount": 1})
            time.sleep(0.15)
            state = evaluate("""(() => ({
                active: document.querySelector('#tabs .tab-btn.active').dataset.tab,
                pressed: Array.from(document.querySelectorAll('#tabs .tab-btn'))
                    .filter(b => b.getAttribute('aria-pressed') === 'true')
                    .map(b => b.dataset.tab),
                visible: Array.from(document.querySelectorAll('main > div[data-panel]'))
                    .filter(p => !p.classList.contains('hidden'))
                    .map(p => p.dataset.panel)
            }))()""")
            shot = cdp("Page.captureScreenshot", {"format": "png", "captureBeyondViewport": False})
            raw = base64.b64decode(shot["data"])
            screenshot = Path(screenshot_dir) / f"route-{button['tab']}-1280x800.png"
            screenshot.parent.mkdir(parents=True, exist_ok=True)
            screenshot.write_bytes(raw)
            expected_visible = EXPECTED_TABS if button["tab"] == "all" else [button["tab"]]
            failures = []
            if state["active"] != button["tab"]:
                failures.append("wrong active tab")
            if state["pressed"] != [button["tab"]]:
                failures.append("wrong aria-pressed state")
            if sorted(state["visible"]) != sorted(expected_visible):
                failures.append("wrong visible panels")
            if raw[:8] != b"\x89PNG\r\n\x1a\n" or len(raw) < 4096:
                failures.append("invalid or tiny screenshot")
            routes.append({
                "tab": button["tab"],
                "name": button["name"],
                "active": state["active"],
                "pressed": state["pressed"],
                "visible_panels": state["visible"],
                "screenshot": str(screenshot),
                "bytes": len(raw),
                "failures": failures,
            })

        failing = [item for item in routes if item["failures"]]
        try:
            commit = subprocess.check_output(
                ["git", "rev-parse", "HEAD"],
                cwd=str(Path(__file__).resolve().parents[2]),
                text=True, timeout=10,
            ).strip()
        except Exception:
            commit = "unknown"
        evidence = {
            "commit": commit,
            "date": time.strftime("%Y-%m-%d", time.gmtime()),
            "viewport": "1280x800",
            "tabs": len(routes),
            "routes": routes,
            "result": "PASS" if not failing else "FAIL",
        }
        out = Path(screenshot_dir).parent / "route-sweep.json"
        if len(sys.argv) > 4:
            out = Path(sys.argv[4])
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(evidence, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        print(json.dumps({"tabs": len(routes), "result": evidence["result"],
                          "failed": [item["tab"] for item in failing]}, sort_keys=True))
        ws.close()
        return 0 if not failing else 1
    finally:
        if browser and browser.poll() is None:
            stop_tree(browser.pid)
        if rest.poll() is None:
            stop_tree(rest.pid)
        shutil.rmtree(profile, ignore_errors=True)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], sys.argv[3])
