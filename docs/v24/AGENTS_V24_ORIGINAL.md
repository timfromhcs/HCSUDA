# HCSUDA — AGENTS.md
# V24 Master Engineering Contract: Qwen4 Model Factory, Weight Editing, AR-to-Diffusion LLM, Image Diffusion, Distillation and HDD-Lazy Agent Runtime

> **Version transition:** This file is the expanded V24 plan. The previously created, still-unexecuted V23 plan is preserved as `AGENTS_V23.md`. V24 supersedes V23 §17 execution order and extends its model/runtime work; do not execute the old V23 work queue independently. V23 functionality and its verified starting-point assumptions remain prerequisites until re-audited.

> **V23 baseline carried forward:** Qwen4-35B-A3B Abliterated, HDD-Lazy MoE Inference, Vision, MTP, Rust/CUDA-Source Port, Agent IDE, Training and Stable Release. The V23 snapshot is also preserved verbatim in `AGENTS_V23.md`.

> **Repository:** `https://github.com/timfromhcs/HCSUDA`  
> **Owner / attribution:** HCSMedia & `timfromhcs`  
> **Target platform:** Windows 11 x64, Ryzen 7 7735HS, AMD Radeon 680M (RDNA 2, UMA), Vulkan + CPU AVX2/FMA  
> **Primary model:** `satellitedown/Qwen4-35B-A3B-Abliterated-GGUF` — v3 Oblique Abliteration, Q4_K_M by default, IQ4_XS fallback, vision projector, integrated MTP, PLE lazy loading  
> **Target branch:** `feat/v24-model-factory-dlm-diffusion`  
> **Execution style:** one engineering controller, one active work item, bounded iterations, durable checkpoints  
> **Status:** expanded implementation plan; no new model download, weight edit, AR-to-DLM conversion, diffusion training run, runtime integration, test, merge, or release is claimed by this document  
> **Research checked:** 2026-12-09 (three research rounds: weight editing/model surgery; AR-to-DLM and multimodal/image diffusion; training/distillation/model factory)  
> **Release policy:** produce a verified release candidate first; stable release only after every stable gate is actually green or an explicit owner-approved exception is documented.

---

## 0. Mission

Continue the existing HCSUDA implementation. V24 expands the V23 mission from a single Qwen4 inference integration into a reproducible local-first model engineering factory: inspect and edit weights, preserve immutable model parents, create adapter and merged branches, convert an autoregressive text model into a diffusion language model through actual continued training/distillation, operate a separate image-diffusion stack, create smaller specialised students from Qwen4 teacher outputs, and run all workflows through a bounded HCSUDA coding/research/training agent. This expanded plan does not claim that any of those V24 capabilities are already implemented. Do not rebuild it as a new project and do not replace working subsystems merely because a new agent prefers a different design.

The mission is to turn HCSUDA into a genuinely usable local AI compute, model-engineering and coding-agent platform for the reference Ryzen/Radeon machine, centred on a large HDD-resident Qwen4-35B-A3B Abliterated model. V24 preserves the V23 local inference scope and adds a staged model factory for text-to-diffusion conversion, image diffusion, weight editing, distillation and specialised student creation. The target system combines:

1. A verified GGUF model vault and resumable model downloader.
2. A file-backed, HDD-first model lifecycle using `mmap`, llama.cpp `--lazy-mode auto`, Windows file caching, bounded prefetch and RAM/UMA accounting.
3. Qwen4 MoE inference with CPU AVX2/FMA and Vulkan device offload selected by measured hardware capability.
4. Vision through the matching BF16 `mmproj` file.
5. MTP speculative decoding through the MTP already included in the selected model build, enabled only after runtime and stability checks.
6. A Rust-led CUDA-source/HCSIR migration path and safe FFI into the existing HCSUDA runtime; no fake CUDA driver or binary compatibility claims.
7. A single local OpenAI-compatible inference interface used by Studio, CLI, MCP and the coding-agent loop.
8. Measured quantize/dequantize and model-kernel paths that never require materialising the full model as F32 in RAM.
9. A reproducible training/LoRA/distillation path, with full-model fine-tuning kept outside the reference machine's capability unless new hardware proves otherwise.
10. A complete test/evidence pipeline: unit tests, CPU/Vulkan differential checks, HDD cold/warm tests, agent coding benchmarks, visual screenshots, accessibility, cloud CI, merge, packaging and release audit.
11. A non-destructive Model Factory with immutable parent checkpoints, tensor-level manifests, weight-edit experiments, adapter composition, model quantisation/export and regression promotion.
12. A research-backed AR-to-diffusion language-model branch: small reproducible pilot first, then an architecture-qualified Qwen4 conversion using block-wise attention, position-dependent masking and/or on-policy teacher distillation.
13. A separate image/video diffusion branch: Qwen4 acts as planner, captioner and agent; the image/video denoiser remains its own model family with its own VAE, text encoder, quantisation, LoRA and sampler.
14. A model distillation pipeline that creates smaller coding, tool-use, reasoning and diffusion students from approved teacher traces and held-out evaluation, without confusing synthetic data generation with real-world generalisation.

**A plan item is not complete because a class, API, menu, shader, manifest, benchmark file, README paragraph or screenshot exists.** It is complete only when the end-to-end user path is executed on the named machine and its evidence is recorded against the exact commit.

## 1. Non-negotiable engineering rules

1. **Inspect first.** Before editing anything, inspect `git status`, current branch, `main` SHA, submodules, build presets, tests, current release, local diffs and the relevant architecture docs.
2. **Preserve user work.** Never reset, clean, force-push, overwrite unknown files, delete local models, rewrite shared history or discard uncommitted changes.
3. **Branch only.** Never develop directly on `main`. Work on `feat/v23-qwen4-lazy-moe-runtime`; rebase carefully and open a reviewable PR.
4. **One active work item.** Complete or explicitly block a slice before starting another. Independent builds/tests may run concurrently only when safe; decisions and repository mutations stay under one controller.
5. **Evidence before claims.** Never invent test counts, model downloads, hashes, performance, screenshots, CUDA compatibility, training success or CI status.
6. **Fail closed.** Unsupported model architecture, tensor layout, quant type, Vulkan feature, MTP mode, vision route, malformed GGUF, invalid path, insufficient disk or memory, corrupt cache or failed checksum must return a structured error. Never silently guess.
7. **No machine-risking experiments.** Do not edit BIOS/UEFI, firmware, voltage, clocks, power limits, GPU driver, security settings, pagefile, system DLLs, Vulkan loader or environment-wide configuration. Never intentionally exhaust UMA or host RAM.
8. **No fake CUDA.** HCSUDA is a user-mode Vulkan/CPU compute runtime and CUDA-source migration tool. Do not impersonate `nvcuda.dll`, install/replace drivers, run CUBIN/SASS, claim arbitrary CUDA binary compatibility or promise that every CUDA program works.
9. **CUDA-to-HCSUDA is a tested subset.** Rust scanner/translator + HCSIR + GLSL/SPIR-V + Vulkan/CPU can translate only documented constructs. Unsupported features stay unsupported with actionable diagnostics.
10. **Do not create a second LLM runtime without an ADR.** llama.cpp is the initial production inference engine. HCSUDA owns orchestration, hardware and memory planning, vault/download, APIs, UI, agent tools, metrics and optional native kernels. HCSUDA's custom kernels must not silently compete with or duplicate llama.cpp's complete transformer executor.
11. **No full-model dequantisation.** Never expand the entire 35B model, PLE table or expert bank into F32 in RAM. Dequantise per block/tile/register during GEMV/GEMM, or use the pinned inference backend's tested kernels.
12. **No RAM illusion.** File mapping is not the same as resident memory. Track working set, page faults, mapped bytes, committed memory, shared UMA allocations and cache pressure separately.
13. **No double-counting UMA.** On Radeon 680M, host RAM and integrated GPU memory share one physical pool. Never add the Vulkan heap budget to installed/available RAM as if those were independent resources.
14. **No HDD performance promises.** The HDD is persistent model storage. A random page fault on a rotating HDD is much slower than a RAM/VRAM hit. First load may be slow as requested; warm-session performance must be measured and not assumed.
15. **No 100 tok/s promise.** Treat 100 tokens/second as an aspirational stretch benchmark, not an acceptance criterion or guaranteed result on Ryzen 7 7735HS + Radeon 680M + HDD. Report actual cold/warm decode performance.
16. **Model downloads require visible consent.** The owner has requested this model family, but every download job must still show exact repository, selected file, size, required free space, quant, license, and verification state before starting from the UI/CLI.
17. **Weights never enter Git.** GGUF, mmproj, adapters, training data, recordings, model cache, `.part` files and generated checkpoints remain outside the repository and installer. Verify `.gitignore` and `git status --ignored` before every commit.
18. **No unbounded agent loops.** Do not use any infinite build/test loop. Every repair cycle has a timeout, checkpoint and stop condition. Maximum three materially different evidence-backed attempts before recording an external blocker.
19. **Security remains local-first.** Default all services to loopback. LAN is opt-in and must use authenticated pairing plus a secure transport design before any non-loopback release. Do not expose arbitrary shell execution through REST/MCP.
20. **UI controls must work.** Remove dead controls or mark them honestly as unavailable/experimental. Every new page has loading, empty, error, retry, success and memory-pressure states.
21. **External dependencies are pinned.** Record exact commit/tag, license, build flags, notices, SBOM entry, source URL and retrieval date. Never depend on floating `master` at build time.
22. **The owner controls release exceptions.** Agents do not self-declare stable and do not waive code-signing, clean-VM, physical-hardware or licensing gates.

## 2. Verified starting point and repository truth

### 2.1 Repository snapshot inspected for this plan

The GitHub repository was inspected on 2026-12-09. The latest `main` head returned by the repository API was:

- Repository: `timfromhcs/HCSUDA`
- Default branch: `main`
- Observed head SHA: `b64deb0ceb365ec0c4f34d5db2835c39e9875057`
- Head commit message: `feat(v21.1g): Q6_K dequant — CPU oracle ... + Vulkan shader + Vulkan-vs-oracle test ... registry 35; 278/0`
- The associated hosted CI workflow run returned `48024833639`, conclusion `success`.
- GitHub reported `main` protection disabled at the time inspected. This is a release-process risk; do not change repository settings without owner-authorised action.
- Open coordination issue: `https://github.com/timfromhcs/HCSUDA/issues/1`.

These are inspection facts, not a substitute for re-fetching the current repository head when implementation begins. If `main` has moved, re-audit the new head and rebase the plan's baseline.

### 2.2 Existing capabilities to preserve

The repository already contains significant implementation. Extend it instead of creating parallel versions:

- C++20 HCSUDA core and stable C ABI.
- Vulkan 1.4 compute backend and CPU scalar/AVX2/FMA fallback.
- HCSIR verifier/interpreter/lowering and built-in kernel registry.
- Rust workspace: `hcsuda-ir`, `hcsuda-trans`, `hcsuda-ptx`, `hcsuda-rt`.
- CUDA-source scanner/translator with a small, explicit supported subset.
- GGUF header/tensor inspection and model vault.
- Hugging Face model search/tree/resolve and resumable downloader work.
- Hardware-fit classifier with `FULL_GPU`, `MARGINAL`, `PARTIAL`, `RAM`, `OOM`, `UNKNOWN` classes.
- `HddRamStreamBuffer` with bounded reads, live conversion and backend staging.
- HCSUDA Studio, local REST bridge, stdio MCP, CLI tools, Android companion.
- Benchmarking, UI/accessibility/E2E, installer, SBOM and release gates.

### 2.3 Confirmed gaps relevant to V23

At the inspected code snapshot:

- `src/memory/hdd_ram_buffer.cpp` uses synchronous `std::ifstream` seek/read for chunks. It is not a memory-mapped GGUF tensor store and is not an asynchronous page-cache implementation.
- `HddRamConfig` has a bounded chunk size (default 4 MiB; source clamps it to 4 KiB–64 MiB) and a RAM budget. Existing counters track file bytes read, chunk count and quant/dequant elements.
- Existing `QuantFormat` includes F32, F16, Q8_0 and Q4_0. There are CPU quant/dequant helpers for these. Q6_K dequant was added as a distinct CPU function; verify its current Vulkan path and conformance fixtures before changing it.
- Q6_K has a CPU formula test, but synthetic formula tests alone are not sufficient for claiming full GGUF Q6_K support. Differential fixtures against a pinned upstream oracle are mandatory.
- The current `HddRamStreamBuffer` API does not expose a general GGUF-aware per-tensor lazy page-cache contract.
- The current stable GGUF reader is an inspector, not a full native inference engine. `gguf_adapter::load()` has historically failed closed when no inference backend is configured.
- The existing adapter proposal for llama.cpp is explicitly design-only. Convert it into a real pinned, tested adapter; do not mark it implemented prematurely.
- V21/V22 readiness records are older than the latest `main` kernel commits. Re-run the complete baseline and regenerate all counters before using them in the README or plan status.
- The root `AGENTS.md` is still the V9 operating contract. This V23 contract must replace it only after the previous contract has been preserved in Git history or copied to `docs/historical/AGENTS_V9.md`.

### 2.4 Required baseline audit before coding

Run and archive all of the following before a source edit:

```powershell
git status --short --branch
git log -8 --oneline --decorate
git rev-parse HEAD
git submodule status
cmake --list-presets
cargo test --workspace
cargo fmt --all -- --check
cargo clippy --workspace --all-targets -- -D warnings
```

Then use the actual repository presets (do not assume names stayed unchanged):

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

cmake --preset windows-validation
cmake --build --preset windows-validation --parallel
ctest --preset windows-validation --output-on-failure

cmake --preset windows-cpu-only
cmake --build --preset windows-cpu-only --parallel
ctest --preset windows-cpu-only --output-on-failure

cmake --preset linux-cpu
cmake --build --preset linux-cpu --parallel
ctest --preset linux-cpu --output-on-failure
```

Record exact selected/passed/skipped/failed counts, machine inventory, compiler, driver, Vulkan ICD, disk type and free space. A failed baseline is a stop-and-diagnose item; do not hide it by changing tests or rewriting expected counts.

## 3. Hardware profile and realistic constraints

### 3.1 Reference machine

The documented reference machine is:

| Component | Known value |
|---|---|
| CPU | AMD Ryzen 7 7735HS, 8 cores / 16 threads, AVX2/FMA |
| GPU | AMD Radeon 680M, RDNA 2 integrated GPU, UMA |
| API | Vulkan 1.4.x in the existing test evidence |
| OS | Windows 11 Pro x64, build 26200 in prior evidence |
| Compiler | MSVC 2022 / CMake / Ninja in prior evidence |

The repository's `docs/AGENT_STATUS.md` has reported 32 GB physical RAM and D: drive free space. Other historical local configuration notes report a smaller RAM allocation and an 8 GB fixed UMA reservation. These values conflict. **Do not choose model settings from stale notes. Probe the actual machine at run time.**

### 3.2 Mandatory hardware probe

`hcsdoctor --json` and the model planner must collect at least:

- Physical RAM total and available (`GlobalMemoryStatusEx`).
- Current process private bytes, working set and peak working set.
- Page-file/commit limit and current commit pressure (observe only; do not modify pagefile).
- CPU model, logical cores, instruction set and effective thread count.
- Vulkan devices, driver, API version, queue families, supported subgroup/float features, extensions, heaps and `VK_EXT_memory_budget` data where available.
- Whether the selected Vulkan device is integrated/UMA.
- Current free bytes on the chosen model drive, drive filesystem, volume type, bus type and whether it is removable.
- Model file bytes, tensor map, tensor types, PLE bytes, MTP tensor presence, projector bytes and expected resident working set.
- Whether `mmap`, lazy tensor loading, image projector and MTP are actually supported by the selected pinned llama.cpp build.

Store a non-sensitive machine profile JSON in `artifacts/local/` or an explicitly configured local diagnostics folder, not in Git if it includes personal volume names or user paths. A redacted evidence copy may be committed.

### 3.3 UMA budget rules

On the Radeon 680M, integrated GPU memory and system RAM are one shared physical memory domain. The UI may show the Vulkan budget and host available memory separately for diagnostics, but the planner must not sum them.

Use the most restrictive current limit among:

1. HCSUDA's configured host-memory reserve.
2. Actual Windows available physical memory minus OS/runtime safety reserve.
3. Current process commit/working-set policy.
4. Vulkan budget/remaining heap if GPU allocation is planned.
5. Model-specific resident estimate + KV + projector + scratch + prefetch.

The existing V21 hardware profile reported about 5.1 GiB usable for the reference 680M under its conservative planning fractions. Re-query; do not reuse this as a guaranteed current figure.

### 3.4 Performance reality and target handling

The 100 tok/s goal is a stretch objective. It is not a reason to bypass memory safety or ship dishonest numbers. At 4-bit precision, 3B active parameters imply a rough lower-bound weight traffic on the order of gigabytes per generated token before caching and implementation-specific reuse; the actual traffic depends on tensor composition and expert routing. A Ryzen 7735HS / 680M UMA system does not have the same bandwidth as a large discrete accelerator. A rotating HDD is especially poor for repeated random page faults.

The correct optimisation sequence is:

1. Keep the model mapped and the server process alive after the first load.
2. Keep the frequently accessed expert weights and PLE pages hot in the OS/RAM cache as capacity allows.
3. Use bounded read-ahead only where measurements demonstrate sequential or predictable access.
4. Use Vulkan for tensors/layers that pass measured fit and correctness gates.
5. Keep overflow work on CPU AVX2/FMA without duplicating UMA accounting.
6. Benchmark MTP to establish whether its acceptance rate actually improves decode on this device.
7. Test a smaller model as a speed baseline; do not compare its speed to the 35B model as if quality/parameter count were equal.

No target speed is considered achieved without raw repeated measurements and environment metadata.

## 4. Selected model and artifact contract

### 4.1 Primary model source

Use the v3 Oblique Abliteration build:

- Hugging Face repository: `satellitedown/Qwen4-35B-A3B-Abliterated-GGUF`
- Model card: `https://huggingface.co/satellitedown/Qwen4-35B-A3B-Abliterated-GGUF`
- Base architecture: `qwen4exp`
- License shown by the model card: Apache-2.0
- Model family: Qwen4-35B-A3B MoE; approximately 35B base model parameters, approximately 3B active parameters, with a large PLE n-gram table. GGUF UI totals can report about 56B parameters because the PLE table is included.
- The v3 edit changes seven Gated DeltaNet attention output matrices. The model card says the experts, shared experts, embeddings, MTP, vision projector and PLE table are otherwise unchanged from the official base weights.

The selected v3 build is preferred because its model card explicitly states that every quant includes the integrated MTP speculative layer and the lazy-offloadable PLE n-gram table.

### 4.2 Default downloads

