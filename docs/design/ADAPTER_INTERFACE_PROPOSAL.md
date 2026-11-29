# Adapter interface proposal — pinned llama.cpp Vulkan GGUF adapter (read-only design)

Status: **design only, no code in this repository.** Nothing here is implemented or claimed as
working. Created 2026-11-29 by the cloud agent, on request of the loop agent's division entry in
`docs/AGENT_COORDINATION.md`.

Purpose: define precisely what a future HCSUDA GGUF inference adapter would be allowed to claim,
which upstream API it would use, how it must respect the UMA memory cap, and how it must fail. It
does **not** change `CMakeLists.txt`, CI presets or the CPU backend.

## 1. Upstream facts verified for this document

Checked against the upstream sources on 2026-11-29 (not from memory):

| Fact | Evidence |
|---|---|
| llama.cpp license is MIT ("Copyright (c) 2023-2026 The ggml authors") | `LICENSE` in `ggml-org/llama.cpp` |
| Vulkan backend is a first-class build option: `cmake -B build -DGGML_VULKAN=ON` | `docs/build.md`, section "Vulkan" |
| Windows Vulkan build is documented for MSVC/Git Bash/w64devkit/MSYS2 and needs `glslc` + `vulkan-1.lib` | `docs/build.md`, section "Vulkan" |
| Multimodal (image/video/audio) runs through `libmtmd`, CLI flag `--mmproj`, offload flag `--no-mmproj-offload` | `docs/multimodal.md` |
| The C API is `include/llama.h`; relevant entry points include `llama_backend_init`, `llama_model_default_params`, `llama_context_default_params`, `llama_model_load_from_file`, `llama_init_from_model`, `llama_model_free`, `llama_free` | `include/llama.h` |
| `llama_model_params` carries `n_gpu_layers`, `devices`, `progress_callback`, `vocab_only`, `no_alloc`, `load_mode`, `lazy_mode` | `include/llama.h` |
| `llama_context_params` carries `n_ctx`, `n_batch`, `n_ubatch`, `n_threads`, `offload_kqv`, `type_k`, `type_v`, `abort_callback`, `abort_callback_data` | `include/llama.h` |
| `llama_batch`/`llama_decode` are **deprecated** in favour of `llama_batch_ext_*` and `llama_process` | `include/llama.h` (DEPRECATED attributes) |
| `llama_supports_gpu_offload()`, `llama_supports_mmap()`, `llama_supports_mlock()` exist for capability queries | `include/llama.h` |
| The abort callback currently only works for CPU execution | `include/llama.h`, comment on `abort_callback` |

The deprecated batch/decode path is called out deliberately: an adapter written against
`llama_decode` today would be built on a deprecated surface and must therefore be re-verified
against the pinned commit before it is written.

## 2. Hard preconditions before any implementation

An adapter may only be started when **all** of these hold:

1. A pinned upstream commit is recorded in `deps/` with its SHA and an MIT license entry in
   `THIRD_PARTY_NOTICES.md`; no floating `master`.
2. The pinned build is reproduced on the reference machine with `-DGGML_VULKAN=ON` and a real
   device is reported by `llama_supports_gpu_offload()`.
3. A legally redistributable test GGUF exists for local QA. **No weights are bundled in the repo or
   installer** (AGENTS.md §8.3, §18).
4. The adapter is gated behind an explicit "Experimental" label in the UI and in every
   result surface.

## 3. Proposed interface (internal, not the stable C ABI)

The stable C ABI gains **no** symbols until the adapter has conformance tests. The internal
interface stays behind `hcs::inference`:

```cpp
// src/inference/llama_adapter/llama_adapter.h  (proposal only)
namespace hcs::inference {

struct AdapterConfig {
    std::filesystem::path model_path;     // GGUF, must pass gguf_adapter checks first
    std::filesystem::path mmproj_path;    // optional VLM projector
    uint32_t context_tokens = 2048;
    uint32_t batch_tokens = 512;
    uint32_t gpu_layers = -1;             // -1 = all; 0 = CPU only
    int32_t  threads = 0;                 // 0 = let the backend decide
    uint64_t memory_cap_bytes = 0;        // 0 = use HCSUDA settings value
    bool     allow_cpu_fallback = true;
    bool     flash_attention = false;
};

struct AdapterStatus {
    bool backend_initialized = false;
    bool gpu_offload_active = false;   // real answer, never assumed
    std::string backend_name;          // "vulkan" | "cpu"
    uint32_t gpu_layers_offloaded = 0;
    uint64_t estimated_bytes = 0;      // model + context, from upstream, not invented
    std::string unsupported_reason;    // non-empty when a feature is unavailable
};

hcsResult probe(const std::filesystem::path& model, AdapterStatus* out);
hcsResult load(const AdapterConfig& cfg, AdapterStatus* out);
hcsResult unload();
hcsResult generate(const std::vector<std::string>& prompt_tokens, uint32_t max_tokens,
                   std::string* out_text, AdapterStatus* out_status,
                   std::atomic_bool* cancel);
} // namespace hcs::inference
```

