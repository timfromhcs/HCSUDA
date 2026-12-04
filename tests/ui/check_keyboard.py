"""Bounded keyboard/focus traversal check for the live Studio UI via Chrome DevTools Protocol."""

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
TAB_LIMIT = 40
MIN_FOCUSABLE = 8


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


def main(rest_exe, chrome_exe):
    rest_port = free_port()
    cdp_port = free_port()
    profile = tempfile.mkdtemp(prefix="hcsuda-kbd-")
    rest = subprocess.Popen([rest_exe, "--port", str(rest_port), "--token", TOKEN],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    browser = None
    try:
        wait_port(rest_port)
        browser = subprocess.Popen([
            chrome_exe, "--headless=new", "--disable-gpu", "--no-first-run",
            "--hide-scrollbars", "--remote-allow-origins=*",
            f"--remote-debugging-port={cdp_port}", f"--user-data-dir={profile}",
            "--window-size=1280,900",
            f"http://127.0.0.1:{rest_port}/ui/",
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

        focus_expr = """(() => {
                const el = document.activeElement;
                if (!el || el === document.body) return {tag: 'BODY'};
                const s = getComputedStyle(el);
                const r = el.getBoundingClientRect();
                const name = el.getAttribute('aria-label') ||
                    (el.labels && el.labels[0] ? el.labels[0].textContent : '') ||
                    (el.textContent || '');
                return {
                    tag: el.tagName, id: el.id,
                    name: String(name).trim().slice(0, 60),
                    outlineStyle: s.outlineStyle, outlineWidth: s.outlineWidth,
                    top: Math.round(r.top), bottom: Math.round(r.bottom),
                    viewportH: innerHeight, scrollY: Math.round(window.scrollY),
                    inViewport: r.top >= 0 && r.left >= 0 &&
                        r.bottom <= innerHeight && r.right <= innerWidth
                };
            })()"""

        observed = []
        for _ in range(TAB_LIMIT):
            cdp("Input.dispatchKeyEvent", {"type": "keyDown", "key": "Tab",
                                           "code": "Tab", "windowsVirtualKeyCode": 9})
            cdp("Input.dispatchKeyEvent", {"type": "keyUp", "key": "Tab",
                                           "code": "Tab", "windowsVirtualKeyCode": 9})
            # Chrome scrolls the focused element into view asynchronously. Poll
            # briefly so we record the settled layout instead of racing it; an
            # element that never reaches the viewport is still reported offscreen.
            state = None
            settle_deadline = time.time() + 1.0
            while True:
                time.sleep(0.04)
                state = evaluate(focus_expr)
                if state.get("tag") == "BODY" or state.get("inViewport"):
                    break
                if time.time() >= settle_deadline:
                    break
            observed.append(state)

        elements = [item for item in observed if item.get("tag") != "BODY"]
        unique = {(item.get("tag"), item.get("id"), item.get("name")) for item in elements}
        unnamed = [item for item in elements if not item.get("name")]
        no_focus_ring = [item for item in elements
                         if item.get("outlineStyle") in ("none", "", "hidden")]
        offscreen = [item for item in elements if not item.get("inViewport")]
        failures = []
        if len(unique) < MIN_FOCUSABLE:
            failures.append(f"only {len(unique)} distinct focusable elements (need {MIN_FOCUSABLE})")
        if unnamed:
            failures.append(f"{len(unnamed)} focused controls have no accessible name")
        if no_focus_ring:
            failures.append(f"{len(no_focus_ring)} focused controls have no visible outline")
        if offscreen:
            failures.append(f"{len(offscreen)} focused controls are outside the viewport")

        try:
            commit = subprocess.check_output(
                ["git", "rev-parse", "HEAD"],
                cwd=str(Path(__file__).resolve().parents[2]),
                text=True, timeout=10).strip()
        except Exception:
            commit = "unknown"
        evidence = {
            "commit": commit,
            "date": time.strftime("%Y-%m-%d", time.gmtime()),
            "tabs": TAB_LIMIT,
            "distinct_focusable": len(unique),
            "unnamed": unnamed,
            "no_focus_ring": no_focus_ring,
            "offscreen": offscreen,
            "sequence": elements[:MIN_FOCUSABLE],
            "result": "PASS" if not failures else "FAIL",
            "failures": failures,
        }
        out = (Path(__file__).resolve().parents[2] / "artifacts" / "v9" / "d4aae3e" /
               "accessibility" / "keyboard-traversal.json")
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(evidence, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        print(json.dumps({"distinct_focusable": len(unique), "failures": failures,
                          "result": evidence["result"]}, sort_keys=True))
        ws.close()
        return 0 if not failures else 1
    finally:
        if browser and browser.poll() is None:
            stop_tree(browser.pid)
        if rest.poll() is None:
            stop_tree(rest.pid)
        shutil.rmtree(profile, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], sys.argv[2]))
