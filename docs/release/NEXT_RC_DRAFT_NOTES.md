# Draft notes for the next release candidate (not published)

> **Historical record (rc.30 → rc.31).** Current identity is `v4.0.0-rc.2`; see
> `docs/release/RELEASE_NOTES.md` and `docs/MASTERPLAN_V4_STABLE.md`.

Status: **published as `v1.0.0-rc.31`**. This document is the record of what changed between
`v1.0.0-rc.30` and rc.31; it is no longer a draft. The rc.31 EXE was rebuilt from current `main`
(SHA-256 `34A4EEFA…`) and hosted CI run `46503186911` was 9/9 green on the code commit. Stable
`v1.0.0` is still blocked by owner actions A1 (code signing), A2 (clean-VM install/upgrade/uninstall)
and A3 (cross-vendor GPU QA).

## Changes on `main` between `v1.0.0-rc.30` and `v1.0.0-rc.31` (all tested)

| Area | Change | Evidence |
|---|---|---|
| REST | `POST /api/v1/translation/scan` — authenticated in-memory CUDA classification, no path access | REST-09/10 |
| REST | `GET /api/v1/models/inspect` — authenticated, path-scoped GGUF inventory | REST-11 |
| Compiler | Experimental textual PTX scalar subset importer (add/sub/mul/div.approx/mov, version/target whitelist) | PTX-01..04 |
| Inference | GGUF header inspector + `hcsgguf` CLI (single file and `--dir` inventory), `load()` fails closed | GGUF-01..03 |
| Security | GGUF inventory rejects symlinks; RFC 8259 escaping keeps distinct names | GGUF-03/04, CI run 46298275180/fix aaf4228 |
| CUDA translation | 11 → 13 tested shapes (`min`, `max` with IEEE NaN semantics pinned) | TR-08, IR-24 |
| Vulkan | Devices rejected up front when storage-binding/push-constant limits are insufficient | cloud agent fix 71c1729 |
| Shaders | Build-list coverage guard in CI; second HCSIR fixture compiled by `glslc` during build | `scripts/check-shader-coverage.ps1`, IR-20 |
| Docs | README counts/status corrected; research notes for adapters, training/media and roadmap | `docs/design/`, `docs/models/` |
| Input hardening | REST strict Origin/header casing, MCP envelope/ID/depth-aware keys, settings key and port validation, GGUF payload bounds, ModelVault path/mtime/dedupe fixes, per-major PTX version bounds | Agent C slices, `docs/AGENT_C_CHANNEL.md` |
| Models | Local Apache-2.0 weights on D: (LLM/VLM/image/video/training base), all git-ignored | `docs/models/LOCAL_WEIGHTS_INVENTORY.md` |

## Gates required before cutting a new RC

1. Hosted CI green on the exact candidate commit, including the Linux portable CPU-only gate and
   the new shader coverage gate.
2. Local Windows gates: native suite, CPU-only, validation layers, secret/OpenAPI/doc consistency,
   artifact checksum, WASM demo.
3. Owner confirmation that no new artifact is expected until signing/clean-VM QA is complete.

## Honest product statement

HCSUDA is a Vulkan-based cross-vendor compute runtime with an expanding CUDA-source migration
layer, a bounded binary inspector and an experimental scalar PTX subset. It does not run NVIDIA
CUBIN/SASS on AMD, does not replace any GPU driver, and does not train or run LLM/image/video
models itself in V1.
