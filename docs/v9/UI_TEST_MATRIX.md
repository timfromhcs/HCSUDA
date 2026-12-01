# HCSUDA V9 UI Test Matrix

| Surface | Route / Control | Verification Status | Notes |
|---|---|---|---|
| Dashboard (`ui_page.cpp`) | `/` · Device & Memory overview | `verified` (`hcs_ui_capture`, 1440x900 and 1280x800) | V7/H7 branding reconciled to `HCSUDA Studio` / `HCS` (`1770a45`); desktop screenshots versioned at `artifacts/v9/d4aae3e/screenshots/` and visually reviewed (2026-12-01). |
| Narrow layout | 500x844 overview | `verified` (visual review) | After the V9-030 CSS rule the navigation wraps and tables fit at the minimum viewable width; screenshot `studio-500x844-viewport-probe.png`. |
| Narrow layout | 390x844 overview | `unverified` (tool limit) | Headless Chrome enforces `innerWidth=500`; width 390 produces a cropped PNG, not a reflow test. The tool now rejects widths below 500 (`V9-F-002`); no responsive claim below 500. |
| Accessibility (stable Overview route) | focus ring, labels, tab state, live regions, colour contrast | `verified` (scoped, regression-guarded) | `hcs_ui_a11y` CTest target runs 19 served-DOM/contrast checks; 4/4 CTest targets passed in `windows-tests` and `windows-validation`; full WCAG claim still open. |
| Accessibility (keyboard traversal) | 40 Tab presses, live 1280x900 UI | `verified` (scoped) | CTest `hcs_ui_keyboard` runs `tests/ui/check_keyboard.ps1` (26 checks, browser/dependency-aware skip); evidence `artifacts/v9/d4aae3e/accessibility/keyboard-traversal.json`. |
| Route sweep (all 6 Studio tabs) | Overview, AI & Flux Studio, Model Vault, CUDA Migration, MCP & API, Settings & Safety | `verified` (tab switching + live load) | CTest `hcs_ui_routes` runs `tests/ui/check_routes.ps1` (6/6 tabs clicked via CDP, `aria-pressed` & visible panel check, zero load error, >=4 KiB PNGs); visual inspection caught two UI defects (`h2` flex split on two headings and hardcoded 10 vs 12 MCP tools) queued for `V9-059`. |
| Accessibility (full WCAG 2.2 AA) | keyboard traversal, screen reader, 200% zoom, all routes | `unverified` | Keyboard traversal and route sweep verified; no screen-reader run, 200%-zoom test, interactive E2E workflow sweep or contrast audit across all states — G7 remains Partial. |
| Screenshot tooling | `tests/ui/capture_ui.ps1 -Viewport W,H` | `smoke-tested` | Default 1280,900 preserved; invalid and sub-500 viewports rejected with exit 1; headless Chrome/Edge capture verified at 500x844, 1280x800 and 1440x900. |
| REST API (`hcsbridge-rest`) | `/health`, `/version`, `/api/v1/*` | `verified` | `test_rest_framing.py` (`REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `REST_TRANSLATION_JOBS_PASS`) & `check-openapi.ps1` (`21 paths`). |
| MCP Server (`hcsbridge-mcp`) | `stdio` (`2025-11-25`) | `verified` | `test_stdio.py` & `test_sdk.py` (`MCP_SDK_SMOKE_PASS sdk=1.27.2`). |
