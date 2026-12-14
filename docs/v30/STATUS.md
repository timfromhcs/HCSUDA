# V30 Status — HCSUDA V29 platform execution ledger

> Authority: `AGENTS_HCSUDA_V29.md` (§15 amendment is authoritative). Published truth: `docs/STATUS_CURRENT.md` (v16.0.2). Target v17.0.0 is a development identity; no tag, GitHub release or cloud deployment was created.

```text
UTC: 2026-12-11T14:12Z
base: v16.0.2 @ 73774cb; branch build/mingw-portability
active package: final documentation, screenshots and benchmarks; then owner-confirmed push
final debug APK SHA-256: fdee52a5fb407191… (E-15); supersedes 7afad54d… (E-13) and 6286e3b4… (E-07)
```

| Package | Status | Evidence / note |
|---|---|---|
| V29-000 | DONE | `AGENTS_HCSUDA_V29.md` §15/§16 added; ledger reconciled to measured state |
| V29-001 | DONE | NDK `29.0.14206865`, AVD `hcsuda_v26`, JBR `25.0.4.1` verified; Gradle is off the build path (headless aapt2 script) — E-05 |
| V29-002 | DONE | All ONNX/AAR SHA-256 values verified; bootstrap quarantined — E-05 |
| V29-003 | OPEN (owner) | Official/standalone Termux (options A/B) still needs an owner licence/ADR decision; Option C is complete and proven |
| V29-004 | DONE | Option C shell implemented, compiled and proven in AVD (`pwd`, exit 0) — E-06, E-09 |
| V29-005 | DONE | 2 validated `SKILL.md` entries and `GET /api/v1/skills`; OpenAPI 47/47 — E-11, E-16 |
| V29-006 | DONE | revision/SHA pinned end-to-end, token off argv via stdin, UI revision/SHA/cancel — E-10 |
| V29-007…008 | DONE | True chunked SSE, threads, Stop/Regenerate, tool cards; approval/worktree/plan resolved as not applicable by `ADR-009.md` — E-14, E-16 |
| V29-009 | DONE (assets) | Owner-selectable SVG marks under `docs/brand/`; no brand self-declared — E-16 |
| V29-010 | DONE | V28 synthetic diffusion runtime packages green; APK wires `/train` with digest `3585c110…` — E-12, E-09 |
| V29-011 | DONE (debug) | APK built, installed, selftested; foreground service start/stop proven in AVD — E-07, E-09, E-13, E-15 |
| V29-012 | DONE (limited) | Raw process-restart samples, thermal state, non-comparability limits — E-13, `MOBILE_BENCHMARKS.md` |
| V29-013 | DONE | README/doc/version gates pass; v16.0.2 published, v17.0.0 development-only |
| V29-014…015 | PENDING | Push authorized by owner; tag/push-to-main/GitHub release/cloud publish not performed |

Screenshots: `docs/screenshots/v30/shwty-selftest.png`, `shwty-service.png`, `studio-agent-stream.png`. No model quality, official Termux integration, physical QA or stable claim.
