# Next cycle plan — current state and what remains (2026-11-30)

Created 2026-11-29; rewritten 2026-11-30 to reflect the measured `v4.0.0-rc.2` state instead of
the old rc.31 numbers. The authoritative path to the next stable major is
`docs/MASTERPLAN_V4_STABLE.md`; this file is the short cycle view.

## Current verified state

| Item | Evidence |
|---|---|
| Release | `v4.0.0-rc.2`, unsigned single-file EXE with published SHA-256 `21000B45…76592` and SBOM |
| Cloud | `https://hcsuda-webgpu-demo.vercel.app` production alias (standalone WebGPU/WASM demo, not native runtime) |
| Windows tests | Vulkan 211/211, CPU-only 207/207, validation 211/211 (zero errors), all `ctest` 2/2 |
| Analyze/Release | both build clean; Release `ctest` 2/2 |
| CI | hosted runs `46526542600` (CI, 9/9 jobs) and `46526542620` (wheels, 3/3 jobs) on `0137462`: `success` |
| Git | `main` at `3d9516f` plus this cycle's verified work; no force-push, no fabricated tag |

## Phase 1 — published artifacts (done for rc.2)

- [x] EXE, `.sha256` and `sbom.json` published on the `v4.0.0-rc.2` GitHub Release.
- [x] Release notes, README and status documents reference that identity.
- [x] Vercel demo described as a standalone demo, not the native runtime.

## Phase 2 — truth alignment (done this cycle)

- [x] README badge/status/matrix reflect rc.2, 211/211 and the open A1–A3 blockers.
- [x] SOTA comparison sourced in `docs/design/SOTA_LANDSCAPE_2026.md`; no SOTA/engine-superiority claim.
- [x] `MASTERPLAN_V4_STABLE.md` defines the gates from rc.2 to stable `v4.0.0`.
- [x] publication.md, RELEASE_CHECKLIST, TEST_MATRIX and AGENT_STATUS agree with the tag.

## Phase 3 — Build-Test-Fix loops (continuous)

- [x] Windows gates re-measured after the `hcsinfer` slice (211/211, 207/207, validation 211/211).
- [x] Contract gates: secrets (243 files), OpenAPI (12 paths), doc consistency (`tests=211/211`),
      artifact scan, shader coverage, WASM kernel gate (21).
- [x] Portable Linux CPU gate exists (`linux-cpu`); last recorded result 136/136 on 2026-11-29,
      not re-run in this session.
- [ ] Hosted CI on the **new** commit of this cycle — must be checked after push; no claim before.

## Phase 4 — honest scope

Owner actions (code signing, clean-VM QA, cross-vendor hardware) stay documented in
`docs/release/EXTERNAL_BLOCKERS.md` and `docs/MASTERPLAN_V4_STABLE.md`. No stable `v4.0.0`
claim while they are open. `hcsinfer` and `agent-bench` remain experimental/smoke.

## Exit

Stable `v4.0.0` when M0–M5 of the masterplan are evidenced — including hosted CI green on the
final commit, signed EXE with regenerated checksum/SBOM, clean-VM QA and cross-vendor QA.
Until then the honest identity is `v4.0.0-rc.2`.
