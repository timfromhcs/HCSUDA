# V27 Status — living checkpoint

> Authority: `docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md`. Never rely on chat history.
> SSOT: `docs/STATUS_CURRENT.md`. Git authority: `git rev-parse HEAD origin/main`.

## Checkpoint (Phase 0)

```text
UTC: 2026-12-10T19:20Z
branch: build/mingw-portability / HEAD 567b06b6554e67b6af1aacd84f2292d5e805b79f
origin/main: 567b06b6554e67b6af1aacd84f2292d5e805b79f (V27 base)
local main ref: 120d10e… (stale, never a diff target)
version: 15.0.0 target in CMake/header/pyproject/__init__/Cargo/Cargo.lock/CITATION/SBOM
active package: V27-000…004 (reconciliation)
commands: see docs/v27/EVIDENCE_INDEX.md
next single action: commit release-doc updates, push main, tag v15.0.0, create release, verify cloud
```

## Package ledger

| ID | Status | Evidence / blocker |
|---|---|---|
| PLAN-V27 | GREEN | 383-line masterplan written after websearch + project search |
| V27-000 | GREEN | v27 ledger files created |
| V27-001 | IN PROGRESS | SHA claims being reconciled to 567b06b |
| V27-002 | GREEN | version bumped to 15.0.0 in 8 sources incl. CITATION |
| V27-003 | IN PROGRESS | RELEASE_NOTES real commit corrected, pending release paragraph honest |
| V27-004 | PENDING | baseline gates after bump |
| V27-010…016 | GREEN* | Rustup 1.29.3 + cargo 1.100.1 (MSVC+GNU), GNU toolchain used; sm_61 in both allowlists; integer ops now explicit UNSUPPORTED; version getter + program/kernel shim forwarders; cargo test/fmt/clippy green, C++ CTest 15/15. R-03 cudaLaunchKernel remains BLOCKED (see FAILURES). |
| V27-020…026 | GREEN | 6 current screenshots + 3 ARIA snapshots + committed capture script/shotlist + social preview; FIX-004 truthful SKIP; theme/reduced-motion/a11y fixes |
| V27-030…034 | GREEN* | fresh P400 24/24 + Xeon 18/24 raw JSON and proof doc; live GitHub description/homepage/20 topics verified; README 361 lines; social preview upload = SEO_OWNER_ACTION |
| G-LOCAL | GREEN | final tree: `cmake --build build\mingw-cpu` EXIT=0, `ctest` EXIT=0 with 3 explicit Skips; repo gates green |

## Non-claims

No release, no tag, no merge, no cloud deploy, no model download, no 9B/Vulkan full run, no training, no fake SEO claim at this checkpoint.