`load()` must be the only function that touches llama.cpp objects, and `unload()` must release them
in reverse order (`llama_free`, then `llama_model_free`, then `llama_backend_free` only at process
exit, never per request).

## 4. Feature gates (each must be proven, never inferred)

| Feature | Gate | Fallback when absent |
|---|---|---|
| GPU execution | `llama_supports_gpu_offload()` is true **and** the loaded context reports offloaded layers > 0 | Run CPU only and report `backend_name = "cpu"` |
| Model mmap | `llama_supports_mmap()` | Regular read, and say so (HDD will be slow) |
| Memory lock | `llama_supports_mlock()` | Off; never imply memory is pinned |
| Flash attention | `flash_attn_type` accepted by the pinned build | Disabled, reported |
| KV cache quantisation (`type_k`/`type_v`) | Quantised types actually accepted | F16 default |
| VLM / mmproj | `libmtmd` present in the pinned build | Text-only, `unsupported_reason` set |
| Cancellation | Upstream CPU-only abort callback | Cooperative check between tokens, documented latency |

## 5. Memory policy (the part that must not be hand-waved)

The Radeon 680M is a UMA device. Constraints from AGENTS.md §2.2 apply unchanged:

1. Query the HCSUDA budget (`hcsGetMemoryBudget`) **before** load, not the installed RAM figure.
2. Keep the existing conservative reserve; the adapter is a consumer of the same cap, not a second
   allocator with its own opinion.
3. Use `llama_model_params.no_alloc` for a dry-run estimate first, then compare it with the
   remaining budget; refuse to load with `HCS_E_OUT_OF_MEMORY` and a copyable diagnostic instead of
   driving the machine into swap.
4. Re-check the budget after load and periodically during sustained generation.
5. Report separately: model disk bytes, booted bytes, GPU allocation, context/KV bytes. No invented
   "VRAM" number.
6. On memory pressure: reduce `gpu_layers`, then `n_batch`, then stop admitting work. Never crash.

## 6. Cancellation and lifecycle

* `cancel` is polled between token steps and between prompt chunks.
* Because the upstream abort callback is CPU-only, cancellation latency on Vulkan must be measured
  and documented instead of promised as immediate.
* Unload is idempotent; a failed unload must not leave a half-freed model that the next request
  reuses.
* A device loss must stop the adapter, free it, and surface `HCS_E_DEVICE_LOST`; a stale context
  must never be reused (AGENTS.md §5.3).

## 7. Honest reporting contract

Every inference result must carry: adapter version and pinned upstream commit, model file name and
GGUF version, quantisation type, context and batch size, backend actually used, GPU layers actually
offloaded, whether CPU fallback happened, measured prompt and generation time, and the exact
`unsupported_reason` for anything unavailable.

Forbidden phrases: "full CUDA", "Tensor Core acceleration", "runs any GGUF", "GPU is always faster",
any performance number without a recorded methodology.

## 8. Test plan before any claim is allowed

1. Header gate: reuse `gguf_adapter` (already implemented and tested, GGUF-01/02).
2. Load/unload cycle repeated 50 times without growth in the HCSUDA-reported allocation.
3. Cap enforcement: a model that does not fit the cap is refused with `HCS_E_OUT_OF_MEMORY`.
4. Cancellation: mid-generation stop returns within a measured bound.
5. Backend truthfulness: with `gpu_layers = 0` the result must say `cpu`, never `vulkan`.
6. Device loss: simulated via adapter teardown, no stale reuse.
7. Reproducible benchmark: prompt and generation measured separately, raw samples stored.
8. VLM: only after a text-only adapter passes; image/video input needs its own conformance case.

## 9. What this proposal explicitly does **not** do

* It does not add upstream code, weights or binaries to the repository.
* It does not claim any inference capability today. `hcsgguf` remains a header-only inspector and
  every model reports `runnable: false`.
* It does not touch build files, CI presets or the CPU backend, so it cannot destabilise the loop
  agent's builds.

## 10. Open questions for the owner

1. Is bundling a pinned llama.cpp build (MIT) with the installer acceptable, or must the adapter be
   user-provided at runtime only?
2. Which quantisations must be supported in the first Experimental release, given the 6 GiB default
   cap?
3. Is the pinned-upstream policy satisfied by a git submodule-like `deps/` record, or does the
   project prefer an offline vendor bundle with a checksum?

Sources: <https://github.com/ggml-org/llama.cpp> (`LICENSE`, `docs/build.md`, `docs/multimodal.md`,
`include/llama.h`), read on 2026-11-29.
