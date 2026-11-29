# Next cycle plan — refreshed release + verification loops

Created 2026-11-29 after the user requested: Vercel deploy, EXE release, README update, main merge,
then a new plan worked through Build-Test-Fix loops.

## Current verified state

| Item | Evidence |
|---|---|
| Cloud | `https://hcsuda-webgpu-demo.vercel.app` production alias, 200 for index/app.js/kernel.wasm |
| Local EXE | SHA-256 `B25DDE7ABB72376F478C72D9EF28A4B5F6A4396FAD0B6DF5A25BD476F9F286AD`, artifact scan PASS |
| Tests | 96/96 HCS, 93/93 CPU-only, 96/96 validation |
| CI | 8/8 hosted jobs green |
| Git | `main` clean, pushed |

## Phase 1 — publish the refreshed artifacts
- [ ] Annotated tag `v0.1.0-rc.4` pushed to `origin`.
- [ ] GitHub Release `v0.1.0-rc.4` with the new EXE, its `.sha256` and `sbom.json`.
- [ ] Release notes describe local + cloud artifacts with the new checksum.

## Phase 2 — README and status alignment
- [ ] Release badge/link/status line point to `v0.1.0-rc.4`.
- [ ] publication.md and RELEASE_CHECKLIST record rc.4 and the refreshed cloud deployment.
- [ ] TEST_MATRIX evidence rows use the new checksum.

## Phase 3 — Build-Test-Fix loops (repeat until all boxes checked)
- [ ] Full local gate check: windows-tests, windows-cpu-only, windows-validation, analyze.
- [ ] Security/contract gates: check-secrets, check-openapi, check-artifact, WASM kernel gate.
- [ ] Vercel public alias returns 200 for all static assets.
- [ ] Hosted CI 8/8 green on the merged `main` commit.
- [ ] Each iteration: implement → build → test → fix/record → commit → push.

## Phase 4 — honest scope
- External owner actions (code signing, clean-VM test, cross-vendor hardware) remain documented in
  `docs/release/EXTERNAL_BLOCKERS.md`. No stable v1.0.0 claim while they are open.

## Exit
All Phase 1–3 boxes checked, hosted CI green, README and release notes agree with the tagged build.
The endless background loop and 2-minute pulse keep driving the iterations.
