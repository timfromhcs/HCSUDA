# Next cycle plan — completed cycle and verified state

Created 2026-11-29 after a cycle request (cloud demo, EXE release, README update, main merge,
Build-Test-Fix loops). Refreshed 2026-11-29 after the portability/gap-closure cycle.

## Current verified state

| Item | Evidence |
|---|---|
| Release | `v1.0.0-rc.30`, unsigned single-file EXE with published SHA-256 and SBOM |
| Cloud | `https://hcsuda-webgpu-demo.vercel.app` production alias (standalone WebGPU/WASM demo) |
| Windows tests | `windows-tests` 119/119, CPU-only 100/100, validation 100/100 with zero errors |
| Portable tests | `linux-cpu` 117/117 on GCC 14 (non-MSVC core + CPU backend + REST/MCP/IR) |
| CI | hosted Windows jobs green (run IDs in `docs/TEST_MATRIX.md`); new `linux-cpu` job pending first hosted run |
| Git | session branch pushed via Git credential helper; `main` merge pending because the CI loop keeps advancing it (see handoff) |

## Phase 1 — published artifacts (done)

- [x] EXE, `.sha256` and `sbom.json` published on the `v1.0.0-rc.30` GitHub Release.
- [x] Release notes, README and status documents reference that identity.
- [x] Vercel demo deployed and described as a standalone demo, not the native runtime.

## Phase 2 — README and status alignment (done)

- [x] Release badge/link/status line point to `v1.0.0-rc.30`.
- [x] publication.md, RELEASE_CHECKLIST and TEST_MATRIX agree with the tagged build.
- [x] Stale version literals and escaped `\n` sequences removed from plan/matrix/matrix docs.

## Phase 3 — Build-Test-Fix loops

- [x] Windows gate set re-recorded in `docs/TEST_MATRIX.md` (native, CPU-only, validation, analyze).
- [x] Security/contract gates: check-secrets, check-openapi, check-artifact, WASM kernel gate.
- [x] Portable Linux CPU gate implemented and executed locally: configure, build, 117/117 tests.
- [ ] Hosted `linux-cpu` job first run green — requires a push with valid GitHub credentials.
- [ ] Hosted Windows CI re-run on the merge commit — same credential constraint.

## Phase 4 — honest scope

External owner actions (code signing, clean-VM test, cross-vendor hardware) remain documented in
`docs/release/EXTERNAL_BLOCKERS.md` and `docs/PLAN_NEXT_STABLE.md`. No stable `v1.0.0` claim is
made while they are open.

## Exit

Hosted CI green for both the Windows and `linux-cpu` jobs, README and release notes agree with the
tagged build, and every remaining item is either internally closed or listed verbatim as an owner
action. See `docs/HANDOFF_PLAN.md` for the next agent's exact commands.