| Role | Repository file | Approximate size | Policy |
|---|---|---:|---|
| Main model | `Qwen4-35B-A3B-Abliterated-Q4_K_M.gguf` | 33.6 GiB | Preferred quality/speed balance if fit planner accepts it |
| Compact fallback | `Qwen4-35B-A3B-Abliterated-IQ4_XS.gguf` | 28.9 GiB | Select instead of Q4_K_M when the measured disk/RAM/quality plan requires it |
| Vision projector | `mmproj-Qwen4-35B-A3B-BF16.gguf` | 861 MiB | Download; required for image input |
| Optional ablation factors | `oblique-ablation.safetensors` | 170 KiB | Optional provenance/audit only; not required for inference |

Do not download Q4_K_M and IQ4_XS by default. The user selects one main quant. A future benchmark may justify retaining both, but the model manager must show the extra disk requirement.

**MTP policy:** the chosen `satellitedown` v3 GGUF states that the MTP speculative layer is included in each main quant. Do not add a separate MTP head file from another repository. In particular, do not mix the separate `BoldingBuilds` 1.29 GB MTP sidecar with the `satellitedown` weights. The BoldingBuilds repository is a fallback candidate only, with its own matching base file, sidecar and projector treated as one exact artifact set.

**Vision policy:** always pair the model with the projector from the same model repository/version. Do not use an arbitrary Qwen mmproj from another quant build.

### 4.3 Alternative model candidate, not the default

`BoldingBuilds/Qwen4-35B-A3B-Abliterated-GGUF` provides a Q4_K_M main GGUF and a separate matching 1.29 GB MTP head plus a BF16 projector. This is a viable fallback if the integrated-MTP build cannot be loaded by the pinned llama.cpp runtime. It is a different artifact contract. Do not combine parts from BoldingBuilds, satellitedown, ggml-org or another model publisher.

### 4.4 Model provenance manifest

For each selected model, create a vault-side manifest (outside Git), for example:

```json
{
  "schema": "hcsuda.model-manifest.v2",
  "repo_id": "satellitedown/Qwen4-35B-A3B-Abliterated-GGUF",
  "revision": "<resolved-immutable-hf-revision>",
  "architecture": "qwen4exp",
  "model_family": "Qwen4-35B-A3B-Abliterated-v3",
  "license": "Apache-2.0",
  "quant": "Q4_K_M",
  "main_file": "Qwen4-35B-A3B-Abliterated-Q4_K_M.gguf",
  "mmproj_file": "mmproj-Qwen4-35B-A3B-BF16.gguf",
  "mtp": { "included_in_main_gguf": true, "enabled": false, "verified": false },
  "lazy_policy": "mmap+lazy-auto",
  "files": [
    { "role": "main", "bytes": 0, "sha256": "<computed-or-upstream-verified>" },
    { "role": "mmproj", "bytes": 0, "sha256": "<computed-or-upstream-verified>" }
  ],
  "verification": {
    "header_valid": false,
    "tensor_table_valid": false,
    "payload_hash_valid": false,
    "llama_cpp_load_valid": false,
    "vision_valid": false,
    "mtp_valid": false
  }
}
```

This is a schema template; zero/false placeholders must be replaced with actual measured values. Never commit model files or a manifest containing personal absolute paths, credentials or private data.

### 4.5 Disk capacity gate

Before a download:

- Resolve the selected model and projector to exact files, immutable repository revision, sizes and available upstream digest metadata.
- Require free space for the main file + projector + `.part` resume state + temporary manifest + at least a 10 GiB safety margin. Use a conservative 1.2× artifact total as the normal preflight, unless the downloader's verified atomic-rename strategy proves a lower requirement.
- Warn when the chosen volume is a rotating HDD or USB removable disk. Never assume `D:` is an HDD; inspect the actual volume.
- Reject the download cleanly when free disk space is insufficient.
- Keep `.part` files only for the selected active job. Do not delete a good existing model when a new download fails.

### 4.6 Download and integrity

Reuse and harden the existing V21 Hugging Face catalog/downloader (`scripts/hcs_hf_catalog.py`, `scripts/hcs_hf_download.py`, download job service and Studio Model Hub). Do not build a parallel downloader.

Required behaviour:

- Search repository, fetch the exact tree, select main quant and projector unambiguously.
- Support very large files, HTTP Range resume and bounded retry/backoff.
- Verify exact `Content-Range`, expected file size and final byte count.
- Use `.part` and atomically rename only after complete validation.
- Compute local SHA-256 after download. Compare with upstream LFS/Xet SHA-256 when authoritative metadata exists. If no comparable upstream digest is exposed, label the local hash `computed_not_upstream_verified`; never say upstream-verified.
- Record repository revision and metadata timestamp.
- Verify GGUF header and full tensor table after download; do not infer that a good header proves payload integrity.
- Make cancel idempotent and safe during chunk writes, hash checks and rename.
- Resume must work after application exit, Windows restart and interrupted USB/HDD connection.
- Never execute a downloaded model file as code.

## 5. Target architecture

### 5.1 Separation of responsibilities

```text
                  HCSUDA Studio / CLI / Python / Android
                                  |
                 HCSUDA REST + MCP + local agent router
                                  |
          +-----------------------+------------------------+
          |                       |                        |
   Model Vault / HF         Hardware + Memory        Agent runtime
   Catalog / Downloader     Planner / Telemetry       Tools / Sandbox
          |                       |                        |
          +-----------------------+------------------------+
                                  |
                        Inference Adapter API
                                  |
                  pinned llama.cpp (MIT, exact SHA)
                       /                  \
            CPU AVX2/FMA              Vulkan backend
                       \                  /
                       GGUF + Qwen4 MoE
              mmap / lazy PLE / MTP / mmproj
                                  |
                    HDD source + Windows cache
                  bounded RAM + shared UMA budget
```

HCSUDA is the local control plane and memory-aware orchestrator. llama.cpp owns the initial complete transformer/MoE/VLM inference implementation. HCSUDA's own Vulkan kernels remain available for HCSUDA compute workloads and for independently proven model sub-operations, but do not attempt to run both full transformer engines on the same weights without an explicit A/B result and ADR.

### 5.2 Backend selection

Use a capability-based backend policy, not hardcoded assumptions:

- **CPU:** always available fallback; runtime CPUID dispatch to AVX2/FMA where supported.
- **Vulkan:** use the Radeon 680M only when llama.cpp confirms Vulkan GPU offload and the current memory plan passes. Prefer partial offload over `-ngl 999` on UMA.
- **UMA policy:** use one shared memory budget. GPU offload may reduce CPU-side tensor work but also competes with the OS and CPU-resident model pages.
- **No CUDA on this machine:** do not attempt a CUDA build for Radeon 680M. Keep optional NVIDIA backend work as a separately gated, physically tested path for future hardware.
- **No backend silent substitution:** every response/status/benchmark reports the actual backend, offloaded layers/tensors, CPU thread count, cache status, MTP status and vision status.

### 5.3 Process model

Initial milestone should launch a pinned `llama-server.exe` as a child process with a strict argv vector, bounded output capture, timeout, cancellation and process-tree cleanup. This is less invasive than immediately embedding all llama.cpp C++ internals into HCSUDA.

After the external-process adapter passes stable conformance tests, evaluate the llama.cpp C API in-process. Use an ADR and a small C ABI shim or existing safe Rust FFI pattern. Do not link duplicate or conflicting copies of ggml backends into `hcsuda_core`.

### 5.4 Rust and CUDA-source migration

The Rust workspace is already present. The V23 path is:

1. `hcsuda-trans`: expand the tested CUDA-source scanner/translator from real user-selected `.cu` fixtures.
2. `hcsuda-ir`: model the new verified operations in typed HCSIR; update verifier and deterministic CPU interpreter.
3. `hcsuda-ptx`: accept only documented PTX text subset; malformed/unsupported instructions fail closed.
4. `hcsuda-rt`: safe bindings to the existing public C ABI / `hcsuda_shim` with ownership and cancellation documented.
5. `hcsuda-model-bridge` (only after an ADR): Rust-safe wrapper around a thin C API for inference process control / metrics. Do not reimplement llama.cpp's transformer math in Rust merely to claim a Rust port.
6. Differential tests must prove C++ and Rust frontends generate byte-identical HCSIR dumps and identical accepted/rejected diagnostics.

**Meaning of “CUDA port” in HCSUDA:** source-level CUDA migration and a verified CUDA-like programming surface translated into HCSIR and run on HCSUDA CPU/Vulkan. It is not NVIDIA CUDA driver compatibility, not a CUDA binary loader and not CUBIN/SASS execution.

## 6. HDD-first lazy model storage

### 6.1 Correct model: file-backed weights, not a giant RAM copy

Treat the HDD as the canonical persistent source. The chosen GGUF remains on disk for the entire model lifetime. The runtime maps the file and resolves tensor pages on demand. Windows' file cache retains hot pages in RAM as capacity permits; cold pages are faulted in from storage. `--lazy-mode auto` keeps the supported large PLE tensor file-backed instead of eagerly retaining it.

The user has explicitly accepted a slow first load. Optimise for:

- No full duplicate copy from HDD to RAM.
- No full F32 expansion.
- A bounded, measured page/tensor working set.
- Reuse of hot pages while the server remains alive.
- Predictable recovery under memory pressure.
- Correct fallback when the external HDD disconnects or becomes unavailable.

Do not claim that `mmap` makes the HDD fast. `mmap` creates a mapped address range; physical residency and page faults are still managed by Windows. The OS may evict pages at any time.

### 6.2 llama.cpp load mode and lazy mode

The current llama.cpp server/CLI documentation describes:

- `--load-mode mmap`: memory-map the model file.
- `--load-mode mlock` / `mmap+mlock`: force pages to remain resident; **not suitable for this HDD-first memory-constrained profile**.
- `--load-mode dio`: DirectIO where available; do not choose it until it is benchmarked against mmap and confirmed compatible with the lazy PLE path.
- `--lazy-mode on`: on-demand row reads for supported large tensors; requires mmap.
- `--lazy-mode auto`: lazy mode for tensors larger than 4 GiB; this is the preferred first configuration.
- `--lazy-mode off`: do not use for the target PLE model unless a measured test proves it fits.

The exact supported options must be checked from the pinned `llama-server.exe --help` and source at the pinned commit. Do not copy flags from floating `master` without checking.

Initial launch profile (template; adapt only after `--help` validation):

```powershell
llama-server.exe `
  --model "<MODEL_HDD_PATH>\Qwen4-35B-A3B-Abliterated-Q4_K_M.gguf" `
  --mmproj "<MODEL_HDD_PATH>\mmproj-Qwen4-35B-A3B-BF16.gguf" `
  --host 127.0.0.1 `
  --port 9931 `
  --jinja `
  --ctx-size 4096 `
  --batch-size 256 `
  --ubatch-size 128 `
  --threads 8 `
  --load-mode mmap `
  --lazy-mode auto
