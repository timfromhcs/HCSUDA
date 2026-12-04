"""Bounded CDP E2E workflow & 200%-zoom reflow verification for HCSUDA Studio."""

import base64
import json
import os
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


def main(rest_exe, chrome_exe, out_dir=None):
    rest_port = free_port()
    cdp_port = free_port()
    profile = tempfile.mkdtemp(prefix="hcsuda-e2e-chrome-")
    sandbox_app = tempfile.mkdtemp(prefix="hcsuda-e2e-appdata-")
    env = os.environ.copy()
    env["LOCALAPPDATA"] = sandbox_app
    env["APPDATA"] = sandbox_app

    rest = subprocess.Popen([rest_exe, "--port", str(rest_port), "--token", TOKEN,
                             "--experimental-jobs"],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env)
    browser = None
    ws = None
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
        msg_id = 0

        def cdp(method, params=None):
            nonlocal msg_id
            msg_id += 1
            cid = msg_id
            ws.send(json.dumps({"id": cid, "method": method, "params": params or {}}))
            deadline = time.time() + 10
            while time.time() < deadline:
                reply = json.loads(ws.recv())
                if reply.get("id") == cid:
                    if "error" in reply:
                        raise RuntimeError(f"{method}: {reply['error']}")
                    return reply.get("result", {})
            raise TimeoutError(method)

        def evaluate(expr):
            res = cdp("Runtime.evaluate", {"expression": expr, "returnByValue": True})
            if "exceptionDetails" in res:
                raise RuntimeError(f"JS exception: {res['exceptionDetails']}")
            return res.get("result", {}).get("value")

        def wait_until(expr, desc, timeout=20.0):
            deadline = time.time() + timeout
            while time.time() < deadline:
                val = evaluate(expr)
                if val:
                    return val
                time.sleep(0.1)
            raise RuntimeError(f"Timed out waiting for: {desc}")

        def click_selector(selector):
            box = evaluate(f"""(() => {{
                const el = document.querySelector({json.dumps(selector)});
                if (!el) return null;
                el.scrollIntoView({{block: 'center'}});
                const r = el.getBoundingClientRect();
                return {{x: r.left + r.width / 2, y: r.top + r.height / 2}};
            }})()""")
            if not box:
                raise RuntimeError(f"Missing element: {selector}")
            cdp("Input.dispatchMouseEvent", {"type": "mousePressed", "x": box["x"],
                "y": box["y"], "button": "left", "buttons": 1, "clickCount": 1})
            cdp("Input.dispatchMouseEvent", {"type": "mouseReleased", "x": box["x"],
                "y": box["y"], "button": "left", "buttons": 0, "clickCount": 1})

        wait_until("document.readyState === 'complete'", "document ready")
        wait_until("!(document.getElementById('status')?.textContent || '').includes('Loading')",
                   "initial telemetry hydration")
        wait_until("document.getElementById('cap') !== null", "settings hydration")

        checks = {}

        # 1. Overview refresh
        click_selector("#refresh")
        time.sleep(0.25)
        err = evaluate("document.getElementById('error').textContent")
        dev_rows = evaluate("document.querySelectorAll('#devices tbody tr').length")
        if err or dev_rows < 1:
            raise RuntimeError(f"Overview refresh failed: err={err!r} dev_rows={dev_rows}")
        checks["overview_refresh"] = {"devices": dev_rows, "error": err}

        # 1b. Live Shaders & EN/DE/FR i18n
        click_selector(".lang-btn[data-lang='de']")
        de_tab = evaluate("document.querySelector(\"#tabs .tab-btn[data-tab='all']\").textContent.trim()")
        click_selector(".lang-btn[data-lang='fr']")
        fr_tab = evaluate("document.querySelector(\"#tabs .tab-btn[data-tab='all']\").textContent.trim()")
        click_selector(".lang-btn[data-lang='en']")
        if de_tab != "Übersicht" or fr_tab != "Aperçu":
            raise RuntimeError(f"i18n switch mismatch: de={de_tab!r} fr={fr_tab!r}")
        click_selector("#tabs .tab-btn[data-tab='visuals-tab']")
        wait_until("!document.querySelector(\"div[data-panel='visuals-tab']\").classList.contains('hidden')",
                   "visuals panel visible")
        evaluate("document.getElementById('visMode').value = '1';")
        click_selector("#visStepBtn")
        vis_dev = wait_until("(() => { const v = document.getElementById('mDev').textContent; return v && v !== '—' ? v : ''; })()",
                             "shader frame render")
        checks["i18n_and_shaders"] = {"de": de_tab, "fr": fr_tab, "backend": vis_dev}

        # 1c. Agent IDE SSE stream + JEV triage
        click_selector("#tabs .tab-btn[data-tab='ide-tab']")
        wait_until("!document.querySelector(\"div[data-panel='ide-tab']\").classList.contains('hidden')",
                   "ide panel visible")
        click_selector("#ideJevBtn")
        jev_json = wait_until("(() => { try { const j = JSON.parse(document.getElementById('ideJevOut').textContent); return j.decision ? j : null; } catch { return null; } })()",
                              "jev triage output")
        click_selector("#ideRunBtn")
        sse_out = wait_until("(() => { const t = document.getElementById('ideStreamOut').textContent; return t.includes('SHWTY Mobile') ? t : ''; })()",
                             "agent sse output")
        checks["agent_ide_sse"] = {"jev_decision": jev_json["decision"], "stream_ok": True, "reply_len": len(sse_out)}

        # 1d. Visual pipeline & Train/RSI tab + Auto-RSI persistence toggle
        click_selector("#tabs .tab-btn[data-tab='train-tab']")
        wait_until("!document.querySelector(\"div[data-panel='train-tab']\").classList.contains('hidden')",
                   "train panel visible")
        click_selector("#turboOptBtn")
        turbo_json = wait_until("(() => { try { const j = JSON.parse(document.getElementById('turboPipeOut').textContent); return j.cfg_scale === 1 ? j : null; } catch { return null; } })()",
                                "sd-turbo prompt optimize")
        click_selector("#vlmSortBtn")
        vlm_json = wait_until("(() => { try { const j = JSON.parse(document.getElementById('turboPipeOut').textContent); return j.verdict === 'accept' ? j : null; } catch { return null; } })()",
                              "vlm sort verdict")
        click_selector("#autoRsiToggle")
        wait_until("document.getElementById('rsiStatePill').textContent === 'Auto-RSI: ON'",
                   "auto rsi pill on")
        click_selector("#runRsiBtn")
        rsi_json = wait_until("(() => { try { const j = JSON.parse(document.getElementById('rsiOut').textContent); return j.ok === true && j.merge_strategy ? j : null; } catch { return null; } })()",
                              "rsi step finish")
        checks["train_and_rsi"] = {
            "turbo_steps": turbo_json["steps"],
            "vlm_verdict": vlm_json["verdict"],
            "rsi_strategy": rsi_json["merge_strategy"],
        }

        # 2. AI & Flux Studio workflows
        click_selector("#tabs .tab-btn[data-tab='studio']")
        wait_until("!document.querySelector(\"div[data-panel='studio']\").classList.contains('hidden')",
                   "studio panel visible")
        evaluate("document.getElementById('fitW').value = '1600'; document.getElementById('fitH').value = '900';")
        click_selector("#runFit")
        fit_json = wait_until("(() => { try { const j = JSON.parse(document.getElementById('fitOut').textContent); return j.src && j.src[0] === 1600 ? j : null; } catch { return null; } })()",
                              "autofit response")
        evaluate("document.getElementById('editOp').value = 'rotate90';")
        click_selector("#runEdit")
        edit_json = wait_until("(() => { try { const j = JSON.parse(document.getElementById('fitOut').textContent); return j.ok === true && j.op === 'rotate90' ? j : null; } catch { return null; } })()",
                               "image-edit response")
        click_selector("#runQlora")
        qlora_json = wait_until("(() => { try { const j = JSON.parse(document.getElementById('qloraOut').textContent); return j && (j.ok === true || j.steps !== undefined) ? j : null; } catch { return null; } })()",
                                "qlora response")
        evaluate("document.getElementById('ttsText').value = 'Studio TTS check.';")
        click_selector("#ttsSpeak")
        voice_txt = wait_until("(() => { const t = document.getElementById('voiceOut').textContent; return (t.startsWith('Neural TTS (') || t.startsWith('Browser TTS fallback')) ? t : ''; })()",
                               "tts status", timeout=20.0)
        checks["studio_workflows"] = {
            "autofit": fit_json,
            "image_edit": edit_json,
            "qlora_keys": sorted(qlora_json.keys()),
            "tts_mode": "neural" if voice_txt.startswith("Neural TTS") else "browser_fallback",
        }

        # 3. CUDA Migration (positive + async job + fail-closed negative)
        click_selector("#tabs .tab-btn[data-tab='migrate']")
        wait_until("!document.querySelector(\"div[data-panel='migrate']\").classList.contains('hidden')",
                   "migrate panel visible")
        click_selector("#runTranslate")
        tr_pos = wait_until("(() => { try { const j = JSON.parse(document.getElementById('translateOut').textContent); return j.translated === true ? j : null; } catch { return null; } })()",
                            "positive CUDA translate")
        click_selector("#submitJob")
        tr_job = wait_until("(() => { try { const j = JSON.parse(document.getElementById('translateOut').textContent); return j.submitted && j.status ? j : null; } catch { return null; } })()",
                            "async translation job")
        evaluate("document.getElementById('cudaSrc').value = '__global__ void bad(float* a) { atomicAdd(a, 1.0f); }';")
        click_selector("#runTranslate")
        tr_neg = wait_until("(() => { try { const j = JSON.parse(document.getElementById('translateOut').textContent); return j.translated === false ? j : null; } catch { return null; } })()",
                            "fail-closed negative CUDA translate")
        checks["cuda_migration"] = {
            "positive_translated": tr_pos["translated"],
            "job_id": tr_job["submitted"].get("id"),
            "negative_translated": tr_neg["translated"],
        }

        # 4. MCP & API 12-tool check
        click_selector("#tabs .tab-btn[data-tab='mcp-tab']")
        mcp_count = evaluate("document.querySelectorAll('#mcpTools tbody tr').length")
        mcp_text = evaluate("document.getElementById('mcpTools').textContent")
        if mcp_count != 12 or "hcsuda_vlm_capabilities" not in mcp_text or "hcsuda_qlora_status" not in mcp_text:
            raise RuntimeError(f"MCP tool table mismatch: count={mcp_count}")
        checks["mcp_tools"] = mcp_count

        # 5. Settings & Safety save, reload persistence, and reset
        click_selector("#tabs .tab-btn[data-tab='settings-tab']")
        wait_until("!document.querySelector(\"div[data-panel='settings-tab']\").classList.contains('hidden')",
                   "settings panel visible")
        evaluate("document.getElementById('cap').value = '2048'; document.getElementById('threads').value = '4';")
        click_selector("#saveSettings")
        time.sleep(0.35)
        cdp("Page.reload", {"ignoreCache": True})
        wait_until("document.readyState === 'complete'", "reload ready")
        wait_until("document.getElementById('cap') !== null", "reload settings hydration")
        saved_cap = evaluate("document.getElementById('cap').value")
        saved_threads = evaluate("document.getElementById('threads').value")
        if saved_cap != "2048" or saved_threads != "4":
            raise RuntimeError(f"Settings did not persist across reload: cap={saved_cap} threads={saved_threads}")
        click_selector("#tabs .tab-btn[data-tab='settings-tab']")
        click_selector("#resetSettings")
        wait_until("document.getElementById('cap').value === '0' && document.getElementById('threads').value === '0'",
                   "settings reset")
        checks["settings_roundtrip"] = {"saved_cap": saved_cap, "saved_threads": saved_threads, "reset_ok": True}

        # 5b. Phone Connect state and one-click quick self-test (real API calls)
        click_selector("#refreshPhone")
        phone = wait_until("(() => { const t = document.getElementById('phoneStatus').textContent; return t.includes('LAN:') && t.includes('Pairing code:') ? t : ''; })()",
                           "phone connect status")
        click_selector("#runSelfTest")
        selftest = wait_until("(() => { try { const j = JSON.parse(document.getElementById('selfTestOut').textContent); return j.result === 'SELFTEST_PASS' ? j : null; } catch { return null; } })()",
                              "quick self test", timeout=30.0)
        checks["phone_and_selftest"] = {
            "lan_offline_state": "LAN: off" in phone,
            "checks": selftest["total"],
            "passed": selftest["passed"],
        }
        if out_dir:
            Path(out_dir).mkdir(parents=True, exist_ok=True)
            shot = cdp("Page.captureScreenshot", {"format": "png", "captureBeyondViewport": False})
            raw = base64.b64decode(shot["data"])
            if raw[:8] != b"\x89PNG\r\n\x1a\n" or len(raw) < 4096:
                raise RuntimeError("Invalid self-test screenshot")
            (Path(out_dir) / "studio-selftest-1280x800.png").write_bytes(raw)

        # 6. 200%-zoom-equivalent reflow check (640x400 CSS viewport @ 2x scale = 1280x800 physical)
        click_selector("#tabs .tab-btn[data-tab='all']")
        cdp("Emulation.setDeviceMetricsOverride", {
            "width": 640, "height": 400, "deviceScaleFactor": 2, "mobile": False
        })
        time.sleep(0.25)
        overflow = evaluate("""(() => ({
            innerWidth: window.innerWidth,
            scrollWidth: document.documentElement.scrollWidth
        }))()""")
        if overflow["scrollWidth"] > overflow["innerWidth"]:
            raise RuntimeError(f"Horizontal overflow at 200% zoom (640px): {overflow}")
        checks["zoom_200pct_reflow"] = overflow

        zoom_png_path = None
        if out_dir:
            out_path = Path(out_dir)
            out_path.mkdir(parents=True, exist_ok=True)
            shot = cdp("Page.captureScreenshot", {"format": "png", "captureBeyondViewport": False})
            raw = base64.b64decode(shot["data"])
            if raw[:8] != b"\x89PNG\r\n\x1a\n" or len(raw) < 4096:
                raise RuntimeError("Invalid 200%-zoom screenshot")
            zoom_png = out_path / "studio-200pct-zoom-640x400.png"
            zoom_png.write_bytes(raw)
            zoom_png_path = str(zoom_png)

        # 7. Narrow mobile viewport reflow check (390x844 @ 2x DPR, mobile emulation)
        has_mobile_pin = evaluate(
            "!!(document.getElementById('pinMobile') && document.getElementById('mobileVisionBadge'))"
        )
        if not has_mobile_pin:
            raise RuntimeError("Missing #pinMobile or #mobileVisionBadge in Agent IDE panel")
        v11_ui = evaluate("""(() => ({
            hasTable: !!document.getElementById('v11AdaptersTable'),
            rows: document.querySelectorAll('#v11AdaptersTable tbody tr').length,
            loopcdDisabled: !!(document.getElementById('runLoopcdBtn') && document.getElementById('runLoopcdBtn').disabled),
            badge: (document.getElementById('loopcdBadge') || {}).textContent || ''
        }))()""")
        if not v11_ui["hasTable"] or v11_ui["rows"] != 7 or not v11_ui["loopcdDisabled"]:
            raise RuntimeError(f"V11 Studio adapter/LoopCD state unexpected: {v11_ui}")
        checks["v11_adapters_and_loopcd_ui"] = v11_ui
        cdp("Emulation.setDeviceMetricsOverride", {
            "width": 390, "height": 844, "deviceScaleFactor": 2, "mobile": True
        })
        time.sleep(0.25)
        overflow_mobile = evaluate("""(() => ({
            innerWidth: window.innerWidth,
            scrollWidth: document.documentElement.scrollWidth
        }))()""")
        if overflow_mobile["scrollWidth"] > overflow_mobile["innerWidth"]:
            raise RuntimeError(f"Horizontal overflow on mobile viewport (390px): {overflow_mobile}")
        checks["mobile_390px_reflow"] = overflow_mobile

        if out_dir:
            out_path = Path(out_dir)
            out_path.mkdir(parents=True, exist_ok=True)
            shot_m = cdp("Page.captureScreenshot", {"format": "png", "captureBeyondViewport": False})
            raw_m = base64.b64decode(shot_m["data"])
            if raw_m[:8] != b"\x89PNG\r\n\x1a\n" or len(raw_m) < 4096:
                raise RuntimeError("Invalid 390x844 mobile screenshot")
            mobile_png = out_path / "studio-mobile-390x844.png"
            mobile_png.write_bytes(raw_m)
            evidence_json = out_path / "e2e-workflows.json"
            evidence_json.write_text(json.dumps({
                "date": time.strftime("%Y-%m-%d", time.gmtime()),
                "result": "PASS",
                "checks": checks,
                "zoom_screenshot": zoom_png_path,
                "mobile_screenshot": str(mobile_png),
            }, indent=2, sort_keys=True) + "\n", encoding="utf-8")

        print(json.dumps({"result": "PASS", "workflows": len(checks)}, sort_keys=True))
        return 0
    finally:
        if ws is not None:
            try:
                ws.close()
            except Exception:
                pass
        if browser and browser.poll() is None:
            stop_tree(browser.pid)
        if rest.poll() is None:
            stop_tree(rest.pid)
        shutil.rmtree(profile, ignore_errors=True)
        shutil.rmtree(sandbox_app, ignore_errors=True)


if __name__ == "__main__":
    out_dir = sys.argv[3] if len(sys.argv) > 3 else None
    sys.exit(main(sys.argv[1], sys.argv[2], out_dir))
