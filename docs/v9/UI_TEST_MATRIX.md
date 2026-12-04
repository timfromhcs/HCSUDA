# HCSUDA V9 UI Test Matrix

> **CI note:** the browser-dependent targets (`hcs_ui_keyboard`, `hcs_ui_routes`, `hcs_ui_e2e`) run
> in headless Chrome/Edge and **SKIP (`exit 0`) on a hosted CI runner that has no browser or no
> `websocket-client`**. They are therefore verified **locally** on the reference machine; a green
> hosted run is not UI evidence. `hcs_ui_capture` and `hcs_ui_a11y` are static served-DOM checks and
> do run in CI.

| Surface | Route / Control | Verification Status | Notes |
|---|---|---|---|
| Dashboard (Studio) | `/` · Overview cockpit | `verified` (`hcs_ui_capture`, 1440x900, 1280x800, 390x844 mobile) | Branding is `HCSUDA Studio v10.0.0-rc.4`. Screenshots under `docs/screenshots/v10/`. |
| Narrow layout | 500x844 overview | `verified` (visual review) | Navigation wraps and tables fit at the minimum viewable width. |
| Narrow layout | 390x844 mobile emulation | `verified` (CDP metrics override) | `Emulation.setDeviceMetricsOverride` (`390x844`, 2x DPR, `mobile: true`) verifies `scrollWidth == innerWidth == 390` (`hcs_ui_e2e`) + `docs/screenshots/v10/studio-mobile-390x844.png`. **Skips on hosted CI.** |
| Accessibility (stable Overview) | focus ring, labels, tab state, live regions, contrast | `verified` (scoped) | `hcs_ui_a11y` runs 19 served-DOM/contrast checks; runs in CI. Full WCAG claim open. |
| Accessibility (keyboard traversal) | 40 Tab presses, live UI | `verified` (scoped, local) | `hcs_ui_keyboard` → `{"distinct_focusable": 38, "failures": [], "result": "PASS"}`; **skips on hosted CI**. |
| Route sweep (all **9** Studio tabs) | Overview, Agent IDE, Live Shaders & CPU, AI & Voice Studio, Train & RSI Loop, Model Vault, CUDA Migration, MCP & API, Settings & Safety | `verified` (local) | `hcs_ui_routes` clicks 9/9 tabs via CDP with `aria-pressed` + visible-panel checks and ≥4 KiB PNGs; evidence `artifacts/v9.5/screenshots/route-sweep.json` (records `git rev-parse HEAD`). **Skips on hosted CI.** |
| Interactive E2E workflows, 200% zoom & mobile reflow | Refresh, autofit, image-edit, QLoRA, TTS, CUDA positive/job/negative, 12 MCP tools, Settings save/reload/reset, EN/DE/FR tabs, Train & RSI + Auto-RSI toggle, `#pinMobile`/`#mobileVisionBadge`, **Phone Connect status**, **Quick Self-Test**, 640x400@2x zoom, 390x844 mobile | `verified` (local) | `hcs_ui_e2e` **12/12** against isolated `LOCALAPPDATA`; `SELFTEST_PASS` from 8 real REST endpoints and `phoneStatus` LAN state asserted; `scrollWidth == innerWidth` at 2× zoom (640px) and mobile (390px). Evidence `docs/screenshots/v10/studio-selftest-1280x800.png` and `e2e-workflows.json`. **Skips on hosted CI.** |
| Phone Connect panel (`rc.4`) | Settings → `#refreshPhone`, `#copyPairing`, `/api/v1/mobile/status` | `verified` (state/evidence) | `OPEN_BROWSER_PHONE_STATUS_PASS scenarios=2`: loopback shows `LAN: off` and no code; LAN mode shows port, `0.0.0.0` bind and a live 6-digit code from the authenticated endpoint. No code is persisted; no physical phone tested. |
| SHWTY Mobile Android chat (emulator) | Chat composer, RSI loop, tool commands, settings web opt-in, self-test intent | `verified` (x86_64 API-35 emulator), `unverified` (ARM64 device) | `SELFTEST_PASS`, chat answer, 2-cycle RSI checkpoint; screenshot `docs/screenshots/android/emulator-chat.png`. Evidence `docs/v12/ANDROID_EMULATOR_EVIDENCE.md`. |
| Studio quick self-test (`rc.4`) | Settings → `#runSelfTest`, `#selfTestOut` | `verified` (browser E2E) | Eight real API calls (health, version, runtime status, memory budget, inference probe, adapters, LoopCD, RSI); output is `SELFTEST_PASS` with per-check detail. A health check, not a quality claim. |
| Opt-in LAN pairing & mobile endpoints | `POST /api/v1/mobile/{pair,screen,vision,voice}`, `GET /api/v1/mobile/status`, UDP `HCSUDA-DISCOVER` | `verified` (loopback) | `rest_mobile_pairing_and_lan_status`, `rest_mobile_vision_accepts_and_records_frames`, `rest_mobile_voice_validates_and_handles_stt`, `rest_mobile_and_rsi_negative_bounds`, `test_udp_discovery.py` (`UDP_DISCOVERY_PASS`); pairing is `404` by default, `401`/`200` gated in LAN mode. No physical phone tested. |
| REST API (`hcsbridge-rest`) | `/health`, `/version`, `/api/v1/*` | `verified` | `test_rest_framing.py` (`REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `REST_TRANSLATION_JOBS_PASS`, `OPENAPI_LIVE_ROUTES_PASS covered=37/37`) & `check-openapi.ps1` (`37 paths`). |
| MCP Server (`hcsbridge-mcp`) | `stdio` JSON-RPC | `verified` | `test_stdio.py` & `test_sdk.py` (`MCP_SDK_SMOKE_PASS sdk=1.27.2`). |
| Accessibility (full WCAG 2.2 AA) | screen reader (NVDA/Narrator) | `unverified` | Keyboard traversal, 200%-zoom & 390x844 reflow, 9-tab sweep and E2E workflows verified; live screen-reader traversal remains unverified. |