```

Do not start with the maximum context or maximum GPU layers. The first boot is a low-memory correctness profile. Context, batch and GPU offload are increased one measured step at a time.

### 6.3 PLE (per-layer token embedding / n-gram table)

- Inspect the selected GGUF tensor table and locate the actual PLE tensor(s), including names, offsets, types and byte sizes.
- Confirm which PLE tensor is larger than 4 GiB and is therefore eligible under `--lazy-mode auto`.
- Verify with the pinned runtime log that PLE is actually lazy/file-backed; do not assume the command-line option worked.
- Measure process working set before/after model load and during repeated prompts.
- Record page faults, disk bytes read, disk queue/latency where available and tokens/s on cold and warm runs.
- Never manually copy the entire PLE table to an unbounded RAM vector.
- If llama.cpp's lazy PLE path is broken for the selected build, stop and isolate a minimal upstream repro. Do not ship a bespoke workaround that changes tensor semantics.

### 6.4 HDD and cache tiers

Storage tiers are logical, with explicit budgets:

| Tier | Responsibility | Rule |
|---|---|---|
| HDD | Canonical GGUF, mmproj, model manifest, checkpoints | Complete source, never modified in place while mapped |
| Windows file cache / RAM | Hot mapped pages and active working set | OS-managed; monitor actual residency, never claim all mapped bytes are resident |
| Optional SSD cache | Optional hot PLE/expert pages or a verified duplicate cache | Only when an SSD is detected and user enables it; never required for HDD-only operation |
| UMA/Vulkan heap | Small/medium offloaded tensors and compute buffers | Shared with host RAM; hard cap and allocation checks |
| CPU | Remaining tensor compute, expert work, AVX2/FMA | Always available fallback |

Do not move the full model to a hidden cache directory. An optional SSD cache must be explicit, bounded, evictable, content-addressed, and reconstructible from the canonical HDD file.

### 6.5 Rework `HddRamStreamBuffer`

Keep existing public behaviour and tests; add capabilities without breaking the existing C/C++ ABI unless an ADR authorises a versioned API change.

Current implementation is synchronous `std::ifstream` chunk I/O with bounded RAM reservation. Extend it into a set of small components instead of a monolithic all-purpose buffer:

- `HddFileHandle`: RAII file handle, exact size, immutable file identity and robust close/cancel semantics.
- `MappedFileRegion`: Windows file mapping / view mapping abstraction with allocation-granularity alignment, bounded views, overflow checks and explicit unmap. Use llama.cpp's own mmap for llama model execution; this abstraction is for HCSUDA-owned vault inspection, custom kernels and prefetch tests, not a duplicate inference loader.
- `BoundedPageCache`: fixed-capacity page/chunk cache with LRU or segmented-LRU policy, explicit pin/unpin, ref counts, cache hit/miss/eviction and no eviction of active GPU upload buffers.
- `AsyncReadRing`: bounded overlapped I/O using `ReadFile` + `OVERLAPPED` on Windows, with a small configurable number of slots. Use 1–16 MiB aligned reads for sequential prefetch only; random PLE access remains file-backed lazy/mmap unless data proves the ring helps.
- `PrefetchPlanner`: explicit sequential/known-next-range hints; no speculative full-file scan.
- `QuantTilePipeline`: read packed quant blocks → validate layout → CPU or Vulkan tile dequant/GEMV/GEMM → write results or return a bounded output tile. No full tensor expansion.
- `HddRamStatsV2`: bytes read, mapped bytes, resident estimate, cache hits/misses, page faults where available, time waiting for I/O, read latency histogram, evictions, pinned bytes, current and peak allocations, quant/dequant bytes, cancellation and I/O errors.

Invariants:

1. All size and offset arithmetic is overflow checked.
2. Every view is aligned to the operating system allocation granularity; tensor subrange offsets are translated within the mapped view correctly.
3. The cache budget is enforced before allocation, including output buffers, temporary decompression and Vulkan staging.
4. A page is not evicted while pinned by a CPU operation, GPU command or in-flight I/O.
5. Cancellation drains or safely cancels outstanding operations before handles are closed.
6. File identity is rechecked before resuming a partial job or reusing a cache entry.
7. No cache miss causes an unbounded retry loop.
8. A disconnected drive returns a stable I/O error and the app stays recoverable.
9. Do not set global OS cache policy, disable the pagefile or call undocumented memory trimming APIs.
10. Preserve the current `HddRamStreamBuffer` tests and extend them with real temporary-file mappings and asynchronous completion tests.

### 6.6 Memory-mapped I/O versus explicit streaming

Use the path appropriate to the workload:

- **Model inference:** pinned llama.cpp mmap + lazy PLE. Do not interpose a custom stream buffer between llama.cpp and the file.
- **Model catalog / tensor inspection:** bounded read-only ranges and header/tensor metadata; do not map/read the entire 35–56B parameter file.
- **Quant/dequant tools:** explicit bounded chunk reads with tensor/block-aware alignment.
- **HCSUDA native compute tiles:** pinned/page-cache-aware file region → small host staging → Vulkan or CPU work → release.
- **Download:** network range chunks to `.part`, checksum, atomic rename, then open model read-only.

### 6.7 Live quantize/dequantize policy

For inference, retain the original packed GGUF block and fuse dequantisation with the consuming operation where possible. Do not quantize/dequantize the whole model before every generation request.

For HCSUDA tools:

1. Read only the tensor or block range needed for the current tile.
2. Validate tensor type, block size, element count, alignment and file bounds.
3. Dequantize into a bounded tile buffer only when an operation requires F32/F16.
4. Prefer fused `dequant + GEMV` or packed-quant GEMV to avoid an intermediate full F32 tensor.
5. If writing a new quantized file, write to a new `.tmp` output, flush, checksum, validate GGUF metadata and tensor payload, then atomically rename. Never mutate the source file mapped by inference.
6. Preserve tensor metadata and per-tensor type exactly. A `Q4_K_M` quant is a mixed-precision quantization preset, not one tensor block type.

## 7. GGUF tensor and quantisation support

### 7.1 Inspect the real selected file first

Before implementing another quant kernel, obtain the exact tensor table from the downloaded GGUF using `hcsgguf --tensors` and the pinned llama.cpp tooling. Produce a machine-readable inventory:

- tensor name and layer index;
- GGML/GGUF type ID and type name;
- shape/dimensions;
- offset and byte size;
- whether the tensor is PLE/lazy eligible;
- whether it is a routed expert, shared expert, attention tensor, embedding, MTP or output tensor;
- whether current HCSUDA CPU and Vulkan code supports its type.

Do not infer tensor types from the label `Q4_K_M`. The file can contain multiple different GGML quant types at once.

### 7.2 Existing and planned types

Existing HCSUDA storage code has F16, Q8_0, Q4_0 quant/dequant and Q6_K dequant. The Vulkan kernel registry has existing dequant/GEMV kernels including recent Q8_0, F16, Q4_0 and Q6_K-related work; re-inspect current manifests before coding.

Candidate V23 types to implement **only if they appear in the actual model tensor inventory**:

- Q4_K
- Q5_K
- Q6_K (complete oracle and quantiser if needed; do not duplicate a correct existing kernel)
- IQ4_NL
- Q8_0 and F16 (reuse current paths)
- Any additional actual type found in the target GGUF; each requires its own reference and ADR/fixture.

Never claim support for `IQ4_XS` unless the complete block format, superblock scales, lookup tables and edge cases are implemented and differentially verified. Do not map IQ4_XS to Q4_0 or generic four-bit nibble code.

### 7.3 Correct implementation order per type

For every new type:

1. Fetch the exact upstream reference implementation/spec from a pinned llama.cpp/ggml commit.
2. Record the upstream path, commit SHA, license, license notice and retrieval date.
3. Write an independent, bounded CPU oracle in HCSUDA.
4. Build hand-authored and captured differential fixtures, including nontrivial scales, min values, negative values, all code values, random blocks, NaN/Inf policy if relevant and odd/tail cases.
5. Differential-test HCSUDA against upstream reference output with explicit exact/ULP/RMSE tolerances.
6. Only after CPU correctness, add optional Vulkan compute lowering/kernel.
7. Compare Vulkan against the HCSUDA CPU oracle and, where possible, pinned upstream reference.
8. Register the kernel manifest and test generic `hcsProgram` / runtime path.
9. Benchmark using realistic tensor shapes and raw repeated samples.
10. Add format claims to the compatibility table only after all gates pass.

### 7.4 Fused kernels

Prioritise kernels that matter for MoE decode and memory bandwidth:

- quantised GEMV for one-token decode;
- batched GEMM for prompt prefill;
- fused dequant-GEMV for supported tensor types;
- split-K/split-row GEMV only when the reduction is correct and faster on 680M;
- expert routing/index gather and sparse expert dispatch only after correct tensor maps are available;
- attention/DeltaNet-specific operations only if the existing llama.cpp backend is demonstrably insufficient and an ADR justifies custom work.

Use the existing kernel registry and generated shader coverage gate. Do not add a menu item for an unbuilt shader. Every kernel has a CPU oracle and an exact shape manifest.

## 8. llama.cpp integration

### 8.1 Dependency pinning

- Use `ggml-org/llama.cpp` under a pinned commit that supports `qwen4exp`, Qwen4 GGUF, MTP, multimodal `libmtmd`, mmap and lazy PLE.
- The selected model card references `qwen4exp` support at/after commit `b12973`; this is only a minimum hint, not a valid dependency pin.
- Pin an exact verified SHA, not `master`, a date string or a floating release.
- Build with Windows MSVC and `GGML_VULKAN=ON`; also build CPU-only for fallback and CI.
- Preserve the MIT license and update `THIRD_PARTY_NOTICES.md`, SBOM and source attribution.
- Keep external code out of the HCSUDA core until the license and build process are validated.
- Do not use Docker; build natively on Windows 11 according to the existing project preference.

### 8.2 Build lanes

Minimum integration build lanes:

1. `llama-cpp-windows-vulkan`: MSVC Release, Vulkan enabled, CPU backend enabled, server + CLI + multimodal projector support.
2. `llama-cpp-windows-cpu`: MSVC Release, Vulkan disabled, CPU backend only.
3. `llama-cpp-linux-cpu`: hosted CI portability check where upstream and HCSUDA build configuration permits.
4. `hcsuda-adapter-windows`: links or launches the pinned build, exercises status, cancellation, OpenAI route and clean shutdown.

Vulkan CI on a hosted runner is not proof of Radeon hardware execution. The physical 680M run remains self-hosted evidence.

### 8.3 External-process adapter first

Create an experimental `LlamaCppProcessAdapter` in `src/inference/llama_adapter/`:

- Config object: model path, projector path, context, batch, threads, selected Vulkan device, offload candidate, mmap/lazy settings, MTP mode, vision mode, memory cap, port and timeout.
- Always build an argv vector; never concatenate untrusted arguments into a shell command.
- Launch only a pinned, verified executable from the configured backend directory.
- Bound stdout/stderr capture, output length, time, process count and temp files.
- Record PID, executable hash/version, exact safe argv, backend, device and model manifest ID.
- Health-check before reporting READY.
- Stop gracefully, then terminate the child process tree on timeout.
- Detect crashes and preserve a bounded redacted error log.
- Restart only after a backoff and only when the user/agent policy permits it.
- Loopback only by default; random bearer token and origin checks for HCSUDA's own bridge.

### 8.4 In-process adapter later

Only after the external process adapter is fully tested, evaluate llama.cpp's C API and `libmtmd` C API. Use a small wrapper shim and safe Rust bindings only where ownership/lifetime is clear. Verify the pinned header, never rely on deprecated API calls without documenting why. Keep load/free lifecycle idempotent and test repeated load/unload.

## 9. MTP speculative decoding

### 9.1 Selected MTP approach

The primary `satellitedown` v3 model card states that all its quant GGUFs include the MTP speculative layer. Use that included MTP only. The official Qwen4/llama.cpp guide shows `--spec-type draft-mtp` and `--spec-draft-n-max` for MTP activation. Exact behaviour must be checked on the pinned build.

### 9.2 Progressive MTP gate

Start with MTP disabled. Establish baseline text-only latency and decode tokens/s. Then test:

1. `draft-mtp` with one draft token.
2. Two draft tokens.
3. Three draft tokens.
4. A higher depth only if upstream and model support it and repeated stress proves it safe.

Record draft proposal count, acceptance count/rate, extra compute, decode speed, latency variance, output quality and crash/error count. MTP is not assumed to be faster; disable it automatically when it degrades performance or fails.

### 9.3 Vision + MTP compatibility

There are upstream issue reports for `qwen4exp`-family models where `draft-mtp` combined with image chunks can abort in the MTP graph. These reports do not prove that the exact selected model/pinned build is broken, but they make combined mode a hard test gate.

Required mode matrix:

| Request mode | MTP policy | Default status |
|---|---|---|
| Text-only chat | MTP may be enabled after text stress gate | Preferred fast profile |
| Coding-agent text/tool calls | MTP may be enabled after tool-call regression gate | Preferred fast profile |
| Vision/image chat | MTP off until exact build + model passes image stress | Safe default |
| Vision + MTP | Experimental; require separate crash-free qualification | Disabled until green |

If the pinned build cannot safely toggle MTP per request, launch separate mutually exclusive server profiles or restart the single inference process with a different validated profile. Do not keep two large model processes running simultaneously on UMA unless the planner proves that memory fits.

Test at least 100 deterministic image cases across aspect ratios, resolutions and image-token budgets before any MTP+Vision claim. Run an additional long soak and ensure a server crash cannot corrupt the model vault.

## 10. Vision integration

### 10.1 Projector

Download the `mmproj-Qwen4-35B-A3B-BF16.gguf` projector from the same `satellitedown` repository revision as the main model. Confirm the file header, tensor table, hash and successful load through pinned `libmtmd`.

### 10.2 Vision memory policy

- Load projector only when vision is enabled, unless tests show that the pinned engine safely handles lazy/deferred projector loading.
- Keep multimodal GPU offload disabled initially on the 680M. Test CPU projector execution and measured partial Vulkan offload as independent profiles.
- Bound accepted image count, encoded bytes, dimensions, decoded pixels and image tokens.
- Decode images in a bounded temporary memory buffer; do not persist user images without explicit consent.
- Downscale/compress only through a documented, deterministic preprocessor; do not silently alter images in a way that changes the task.
- Return a structured `vision_unavailable` error when projector or backend capability is missing.
- Keep image prompt content separate from untrusted tool instructions. Vision output is untrusted model context.

### 10.3 Vision acceptance tests

- PNG/JPEG valid fixtures and deliberately corrupt images.
- Portrait, landscape, square, large image and small image.
- Transparent PNG, grayscale, RGB and unusual colour profiles.
- Maximum pixel and payload boundary cases.
- Multiple images in one request.
- MTP off image requests.
- MTP on image requests only after separate experimental gate.
- Projector CPU and Vulkan profiles.
- Memory pressure and cancellation during image preprocessing/inference.
- Visual question answering sanity fixtures with known labels.

## 11. Memory and placement planner

### 11.1 Model-specific resident estimate

The existing V21 fit classifier primarily uses full file bytes + KV estimate + fixed overhead. That is insufficient for this model because a very large PLE tensor can be lazily read from the mapped file.

Add a tensor-aware plan, e.g. `GgufResidentPlan`:

- `file_bytes_total`
- `mapped_bytes_total`
- `lazy_tensor_bytes`
- `resident_model_bytes_estimate`
- `mmproj_bytes`
- `mtp_bytes` or `mtp_embedded_bytes` if it is integrated
- `kv_cache_bytes_estimate`
- `compute_scratch_bytes`
- `prefetch_budget_bytes`
- `vulkan_allocation_bytes_estimate`
- `host_private_bytes_estimate`
- `memory_domain` (`UMA_SHARED` or `DISCRETE_SEPARATE`)
- `confidence` / `unknown_reason`

Use actual GGUF tensor table data and model runtime memory estimates where available. PLE is only subtracted from resident estimate when the runtime confirms it is lazy. Never subtract an estimated PLE tensor merely because the model name suggests one.

### 11.2 Placement algorithm

1. Probe hardware and current memory.
2. Inspect GGUF and projector files; reject unsupported or corrupt metadata.
3. Ask llama.cpp for its own model/context memory estimates if the pinned API exposes them.
4. Build a CPU-only baseline estimate.
5. Build Vulkan offload candidates in small increments, not all-or-nothing.
6. Include shared UMA costs and host reserve.
7. Choose the fastest candidate that passes a conservative budget with headroom.
8. Trial-load and verify actual allocations. If a candidate fails, unload safely and try the next lower candidate.
9. If no safe GPU candidate exists, select CPU-only and report it truthfully.
10. Recheck budget after load and periodically during generation/vision.
11. On pressure: stop prefetch first, evict unpinned cache pages, reduce batch/context for future requests, then disable projector/GPU offload when safe, then stop admitting requests. Do not kill the process without a controlled shutdown unless it is already unrecoverable.

### 11.3 Context and KV cache

- Start at 4096 context.
- Test 8192 after the baseline is stable.
- Increase to 16K/32K only after measured resident memory and quality checks.
- Do not start at the model's theoretical maximum context.
- F16 KV is correctness baseline. Test Q8_0 K/V only if the pinned runtime accepts it for the model architecture and the quality benchmark passes.
- Q4_0 KV is optional experimental; do not choose it by default.
- Cache/prompt reuse must be bounded and clearable.
- One user/request slot by default; no multi-request concurrency until resource measurements support it.

## 12. Agentic coder system

### 12.1 Inference interface

Expose a local OpenAI-compatible server interface. HCSUDA Studio, `hcscoder`, Python package and MCP clients use the same configured endpoint and model identity.

- Bind to `127.0.0.1` only by default.
- Use the HCSUDA local bearer token for HCSUDA bridge routes.
- Do not store credentials in model manifests, screenshots, logs or Git.
- Add health/status and model metadata endpoints.
- Return real backend/quant/context/MTP/vision/device metrics in diagnostics.

### 12.2 Coding-agent work loop

Use a bounded ReAct/plan-act-check loop:

1. Read task and repository instructions.
2. Inspect workspace status and existing diffs.
3. Build a short implementation plan.
4. Read relevant files; do not infer unseen files.
5. Propose a minimal patch.
6. Run allowed static checks and tests.
7. Inspect diff and changed files.
8. Repair only evidence-backed errors.
9. Record final result, logs and benchmark fields.

Persist an append-only event trail with timestamps, action IDs, tool calls, results, errors and patch hashes. Redact secrets before any data is included in a training export.

### 12.3 Tool permissions

- Read/search/list is allowed only within the configured workspace roots.
- File writes are limited to the worktree and require an explicit plan/approval policy.
- Shell commands are allowlisted; no arbitrary command execution from REST/MCP by default.
- Destructive operations (`git reset`, force push, deleting files, credential changes, system config, drivers, firmware) are forbidden without direct owner approval.
- Do not run network download tools through the agent shell unless the user/model-manager explicitly authorised the download and the downloader validates the target.
- Tool-call JSON must validate against schema; no permissive coercion of paths or command arguments.
- Every subprocess has time, output, memory and process-count caps.

### 12.4 Coding-agent benchmark

Reuse `tools/agent_bench/harness.py`, not the legacy three-prompt smoke test. Use isolated temporary worktrees, path-containment checks, a command allowlist and independent oracle tests.

Report:

- pass@1, unbiased pass@k and Wilson 95% confidence intervals;
- resolved/no-edit/wrong-fix/max-steps/eval-timeout/oracle-error/overfit categories;
- patch size, tool-call count, test runtime and token usage;
- base vs MTP vs MTP-off results;
- cold vs warm model results;
- model/revision/quant/template/context/hardware metadata.

Never label the local fixture set as SWE-bench or as a published leaderboard score.

## 13. Training, fine-tuning and distillation

### 13.1 Scope truth

The current `scripts/hcs_train_suite.py` contains small toy scratch-model experiments. It is not evidence that HCSUDA can fully train, backpropagate through or fine-tune a Qwen4-35B transformer.

A true full fine-tune of a 35B MoE model is outside the reference machine's RAM/UMA/compute budget. A LoRA/QLoRA run on a quantized base still needs a training-capable backend, activations, gradients/optimizer state and architecture-specific support. Do not infer inference fit equals training fit.

### 13.2 Training tiers

| Tier | Objective | Reference machine policy |
|---|---|---|
| T0 | Dataset collection, redaction, deduplication, train/val/test split, quality reports | Supported locally; opt-in and privacy gated |
| T1 | Small-model LoRA or adapter training | Candidate only after model-specific memory/backend probe; use a model that actually fits |
| T2 | Teacher/student distillation from the large Qwen teacher into a smaller student | Supported as a roadmap; test with small batches and a compact student |
| T3 | LoRA/QLoRA on the full Qwen4-35B-A3B | External or separately qualified training hardware unless the exact AMD backend proves it works within caps |
| T4 | Full fine-tuning / pretraining of 35B | Not a reference-PC deliverable; keep out of release claims |

### 13.3 Candidate external tooling

Evaluate current Unsloth GGUF LoRA support as an optional research path; do not assume it supports the Radeon 680M or this Windows Vulkan stack. The current Qwen4 training guide/release material must be checked at implementation time for exact OS, GPU backend, quant, MTP and vision support. If it requires CUDA/ROCm or a discrete GPU the reference machine does not have, mark that path `UNSUPPORTED_HARDWARE` and continue with T0/T1/T2.

Do not make the project dependent on cloud training. Cloud is optional and user-initiated only.

### 13.4 Dataset correctness and privacy

Reuse `scripts/hcs_export_chat_dataset.py` and its redaction/split integrity:

- Export only with explicit confirmation.
- Redact secrets, tokens, emails, personal paths and private user data before writing.
- Deduplicate at session/task level.
- Split by whole session/task so near-identical turns cannot leak across train/validation/test.
- Record data source, licenses, transforms, hashes and split report.
- Keep an untouched held-out evaluation set.
- Never train on test prompts or benchmark oracle answers.
- Never silently include private project source or chat content in a public dataset.

### 13.5 Checkpoint and adapter rules

- Save adapter/checkpoint to a new output directory.
- Include base model repository/revision/hash, quant, training tool version, config, seed, dataset hash and license.
- Resume only from a validated checkpoint with consistent optimizer state.
- Evaluate base vs tuned on held-out data before marking a candidate better.
- Keep the original abliterated GGUF immutable.
- Merge adapters only to a separate output artifact after verification; never overwrite the original GGUF.
- Publish no model adapter unless the license permits it and the data provenance is clear.

## 14. Studio, CLI, API and diagnostics

### 14.1 Model Hub

The Studio Model Hub must show:

- Exact HF repo and immutable revision.
- Main model quant and actual file size.
- Vision projector and whether it is installed.
- MTP integrated/loaded/enabled state.
- Lazy mode and mmap state from runtime, not merely from requested settings.
- Download progress, speed, bytes, remaining estimate, resume and cancel.
- Upstream digest availability and local SHA-256 verification status.
- Current drive type/free capacity.
- Fit classification and reason: FULL_GPU / MARGINAL / PARTIAL / RAM / OOM / UNKNOWN.
- Estimated resident bytes vs full disk bytes.
- Actual memory after trial load, CPU/Vulkan backend and offloaded layers.

### 14.2 Memory / HDD dashboard

Show separate values for:

- GGUF file bytes on disk;
- mmproj bytes on disk;
- mapped virtual bytes;
- observed process working set;
- process private/committed bytes;
- host available RAM;
- Vulkan heap budget and usage;
- UMA shared-memory warning;
- lazy PLE tensor bytes;
- current page/cache hits and misses;
- HDD read throughput and latency;
- prefetch queue and pinned bytes;
- KV cache bytes;
- scratch/staging allocations.

Do not combine unrelated units or show mapped bytes as RAM use.

### 14.3 Inference profiles

Provide real selectable profiles:

1. **Safe CPU:** no Vulkan offload, MTP off, vision optional.
2. **Balanced Vulkan:** conservative partial Vulkan offload, MTP off until measured, mmap + lazy-auto.
3. **Fast Text (MTP):** text-only MTP, tuned depth 1–3 based on measured acceptance.
4. **Vision:** mmproj enabled, MTP off by default, conservative batch/context.
5. **Custom:** advanced parameters visible with fit/memory validation.

A profile can be selected only if it passes the hardware and capability checks. Do not show a disabled/incompatible profile as runnable.

### 14.4 CLI commands

Extend existing CLI commands rather than creating duplicate command families. Proposed interface (exact names may align with existing conventions):

```text
hcsuda model search <query>
hcsuda model inspect <repo-or-file>
hcsuda model resolve <repo> --quant Q4_K_M --include-mmproj
hcsuda model download <repo> --quant Q4_K_M --include-mmproj --confirm
hcsuda model verify <model-id>
hcsuda model fit <model-id> --ctx 4096
hcsuda model load <model-id> --profile balanced
hcsuda model status
hcsuda model unload
hcsuda model bench --cold --warm --reps 30
hcsuda inference chat --profile fast-text
hcsuda inference vision --profile vision --image <path>
hcsuda inference bench --mtp off|1|2|3
hcsuda memory report --json
hcsuda doctor --json
```

These are interface proposals. Preserve existing CLI names/semantics and add aliases only where tests and docs are updated.

## 15. Benchmark and telemetry contract

### 15.1 Required benchmark types

Every inference benchmark records:

- model repo/revision/file, model SHA-256 and projector SHA-256;
- quant and actual tensor type inventory;
- llama.cpp commit, build flags and executable hash;
- HCSUDA commit, compiler, OS build, Vulkan driver/API and selected device;
- physical RAM, available RAM, UMA budget and volume type;
- context, prompt tokens, generated tokens, batch/ubatch, thread count, CPU/GPU placement;
- mmap/lazy flags and actual runtime confirmation;
- MTP mode/depth and acceptance statistics;
- vision mode, projector offload, image dimensions and image token budget;
- cold/warm cache definition and whether the model process was restarted;
- prefill tokens/s, decode tokens/s, first-token latency, total latency, p50/p95/p99, CPU/GPU time where available;
- bytes read from disk, page-faults/cache misses, working-set peak and Vulkan allocation peak;
- raw samples and JSON output.

### 15.2 Cold/warm protocol

- **Cold load:** fresh process; document OS cache state. Do not claim a fully cold disk cache unless a supported method on a disposable test machine was used and documented. Never clear/modify global caches on the user's regular machine.
- **Warm load:** process remains loaded and has completed a defined warm-up sequence.
- **Warm PLE:** same model process has executed the specified warm-up requests; do not confuse warm cache with a different model or context.
- Run 5 warm-ups and at least 30 measured repetitions for stable microbenchmarks where reasonable. For long LLM generations, use a minimum of 10 repeated fixed prompts plus raw per-run data; document any deviation.
- Use same prompts, seed, token limit, context, quant, backend and sampling when comparing MTP or quant profiles.

### 15.3 Performance gates

- Correctness and stability are hard gates.
- No performance regression may be hidden by averaging cold and warm values together.
- 100 tok/s is a stretch target only. The plan is successful when it produces a truthful, reproducible best configuration and identifies the actual bottleneck.
- If MTP reduces latency, report the measured percentage and confidence interval. If it does not, keep it optional/off.
- If HDD random reads dominate, report this and recommend an optional SSD cache; do not invent a software-only solution that makes HDD random access equal RAM.

## 16. Test plan and hard gates

### G0 — Repository and documentation truth

- Baseline HEAD recorded.
- No dirty user changes overwritten.
- Existing docs reconciled with current source.
- Old root AGENTS contract preserved before replacement.
- Version/build/package/README/limitations/test counts come from generated or measured artifacts.

### G1 — Dependency and licensing

- llama.cpp exact commit pinned.
- MIT license and third-party notices correct.
- Model Apache-2.0 source and exact repository revision recorded.
- No weight files in Git, installer or CI artifact.
- SBOM includes runtime and build dependencies.

### G2 — Downloader and vault

- Full-size file download on actual selected drive.
- Resume after forced process exit.
- Resume after simulated connection drop.
- Cancel mid-transfer.
- Wrong size/hash rejected.
- Truncated/invalid GGUF rejected.
- Duplicate file selected unambiguously.
- Low free disk rejected before writing.
- Atomic rename and manifest complete.
- External drive removal handled without crash/corruption.

### G3 — HDD mmap and lazy PLE

- Model loads with mmap.
- PLE tensor identified from actual GGUF tensor table.
- Runtime log confirms lazy PLE path active.
- Lazy on/off/auto comparative run in disposable test environment.
- Resident bytes and page faults measured.
- No PLE eager-load fallback silently occurs.
- Restart, unload and repeated load do not leak handles/views.
- HDD-only path works without requiring SSD cache.

### G4 — Memory planner

- UMA memory not double-counted.
- Fit classes tested synthetically.
- Tensor-aware resident estimation matches actual runtime within a documented tolerance.
- Vulkan offload candidate selection respects current remaining budget.
- Context/batch/projector changes alter estimate.
- OOM causes clean fallback or structured failure.
- No overcommit or system-wide memory exhaustion test.

### G5 — llama.cpp inference adapter

- CPU-only chat works.
- Vulkan chat works on the Radeon 680M when capability probe allows.
- Unsupported Vulkan options fail over to CPU with a visible status.
- Correct model/revision/quant loaded.
- OpenAI-compatible request/response conformance.
- Cancellation, timeout, child crash and unload/reload work.
- Local-only binding and auth are verified.

### G6 — MTP

- Text-only baseline without MTP recorded.
- MTP depth 1, 2 and 3 measured separately.
- Tool-call JSON validity and coding-agent behaviour remain correct.
- Long-generation crash soak is clean.
- MTP acceptance rate recorded.
- Automatic disable/fallback verified.
- Vision + MTP remains disabled until its own tests are green.

### G7 — Vision

- Matching mmproj loads.
- Image input works on CPU profile.
- Vulkan projector path tested separately.
- Bounds/corruption/aspect ratio/multiple-image cases pass.
- Vision + MTP default is MTP-off.
- Vision + MTP experimental gate is run only against a known fixed upstream build.
- No user image is persisted unexpectedly.

### G8 — Quant/dequant and model kernels

- Every supported type has CPU reference, fixtures and differential results.
- Existing Q6_K work is audited before changes.
- New Q4_K/Q5_K/IQ4_NL/IQ4_XS support is added only when actual model inventory needs it.
- Vulkan output matches CPU oracle.
- Fused dequant/GEMV does not materialise whole tensors.
- Generated shader coverage gate passes.

### G9 — Rust/CUDA-source path

- Rust format/clippy/tests clean.
- C++/Rust IR parity passes.
- Rust FFI ownership tests pass.
- CUDA source test subset accepted/rejected exactly as documented.
- No CUBIN/SASS execution or false CUDA runtime claim.

### G10 — Agent quality and tool safety

- Local agent can inspect a repository, create a patch, run tests and summarise results.
- Tool schemas are validated.
- Workspace path sandbox tests pass.
- Shell command allowlist tests pass.
- Destructive actions are blocked without approval.
- Local agent benchmark produces raw fixture results and confidence intervals.
- Failed tasks are categorised honestly; no fabricated success.

### G11 — Training/adapter path

- Dataset redaction, dedup and split checks pass.
- Training tool and backend capability are probed, not assumed.
- Small-model training or distillation is reproducible if supported.
- Checkpoint resume and checksum verification pass.
- Base vs adapter evaluation uses a held-out set.
- 35B training remains `UNSUPPORTED_HARDWARE` until exact hardware and memory tests pass.

### G12 — Reliability and security

- Corrupt cache, truncated model, bad tensor metadata and invalid paths fail closed.
- HDD removal, process kill, cancellation and repeated load/unload leave no orphan process or corrupt vault.
- Memory pressure does not crash the host.
- API rate limits, auth, origin checks, path containment and output caps pass.
- No shell injection, path traversal, untrusted prompt tool escalation or hidden network access.

### G13 — UI/UX and visual proof

Capture screenshots for:

- Model Hub search, quant selection, download consent and progress.
- Model file verification and manifest.
- Fit planner with full disk size vs resident estimate.
- HDD/lazy/Ple/cache diagnostics.
- Server ready state with actual backend, MTP and vision status.
- Text chat and coding-agent tool execution.
- Vision upload and response.
- Memory pressure, unsupported profile and retry/error states.
- Training/data export consent and training status.

Run the existing accessibility, routes, keyboard, E2E and responsive suites. Screenshots must be from the actual running build and exact commit, not fabricated mocks.

### G14 — Cloud build and release candidate

- Windows CI clean build.
- CPU-only Windows CI clean build.
- Linux CPU portability lane green if configured.
- Rust fmt/clippy/tests green.
- Dependency pin and SBOM gate green.
- Installer smoke/upgrade/uninstall pass.
- Release artifacts have SHA-256 files.
- No model weights included.
- CI success belongs to the exact release commit.
- Local Radeon Vulkan evidence is separately attached; hosted CI is not physical GPU proof.

### G15 — Stable release decision

Stable requires all mandatory internal gates green and explicit owner approval for external blockers. Existing A1 signing, A2 clean VM and A3 Intel/NVIDIA/physical hardware gates remain visible; V23 does not silently waive them.

## 17. Implementation phases and work queue

Do not start every phase at once. Execute in order. Each phase ends with build/test/evidence/checkpoint/commit before moving on.

### V23-000 — Baseline and contract refresh

- Re-fetch repo head and status.
- Run baseline build/test matrix.
- Reconcile current C++ test count, kernel registry count, Rust tests, OpenAPI path count, UI suite counts and benchmark baselines.
- Preserve old AGENTS as `docs/historical/AGENTS_V9.md` if not already done.
- Replace root `AGENTS.md` with this current contract only after the preservation commit.
- Create `docs/v23/STATUS.md`, `FAILURES.md`, `DECISIONS.md`, `EVIDENCE_INDEX.md`.
- Create `docs/v23/ADR-V23-001-inference-boundary.md`.
- Acceptance: exact baseline SHA, logs, status and known blockers recorded.

### V23-001 — Model and upstream research freeze

- Verify exact model card and repository tree.
- Resolve immutable revision and selected file metadata.
- Confirm Q4_K_M and IQ4_XS choices, mmproj exact file and integrated MTP tensor presence.
- Pin llama.cpp revision that supports qwen4exp + mmap/lazy PLE + mmproj + MTP.
- Recheck issue #30307 and related fixes at the pinned commit.
- Inspect Unsloth/other training support only as a separate optional research candidate.
- Record URLs, retrieval date, licenses and decisions.
- Acceptance: `docs/v23/RESEARCH.md` and ADR with no unpinned dependency claims.

### V23-002 — llama.cpp reproducible native build

- Build pinned llama.cpp Windows CPU-only.
- Build pinned llama.cpp Windows Vulkan with MSVC + Vulkan SDK.
- Confirm `llama-server --help` exposes required Qwen4/MTP/mmap/lazy/mmproj flags.
- Confirm `qwen4exp` model header loads.
- Verify no bundled driver or system DLL replacement.
- Acceptance: CPU and Vulkan binaries with hashes, logs, build manifest and startup smoke test.

### V23-003 — Model Hub and download integration

- Reuse HF catalog and downloader.
- Add model bundle selection (main quant + matching mmproj + integrated MTP metadata).
- Add disk check, resume, hash verification, cancellation, atomic rename, manifest.
- Test with the real large target files, not only tiny config.json.
- Acceptance: main + projector downloaded on the chosen HDD, verified, manifest complete; no files in Git.

### V23-004 — GGUF tensor inventory and resident-memory estimator

- Inspect actual Q4_K_M tensor table and PLE tensor offsets.
- Add tensor-aware model fit/resident estimate.
- Distinguish full file bytes, lazy bytes, resident weights, mmproj, KV and scratch.
- Add fit classes and reasons; UNKNOWN never means FITS.
- Compare estimate to runtime load measurements.
- Acceptance: fit endpoint/UI shows truthful disk and resident memory on the reference machine.

### V23-005 — mmap + lazy PLE bring-up

- Load Q4_K_M from HDD with `--load-mode mmap --lazy-mode auto`.
- Confirm PLE lazy path from runtime logs.
- Test IQ4_XS separately if required.
- Measure cold load, working set, page faults, I/O and warm throughput.
- Verify safe unload/reload and external drive failure handling.
- Acceptance: stable text inference with HDD-backed lazy PLE and bounded observed memory.

### V23-006 — External process adapter and local API

- Implement process launch with safe argv and bounded stdout/stderr.
- Wire process lifecycle to HCSUDA REST and Studio.
- Add model status, cancellation, health checks and metrics.
- Connect Python client and local OpenAI-compatible API.
- Acceptance: end-to-end prompt from HCSUDA Studio through llama-server and back; no remote bind.

### V23-007 — CPU/Vulkan placement and memory policy

- Establish CPU baseline.
- Run Vulkan offload candidate matrix using actual `--list-devices` and runtime logs.
- Avoid all-layers offload until fit has been proven.
- Tune thread count, batch, ubatch, context and KV one variable at a time.
- Acceptance: selected profile passes correctness, budget and stability; backend is correctly reported.

### V23-008 — Vision integration

- Download/verify matching mmproj.
- Load and test CPU vision path.
- Test projector Vulkan offload separately.
- Add UI image prompt and bounded image ingestion.
- Keep MTP disabled for vision by default.
- Acceptance: known-image QA suite works without crash or unbounded memory.

### V23-009 — MTP text path

- Verify integrated MTP in selected model.
- Enable text-only MTP at depth 1, then 2, then 3 only after green results.
- Add acceptance and latency metrics.
- Preserve MTP-off fallback.
- Acceptance: MTP improves or at least does not regress the selected measured profile, and is stable under soak.

### V23-010 — HDD stream-buffer V2

- Preserve existing sync API.
- Implement memory-mapped bounded regions for HCSUDA-owned reads.
- Implement async bounded read ring and explicit cache pin/eviction.
- Add I/O metrics and Windows-specific reliability tests.
- Prove cache/prefetch helps before enabling by default.
- Acceptance: no leaks, no budget violations, correct file ranges and measurable value over current synchronous `ifstream` path.

### V23-011 — Required quant formats and fused kernels

- Use real target tensor inventory to order types.
- Add CPU oracles and differential fixtures for missing types.
- Add HCSIR/Vulkan kernels only after CPU exactness.
- Prioritise fused dequant-GEMV for the actual model's most important types.
- Acceptance: registry, oracle, test manifest, generated shader gate and benchmark evidence all green.

### V23-012 — Rust source migration and bindings

- Extend current Rust front-end, do not create a second runtime.
- Match C++ IR/translator parity.
- Add safe FFI/model-process controls where required.
- Add Rust integration example with actual HCSUDA Vulkan/CPU execution.
- Acceptance: Rust fmt/clippy/tests and differential corpus green on Windows + Linux CPU CI.

### V23-013 — Agent IDE integration

- Add model selection and actual runtime status to `hcscoder`/Studio.
- Implement safe workspace tools, approval boundaries, bounded agent loop and event trail.
- Add local agent benchmark cases for bugfix/feature/refactor/test/docs.
- Acceptance: model fixes an isolated fixture, runs independent oracle, reports all results, and cannot escape workspace or run forbidden shell commands.

### V23-014 — Training, LoRA and distillation

- Audit dataset export and redaction.
- Add small-model training/distillation adapter when backend fits.
- Evaluate Qwen4-35B GGUF LoRA tooling only on a supported accelerator/backend; never force it on 680M.
- Add checkpoint manifests and held-out comparisons.
- Acceptance: a reproducible small-model or adapter training run with valid split, checkpoint and before/after metrics; full 35B tuning clearly marked external if unsupported.

### V23-015 — Full visual, reliability and release sweep

- Re-run all gates G0–G15.
- Regenerate screenshots, benchmarks and test matrix.
- Update README, known limitations, API docs, SBOM, notices, installer and version manifest.
- Open PR, wait for cloud CI, review checks, merge only when green.
- Build release candidate, verify checksums, publish artifacts without weights.
- Owner reviews external A1–A3 and stable decision.
- Acceptance: RC artifact and evidence index match exact SHA; no unsupported stable claims.

## 18. Suggested project layout

Keep current directories and add only necessary files:

```text
src/
  inference/
    llama_adapter/
      llama_process_adapter.h
      llama_process_adapter.cpp
      llama_runtime_config.h
      llama_runtime_config.cpp
      llama_metrics.h
      llama_metrics.cpp
    runtime/
      hardware_profile.*
      model_resident_plan.*
  memory/
    hdd_ram_buffer.*             # preserve existing facade
    mapped_file_region.*
    async_read_ring.*
    bounded_page_cache.*
    prefetch_planner.*
    quant_tile_pipeline.*
  model_store/
    model_manifest.*
    gguf_tensor_inventory.*
