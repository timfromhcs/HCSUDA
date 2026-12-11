# V30 Gates — evidence-linked status (2026-12-11T14:12Z)

| Gate | Status | Evidence |
|---|---|---|
| G1 toolchain | PASS | E-05 (NDK/AVD/JBR; Gradle off build path) |
| G2 consent manifest | PASS | E-05 (all asset hashes verified; bootstrap quarantined) |
| G3 app-private shell (Option C) | PASS | E-06, E-09 (`pwd` exit 0, honest label) |
| G4 foreground service + bounded spawn | PASS | E-15 (`isForeground=true`, channel `shwty_local`, stop proven) |
| G5 HF download contract | PASS | E-10 (revision/SHA/cancel/token off argv) |
| G6 agentic desktop shell | PASS | E-14, E-16 (chunked SSE, threads, stop/regenerate, tool cards; ADR-009 resolves approval scope) |
| G7 skills/MCP registry | PASS | E-11, E-16 (2 validated SKILL.md, `GET /api/v1/skills`, OpenAPI 47/47) |
| G8 synthetic diffusion adapter | PASS | E-12, E-09 (`/train` + digest in APK selftest) |
| G9 APK build/install/screenshots | PASS (debug) | E-07, E-09, E-13, E-15 (installed APK, selftest and service screenshots) |
| G10 mobile benchmarks | PASS (limited) | E-13, `MOBILE_BENCHMARKS.md` (raw samples, thermal state, limits) |
| G11 docs/README honesty | PASS | doc/version gates (v16.0.2 published; v17.0.0 dev-only) |
| G12 release | PENDING | Owner authorized push; no tag, GitHub release or cloud deploy performed |
| G13 owner blockers visible | PASS | `STATUS.md`, `FAILURES.md`, `RELEASE.md`, `ADR-009.md` |

`SKIP` is never `PASS`. Three UI browser tests remain skipped, not passed. No stable claim.
