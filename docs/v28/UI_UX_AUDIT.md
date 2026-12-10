# V28.1 UI/UX audit — honest, severity-ranked (2026-12-10T22:07Z)

Evidence: `docs/screenshots/v27/*`, `docs/v27/VISUAL_QA.md`, `tests/ui/check_a11y.ps1`, `src/api/rest/studio/{index.html,app.js,studio.css}`, `webgpu-demo/index.html`, CTest output on the final tree. Scope: Studio Web UI + WebGPU demo; SHWTY Mobile is a separate AOSP-only proof.

## Severity-ranked issues

| Severity | Issue | Evidence / status |
|---|---|---|
| P0 | Three UI CTest targets are explicit SKIPs; no hosted keyboard/route/E2E coverage | CTest 19/19: `hcs_ui_keyboard`, `hcs_ui_routes`, `hcs_ui_e2e` printed `SKIP:`; FIX-004 makes this truthful, not PASS |
| P0 | No screen-reader or 200 % zoom proof | historical v9 notes and `docs/v27/VISUAL_QA.md` label unverified; no assistive-technology run exists |
| P0 | No live-agent plan viewer / heartbeat telemetry | `docs/KNOWN_LIMITATIONS.md` has no agent diagnostics page; V28 Part A required it |
| P1 | Light theme had no visual proof until V27; contrast gate initially dark-only | V27 added `studio-desktop-light-1280x800.png`; `check_a11y.ps1` now checks light pairs |
| P1 | Settings theme select drifted from `data-theme` | Fixed in `app.js` saveSettings handler; needs a regression test (not yet present) |
| P1 | Reduced motion had two values and string-only test | Unified to `1ms` in `studio.css`; computed-duration test not yet present |
| P1 | No compact/medium/expanded semantic layout proof for Android | AVD screenshots show AOSP UI only; no SHWTY APK built; window size classes not verified in app |
| P1 | WebGPU demo lacks colour-scheme, reduced-motion and ARIA landmarks beyond bare tags | `webgpu-demo/index.html` now has meta/favicon but no skip-link/aria controls |
| P2 | Brand assets lack monochrome/reversed variants and 16/32 px inspected set | `ui/assets/brand/` has 4 files; no raster inspection proof |
| P2 | Social preview uploaded? | image exists (`docs/assets/social-preview.png`); `SEO_OWNER_ACTION` remains open |
| P2 | Screenshot evidence is browser/AVD, not physical phone | explicitly stated; A1/A3 remain owner gates |

## What is verified

- Theme toggle, density toggle, skip link, `aria-pressed` tabs, `aria-live` regions, keyboard shortcuts and 960/640 px breakpoints exist in code (`studio.css:15-108,220-229,401-424`; `app.js:1079-1139`; `index.html:13-50`).
- Six current browser screenshots and three Playwright accessibility snapshots exist with byte sizes and SHA-256 prefixes in `docs/v28/VISUAL_QA.md`.
- Light/dark, tablet (820×1180), mobile (390×844), reduced-motion and dashboard (1440×900) viewports are captured from the local loopback server.
- `check_a11y.ps1` reports `PASS: served Studio a11y contract (22 checks)` on the final tree.

## WCAG 2.2 mapping (honest)

- Relevant SCs: 1.4.3 contrast (both themes checked), 2.4.7/2.4.11 focus visible/not obscured (code-level only), 2.5.8 target size ≥24×24 (not measured), 3.3.2 labels/instructions (DOM checks), 2.3.3 animation from interactions (reduced-motion CSS, not runtime-measured).
- No claim of full WCAG conformance.

`last_reviewed: 2026-12-10T22:07Z` · `commit: 08fe43d` · `next_single_action: add computed-duration and theme-drift regression tests`
