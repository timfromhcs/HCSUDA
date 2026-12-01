# Train → inference → agent → server roadmap (2026-11-29)

User request: make the whole chain work "on HCSUDA main, in all axes/wheels". This document states
what is real now, what is a documented design, and what is explicitly not V1. No claim here implies
HCSUDA itself trains or runs a model.

## What is real on `main` now

The 2026-12-01 experimental training slice verifies the synthetic native path on CPU
and Radeon Vulkan. Checkpoints use the existing `HCSLORA1` layout and are published
only after a complete write. The CLI reports a failed checkpoint publication as
`HCS_E_IO`. Run `tests/inference/test_training_checkpoint.py` with the built
`hcsinfer` executable to exercise both paths. This evidence covers synthetic
training and checkpoint publication. The Transformer and checkpoint-resume work
remain in the V5 roadmap.

| Layer | Reality | Evidence |
|---|---|---|
| Storage | 9 local GGUF/weight sets on D:, all git-ignored; Apache-2.0 sources verified via HF API | `docs/models/LOCAL_WEIGHTS_INVENTORY.md` |
| Inspection | `hcsgguf <file>` and `hcsgguf --dir <dir>` emit header + SHA-256 JSON; `load()` fails closed | GGUF-01..03, batch scan of 6/6 files |
| Server | `GET /api/v1/models/inspect` returns the bounded, path-scoped inventory; local-only + bearer | REST-11 |
| Translation | 11 tested CUDA source shapes + experimental scalar PTX subset + bounded binary inspector | TR-01..06, PTX-01..04, BIN-01..02 |
| Compute | 129→130 native tests, CPU + Vulkan reference, 25 kernels | TEST_MATRIX |

## Designed but not implemented

- `docs/design/ADAPTER_INTERFACE_PROPOSAL.md` (cloud agent): pinned llama.cpp Vulkan GGUF adapter
  with exact C-API entry points, capability checks, memory cap, cancellation and Experimental label.
  **Hard preconditions**: pinned upstream commit + MIT notice, reproduced Vulkan build, real QA model,
  explicit Experimental UI label. Until all four hold, no adapter symbol is added to the stable ABI.
- `docs/design/TRAINING_AND_MEDIA_FEASIBILITY.md` (cloud agent): training/image/video feasibility.

## Explicitly out of scope for V1 (no false claim)

- HCSUDA does not train or finetune: no autograd, no optimizer, no dataset loader, no training loop.
- HCSUDA does not run LLM/VLM/image/video inference itself. Any such run uses a pinned external
  backend and is labeled with the actual backend, device and fallback.
- No global `nvcuda.dll`, no CUDA/CUBIN/SASS execution on AMD, no fake driver.
- No arbitrary shell/code execution through REST or MCP.

## Next slices (ordered, each ends with build → test → commit → push → CI)

1. Finish checksum/CI evidence for the newly requested 1–3B LLMs and Z-Image model.
2. Implement an opt-in external-adapter launcher design (argv array, no shell, path allowlist) —
   design only until a pinned backend exists.
3. Gate any inference REST/MCP tools behind the same Experimental label and consent.
4. Keep the endless loop and the two-minute pulse running; review cloud-agent changes by rebase.
