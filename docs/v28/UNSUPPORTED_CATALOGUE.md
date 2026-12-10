# V28.1 Unsupported catalogue — fail-closed contract (2026-12-10T22:11Z)

Nothing here is "supported by proxy". Every row is either rejected in code or recorded as an owner/hardware blocker.

| Construct / API | Status | Fail-closed evidence |
|---|---|---|
| CUBIN / SASS execution | Unsupported, permanent | `docs/compatibility/cuda-api-matrix.md:20`; `src/translation/binary/inspect.cpp` reports `executable=false` |
| `nvcuda.dll` replacement / NVML identity spoofing | Never | `cuda-api-matrix.md:34-35`; no system DLL copied or installed |
| Inline PTX execution (`asm volatile`) | Unsupported | PTX importer accepts only textual scalar instructions; inline assembly not parsed |
| Integer PTX opcodes emitted as f32 | Rejected since V27 | `crates/hcsuda-ptx/tests/parity.rs:150` `integer_opcodes_are_rejected_not_emitted_as_f32` |
| Atomics, MMA/WMMA, tensor cores | Unsupported | `cuda-api-matrix.md:26,30`; translator allowlist has no such forms |
| HCSIR barrier lowering | Rejected | `src/ir/lower_glsl.cpp:84-86`: "barrier lowering requires uniform control-flow analysis (not implemented)" |
| `cudaLaunchKernel` / real sync errors | BLOCKED (R-03) | absent from `hcsuda_cuda_compat.h`; sync/get-last-error are always-success stubs |
| CUDA 13 nvcc build for sm_61 | Unsupported | CUDA 13 removes offline compilation for <CC7.5; pin is CUDA 12.9 / torch cu126 |
| ZLUDA / HIPIFY / SCALE integration | Out of scope | `docs/v28/CUDA_COMPATIBILITY.md` decisions; no dependency installed |
| Full-model Vulkan / 9B load | HALTED (B-007) | OOM-protect crash; no memory plan or owner approval |
| Pretrained DLM training | BLOCKED (B-001) | no model files on disk; no download consent |
| Hosted SWE-bench / Terminal-Bench score | Not claimed | local harnesses explicitly `not comparable` |

Static gate: `python tests/scripts/test_unsupported_catalogue.py` asserts the on-disk contract above. It does not run GPU code.

`last_reviewed: 2026-12-10T22:11Z` · `commit: 08fe43d` · `next_single_action: R-03 dispatch mapping needs owner/hardware approval`
