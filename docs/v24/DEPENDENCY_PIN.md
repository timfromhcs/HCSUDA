# llama.cpp dependency pin (V24-003, selected 2026-12-09)

| Field | Value |
|---|---|
| Repository | `ggml-org/llama.cpp` (MIT) |
| Tag | `b13099` (published 2026-12-09T14:05:30Z) |
| Immutable commit | `6668410446f992b372f645730ba25ec98c2439ea` |
| Pin method | `git clone --depth 1 --branch b13099` into `external/llama.cpp-b13099` (gitignored) |
| Retrieved | 2026-12-09T14:15Z |
| Why this pin | `src/models/qwen35.cpp` exists at this commit and handles hybrid Gated DeltaNet (recurrent) + dense attention layers, with explicit MTP-layer comment. Newer than the `qwen35` support floor reported by model cards (b9180) and the Qwen4 floor (b12973). |
| Build lanes | Windows MSVC CPU-only first; Vulkan lane second; no Docker, no driver replacement |
| License/notices | MIT — update `THIRD_PARTY_NOTICES.md` and SBOM before any release; source stays outside `hcsuda_core` until validated |

Verification commands (recorded in `EVIDENCE_INDEX.md` when complete):

```text
git -C external/llama.cpp-b13099 rev-parse HEAD
git -C external/llama.cpp-b13099 --no-pager log -1 --oneline
```

Not yet verified: exact `--help` flag set at this commit (`--mmproj`, MTP spec type, mmap/lazy mode),
CPU build, Vulkan build, GGUF load. `SKIP` is not `PASS`; these remain open gates until executed.
