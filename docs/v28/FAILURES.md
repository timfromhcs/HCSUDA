# V28 Failures — exact blockers (inherited + new)

| ID | Class | State | Details |
|---|---|---|---|
| B-007 | VULKAN_FULL_MODEL_OOM | HALTED | 9B `-ngl 99` OOM; no full-model Vulkan run without bounded plan + owner approval |
| B-006 | TEST_INFRASTRUCTURE | OPEN | DiffusionLLM WSL path test 81/1, exit 127; no relabel |
| A1/A2/A3 | OWNER | OPEN | signing, clean VM, physical Intel/phone QA |
| R-03 | CUDA_LAUNCH_UNVERIFIED | BLOCKED | no cudaLaunchKernel; sync/get-last-error stubs always success |
| Q-NEW-01 | UNVERIFIED_EXTERNAL_CLAIM | OPEN | no proof llama.cpp recognises dQwen3.5 GGUF as diffusion |
| MODEL-ABSENT | MODEL_ARTIFACT_MISSING | ACTIVE | no GGUF/Safetensors on disk; synthetic training only, no download |
| BUILD-REPEAT | BUILD_REPRODUCIBILITY | PENDING | two v15 installer hashes in evidence; repeat build required |
| TRAIN-LOOP | SYNTHETIC_ONLY | PENDING | new runtime test must prove optimizer step, not model quality |
