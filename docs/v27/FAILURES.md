# V27 Failures — exact blockers

| ID | Class | State | Missing input / evidence |
|---|---|---|---|
| B-007 | VULKAN_FULL_MODEL_OOM | HALTED | 9B `-ngl 99` OOM crash; no full-model Vulkan run without bounded plan + owner approval |
| B-006 | TEST_INFRASTRUCTURE | OPEN | DiffusionLLM WSL path test 81/1, exit 127; no relabel |
| A1/A2/A3 | OWNER | OPEN | signing, clean VM, physical Intel/phone QA |
| FIX-004 | SKIP_AS_PASS | RESOLVED | `SKIP_REGULAR_EXPRESSION "SKIP:"` on all five UI CTest entries; CTest now lists keyboard/routes/e2e as Skipped, not Passed |
| R-TOOL | TOOLCHAIN_MISSING | RESOLVED | Rustup 1.29.3 + GNU toolchain installed user-level; cargo 1.100.1 |
| R-03 | CUDA_LAUNCH_UNVERIFIED | BLOCKED | No `cudaLaunchKernel` implementation in the C++ compat layer; adding it requires a dispatch mapping + negative tests beyond this bounded package. B-007 forbids machine-risking GPU runs. Recorded, not claimed. |
| Q-NEW-01 | UNVERIFIED_EXTERNAL_CLAIM | OPEN | No proof llama.cpp recognises dQwen3.5 GGUF as diffusion model |
| REL-PENDING | RELEASE_ASSET_MISSING | PENDING | v15 assets + SHA256SUMS not yet created |

Policy: three materially different, evidence-backed repairs per failure, then a precise blocker. `SKIP` never `PASS`.