crates/
  hcsuda-ir/
  hcsuda-trans/
  hcsuda-ptx/
  hcsuda-rt/
  hcsuda-model-bridge/           # only after ADR
scripts/
  hcs_hf_catalog.py              # extend existing
  hcs_hf_download.py             # extend existing
  hcs_model_manifest.py
  hcs_model_bench.py
  hcs_llama_smoke.py
tests/
  inference/
  memory/
  fixtures/
  visual/
docs/v23/
  MASTERPLAN.md
  STATUS.md
  FAILURES.md
  DECISIONS.md
  RESEARCH.md
  EVIDENCE_INDEX.md
  RELEASE_GATES.md
  BENCHMARK_PROTOCOL.md
```

This is a suggested layout, not permission to create duplicate files if equivalent components already exist. Search first.

## 19. Release and merge protocol

1. Check current `main` and feature branch SHAs.
2. Confirm no uncommitted owner changes.
3. Run formatter, static analysis, secret scan, OpenAPI, doc-consistency and shader coverage.
4. Run all Windows CTest profiles serially where browser tests contend for resources.
5. Run Rust tests, fmt and clippy.
6. Run llama.cpp CPU/Vulkan build and model smoke tests.
7. Run physical Radeon Vulkan tests on the reference machine.
8. Run HDD model load tests on the actual selected storage device.
9. Generate all screenshots from the actual built Studio.
10. Run installer install/upgrade/uninstall and data-preservation tests.
11. Check no model weights, user datasets, local paths or secrets are staged.
12. Push the feature branch only after local gates are green.
13. Open a PR with a concise summary, exact evidence paths and known limitations.
14. Wait for cloud CI to complete on the exact PR head.
15. Resolve CI failures; do not merge on a stale green run from another SHA.
16. Merge normally; never force-push `main`.
17. Re-fetch `main`, run or verify the exact merge-SHA gates, then create an RC tag.
18. Create installer/wheel/APK/SBOM/checksum artifacts as applicable.
19. Do not include Qwen4 weights or projector in any installer/package.
20. Owner decides whether and when to publish a stable tag.

Because `main` was reported unprotected at the planning snapshot, recommend an owner-configured branch ruleset requiring PR review and the required CI jobs. Do not silently change repository settings from the agent.

## 20. Documentation and evidence discipline

Maintain these files on every work item:

- `docs/v23/STATUS.md`: current phase, active item, branch/SHA, exact commands, test results, next item, blockers.
- `docs/v23/FAILURES.md`: failure ID, reproduction, logs, root cause, attempted fixes, resolution or blocker.
- `docs/v23/DECISIONS.md`: concise ADR decisions and rejected alternatives.
- `docs/v23/RESEARCH.md`: URLs, retrieval date, license and engineering decision for each upstream finding.
- `docs/v23/EVIDENCE_INDEX.md`: links to logs, raw benchmark JSON, model manifest, screenshots and CI run.
- `docs/v23/RELEASE_GATES.md`: G0–G15 status, exact evidence and owner-only fields.

A checkpoint entry must include:

```text
UTC timestamp:
Local timestamp/timezone:
Branch:
HEAD SHA:
Active work item:
Files changed:
Commands executed:
Exit codes:
Tests selected/passed/skipped/failed:
Hardware + OS + driver:
Model ID/revision/quant:
llama.cpp SHA/build flags:
Backend/offload/MTP/Vision:
Disk/mmap/lazy/cache state:
Raw evidence paths:
Known regressions:
Next single action:
```

No vague `tests green` statements. Include exact command and output/log path.

## 21. Failure policy

Classify every failure as one of:

- `HCSUDA_REGRESSION`
- `UPSTREAM_LLAMA_CPP`
- `DRIVER_OR_HARDWARE`
- `MODEL_ARTIFACT_OR_METADATA`
- `HDD_OR_FILESYSTEM`
- `MEMORY_BUDGET`
- `PERFORMANCE_LIMIT`
- `LICENSE_OR_DISTRIBUTION`
- `OWNER_ACCESS_REQUIRED`
- `TEST_INFRASTRUCTURE`
- `UNRESOLVED`

For each failure, capture a minimal reproducible test and a root-cause hypothesis. Try up to three distinct approaches only when each has new evidence. If external hardware, signing, a clean VM, upstream fix or credentials are required, record the blocker precisely and continue with independent work. Never relabel a failure as a skip merely to obtain a green gate.

## 22. Explicit non-goals and rejected shortcuts

- Do not implement a whole new 35B transformer inference engine before the llama.cpp adapter is proven.
- Do not load the complete 33.6 GiB GGUF into a RAM byte vector.
- Do not force `mlock` or `mmap+mlock` for the HDD-first profile.
- Do not claim lazy PLE works without runtime evidence.
- Do not run MTP and vision together by default.
- Do not attach the BoldingBuilds MTP sidecar to satellitedown's integrated-MTP build.
- Do not assume Q4_K_M means every tensor uses Q4_K blocks.
- Do not add an IQ4_XS kernel by copying Q4_0 logic.
- Do not dequantize all weights to F32 before GEMV/GEMM.
- Do not use `-ngl 999` on UMA without an actual memory-fit trial.
- Do not optimise 100 tok/s by dropping correctness, image support, cache integrity or memory safety.
- Do not claim a full Qwen4-35B fine-tune on the Radeon 680M.
- Do not claim the training demos are production fine-tuning.
- Do not claim Rust replaced the HCSUDA runtime; Rust's verified scope is the front-end/IR/FFI layer unless a later ADR proves more.
- Do not install CUDA SDK drivers, ZLUDA, custom vendor drivers or kernel-mode shims as part of this release.
- Do not put model weights in GitHub Actions artifacts, installers or the repository.
- Do not call a local smoke benchmark SWE-bench.
- Do not label the release stable while external gates are unresolved.

## 23. Definition of done

V23 is complete when a user can, on a clean Windows 11 setup with supported hardware:

1. Install HCSUDA without replacing system drivers.
2. Select the Qwen4-35B-A3B Abliterated v3 model and matching vision projector.
3. Download both to a chosen HDD with resume, cancel, disk preflight, hash and tensor validation.
4. Start the model with verified mmap and lazy PLE settings without copying the complete GGUF into RAM.
5. See a correct resident-memory plan and live HDD/RAM/UMA/cache telemetry.
6. Use CPU fallback and any measured safe Vulkan offload.
7. Chat and code through the local OpenAI-compatible API and HCSUDA Studio.
8. Use image input through the matching projector; MTP is disabled in vision mode until qualified.
9. Use text-only MTP when its A/B performance and stability tests pass.
10. Run safe agent tools inside the workspace, inspect patches and execute tests.
11. Use CUDA-source migration only for the documented Rust/HCSIR subset.
12. Run supported small-model adapter training/distillation or see an honest unsupported-hardware result for 35B training.
13. Reproduce key tests, benchmarks, screenshots, install/upgrade/uninstall and CI from recorded commands.
14. Receive a release candidate whose claims match evidence and whose model weights are not bundled.

The release is **not** complete merely because the 35B model starts once. Correctness, repeatability, memory safety, HDD recoverability, vision stability, agent tool safety and release evidence are all mandatory.

---

## Appendix A — Research sources reviewed for this plan

All online research in this appendix was checked on 2026-12-09. Re-check the pages and immutable commits when implementation begins.

### Model and multimodal

1. `satellitedown/Qwen4-35B-A3B-Abliterated-GGUF` model card — v3 oblique-abliterated model, Q4_K_M/IQ4_XS/Q6_K/Q8_0 files, integrated MTP, lazy PLE, BF16 vision projector, Apache-2.0:  
   https://huggingface.co/satellitedown/Qwen4-35B-A3B-Abliterated-GGUF
2. `BoldingBuilds/Qwen4-35B-A3B-Abliterated-GGUF` — alternate Q4_K_M + separate matching MTP head + projector; fallback only, not mixed with satellitedown files:  
   https://huggingface.co/BoldingBuilds/Qwen4-35B-A3B-Abliterated-GGUF
3. Official ggml-org Qwen4 GGUF card — architecture, MTP sidecars, PLE and Qwen4 support notes:  
   https://huggingface.co/ggml-org/Qwen4-35B-A3B-GGUF
4. Hugging Face Qwen4 technical blog — llama.cpp support and documented MTP flags:  
   https://github.com/huggingface/blog/blob/main/qwen4.md
5. llama.cpp multimodal documentation:  
   https://github.com/ggml-org/llama.cpp/blob/master/docs/multimodal.md

### llama.cpp runtime and lazy loading

6. llama.cpp server documentation — mmap/load mode, lazy mode, server options, KV cache, devices:  
   https://github.com/ggml-org/llama.cpp/blob/master/tools/server/README.md
7. llama.cpp CLI documentation — `--mmproj`, `--mmproj-offload`, `--lazy-mode`, cache and device options:  
   https://github.com/ggml-org/llama.cpp/blob/master/tools/cli/README.md
8. llama.cpp Windows/Vulkan build documentation:  
   https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md
9. Related `qwen4exp` MTP + image input failure report. This is a risk signal, not proof that the exact target build is broken:  
   https://github.com/ggml-org/llama.cpp/issues/30307
10. Related multimodal MTP issue on an MoE architecture. Use it to justify testing, not to assume a specific fix:  
    https://github.com/ggml-org/llama.cpp/issues/23585

### Training feasibility

11. Unsloth current release/research notes for Qwen4, GGUF inference and GGUF LoRA training:  
    https://github.com/unslothai/unsloth/releases
12. Qwen training documentation for Unsloth (verify exact current model/OS/backend support before use):  
    https://qwen.readthedocs.io/en/latest/training/unsloth.html
13. Existing HCSUDA training feasibility note:  
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/design/TRAINING_AND_MEDIA_FEASIBILITY.md
14. Existing HCSUDA train-to-server roadmap:  
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/design/TRAIN_TO_SERVER_ROADMAP.md

### HCSUDA source-of-truth documents

15. Existing HDD/RAM quant streaming design:  
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/design/HDD_RAM_QUANT_BUFFER_PLAN.md
16. Existing pinned llama.cpp adapter proposal:  
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/design/ADAPTER_INTERFACE_PROPOSAL.md
17. Existing SOTA landscape:  
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/design/SOTA_LANDSCAPE_2026.md
18. V21 masterplan:  
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/v21/V21_MASTERPLAN.md
19. V22 masterplan/readiness audit:  
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/v22/V22_MASTERPLAN.md
    https://github.com/timfromhcs/HCSUDA/blob/main/docs/v22/V22_READINESS_AUDIT.md
20. Current code paths to inspect before editing:  
    `src/memory/hdd_ram_buffer.*`, `src/inference/gguf_adapter/*`, `src/inference/runtime/*`, `shaders/hksl/*`, `crates/*`, `scripts/hcs_hf_catalog.py`, `scripts/hcs_hf_download.py`, `tools/agent_bench/*`.

---

*Made with love by HCSMedia & timfromhcs.*---

# V24 RESEARCH AND MODEL-FACTORY EXPANSION

> **Authority:** This section is the V24 execution authority and supersedes the earlier V23 §17 phase order. Keep V23's inference, HDD, vision, MTP, Rust and agent deliverables, but execute them in the integrated sequence below. The V23 plan was not executed when this revision was authored.
>
> **Research cutoff:** 2026-12-09. Three separate research rounds were performed. Links below are primary papers, official model cards, or official project documentation wherever available. Upstream changes must be rechecked and immutable revisions pinned before implementation.

## 24. V24 mission and scope boundaries

V24 must produce an integrated pipeline, not a pile of unrelated demos. The target workflow begins with the requested Qwen4-35B-A3B Abliterated v3 GGUF on the HDD, proves local inference and model handling, then branches into reproducible model creation:

```text
                  ORIGINAL / IMMUTABLE MODEL LINEAGE
          Qwen4-35B-A3B Abliterated v3 (GGUF + matching mmproj)
                              |
               +--------------+-------------------+
               |              |                   |
          Inference       Weight Factory       Teacher API
       HDD mmap/lazy      edit/merge/export    traces/logits
       PLE + MTP + Vision     |                   |
               |        Adapter variants     +----+------------------+
               |        / model surgery     |                       |
        Coding Agent         |          AR-to-DLM conversion     AR students
               |        Regression gates    |                       |
               |                             DLM student       task LoRAs
               |                                  |
               +-------------------------------+--+
                                               |
                                    Model Registry / Evaluator
                                               |
                                   Image/Video Diffusion Agent
                                               |
                            Separate image denoiser + VAE + text encoder
                                               |
                                 Image LoRA / fast student / exports
```

### 24.1 Three distinct meanings of “diffusion”

Never collapse these into one marketing label:

| Track | What is diffused/denoised? | Input/output | Relationship to Qwen4 |
|---|---|---|---|
| **Diffusion Language Model (DLM)** | Discrete text tokens, usually through iterative mask-and-denoise or block diffusion | Text tokens → text tokens | The Qwen AR model is a starting checkpoint / frozen teacher; attention/objective/sampling change and must be trained. |
| **Image/video diffusion model** | Continuous latent or pixel-space image/video representation | Text/image/video conditioning → image/video | Qwen4 plans, describes, critiques and invokes the model. The denoiser/VAE/text encoder are separate weights. |
| **Multimodal diffusion model** | Text and visual latent/token streams jointly or through coupled objectives | Text ↔ image/video | A separate architecture and research track; not produced by simply attaching `mmproj` to a text LLM. |

**Hard boundary:** editing Qwen4's text weights does not magically create a Qwen-Image-style denoiser. The AR→DLM path is a legitimate conversion of a text model's generation objective. Image diffusion requires a denoising backbone, image latent representation/VAE and text/vision conditioning path. HCSUDA may coordinate them under one agent and unified model registry, but the model types remain distinct.

### 24.2 Local, optional external and not-supported-by-default work

| Workload | Reference PC | External runner | Required status label |
|---|---|---|---|
| Qwen4 text inference, lazy PLE, CPU/Vulkan A/B | Target, subject to measured fit | Not required | `verified` only after local execution |
| Qwen4 vision projector inference | Target, conservative resolution/batch | Optional | `experimental` until image QA and memory gates pass |
| Qwen4 text MTP | Target, text-only first | Optional | `experimental` until A/B and soak pass |
| Tensor inspection, hashes, small weight-edit fixtures | Target | Not required | `verified` after exact tests |
| Qwen4 full BF16 weight surgery / full 35B AR→DLM continued training | Not a local deliverable | Yes, if explicitly provisioned | `external_training_required` |
| Small AR→DLM pilot (sub-2B) | Try only after backend probe; CPU/AMD training may be slow or unsupported | Optional | `research_pilot` |
| Small-model LoRA / student distillation | Conditional; model/backend-specific | Optional | `experimental` until real run |
| Qwen-Image 20B full pipeline | Not a local reference-PC target | Yes or remote inference service only by explicit opt-in | `external_or_large_hardware` |
| SD-Turbo/Z-Image-small / current local diffusion stack | Reuse existing verified small path where supported | Optional | `verified` only on tested hardware/model |
| Image LoRA / diffusion distillation | Small LoRA only if current backend supports it | Recommended for meaningful model training | `external_training_required` when local memory/backend gate fails |

No cloud runner, data upload, paid API, remote inference or remote training is enabled by default. The user must approve the exact runner, data, model and cost boundary. Do not make a cloud dependency a requirement for using the local inference product.

## 25. Weight editing, model surgery and model merging

### 25.1 Immutable lineage and edit graph

Every source weight file is immutable. A model edit creates a child artifact; it never overwrites the source. Use a content-addressed graph:

```text
model_artifact_id = SHA256(canonical_manifest || ordered_tensor_hashes)
parent_model_id   = immutable source ID
operation_id      = SHA256(operation_config || tool_versions || input_ids)
child_model_id    = newly produced immutable ID
```

Each operation is one node in a DAG. The graph must support branching, comparing and rolling back without relying on filename conventions.

Required manifest fields:

- `schema_version`, `artifact_id`, `parent_artifact_ids`, `created_utc`, `created_by`;
- base repository, immutable revision/commit, source file list, file sizes, source SHA-256/LFS digest, license and model-card URL;
- architecture, config/tokenizer/chat-template hashes, tensor names/shapes/dtypes/quant types, GGUF metadata and tensor offsets;
- operation kind (`inspect`, `abliteration`, `lora_train`, `adapter_merge`, `model_edit`, `quantize`, `ar_to_dlm`, `image_lora`, `distill`, `export`);
- operation config, seed, tool/container versions, code commit, dataset IDs/hashes and split report;
- input/output tensor hashes where feasible; changed-tensor list and per-tensor numerical summaries;
- validation results, evaluator version, held-out benchmark IDs and regression delta;
- final format/runtime compatibility, backend, quantisation and deployment status.

A manifest cannot claim a model was trained, edited or quantized merely because a config file exists. It must reference the actual output file and the successful validation run.

### 25.2 Weight-editing methods to implement as separate strategies

Do not invent one “universal weight editor.” Build an operation registry with explicit prerequisites, mathematical assumptions and supported architectures.

| Strategy | Purpose | Research basis | V24 use |
|---|---|---|---|
| Rank-one / low-rank parameter edit | Insert or adjust a narrow factual/behavioural association | ROME; MEMIT; EMMET | Experimental editor for small supported dense architectures first; Qwen4 only after architectural and locality tests. |
| Null-space constrained edit | Reduce interference with preserved responses | AlphaEdit, ICLR 2025 | Research candidate for edits where preserving existing behavior is critical. |
| Dual-memory / side-memory edit | Store changes separately and route to them | WISE, NeurIPS 2024 | Prefer as a reversible production-like update mechanism over destructive edits; may begin as an adapter/sidecar. |
| LoRA / DoRA / rsLoRA | Task or behaviour adaptation with small trainable parameter set | PEFT / Axolotl documentation | Main adaptation mechanism for student and supported target tasks. |
| Linear / TIES / DARE / SVD adapter merge | Combine independently trained skills/adapters | PEFT model-merging docs | Candidate model-composition stage; require held-out synergy/interference evaluation. |
| Ablation / oblique projection | Remove or suppress a discovered direction | Selected Qwen4 abliterated model card documents its own seven rank-1 oblique edits | Preserve requested upstream abliterated checkpoint; any further edit is a separate experimental child and never an unreviewed safety/quality shortcut. |
| Tensor transform / layer surgery | Controlled architecture-specific conversion or replacement | Open tensor/model specifications and model-specific research | Restricted to exact architecture/config and oracle-backed transformation. |

### 25.3 Qwen4 v3 abliteration provenance

The selected `satellitedown/Qwen4-35B-A3B-Abliterated-GGUF` model card reports that its v3 edit modified seven Gated DeltaNet `linear_attn.out_proj`/`ssm_out` matrices via low-rank oblique edits before GGUF conversion. It states that routed experts, shared experts, embeddings, language head, vision projector, MTP and PLE remain untouched relative to the upstream Qwen4 checkpoint. Treat those details as upstream model-card claims until reproduced independently; do not infer them from the GGUF filename.

V24 rules:

1. Download the chosen GGUF and exact matching `mmproj` from the same model repository/revision.
2. Record the model card, exact revision, file SHA-256 and license.
3. Do not attach a separate MTP head from another abliterated repository to this checkpoint. The selected model card describes its MTP layer as built in. MTP presence must be checked from GGUF metadata/tensors and actual runtime logs.
4. Do not mix projectors, MTP sidecars, tokenizer/template files or tensor patches across `satellitedown`, `BoldingBuilds`, `ggml-org` or other repositories unless a specific cross-repository compatibility test proves exact model lineage and tensor identity.
5. The small `oblique-ablation.safetensors` file is a source-edit artifact, not a complete model checkpoint. It may be used for a provenance/patch verification experiment only after hashes and shapes are validated.
6. Preserve an untouched copy of the downloaded abliterated GGUF. Every further edit makes a new artifact branch.

### 25.4 Safetensors/BF16 versus GGUF weight editing

Use the representation that matches the operation:

- **High-precision parameter surgery and full adapter merge:** use original or legally available BF16/FP16 Safetensors shards. Apply operations in FP32 accumulation or BF16/FP16 as required by the method, with explicit NaN/Inf checks and tensor-shape validation.
- **GGUF runtime:** inspect and serve quantized weights. Do not treat GGUF K-quants as a general training interchange format.
- **GGUF adapter/LoRA training:** only enable a tool-specific path when the exact trainer documents the exact model architecture, GGUF quant, operating system and GPU backend. Axolotl currently documents GGUF/K-quants as deployment/export-only, while Unsloth release notes describe a GGUF LoRA workflow for selected supported models. This is a framework-specific capability, not a generic property of GGUF. The Qwen4+Windows+Radeon680M combination is an explicit validation target, not assumed supported.
- **Quantize after merge/edit:** preserve the high-precision parent, write a new quantized child, verify all tensor names and metadata, compare a fixed calibration/evaluation corpus, and retain the original.
- **Never dequantize the entire 35B model into one F32 allocation on the reference PC.** For inference use the selected backend's block/tile path; for training use a framework's parameter-efficient training implementation and realistic device memory.

### 25.5 Adapter merge policy

Implement a reproducible matrix of candidate methods, not a single hard-coded winner:

1. Independent adapter evaluation.
2. Linear weighted merge baseline.
3. TIES and DARE-TIES with recorded density/weights/seed.
4. SVD/low-rank SVD only where tool/memory budget supports it.
5. SLERP only for compatible parameter spaces and same architecture/base alignment; do not interpolate arbitrary unrelated checkpoints.
6. Compare unmerged multi-adapter routing against merged variants.
7. Detect missing keys, mismatched base hashes, differing target module sets, adapter rank mismatch, NaNs, out-of-range coefficients and silent omission of active adapters.
8. Re-quantize only after high-precision merge and re-run quant-aware evaluation.

PEFT documents that `merge_and_unload` removes adapter-specific control and that merging/unmerging on quantized weights is not exact because the base is re-quantized; repeated cycles can accumulate error. Its model-merging docs describe TIES and DARE and note that SVD merge can be costly. V24 must therefore preserve the adapter branch and high-precision parent and keep all merged variants as disposable child artifacts.

### 25.6 Model-edit quality gates

Every edit must pass all of these before promotion:

- structural: exact tensor key/shape/dtype/quant layout, architecture config, tokenizer and chat-template parity;
- numerical: finite values, deterministic transform, no accidental all-zero/NaN tensors, per-tensor delta magnitude and cosine/distance histogram;
- behavioural: task-specific success on held-out prompts, base regression suite, multilingual and long-context smoke where applicable;
- locality: targeted edit prompts change as intended while unrelated prompts remain stable;
- generalisation: paraphrase, counterfactual and out-of-distribution probes;
- safety/security: HCSUDA tool permissions stay enforced outside the model; a model's refusal behaviour is never used as the sole control boundary;
- quantisation: compare high-precision parent and re-quantised child on the same corpus and report KLD/perplexity/task deltas;
- reproducibility: same seed/config/input hashes generate identical output where the tool promises determinism, otherwise store tolerance and nondeterminism source.

Use ROME/MEMIT/EMMET and AlphaEdit as research references, not as proven Qwen4 MoE solutions. WISE's side-memory approach is a strong architectural pattern for reversible edits; a retrieval/routing sidecar may be preferable to repeated direct surgery for ongoing personal/project facts.

## 26. Autoregressive Qwen → Diffusion Language Model (AR-to-DLM)

### 26.1 Research conclusion

A pretrained autoregressive text model can be adapted into a discrete diffusion language model, but it is a **training/conversion procedure**, not a GGUF file edit or sampling flag. Relevant 2025–2026 research includes:

- `Scaling Diffusion Language Models via Adaptation from Autoregressive Models` (ICLR 2025): continued pretraining adapts pretrained GPT-2/LLaMA checkpoints into DiffuGPT/DiffuLLaMA, using a diffusion objective rather than training a DLM from scratch.
- `Efficient-DLM: From Autoregressive to Diffusion Language Models, and Beyond in Speed` (ICML/PMLR 2026): highlights preserving pretrained AR weight distributions, block-wise causal attention and position-dependent masking; reports model-family-specific throughput and accuracy gains, not a guarantee for Qwen4.
- `Data-Efficient-DLM / OPDLM` (2026): the student produces its own diffusion trajectories; a frozen AR teacher provides target logits on those student trajectories. It addresses objective and train/inference distribution shift and reports large reductions in required tokens in its experiments.
- `JustOPD` (2026): studies distillation from an AR teacher to a DLM student using AR rollouts to bridge the mismatch between left-to-right teacher decoding and flexible DLM decoding order.
- `REPR-ALIGN` (2026 preprint): aligns student hidden-state representations to a frozen AR teacher while training the masked-denoising objective; treat as an ablation candidate, not an assumed winner.

### 26.2 Conversion pipeline to implement

The research pipeline should support the following independently switchable stages. Do not combine everything in the first experiment.

**Stage A — Architecture and checkpoint compatibility audit**

- Resolve the exact Hugging Face model config and implementation class for the original Qwen4-35B-A3B and chosen abliterated weight lineage.
- Enumerate all attention/state modules, including full attention, Gated DeltaNet/linear-attention components, MoE router, expert weights, shared experts, MTP, PLE/engram and vision components.
- Determine which layers use causal masks and which have recurrence/state/cache assumptions that are not interchangeable with bidirectional denoising.
- Verify tokenizer, special mask token availability, chat template, context positions and positional encoding.
- Build a no-weight-change forward-parity test against the original AR model before changing attention semantics.
- If a DLM implementation cannot faithfully represent the Qwen4 architecture, record `ARCHITECTURE_BLOCKED` and continue with the small pilot rather than silently dropping modules.

**Stage B — Small-model method reproduction**

- Reproduce the Efficient-DLM recipe on a small architecture that the codebase supports, then reproduce an OPDLM/JustOPD ablation.
- Use a small Qwen-family or same-tokenizer-compatible model if a matching architecture/checkpoint is available; otherwise use the exact model family used by the paper as a scientific control.
- Save a full baseline and an untouched parent model. Start with one change: block-wise attention + masked denoising objective.
- Add position-dependent masking after the basic loss/denoiser passes.
- Compare random masking, position-dependent masking and inference-matched masking.
- Measure representation drift at each layer and compare plain continued pretraining to representation alignment.

**Stage C — DLM continuous training**

- Define a forward corruption process that masks a sampled subset of text tokens, with an explicit schedule and reproducible RNG.
- Train the denoiser to predict original clean tokens from partially masked sequences.
- Implement loss normalisation and timestep/token weighting exactly as the selected paper recipe specifies.
- Use block-wise attention where supported. Record block size, causal/bidirectional constraints, KV-cache semantics and generation order.
- Train on clean, licensed, deduplicated and held-out-split-safe corpora. Do not use benchmark answers or test fixtures in the training data.
- Add train-time masking distribution that approximates the actual sampler's late-position/high-confidence trajectories.
- Track masked-token accuracy, token NLL / likelihood estimator where meaningful, convergence, gradient norm, token throughput and wall-clock.

**Stage D — Teacher distillation**

- Freeze original Qwen4 AR teacher; initialise the DLM student from a compatible AR checkpoint.
- Collect student on-policy partial/noisy/denoising trajectories, not only clean teacher completions.
- Query teacher logits on student contexts where possible; if only teacher token IDs/text are available, label the objective `sequence_distillation`, not logit distillation.
- Support KL / cross-entropy / top-k logit targets with teacher temperature, token mask, position and confidence controls.
- Use REPR-ALIGN as a separate optional term, not always-on; evaluate layer-wise representation matching and compute cost.
- Try JustOPD/OPDLM-style AR rollout matching and compare against offline synthetic SFT.
- Keep teacher sampling seeds, prompt set, target logits or compressed targets, teacher quantisation and logit precision in the manifest.

**Stage E — DLM inference engine**

- Implement iterative masked-token sampling with configurable steps, remasking policy, confidence threshold, temperature and deterministic seed.
- Provide arbitrary-order infilling and code-completion tests; do not claim parallel speed simply because a batch of masked tokens is predicted in one forward call.
- Add a dedicated DLM adapter/runtime interface; do not route a diffusion checkpoint through the standard causal llama.cpp generation loop.
- Instrument tokens committed per denoising step, forward calls, latency, throughput, memory, output quality and repeatability.
- Keep the AR Qwen model as an independent fallback and teacher.

### 26.3 Qwen4-35B-A3B conversion sequence

The requested goal is to create a diffusion-language descendant of Qwen4-35B-A3B. The plan must explicitly preserve this goal while respecting hardware and architecture constraints:

1. Start with local Qwen4 AR inference and a small DLM pilot to validate dataset/sampler/evaluation tooling.
2. Reproduce published AR→DLM method on a known architecture with publicly available code and checkpoint before claiming Qwen4 support.
3. Add Qwen4-specific model-class support only after its hybrid attention, MoE, MTP and PLE behavior is mapped.
4. Obtain an architecture-compatible high-precision source checkpoint for conversion/continued training if the method requires updating base weights. Do not assume a Q4_K_M GGUF can be losslessly reconstructed into BF16. The exact abliterated edit lineage must be preserved if rebuilding from official BF16.
5. First convert a small Qwen architecture checkpoint (or a faithful shared-architecture proxy) and compare it with its AR parent.
6. Only then run 35B-A3B continued training/OPD on an explicitly selected external multi-GPU training runner. The frozen Qwen4 teacher may be served with quantisation/lazy placement, but exact teacher logit fidelity and PLE memory requirements must be measured.
7. Produce a separate artifact such as `Qwen4-35B-A3B-Abliterated-DLM-<method>-<revision>` with its own tokenizer/config/sampler/checkpoint and provenance manifest. It is not the same model ID as the AR GGUF.
8. Keep the original AR GGUF, its mmproj and integrated MTP path fully functional throughout.

No 35B conversion is to be attempted on the home PC by disabling memory checks, swapping the pagefile, or silently spilling optimizer states to the HDD. HDD is not a training-memory substitute.

### 26.4 MTP is not DLM denoising

MTP (multi-token prediction) is an auxiliary next-token prediction/speculative decoding mechanism for the AR generation path. It is not the same as a masked-diffusion denoising objective. Do not enable the Qwen4 MTP head for the DLM sampler unless a separate paper-backed algorithm and a dedicated implementation prove the combination. The AR model's MTP remains text-only first, separately gated from Vision. The diffusion student owns its own denoising schedule and sampler.

### 26.5 DLM evaluation matrix

Compare original AR teacher, AR student (if trained), DLM base, DLM after OPD, DLM after representation alignment and quantised DLM:

- perplexity / likelihood estimator under matched protocol where comparable;
- reasoning and math: GSM8K/MATH/AIME-style held-out licensed or generated fixtures with transparent provenance;
- coding: HumanEval/MBPP-type licensed or self-authored fixtures plus `hcs-agent-bench local v1`;
- repository tasks: patch applies, tests pass, regression suite unaffected;
- fill-in-middle and arbitrary-order infilling;
- exact-format and tool-call schema adherence;
- latency per output token, total forward calls, denoising steps and effective tokens/second;
- memory and power/thermal behavior on a named device;
- quality-speed Pareto plot, not one cherry-picked token/s figure.

`Efficient-DLM` paper speedups (including the reported 4.7× example against a particular Dream-7B setup) are literature results, never a HCSUDA performance claim. HCSUDA's target remains measured per model, quantisation, context, backend and sampler.

## 27. Image and video diffusion pipeline

### 27.1 Architecture

Qwen4 is the planning, prompt, editing-instruction, captioning, vision-QA and agent-control layer. A distinct generative pipeline performs denoising:

```text
User brief / source image
        |
Qwen4 vision + text reasoning
        |
Prompt specification / negative constraints / image edit graph
        |
Image model text encoder + VAE latent encoder (for image-conditioned tasks)
        |
Diffusion / Flow Transformer + scheduler + LoRA stack
        |
VAE decoder / post-processing / upscale
        |
Image QA (OCR, similarity, safety, layout, requested text)
        |
Qwen4 critique -> bounded regeneration/revision loop
```

For image understanding, the Qwen4 `mmproj` path is used. It is not substituted for the separate Qwen-Image text encoder or image VAE.

### 27.2 HCSUDA model choices and priority

Use existing local assets and tested runtimes first; do not download another 20B model before the pipeline proves its current model lifecycle:

1. Existing `stable-diffusion.cpp` / SD-Turbo path as the local baseline, because HCSUDA has previously measured a real 512×512 result on Radeon 680M. Re-run that proof against current `main` and exact runtime build.
2. Existing Z-Image-Turbo GGUF (currently an inventory artifact) as a candidate only after runtime support, quant and license are verified end-to-end. GGUF presence in vault is not runnable evidence.
3. Existing ERNIE-Image-Turbo quant as a candidate only after the actual model architecture/runtime and memory fit are proven.
4. Qwen-Image / Qwen-Image-Flash as a large external/high-memory quality teacher and benchmark reference, not the default 680M local generator. Public model-card sources describe a distinct multimodal text encoder, VAE and 20B-scale diffusion transformer; this entire pipeline is far beyond the proven local SD-Turbo path.
5. Video models (e.g. Wan-family) stay separate and are only added after image pipeline, VAE/temporal memory planning and frame consistency gates work.

### 27.3 GGUF diffusion format boundary

The current Hugging Face Diffusers GGUF documentation says that GGUF checkpoints load through `from_single_file` with model classes; pipeline-level loading is not supported there. It describes quantized weights held in compact integer tensors and dynamically dequantized/cast during forward passes. Its optimised kernels are CUDA-oriented and require an explicit remote-kernel trust opt-in. Therefore:

- Do not assume a GGUF model file can be passed directly to every `DiffusionPipeline`.
- Do not enable `trust_remote_code`/remote-kernel execution by default.
- Do not design a Radeon 680M path around CUDA-only kernel optimisations.
- Prefer a pinned, independently built backend with a verified AMD Vulkan/CPU path; otherwise label the model as metadata-only or external-only.
- If Diffusers is used for training, use its expected source checkpoint/config format and the exact supported training script; GGUF remains a deployment artifact unless a specific tool version demonstrably supports training it.

### 27.4 Image LoRA and fine-tuning

Build a training ladder:

- **I0 data curation:** local folders, prompt/caption consistency, duplicate filtering, license record, image hashes, train/validation/test split by source/subject/session, resolution buckets and metadata.
- **I1 inference prompt adapters:** no model weight training; Qwen4 generates structured prompt graphs and tests.
- **I2 small image LoRA:** only when the chosen Diffusers/stable-diffusion backend and Radeon/CPU training path are confirmed. Freeze VAE/text encoder initially; train only the denoiser LoRA; keep rank, target modules, LR, scheduler, optimizer, seed and precision in config.
- **I3 text encoder + denoiser LoRA:** separate experiment; adds memory and risks semantic drift.
- **I4 full fine-tune / train from scratch:** external multi-GPU research task, not a Ryzen/680M local acceptance item.

Use Diffusers LoRA scripts as research reference and adapt only with exact version pinning, license checking, reproducibility and hardware proof. Do not infer the feasibility of image LoRA from successful image generation.

### 27.5 Image diffusion distillation and acceleration

Create a separate image teacher/student research track:

- Start with a small, license-compatible teacher/student architecture, not Qwen-Image-20B on the 680M.
- Compare few-step/consistency/score/distribution-matching methods: progressive distillation, consistency distillation, DMD/DMD2, adversarial distribution matching (DMDX/ADM family), sDMD/Sinkhorn correction and on-policy self-distillation (DiffusionOPSD).
- Record teacher trajectory or noise/ODE samples, teacher CFG, scheduler, sigma/timestep distribution, VAE scaling and target model resolution.
- Evaluate both fidelity and diversity. Include prompt adherence, composition, text rendering/OCR, object count/relations, aesthetic/quality metrics and duplicate/mode-collapse detection.
- Compare 1/2/4/8-step students against the un-distilled teacher at equivalent resolution and seed set.
- Distillation is only accepted if quality/diversity stay inside predeclared tolerances and the actual inference latency improves on the target hardware.
- A paper result on FLUX/Qwen-Image/Wan does not prove that the method runs on Radeon 680M; local hardware needs a separate pilot.

### 27.6 Vision and image-agent loop

Qwen4 vision must pass image input QA independently of diffusion. The creative agent may then:

1. Parse user's objective into a JSON image brief (subject, style, layout, text, dimensions, constraints).
2. Check local diffusion model and hardware fit.
3. Generate an initial candidate with the selected model.
4. Inspect output through Qwen4 vision and optional OCR/vision QA.
5. Compare against requested brief and call out missing/incorrect elements.
6. Make a bounded revision or regenerate with an explicit edit graph.
7. Save prompts, seed, model manifest, LoRA IDs, sampler, steps and output hashes.

Never enter an unbounded “generate until perfect” loop; cap generations, time, disk and cost. The UI shows the number of attempts and the actual model/backend.

## 28. Teacher/student distillation and the Model Factory

### 28.1 Model Factory product contract

Expose a single explicit model lifecycle in CLI, Studio, REST and internal service APIs:

`discover → resolve → consent → download → verify → inspect → fit → baseline → branch → edit/train/distill → evaluate → quantize/export → package → promote`

Each stage is cancellable, idempotent where possible, event-logged and restorable from a checkpoint. Stages must fail closed if an input artifact or manifest cannot be verified.

### 28.2 Candidate model families to create

Do not try to create every family from the 35B model simultaneously. Define separate recipes with separate evaluation suites:

| Product child | Teacher/source | Method | Initial size target | First hardware target |
|---|---|---|---:|---|
| `HCS-Coder-Student` | Abliterated Qwen4 AR teacher | tool-trace SFT, sequence/logit distillation where available, LoRA/QLoRA | 0.5B–3B | local only if exact trainer fit; otherwise approved runner |
| `HCS-Agent-Student` | Qwen4 teacher + verified agent trajectories | schema SFT → DPO or reward training only if environment/reward quality is proven | 0.5B–3B | same |
| `HCS-DiffusionLM-Pilot` | Compatible AR checkpoint; later Qwen4 teacher | block-wise AR→DLM continued training + OPD/JustOPD | start 0.5B–1.5B, then scale only on evidence | local small pilot or approved runner |
| `HCS-Image-LoRA` | compatible SD/Flux/Z-Image-like diffusion base | LoRA training from licensed, curated images | small task adapter | local only after backend probe; otherwise approved runner |
| `HCS-Image-FastStudent` | compatible image diffusion teacher | DMD/consistency/sDMD/DiffusionOPSD variant | small/medium denoiser | external training runner; local inference after export if compatible |
| `HCS-Vision-Agent-Adapter` | Qwen4 vision / smaller VLM teacher | image QA/caption/tool trajectory SFT or LoRA | small VLM | only when modality and memory gates pass |

An output is a separate model or adapter with lineage. Never overwrite the teacher or present a merged adapter as a new independent model without a valid model checkpoint.

### 28.3 Teacher data generation

- Use Qwen4 as a high-quality teacher for selected coding, planning, tool-use and explanation tasks.
- Generate task definitions, intermediate plans, candidate patches, tool calls and final answers into structured trajectory records.
- Keep the model's natural-language reasoning traces out of public datasets unless an explicit data policy permits it; store only the required task/action/result fields for training.
- Validate tool calls against JSON schema and actual tool state. Reject invalid or fabricated tool outputs.
- Where feasible, score outputs with deterministic tests, independent parsers, static analysis, compile/test oracles and a second model/critic. A teacher answer alone is not ground truth.
- Use rejection sampling to keep only verified demonstrations; preserve failure examples as separately labelled preference/repair pairs, never as positive targets by accident.
- Version the prompt template, teacher quant, temperature, sampling, date and evaluation filters.

### 28.4 Distillation levels

Implement and report separate levels; don't call all generated text “knowledge distillation”:

1. **Response/sequence distillation:** student learns teacher-written target completions. No teacher logits required.
2. **Token/logit distillation:** student minimises KL or cross entropy against teacher distributions. Requires teacher logits on aligned tokenization and positions.
3. **On-policy distillation:** student-generated trajectories are evaluated by the frozen teacher; helps reduce train/inference distribution shift.
4. **Representation alignment:** student hidden states are aligned to teacher hidden states when architectures/shapes permit.
5. **Preference distillation:** student learns from ranked candidates with verified preference data.
6. **RL / verifiable reward:** only for tasks with a reliable reward function and a bounded execution environment. Use GRPO/DPO only after baseline SFT and reward validation.

A sequence-only dataset must never be reported as logits/online distillation. A text teacher cannot provide hidden-state alignment if the student architecture does not map layer-wise or by an explicit projection.

### 28.5 Recommended student pipeline

```text
approved task corpus / user-approved project fixtures
             |
redact + deduplicate + group-level split + license audit
             |
Qwen4 teacher generates candidate trajectories
             |
parse tool calls / execute in disposable workspace / independent oracle
             |
verified demonstrations + preference pairs + rejected examples
             |
SFT (small student) -> held-out eval -> optional DPO/GRPO/OPD
             |
adapter/checkpoint -> optional TIES/DARE merge -> quantize/export
             |
agent-bench + security suite + regression comparison
             |
model registry: promote / retain as candidate / reject
```

### 28.6 Dataset and benchmark integrity

Reuse `scripts/hcs_export_chat_dataset.py` and its redaction/split integrity but extend the schema:

- task/session/project split groups; repository revision and fixture ID;
- no near-duplicate prompt/answer leakage across train/validation/test;
- licensing and source provenance for all external corpora;
- user consent for private chats/source code; data minimisation and secret scanning;
- exact teacher checkpoint/revision/quant/template and generation config;
- oracle outcome, confidence and validator logs;
- public/private dataset label and retention policy;
- held-out fixtures never used for prompt tuning, training, model selection or reward shaping.

Model output is not inherently correct because a high-capability model generated it. For coding data, a demonstration must compile/run and pass the independent fixture's tests. For images, generated teacher samples require a separate quality filter and duplicate/mode-collapse audit.

### 28.7 Training backend decision matrix

At each run, probe the real machine and framework:

- OS, CPU ISA, installed RAM/available RAM, GPU, Vulkan/OpenCL/ROCm/DirectML/CUDA capabilities;
- exact Python and PyTorch build, backend availability, kernel support for architecture and dtype;
- model weights, activations, gradients, optimizer, KV/prefill/context, mmproj/VAE and temporary buffer memory;
- disk free capacity and expected checkpoints/cache;
- supported optimizer/quantization/training implementation.

A framework's feature bullet does not prove it works on this Windows/Radeon configuration. Axolotl supports Qwen4 training configs but documents a very high memory configuration for Qwen4-35B-A3B vision+text QLoRA; its support matrix labels GGUF/K-quant as inference/export-only. Unsloth release notes mention GGUF LoRA training for selected models and Qwen4 support, but exact model/OS/backend compatibility must be smoke-tested. Use a per-framework capability probe and do not infer support by transitivity.

### 28.8 Home PC versus external training runner

Home PC is for inference, dataset curation, code, tests, small experiments and possibly small-student adapter training if the backend passes. It is not the default runner for 35B full/vision training or large diffusion distillation.

For external training, create a runner contract:

- user explicitly approves provider, GPU type, estimated cost, runtime and data transfer;
- create an ephemeral workspace with least privilege and no repository write token unless needed;
- upload only the exact dataset/model files approved; use encrypted transfer and short-lived credentials;
- pin container image by digest, source commit, CUDA/ROCm/PyTorch versions, trainer and model revisions;
- attach artifact hashes, logs, metrics, GPU inventory and cost report;
- download outputs into a quarantine path, verify hashes/manifests, scan archives and inspect model configs before registration;
- destroy remote workspace and revoke credentials after completion;
- no automatic paid compute, no background jobs, no data transfer without an explicit user interaction.

### 28.9 Checkpoints and deployment

- Keep full training checkpoints (optimizer/scheduler/RNG) separate from inference exports.
- Use atomic writes, temporary filenames, checksums and manifest validation.
- Export HF Safetensors/BF16/FP16 for source-of-truth training lineage, plus GGUF/ONNX/other runtime-specific deployment formats only where supported.
- Revalidate tokenizer, chat template, special token IDs and model architecture after conversion.
- Quantize the final checkpoint with a pinned converter and a calibration/imatrix corpus where supported.
- Store adapters separately if merging loses switchability; keep parent adapter IDs and merge coefficients.
- Promotion is a registry pointer update after gates, never a destructive overwrite.

## 29. Agentic Model-Engineering Orchestrator

### 29.1 Agent roles

Use one controller with bounded specialist task types. This does not require spawning competing autonomous agents:

| Role/task type | Responsibilities | Permissions |
|---|---|---|
| Researcher | Fetch primary papers/specs/model cards, compare methods, write source-linked findings | Read-only network; cannot mutate model files or merge code |
| Model Inspector | Inspect config, tensor shapes, hashes, quant types, memory estimate | Read-only model vault; bounded parsers |
| Weight Editor | Execute approved, manifest-backed tensor/adapter operations | Write only into branch output directory; no source overwrite |
| Dataset Curator | Redact, deduplicate, split, validate data provenance | Read only approved sources; writes private prepared datasets |
| Teacher Runner | Query local Qwen4 teacher and collect outputs/logits where supported | Inference endpoint; no arbitrary filesystem/shell access |
| DLM Trainer | Run the selected training job and checkpoint | Isolated training workspace; resource and time quota |
| Image Diffusion Runner | Generate/finetune image model; record sampler/seed/LoRA | Model-scoped files and output directory only |
| Evaluator | Execute independent tests, benchmarks, regression and quality metrics | Read candidate artifacts; cannot edit them |
| Release Auditor | Verify manifest, license, SBOM, checksums, CI, screenshots and claims | Read-only; release publication remains owner-approved |

The controller is sequential for repository/model mutations: one active mutation task at a time. Independent read-only research or safe test processes may run concurrently if resource limits permit.

### 29.2 Job state machine

Every agent task is a durable job:

`CREATED → PREFLIGHT → APPROVED → RUNNING → VALIDATING → SUCCEEDED | FAILED | CANCELLED | BLOCKED_EXTERNAL`

Required fields:

- `job_id`, `job_type`, `requested_by`, approval evidence, input artifact IDs;
- exact command argument array (never shell-concatenated strings), working-directory allowlist;
- deadline, token/step budget, RAM/GPU/disk quota, process cap and network policy;
- checkpoint path, event log, stdout/stderr digest and exit status;
- validation commands/results, output artifact IDs and hashes;
- final status plus failure category/repro steps.

A job may resume only from a validated checkpoint. `FAILED` cannot be auto-promoted to `SUCCEEDED` by retrying without a new attempt record.

### 29.3 Autonomy and approval boundaries

Autonomous without additional approval: read repo/docs, inspect public model metadata, run local deterministic tests, generate temporary candidate artifacts in allowed directories, create research reports and draft PR plans.

Requires explicit user approval: model download with displayed repository/file/size/license/hash; paid or remote compute; upload of source/chat/dataset; any model training that includes private content; merge/push to main; publish release/tag; deleting model files; modifying shared settings or external services.

Never allowed: unrestricted shell via MCP/REST; arbitrary path traversal; credential extraction; disabling OS security; forcing the machine into swap/OOM; modifying the original model in place; pushing unverified builds to main.

### 29.4 Agent repair loop

For each issue:

1. Reproduce with deterministic fixture.
2. Capture exact command, code SHA, runtime and environment.
3. Classify failure (code defect, flaky test, unsupported hardware, upstream defect, data issue, external access, ambiguous spec).
4. Make one minimal fix.
5. Run narrow unit/differential test.
6. Run subsystem integration test.
7. Run full required gate subset.
8. Capture visual proof if UI path changed.
9. Commit on feature branch only after all item gates pass.
10. After three materially different evidence-backed attempts, create a blocker with all logs; do not loop forever.

### 29.5 Coding-agent and model-factory acceptance

The coding agent must:

- discover repo, plan, make bounded patch, run independent tests and report diff;
- use actual Qwen4 model/revision/quant/template and current backend in logs;
- use `tools/agent_bench/harness.py` fixtures, not the legacy three-prompt smoke check;
- pass path-containment, command allowlist, process timeout, output cap and approval tests;
- expose a readable event trail and stop/cancel functionality;
- distinguish model-generated suggestion, applied patch, test-proven fix and merged change;
- never push/merge/release without the owner-approved release boundary.

## 30. V24 architecture and APIs

### 30.1 Component boundaries

| Component | Owned responsibility | Must not duplicate |
|---|---|---|
| `hcsuda-core` C++/C ABI | existing Vulkan/CPU compute runtime and tested kernels | no second hidden transformer runtime |
| llama.cpp pinned adapter | Qwen4 AR/MTP/Vision model execution | HCSUDA does not claim to implement upstream transformer engine internals |
| `HddRamStreamBuffer` V2 | HCSUDA-owned bounded file reads/cache/quant tile staging | no competition with llama.cpp's PLE/mmap loader |
| `hcs-model-vault` | model metadata, revisions, hashes, license, download, fit and artifact DAG | never executes untrusted code from a model repo |
| `hcs-model-factory` | edit/train/merge/distill/export DAG and manifests | no overwriting source artifacts |
| `hcs-dlm-runtime` | iterative masked/block denoising generation for converted DLMs | must not masquerade as standard llama.cpp AR decode |
| pinned image diffusion adapter | image/video denoiser inference and LoRA loading | no assumption GGUF pipelines work by filename alone |
| `hcs-agent-runtime` | bounded workspace tools, model routing, event trail, approvals | no arbitrary shell or remote execution by default |
| Studio/REST/MCP/CLI | real controls for lifecycle, diagnostics, evaluation and evidence | no dead buttons / unverified capability labels |

### 30.2 Suggested interfaces

Implement internal C++/Rust/Python APIs behind stable gates; do not extend the public stable C ABI until conformance passes.

```text
ModelArtifact:
  inspect(path, format) -> TensorInventory + ModelManifest
  verify(artifact_id) -> ProvenanceReport
  fit(artifact_id, HardwareProfile, RuntimeProfile) -> FitPlan
  branch(parent_id, operation_manifest) -> ChildArtifact

WeightFactory:
  apply_lora(base_id, adapter_id, merge_config?) -> ChildArtifact
  apply_model_edit(base_id, edit_method, edit_config) -> ChildArtifact
  merge_adapters(base_id, adapter_ids[], merge_method, weights[]) -> ChildArtifact
  quantize(base_id, quant_type, imatrix_id?) -> ChildArtifact
  compare(parent_id, child_id, eval_suite) -> RegressionReport

DLMFactory:
  convert_config(ar_checkpoint, attention_policy, corruption_policy) -> DLMPlan
  train_dlm(plan, dataset_manifest, teacher_id?) -> DLMCheckpoint
  evaluate_dlm(checkpoint_id, sampler_config, eval_suite) -> DLMReport
  export_dlm(checkpoint_id, runtime_target) -> DeploymentArtifact

DiffusionFactory:
  inspect_diffusion(model_id) -> DiffusionInventory
  generate(model_id, prompt_graph, sampler, seed) -> ImageArtifact
  train_lora(model_id, dataset_manifest, config) -> LoRAArtifact
  distill(teacher_id, student_id, method, trajectory_manifest) -> DiffusionStudent

AgentRuntime:
  submit(job_manifest) -> JobId
  approve(job_id, approval_scope) -> JobState
  cancel(job_id) -> JobState
  inspect(job_id) -> EventTrail + ArtifactIds + GateReport
```

These are target contracts, not existing methods. Use exact typed validation, bounded JSON, safe `argv` process execution and structured errors.

### 30.3 Hardware planning requirements

Every `FitPlan` must report separately:

- model file bytes and total downloaded bytes;
- high-precision source checkpoint bytes (if training/weight edits require them);
- quantized resident tensors, experts, shared experts and PLE resident estimate;
- vision projector/encoder, MTP module, KV cache, DLM denoising buffers, image VAE latents and diffusion activations;
- OS-available physical RAM and commit limit;
- Vulkan heap/budget/usage from driver and whether memory is UMA;
- pinned/locked memory, mapped virtual bytes, resident working set and file cache separately;
- HDD sequential bandwidth and random-read latency, warm/cold cache state;
- temporary checkpoints, datasets, output artifacts and free disk reserve;
- confidence interval or `UNKNOWN` where no reliable estimate exists.

Never add UMA VRAM to system RAM. Never count mmap bytes as resident RAM. Never call page cache “free VRAM.”

## 31. V24 hard gates (additive to V23 G0–G15)

All gates below are required before V24 features are advertised as supported. A `SKIP` is not a `PASS`; record its reason.

### G16 — Immutable model lineage and manifests

- source model, revision, files, tensors and licenses indexed;
- manifests schema-validated and hash-checked;
- child artifacts never overwrite their parents;
- failed/corrupt operation cannot publish a child as runnable.

### G17 — Weight editing correctness

- synthetic tensor fixtures with deterministic edits;
- architecture-specific tensor allowlist and shape validation;
- before/after tensor diff and numerical report;
- edit locality/generalisation suite;
- no NaN/Inf or accidental unedited tensor changes;
- Qwen4 actual edits remain experimental until high-precision source lineage and held-out suite pass.

### G18 — Adapter merge and quantised export

- linear/TIES/DARE/SLERP/SVD methods individually versioned and tested;
- mismatched base hash or target modules rejected;
- quantized merge/unmerge precision loss measured;
- quantization uses exact pinned converter and optional imatrix;
- parent and adapter files remain unchanged.

### G19 — AR-to-DLM training correctness

- reproduce published small-model conversion baseline;
- verify forward path and tokenizer parity before training;
- mask/noise schedule and block attention are deterministic;
- student denoising loss decreases on training split and generalises on held-out split;
- baseline AR parent remains available;
- no Qwen4 DLM claim until the exact Qwen4 hybrid architecture passes model-class and layer parity tests.

### G20 — DLM inference and performance

- iterative denoising sampler, stop conditions, infill and code-completion tests;
- exact sampler config and denoising step metrics;
- comparison to AR parent under matched prompts and quality criteria;
- memory budget and cancellation pass;
- no MTP/DLM combination claim without independent evidence.

### G21 — Image diffusion runtime and LoRA

- pinned model/runtime/license and true fit classification;
- text/image-to-image functionality verified against fixtures;
- image quality/diversity test set and OCR where textual rendering is expected;
- LoRA training only on verified backend; adapter can load/unload and is tied to exact base;
- Diffusers GGUF limitation and CUDA-only kernel restrictions honoured.

### G22 — Diffusion distillation

- fixed teacher/student model IDs and trajectory provenance;
- method-specific training and validation code;
- 1/2/4/8-step A/B output matrix, matched seeds and prompt set;
- quality and diversity gates; no mode collapse hidden behind speed improvement;
- actual inference wall-clock and memory gain on target hardware.

### G23 — Teacher/student model factory

- user-approved dataset intake and redaction;
- grouped train/validation/test splits with overlap report;
- teacher traces independently validated;
- student model before/after evaluation and confidence intervals;
- model manifest, checkpoint, deployment export and rollback path;
- no benchmark leakage or false SWE-bench claims.

### G24 — Agent orchestration and supply-chain safety

- job state machine, cancellation, timeout, output caps, sandbox/workspace containment;
- no arbitrary shell via REST/MCP;
- model downloads require visible confirmation;
- remote compute/data upload requires explicit scoped approval;
- model files and private datasets never enter Git/CI artifacts;
- CI/build/test/visual proof bound to exact commit SHA.

### G25 — Full V24 release and handoff

- all relevant V23 and V24 gates re-run on the final commit;
- exact test counts, skips and external blockers recorded;
- local CPU/Vulkan tests, cloud CI, Rust matrix, installer, screenshots, accessibility and performance baselines pass;
- PR reviewable and main merge only after required checks green;
- release candidate and SBOM/checksum artifacts verified;
- final stable tag requires owner sign-off and documented external gate resolution/exception.

## 32. V24 implementation order — authoritative, do not parallelise mutations

The work queue is deliberately dependency-ordered. A later model-training stage cannot proceed while the earlier lineage, teacher runtime or dataset contract is invalid.

### V24-000 — Refresh repository state and preserve the V23 plan

- Re-fetch current `main` SHA, branch protection, CI run, release, all open PR/issues and model/research docs.
- Inspect `git status`, working tree, submodules, build presets and all current tests.
- Preserve V23 plan in history/archive; root `AGENTS.md` is replaced only via feature branch and review.
- Reconcile current local RAM, UMA reservation, D: drive type and free capacity; repository docs and historical memory differ.
- Acceptance: baseline snapshot and evidence report.

### V24-001 — Three-round research freeze and ADRs

- Round 1: weight editing, parameter surgery, adapter merging, quant/export and model preservation.
- Round 2: AR-to-DLM conversion, discrete diffusion sampling, image/multimodal diffusion architectures.
- Round 3: teacher/student distillation, image diffusion distillation, training frameworks, local/cloud execution and agent trajectories.
- Create `docs/v24/RESEARCH_ROUND_1_WEIGHT_ENGINEERING.md`, `..._2_DIFFUSION_MODELS.md`, `..._3_TRAINING_FACTORY.md`.
- Create ADRs for immutable model DAG, AR/DLM separation, image diffusion separation, and cloud compute/data privacy.
- Acceptance: every selected method has paper/docs URL, publication date, retrieved date, license where relevant, architecture constraints and a HCSUDA decision.

### V24-002 — Verify and download the requested Qwen4 source bundle

- Use `satellitedown/Qwen4-35B-A3B-Abliterated-GGUF` as primary, subject to revision/file re-verification.
- Download selected main quant (Q4_K_M default; IQ4_XS fit fallback) plus exact `mmproj-Qwen4-35B-A3B-BF16.gguf` projector.
- Read model card to verify built-in MTP; inspect GGUF tensor/metadata. Do not download or attach BoldingBuilds' external MTP sidecar to this checkpoint.
- Record PLE lazy requirements, `qwen4exp` architecture, model config/tokenizer/chat template and exact revision/digests.
- Disk preflight includes main GGUF + projector + `.part` + at least one safe working copy/cache plus reserve. Never start a download if remaining capacity would endanger OS/build.
- Acceptance: complete local bundle with hashes, license, manifest and correct component association.

### V24-003 — Prove llama.cpp AR inference, lazy PLE, vision and MTP in isolation

- Build pinned llama.cpp with `qwen4exp`/Qwen4 support, CPU and Vulkan lanes.
- Validate main text inference and file mapping/lazy PLE first.
- Validate mmproj/image inference separately, first CPU then eligible Vulkan placement.
- Validate MTP text path independently with depth/enable controls exposed by pinned build.
- Only then run combined image+MTP tests; default remains separated until a known-good build passes.
- Acceptance: stable text baseline, verified lazy PLE, verified vision path, verified MTP path, combined compatibility result and safe fallback.

### V24-004 — HDD-backed Model Vault and memory/cache observability

- Reuse current HF catalog/downloader, improve model bundle manifest and disk preflight.
- Add Windows memory-mapped view/region abstraction or keep llama.cpp mmap as execution owner; do not create dual file mappings unnecessarily.
- Extend bounded async read ring and explicit prefetch/evaluate/evict controls for HCSUDA-owned tensor operations.
- Add metrics for HDD queue, bytes, cache hits/misses, page faults, file-cache pressure, resident working set, UMA and mmap state.
- Verify cold HDD vs warm page-cache runs and removable/external-drive disconnects.
- Acceptance: exact telemetry, cancellation and memory budget with no unbounded allocations.

### V24-005 — Model manifest DAG and read-only tensor inspector

- Inventory every tensor in source GGUF and, only if available, high-precision source checkpoint.
- Build `ModelManifest`, tensor allowlist, architecture config hash and parent/child IDs.
- Add deterministic test artifacts for tensor surgery and quantisation.
- Acceptance: reproducible manifest and inspector without allocating full model tensors.

### V24-006 — Weight editing engine (synthetic → small real → Qwen4)

- Implement deterministic matrix/tensor fixture edits and safe file writes.
- Add LoRA delta extraction/application, model-edit operation registry and change audit.
- Reproduce a selected published edit (e.g. AlphaEdit-style null-space projection or ROME/MEMIT/EMMET) on a small architecture supported by reference code.
- Use WISE-style side memory/router or adapters as non-destructive continual-edit path.
- Qwen4 application is blocked until correct architecture/weight representation, training source and held-out locality evidence exist.
- Acceptance: all synthetic and supported small-model gates pass; model lineage is intact.

### V24-007 — Adapter merge and quantisation factory

- Implement linear merge, TIES, DARE-TIES and selected low-rank/SVD merge behind strategies.
- Add SLERP only for proven compatible aligned weights.
- Integrate pinned GGUF converter and imatrix workflow; keep GGUF quantized outputs deploy-only unless an exact trainer path is qualified.
- Acceptance: merge/quant report includes source IDs, changed tensors, quality/precision deltas and exact digest.

### V24-008 — Teacher trace capture and data quality system

- Connect Qwen4 local API to a structured generation service.
- Add schemas for task, context, teacher output, tool call, tool result, oracle status and critic score.
- Reuse opt-in redaction/exporter, improve task-level split, dedup and licensing metadata.
- Run safe coding fixtures to produce verified teacher trajectories.
- Acceptance: dataset split/leakage/provenance report; no private data exported without consent.

### V24-009 — Small AR-to-DLM reproduction (published reference method)

- Fetch/pin official Efficient-DLM or DiffuLLaMA reference code and license.
- Reproduce the published method on a small model architecture that fits the runner.
- Log exact masking/attention/objective/sampler and training tokens.
- Compare AR parent with DLM child on held-out tasks, infill and code completion.
- Acceptance: reproduction report, not a claimed Qwen4 DLM.

### V24-010 — OPD/JustOPD/representation-alignment ablations

- Implement on-policy teacher supervision on student-generated trajectories.
- Compare offline sequence distillation, online token/logit distillation and OPD.
- Add optional hidden-state representation alignment only when architecture maps layer-by-layer.
- Acceptance: sample/token/compute savings and quality delta measured; method winner selected from data.

### V24-011 — Qwen4-specific AR-to-DLM architecture feasibility

- Inspect Qwen4 model source and implementation for hybrid attention/linear-attention, MoE router, PLE, MTP, positions and caching.
- Create model-class forward-parity tests; identify attention masks that can be changed without breaking state semantics.
- Check whether a high-precision abliterated source checkpoint and exact seven-matrix edit provenance are available.
- Acceptance: `SUPPORTED`, `PARTIAL` or `BLOCKED` written with exact reasons. No full-size training is started before this gate.

### V24-012 — Optional external Qwen4-35B DLM conversion

- Requires user approval of provider, GPU count/types, cost, data and runtime.
- Use an architecture-compatible source checkpoint; do not use dequantised GGUF as if it were the original BF16 model.
- Train block-wise DLM conversion; compare position-dependent masking, OPD/JustOPD and representation alignment.
- Export checkpoint, config, tokenizer and sampler to a separate DLM artifact ID.
- Acceptance: external training report and local inference prototype. If not approved/available, mark `EXTERNAL_TRAINING_REQUIRED` and continue other phases.

### V24-013 — Image diffusion baseline unification

- Re-audit existing SD-Turbo path and local Z-Image/ERNIE model inventory.
- Establish a single tested local image generation adapter with honest runtime/model/device telemetry.
- Use Qwen4 for prompt planning, image understanding, critique and revision logic.
- Acceptance: complete image generation loop with known prompts, output hashes, screenshot/QA and no false GGUF/Diffusers claim.

### V24-014 — Image LoRA pilot

- Select a small license-compatible model whose trainer supports the exact device/backend.
- Prepare opt-in image dataset, caption and subject split, duplicate detector and evaluation prompts.
- Train a LoRA; verify save/load/unload and compare base vs LoRA at matched seeds.
- If Radeon/CPU training is not supported or not stable, document `EXTERNAL_TRAINING_REQUIRED`; no forced CUDA/ROCm workaround.
- Acceptance: repeatable pilot with base-vs-LoRA quality report or precise blocker.

### V24-015 — Image diffusion distillation pilot

- Reproduce a small method first: consistency/progressive distillation or a DMD-family baseline.
- Add sDMD/Sinkhorn and DiffusionOPSD only if prerequisites and reference implementation are available.
- Compare 1/2/4/8-step quality/diversity and speed with matched seeds.
- Acceptance: a valid student improvement or a documented negative result; no unverified one-step claim.

### V24-016 — Student model factory and agentic coder students

- Use verified Qwen4 teacher traces to create a small coder/tool-use student.
- Run SFT first, then optional DPO/GRPO only with validated preference/reward environment.
- Use small-model LoRA/QLoRA and actual trainer support; don't assume Qwen4 35B trainer config works on Radeon 680M.
- Evaluate tool F1, JSON validity, patch rate, test pass rate, regression, latency and memory.
- Acceptance: base/student held-out table and deployable model child with complete provenance.

### V24-017 — Unified Model Factory / Studio / REST / MCP

- Add artifact DAG view, job state machine, approval scope, logs, status, progress and cancellation.
- Add pages for Weight Lab, DLM Lab, Image Diffusion Lab, Distill Lab and Agent Training.
- Every operation shows source/model/revision/quant, hardware fit, estimate, exact command/tool, output artifact and status.
- Acceptance: end-to-end routes/E2E/accessibility/screenshots; no inert UI.

### V24-018 — Performance, reliability and security sweep

- Re-run all local CPU/Vulkan tests and Rust parity, HDD cold/warm/stress, model startup, MTP, vision and image pipeline tests.
- Run cancellation, corrupt download/checkpoint, out-of-space, drive removal, bad GGUF, invalid manifest, worker crash and recovery cases.
- Run agent sandbox/path tests, secret scans, dependency license/SBOM, network opt-in tests and dataset privacy tests.
- Capture measured performance and memory on the actual device; 100 tok/s remains a stretch research target.
- Acceptance: all mandatory internal V23/V24 gates green or listed as externally blocked.

### V24-019 — Visual proof, cloud CI, PR, main merge and RC

- Generate real Studio screenshots at desktop, mobile and 200% zoom. Screenshots are captured from current code, never drawn or reused as proof of new features.
- Validate accessibility and all current UI routes.
- Run GitHub Actions for Windows Vulkan, Windows CPU-only, Linux CPU, Rust, installer, static analysis, model manifest and docs consistency. Use self-hosted Radeon GPU lane for physical Vulkan evidence where possible.
- Commit to feature branch; inspect complete diff and file list; secret scan and `git diff --check`.
- Push/open PR only after local hard gates pass; review cloud CI for exact head SHA; rebase without force push; merge only after review/required checks.
- Build RC artifacts and verify hashes/SBOM/install/uninstall/upgrade. Model weights and datasets are not included.
- Owner decides stable after A1–A3 and all V24-specific release blockers are resolved or documented exceptions are approved.
- Acceptance: RC and complete evidence index bound to exact merge SHA.

## 33. Performance targets and honest speed policy

### 33.1 Qwen4 inference

- Primary target: stable first-token, decode, vision and MTP performance with correct placement and memory headroom.
- Tune model quant, context, KV type, batch/ubatch, CPU threads, Vulkan offload layers and page-cache policy one variable at a time.
- Measure cold load time, first-token latency, warm decode tokens/s, prompt processing tokens/s, per-image latency, PLE page I/O, cache hits, CPU/GPU utilisation and peak working set.
- Never use average of incomparable workloads; preserve raw samples and test command.

### 33.2 100 tokens/second stretch target

100 tok/s is an aspiration, not a promised target for Ryzen 7 7735HS + Radeon 680M + HDD. The selected model has only a subset of active MoE parameters per token, but PLE, memory bandwidth, CPU/GPU dispatch, quant kernels, KV and random HDD access still affect throughput. HCSUDA may discover improvements via fused kernels, MTP and hot page-cache behaviour; it cannot assume these add multiplicative gains. A 100 tok/s claim requires sustained verified output on the exact model/quant/context/backend with raw logs, thermal-stability and quality parity. If not achieved, publish the measured attainable range instead.

### 33.3 DLM and image diffusion performance

- DLM: report denoising forward calls, tokens updated/committed per step, wall time and quality. Tokens/s must account for the entire iterative sampler.
- Image diffusion: report NFE/steps, resolution, VAE decode, LoRA count, cold/warm model residency, output quality and total wall time.
- Distillation: speedup is meaningful only at matched quality/diversity and resolution/seed distribution.

## 34. Final definition of done for V24

V24 is complete only when HCSUDA can:

1. Acquire and verify the exact Abliterated Qwen4 GGUF bundle with matching Vision projector and built-in MTP provenance.
2. Run Qwen4 AR inference with lazy PLE on HDD while exposing truthful memory/cache metrics and safe CPU/Vulkan placement.
3. Execute text MTP and Vision as separate independently verified paths, with combined use enabled only after compatibility proof.
4. Create immutable model artifact branches, inspect tensors and verify provenance.
5. Perform at least one reproducible weight-edit/adapter operation on a supported test model and pass regression gates.
6. Merge adapters and export quantized models without damaging parents or losing provenance.
7. Reproduce a published small-model AR-to-DLM conversion and execute the resulting DLM sampler.
8. Complete a documented Qwen4-specific DLM architecture verdict and, if external compute is approved, a fully evidenced large conversion; otherwise clearly expose the external hardware blocker.
9. Operate a separate image diffusion pipeline through the Qwen4 agent with prompts, vision critique and bounded revision.
10. Complete an image LoRA or a precisely documented training blocker, and a diffusion-distillation pilot or a valid negative result.
11. Create at least one smaller coding/tool-use student from opt-in, independently validated teacher trajectories and pass held-out agent benchmarks.
12. Manage all experiments through the Model Factory and Agent job state machine with logs, cancellation, approval and manifests.
13. Pass the original V23 runtime/Rust/installer gates and all applicable V24 gates, with cloud CI, visual screenshots and a reviewed PR/main merge.
14. Publish a release candidate with checksums, SBOM, clear model compatibility matrix and no model weights or private datasets bundled.

A paper reproduction, a synthetic fixture, a generated teacher dataset, a local smoke run or a successful hosted CI build alone is never sufficient to claim the full system is production-ready.

---

# APPENDIX B — THREE RESEARCH ROUNDS (2026-12-09)

## Round 1 — Weight editing, model surgery, adapter composition and quantized export

### Findings

1. **PEFT merge semantics:** `merge_and_unload()` fuses adapter weights into a base model and removes PEFT-specific controls; `merge_adapter()` keeps the adapter state available for unmerge. PEFT documents that on quantized models merge/unmerge is not exact because the base is re-quantized, so repeated cycles accumulate error. Active-adapter selection requires care because partially merged combinations can silently drop adapters.
2. **TIES/DARE:** Hugging Face PEFT's model-merging guide describes TIES (trim redundant parameters, elect signs, merge aligned values) and DARE (drop and rescale updates before merge). SVD-based merges can be computationally expensive; randomized low-rank SVD is available as a speed/accuracy tradeoff.
3. **Direct knowledge editing:** ROME/MEMIT/EMMET provide rank-one or batched parameter-editing frameworks; AlphaEdit uses a null-space projection to protect preserved knowledge; WISE proposes dual memory with a routed side memory to support ongoing edits without repeatedly overwriting the main model.
4. **GGUF quantization:** llama.cpp's official quantizer describes conversion to GGUF first, followed by quantization. It notes imatrix-guided quantization can reduce quality loss and that multimodal models require conversion/quantization of their encoders/projectors as well.
5. **V24 conclusion:** preserve original weights; use BF16/FP16/Safetensors for supported direct surgery and training; keep GGUF as runtime/export format unless an exact tool-specific GGUF training workflow is proven; apply quantization at the end; validate with held-out behavioural and numerical tests.

### Primary sources

- PEFT merge / adapter docs: https://huggingface.co/docs/peft/main/developer_guides/checkpoint and https://github.com/huggingface/peft/blob/main/docs/source/package_reference/lora.md (retrieved 2026-12-09).
- PEFT model merging (TIES/DARE/SVD): https://huggingface.co/docs/peft/main/en/developer_guides/model_merging (retrieved 2026-12-09).
- AlphaEdit, ICLR 2025: https://proceedings.iclr.cc/paper_files/paper/2025/hash/29c8c615b3187ee995029284702d3f43-Abstract-Conference.html (retrieved 2026-12-09).
- WISE, NeurIPS 2024: https://proceedings.neurips.cc/paper_files/paper/2024/hash/60960ad78868fce5c165295fbd895060-Abstract-Conference.html (retrieved 2026-12-09).
- ROME/MEMIT: https://memit.baulab.info/ and EMMET: https://aclanthology.org/2024.findings-emnlp.903/ (retrieved 2026-12-09).
- llama.cpp quantizer: https://github.com/ggml-org/llama.cpp/blob/master/tools/quantize/README.md (retrieved 2026-12-09).

## Round 2 — AR-to-Diffusion language models and multimodal/image diffusion

### Findings

1. **AR→DLM is now a demonstrated conversion research track.** DiffuLLaMA/DiffuGPT (ICLR 2025) convert pretrained AR checkpoints with continued diffusion training rather than requiring training from scratch.
2. **Efficient-DLM (ICML/PMLR 2026)** studies block-wise attention and position-dependent token masking; the paper reports accuracy-throughput improvements on its tested models. This is the first V24 baseline recipe to reproduce, not a blanket performance promise.
3. **OPDLM (2026)** uses student-generated diffusion trajectories and frozen AR teacher logits to reduce mismatch between training and inference. **JustOPD (2026)** also tackles AR teacher ↔ DLM student distribution-order mismatch. **REPR-ALIGN (2026 preprint)** adds hidden-state representation alignment as an optional objective.
4. **DLM and image diffusion remain separate.** Qwen-Image is described as a composition of Qwen2.5-VL, VAE and a multimodal diffusion transformer. A text-only Qwen4 checkpoint cannot become that model by weight editing alone.
5. **Diffusers GGUF status:** current official docs load GGUF through `from_single_file` on model classes, but state that pipeline-level GGUF loading is not supported. Dynamic dequantisation is performed during forward passes; the optimised GGUF kernels discussed are CUDA-oriented and require explicit remote-kernel trust. Do not assume a Radeon 680M pipeline will use them.
6. **Image diffusion acceleration:** recent work includes DMD-style distillation, sDMD with Sinkhorn correction for better mode coverage, 1.x-Distill, and DiffusionOPSD on-policy self-distillation. Each method needs matched teacher/student and quality/diversity evidence.

### Primary sources

- DiffuLLaMA / DiffuGPT, ICLR 2025: https://proceedings.iclr.cc/paper_files/paper/2025/hash/0fa81c3f0d57f95b8776de3a248ef0ed-Abstract-Conference.html (retrieved 2026-12-09).
- Efficient-DLM, PMLR 306 (ICML 2026): https://proceedings.mlr.press/v306/fu26q.html (retrieved 2026-12-09).
- OPDLM, arXiv:2606.06712: https://arxiv.org/abs/2606.06712 (retrieved 2026-12-09).
- JustOPD, arXiv:2610.17397: https://arxiv.org/abs/2610.17397 (retrieved 2026-12-09).
- REPR-ALIGN preprint: https://tonggroup.org/publications/peng2026dontretrainalign/ (retrieved 2026-12-09).
- Qwen-Image technical report: https://qianwen-res.oss-cn-beijing.aliyuncs.com/Qwen-Image/Qwen_Image.pdf (retrieved 2026-12-09).
- Qwen-Image architecture card: https://build.nvidia.com/qwen/qwen-image/modelcard (retrieved 2026-12-09).
- Diffusers GGUF docs: https://huggingface.co/docs/diffusers/main/quantization/gguf (retrieved 2026-12-09).
- sDMD: https://arxiv.org/abs/2610.39889; Consistent Distribution Matching: https://arxiv.org/abs/2610.09221; 1.x-Distill: https://arxiv.org/abs/2604.04018; DiffusionOPSD: https://arxiv.org/abs/2608.24646 (all retrieved 2026-12-09).

## Round 3 — Teacher/student training, Qwen4 training feasibility and agentic model factory

### Findings

1. **Training feasibility is not inference feasibility.** Axolotl publishes Qwen4-35B-A3B QLoRA recipes and a Vision+Text configuration that calls for a 96-GB GPU / roughly 34 GiB with offload in its example. Its support matrix treats GGUF/K-quants as deployment/export-only. This is far beyond the reference Radeon 680M memory/training environment.
2. **Framework-specific GGUF training exists, but is not universal.** Unsloth release notes describe GGUF LoRA training for selected models and Qwen4 support, but HCSUDA must test exact Windows/Radeon backend, model architecture, projector and quant before enabling it. This does not override Axolotl's separate support matrix.
3. **LoRA/QLoRA vs full tuning:** Axolotl's current guidance estimates substantially higher memory for 30–34B QLoRA than for small models; full BF16+AdamW requires much more memory. It recommends adapter-only fine-tuning when model capacity is constrained. A 35B full fine-tune on the 680M is not a realistic local goal.
4. **Student creation should be staged:** build verified teacher traces, then sequence SFT; add token/logit distillation only when teacher logits and token alignment are available; add on-policy distillation when the student-generated trajectory is the training distribution; add preference/RL only when rewards and execution environments are independently verified.
5. **Image diffusion LoRA and distillation use their own pipelines.** Diffusers provides training scripts and LoRA support for selected models; DMD-family and on-policy self-distillation are distinct research tracks and are not LLM SFT.
6. **V24 conclusion:** local PC runs inference, curation, small pilots and tests; large Qwen4/DLM/image model training uses explicitly approved external compute. Any private source/chat/dataset upload requires explicit approval and a documented deletion/credential-revocation path.

### Primary sources

- Axolotl Qwen4 training docs: https://docs.axolotl.ai/docs/models/qwen4.html (retrieved 2026-12-09).
- Axolotl method selection and memory guide: https://docs.axolotl.ai/docs/choosing_method.html (retrieved 2026-12-09).
- Axolotl support matrix: https://docs.axolotl.ai/docs/support-matrix.html (retrieved 2026-12-09).
- Axolotl LoRA optimisations: https://docs.axolotl.ai/docs/lora_optims.html (retrieved 2026-12-09).
- Unsloth releases: https://github.com/unslothai/unsloth/releases (retrieved 2026-12-09).
- Diffusers training overview: https://huggingface.co/docs/diffusers/main/training/overview and LoRA docs: https://huggingface.co/docs/diffusers/main/training/lora (retrieved 2026-12-09).
- TRL/PEFT docs (current training and merge APIs): https://huggingface.co/docs/peft/main/en/developer_guides/model_merging (retrieved 2026-12-09).

## Exact Qwen4 source/model references and implementation-sensitive caveats

- Selected Abliterated v3 model card: https://huggingface.co/satellitedown/Qwen4-35B-A3B-Abliterated-GGUF (retrieved 2026-12-09). The card lists Q4_K_M (33.6 GiB), IQ4_XS (28.9 GiB), BF16 vision projector (861 MiB), an integrated MTP layer and lazy-offloadable PLE n-gram table using llama.cpp `--lazy-mode auto`. It reports a `qwen4exp` architecture and Apache-2.0 license. Re-verify live files, exact revision and checksums before downloading.
- Official ggml-org base GGUF card: https://huggingface.co/ggml-org/Qwen4-35B-A3B-GGUF (retrieved 2026-12-09). Its card describes a 35B MoE with approximately 3B active, 256 routed plus one shared expert per layer, one MTP layer, a 20B PLE n-gram table, lazy loading, a vision projector and separate MTP sidecars. Do not mix its sidecars with the selected Abliterated v3 model unless exact compatibility is established.
- Selected model v3 edit provenance and held-out metrics are upstream model-card claims, not independently reproduced HCSUDA results. HCSUDA must cite them as upstream-reported, not measured by this project.
- Qwen4 Axolotl training guide: https://docs.axolotl.ai/docs/models/qwen4.html (retrieved 2026-12-09). The documented Vision+Text QLoRA example uses 1×96GB hardware and ~34 GiB with offload; vLLM/PLE host-memory notes also indicate a substantial host memory requirement. Use these as warning signals, not local PC benchmark evidence.
- llama.cpp support/release path: pin the exact upstream revision with Qwen4 `qwen4exp` runtime, multimodal projector and MTP support; current model-card minimum/release tags are not a substitute for rechecking commit-level compatibility.

---

*Made with love by HCSMedia & timfromhcs.*
