# V40 Status — execution ledger (plan: AGENTS_HCSUDA_V40.md)

```text
UTC: 2026-12-14
published: v17.0.1 (tag c44d677; signed installer asset 18814d56…)
```

| Package | Status | Evidence |
|---|---|---|
| V40-000 v17.0.1 release chain | DONE | PR #12 merged (`c44d677`), tag v17.0.1, release workflow success, installer signed + silent-tested + re-uploaded, SHA256SUMS download-verified (`18814d56…` exe, `fa6691b6…` wheel) |
| V40-001 GPU bridge diagnosis | DONE | `docs/v40/GPU_BRIDGE.md` (both cards × all paths, exact errors) |
| V40-002 Headless GUIs | DONE | `scripts/capture_headless.py`, 6 shots in `docs/screenshots/v40/` + `SCREENSHOTS.md` |
| V40-003 Vercel parity section | DONE (live) | section in `webgpu-demo/index.html`; WASM test PASS; production deployment `dpl_79gjB7GH…` on the public `hcsuda-webgpu-demo` project serves it (alias HTTP 200, len 26695, parity+HF verified 2026-12-14) |
| V40-004 API sync | DONE | drift found (`/api/v1/dllm/frames` missing) and fixed; OpenAPI 48 paths PASS (`API_SYNC.md`) |
| V40-005 Android APK test | DONE | 17.0.1 APK built (`versionCode=170001` dumpsys-verified), installed + started in AVD, screenshot `shwty-avd-v171.png` SHA `D99CEC93…` |
| V40-006 Parity refresh | DONE | `docs/v40/PARITY_REFRESH.md` |
| V40-007 Final gates + merge | DONE | PR #13 merged (`446866a`), main CI green (run 49298420101), Vercel production verified live |

Research: 5 project + 5 web rounds. Halts unchanged: B-007, A2, A3; A1 now partially closed (signed, untrusted chain).
