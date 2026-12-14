# V30 Release — prepared, not published

Target v17.0.0 only after G1–G13. Last published stable v16.0.2 @ `73774cb`. The owner confirmed on 2026-12-11T13:55Z: fix everything, update docs/screenshots/benchmarks, then push.

Executed release-adjacent work:
- Feature branch push is authorized and will be performed; **no force push to `main`**, no tag, no GitHub release, no cloud deployment (AGENTS.md rule 3 and rule 16).
- Published truth remains v16.0.2; repository version gates still assert 16.0.2.
- Debug APK `artifacts/SHWTY-Mobile-v17.0.0.apk`, SHA-256 `fdee52a5fb407191…`, is a development artifact, not a signed release.
- Evidence: `docs/v30/EVIDENCE_INDEX.md` E-01…E-16; gates in `docs/v30/GATES.md`.
- Screenshots: `docs/screenshots/v30/{shwty-selftest,shwty-service,studio-agent-stream}.png`.
- Benchmarks: `docs/v30/MOBILE_BENCHMARKS.md`.

Open before any tag/release: release keystore/signing (APK_DEBUG_SIGNING), Termux A/B licence decision, physical arm64 QA, and B-007 halt. No stable claim.
