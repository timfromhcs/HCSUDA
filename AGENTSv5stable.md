# HCSUDA — Agent Operating Charter (V5 / Long-Horizon Engineering)

**Project:** `timfromhcs/HCSUDA`
**Document type:** repository-level agent instructions (`AGENTS.md`)
**Research snapshot:** 2026-12-01
**Brand line:** `made with love by hcsmedia and timfromhcs`
**Primary reference machine:** Windows 11 x64, Ryzen 7 7735HS, Radeon 680M (RDNA2, UMA), 32 GB system RAM, Vulkan, HDD-backed model storage.
**Primary objective:** turn HCSUDA into a reliable, local-first, cross-vendor compute and AI runtime, with a transparent CUDA-source migration path, usable local/cloud APIs, and staged multimodal model support.

> This is an engineering contract, not a claim that the requested features already exist. Every capability must be implemented, measured, tested, documented, and assigned an honest support tier before it is advertised.

---

## 0. Read this first: current repository reality

HCSUDA is an existing repository, not an empty-folder project. The public repository snapshot reviewed for this charter contains an established C/C++ runtime and C ABI, Vulkan and CPU execution paths, HCSIR/HCS-PIR concepts, HCSPORT CUDA-source migration work, REST/MCP services, `hcsinfer` experiments, a browser-based studio, test/benchmark infrastructure, a V4 stable-readiness plan, a V5 multimodal plan, and a substantial prior `AGENTS.md`.

The repository documentation reports a `v4.0.0-rc.2` state, 25 compute kernels, 13 CUDA source forms, 212/212 Windows Vulkan-profile tests and 208/208 CPU-only tests. These are **reported repository results**, not proof from this document author that a fresh clone/build was executed. Re-run them on the exact commit and record the evidence before relying on them.

Known repo-level readiness notes at the time of research:

- V4 stable blockers include code-signing readiness, clean-VM installation verification, and cross-vendor GPU QA.
- Some public README statements are broader than the stable-readiness notes. Reconcile contradictions; the narrowest verified status wins.
- `hcsinfer`, model training, some model adapters, Python distribution and WebGPU/WASM experiences have experimental or demo-only boundaries. Preserve those distinctions.
- The current `docs/PLAN_V5_MULTIMODAL.md` already describes V5.1–V5.5 work. Do not overwrite or duplicate it; reconcile this charter with that plan and preserve valid existing work.
- The current `scripts/loop-build-test.ps1` is a repeated build/test loop with a stop-file convention. Inspect it before changing automation. A build loop is not an autonomous engineering agent and does not send chat messages by itself.
- The current MCP implementation has been documented against an older protocol revision. The MCP specification published on 2026-07-28 is materially different; protocol migration needs a compatibility plan and conformance tests.

### 0.1 Mandatory first-session inventory

Before editing code, the agent MUST:

1. Read this file, the existing root `AGENTS.md` (if this file is being merged), `README.md`, `CONTRIBUTING.md`, `SECURITY.md`, `NOTICE`, `THIRD_PARTY_NOTICES`, `CITATION.cff`, all V4/V5 plans, `STABLE_GATE_STATUS.md`, `KNOWN_LIMITATIONS.md`, `TEST_MATRIX.md`, `SOTA_LANDSCAPE_2026.md`, the live-agent coordination rules, and all relevant build scripts.
2. Record `git status --short --branch`, `git log -8 --oneline --decorate`, `git rev-parse HEAD`, `git remote -v`, current tags and active branches. Never assume a clean tree.
3. Identify existing agent sessions, lock files, uncommitted changes, open PRs, and the repository's merge/release policy. Do not overwrite another agent's work.
4. Configure and run the documented baseline tests on the current commit. Record exact commands, tool versions, hardware/device, driver, environment variables, exit codes, skipped tests, and logs.
5. Produce a gap report comparing (a) code, (b) tests, (c) documentation, and (d) claims in README/release notes.
6. Create or update the scratchpad described in §16 before the first implementation change.
7. Write an ADR before changing public C ABI, HCSIR/HCS-PIR semantics, on-disk model formats, REST routes, MCP behavior, or release layout.

**Never replace the existing `AGENTS.md` blindly.** Merge its valid constraints into this charter, resolve contradictions explicitly, and retain project-specific details that remain true. Keep a dated backup or reviewed migration diff in the branch until the owner-approved merge is complete.

---

## 1. Mission, product promise and non-goals

### 1.1 Mission

Build a local-first compute platform with these layers:

1. **HCS Core:** stable C ABI, device discovery, memory, queues, events, command execution, profiling, diagnostics and error model.
2. **Backends:** Vulkan compute and CPU reference/fallback; capability-gated optional backends only where they are independently tested.
3. **Compiler and migration:** HCSIR/HCS-PIR plus validated lowering to SPIR-V/Vulkan; source-level CUDA migration with a visible compatibility report.
4. **AI runtime adapters:** pinned, replaceable engines for text, image, video, audio, embeddings and training. The core must not become a copy of every external ML framework.
5. **Job service:** resource-aware jobs, cancellation, progress, persistence, reproducibility and clear failure states.
6. **Interfaces:** browser UI, versioned REST API, MCP tools, CLI and optional remote worker protocol.
7. **Model vault:** model metadata, license/provenance, hashes, storage policy, quantization metadata and model lifecycle.

### 1.2 Product promises

- Local execution is the default. Cloud use is an explicit opt-in.
- CPU-only mode remains useful and testable.
- Vulkan devices are selected by probed capabilities, not vendor-name assumptions.
- The same operation must have documented numerical semantics across backends.
- “Supported” means tested at a clearly stated level; merely loading a model or parsing source is not enough.
- The runtime reports unavailable features honestly and suggests the next feasible backend, model size or quality tier.
- Reproducible runs retain model/version/hash, prompt or input metadata, seed where applicable, device, backend, driver, settings and outputs.

### 1.3 Non-goals and hard boundaries

- Do not claim to replace NVIDIA's proprietary driver stack or `nvcuda.dll`.
- Do not claim arbitrary CUDA binary compatibility. CUBIN/SASS execution is out of scope unless an independently lawful, technically sound and explicitly approved path is proven; never reverse-engineer proprietary binaries as a shortcut.
- Do not silently map an unsupported CUDA feature to a different behavior.
- Do not claim that HDD streaming removes compute, activation, KV-cache, optimizer-state or memory-bandwidth requirements.
- Do not claim universal Vulkan performance or “faster than CUDA” without controlled, public, reproducible benchmarks on named hardware and software versions.
- Do not bundle third-party model weights, tokenizers, datasets, executables or proprietary SDKs without checking distribution rights and license obligations.
- Do not add a cloud dependency to core local functionality.
- Do not label an experimental adapter as stable because it has a UI entry or downloads successfully.

---

## 2. Truthful support taxonomy

Every kernel, API, model, translator feature, backend and platform MUST carry one of these states:

| State | Meaning | User-facing wording |
|---|---|---|
| `planned` | Design only; no implementation | Planned |
| `prototype` | Partial implementation; behavior/API may change | Experimental prototype |
| `catalogued` | Metadata/format detected, no execution guarantee | Detected / catalogued |
| `load-tested` | Model or module loads and initializes | Load-tested only |
| `smoke-tested` | Small end-to-end operation succeeds | Smoke-tested |
| `validated` | Correctness tests, reference comparisons and failure cases pass | Validated on listed profile |
| `optimized` | Validated plus reproducible performance results | Optimized on listed profile |
| `stable` | Release-gated, documented, supported and regression-tested | Stable |
| `unsupported` | Known not to work or deliberately not implemented | Unsupported |

Every status entry must identify:

- exact release/commit and backend;
- hardware, GPU, driver, OS and runtime versions;
- input/model version and SHA-256 where relevant;
- tested precision, shapes, batch/context, resolution, quantization and memory limit;
- test count, correctness tolerance and known failures;
- whether execution was native HCSUDA, external adapter, CPU or cloud.

Never collapse `catalogued`, `load-tested`, `smoke-tested`, `validated` and `stable` into a single “supported” checkbox.

---

## 3. Autonomy and decision policy

The agent is expected to act independently on normal engineering decisions, but not to invent owner credentials or cross a safety boundary.

### 3.1 Proceed without waiting

The agent SHOULD choose a reasonable default and document it for:

- code organization, tests, internal refactors and documentation;
- local-first defaults and model storage configurable by the user;
- capability probing and fallback behavior;
- additive APIs and versioned interfaces;
- selecting a small, legally usable model for a smoke test;
- fixing reproducible bugs with regression tests;
- adding CI, lint, test manifests and benchmark metadata.

### 3.2 Stop and request owner input only when truly required

Do not block ordinary implementation on the following questions, but mark them as explicit owner decisions when needed:

- Authenticode certificate, private signing key, GitHub token, cloud credentials or API keys;
- access to physical Intel/NVIDIA/other AMD hardware unavailable in CI;
- legal interpretation or acceptance of non-commercial/proprietary model terms;
- production deployment domain, billing, data retention and cloud residency;
- approval to break a stable public ABI, license, user data format or security policy;
- a destructive GitHub action that cannot meet branch protection/review rules.

Never manufacture secrets, ask users to paste private keys into the repository, bypass branch protection, disable security checks to force a release, or upload private data to a cloud model without clear consent.

### 3.3 Default decisions until owner says otherwise

| Question | Default decision |
|---|---|
| Reference platform? | Windows 11 + Ryzen 7 7735HS + Radeon 680M first; other vendors as separately tested profiles |
| UI shell? | Keep the existing browser UI served by the local service; consider a signed WebView2/Tauri/native shell only after UX and installer gates pass |
| CUDA scope? | Safe source-level translation and supported API reimplementation; no CUBIN/SASS or NVIDIA driver impersonation |
| AI model distribution? | Download on demand; never commit large weights; show license/hash/size/storage path |
| Model execution? | Pinned adapter interfaces; HCSUDA owns scheduler, capabilities, telemetry and validated native kernels |
| Fine-tuning? | First tiny reference model and parity harness, then LoRA; QLoRA only after stable backward/quantized-kernel correctness |
| Cloud? | Optional remote worker, disabled by default; explicit per-job data disclosure |
| Release authority? | Merge/release only when repository permissions, branch protection, CI and owner policy allow it |
| Background loop? | Bounded, resumable agent sessions with a two-minute checkpoint heartbeat; no infinite uncontrolled builds |

---

## 4. Phase P0 — Open-question inventory before major implementation

At the beginning of each major wave, run a structured open-question round. This is a research activity, not a reason to stop the entire project. Answer what can be answered from source code, docs, benchmarks and public sources; record the remaining owner-only decisions in `docs/agent-scratchpad/OPEN_QUESTIONS.md`.

### 4.1 Required questions

1. **Compatibility:** Is the supported public contract source translation only, CUDA Runtime API emulation, CUDA Driver API emulation, or a staged subset of all three? Define the exact boundary per feature.
2. **Compiler:** Is HCSIR/HCS-PIR sufficient for planned transformations, or should HCSUDA add an MLIR dialect/import-export bridge? Which optimizations have measured benefit?
3. **Vulkan minimum:** What is the lowest practical Vulkan API/SPIR-V feature baseline? Which newer capabilities are optional and which are required? Do not assume every card supports the same extensions.
4. **Memory:** Which allocations should use UMA host-visible memory versus device-local memory plus staging? What budget is safe on the 32 GB reference machine? How is budget enforced under OS pressure?
5. **Synchronization:** Should queues/events use timeline semaphores, with what fallback for devices lacking a capability? Are graph dependencies a true DAG or only a linear chain today?
6. **Kernel ABI:** How should the C ABI's argument/descriptor limits map to Vulkan descriptor-set limits? What is the correct fallback if a device exposes fewer descriptors?
7. **Cross-vendor QA:** Which physical AMD, Intel and NVIDIA GPUs can be tested? Which CI runners are available? Any untested vendor remains an explicit release limitation.
8. **Training:** Is v5 expected to include native Vulkan transformer training for a defined small model family, or only an external training adapter? Recommended default: build a narrow native path and provide adapter support for broader training ecosystems.
9. **Model policies:** Which model licenses can the application present and execute? What license metadata, attribution and distribution restrictions must be enforced?
10. **FLUX:** Which FLUX.2 Klein variants are legally and technically acceptable for the first supported image workflow? Recommended default: evaluate Klein 4B first; larger variants are opt-in tiers.
11. **Video:** Which Wan 2.1/2.2 task and model size can pass a realistic memory/time gate on the reference machine? Do not assume Wan 2.2 A14B is viable on a 680M UMA system.
12. **Data storage:** Which drives/directories are allowed for models, datasets, outputs, caches and temporary checkpoints? What is the cleanup and quota policy?
13. **UI:** Does the browser studio remain the canonical UI, with an optional desktop wrapper, or is a fully native shell required? The default is browser UI until evidence justifies a shell rewrite.
14. **MCP:** Which MCP protocol revisions and transports must be supported for current clients? How is compatibility tested for older clients?
15. **API:** Is the REST API local-only, local plus remote-worker, or exposed publicly? Default: loopback-only unless remote access is explicitly configured with authentication and TLS.
16. **Cloud:** Which provider, region, compute types, budget cap and data classes are permitted? Default: cloud disabled and no automatic uploads.
17. **Release:** Is a code-signing certificate available? Who approves stable releases? What is the release branch/tag policy?
18. **Long-horizon agent:** Which agent CLI/runtime is authorized to run unattended, how are credentials injected, and which notification destination is configured? A shell alone cannot send messages to this chat.

### 4.2 Decision record format

For each question, write:

- ID and date;
- question and why it matters;
- evidence found in repo/papers/benchmarks;
- options and trade-offs;
- recommendation and confidence;
- owner-only dependency, if any;
- accepted decision, ADR link and date.

Do not repeat resolved questions each session unless new evidence changes the answer.

---

## 5. Phase P1 — SOTA research loop

Before adopting a new framework, kernel, model, paper or protocol, research it against current official documentation and primary publications. Record the date accessed and distinguish a peer-reviewed result, preprint, vendor documentation, benchmark blog and third-party claim.

### 5.1 Research method

1. Search primary papers and official project documentation first.
2. Confirm current release/version, compatibility matrix, supported OS/GPU/backend and license.
3. Read source code/build instructions for implementation-sensitive details.
4. Reproduce the smallest relevant experiment in HCSUDA.
5. Compare correctness before performance.
6. Measure against a named baseline with a published command and environment.
7. Record memory peak, throughput/latency, energy or power if available, failure modes and engineering cost.
8. Add an ADR: adopt, adapt, benchmark-only, defer or reject.

A claimed SOTA result is not actionable until the model, dataset, hardware, software stack, precision, batch, warm-up, measurement protocol and metric are clear.

### 5.2 Required research tracks

- Portable GPU programming: Vulkan compute, SPIR-V, subgroup operations, cooperative matrices, synchronization, descriptors and memory heaps.
- Compiler infrastructure: Clang/LLVM AST, MLIR GPU/SPIR-V dialects, IREE HAL/compiler pipeline, SPIRV-Tools validation/optimization and debugging.
- CUDA migration: HIPIFY, SYCLomatic, chipStar (including its native Vulkan-SPIR-V path), ZLUDA and other legal source/API translators. Evaluate each for coverage and licensing; none is assumed to deliver universal CUDA compatibility.
- LLM inference: llama.cpp Vulkan, GGUF, KV-cache, quantized GEMM, attention, continuous batching and OpenAI-compatible APIs.
- Training and fine-tuning: LoRA, QLoRA, PEFT, optimizer states, gradient accumulation, quantization-aware validation and reproducible checkpoints.
- Image generation: FLUX.2 Klein and other Diffusers/ComfyUI-compatible architectures; VAE tiling, attention/memory optimizations and LoRA.
- Video generation: Wan 2.1/2.2, frame chunking, temporal consistency, VAE decode, video evaluation and VRAM/UMA limits.
- Audio and multimodal: ASR, TTS, audio conditioning, image/video understanding, embeddings and multimodal jobs.
- Protocols: current MCP spec, MCP Apps/Tasks extensions, OpenAPI, SSE/WebSocket job progress, OAuth and secure local services.
- Software supply chain: protected branches, dependency lockfiles, action pinning, SBOM, artifact attestations and reproducible builds.

### 5.3 SOTA comparison candidates and initial stance

| Candidate | Why research it | Initial stance for HCSUDA |
|---|---|---|
| LLVM/Clang + HCSIR/HCS-PIR | Parsing, type system, optimization, code generation | Keep a clean HCS pipeline; use LLVM tooling where it reduces maintenance |
| MLIR SPIR-V dialect | Progressive lowering into SPIR-V | Prototype import/export or a dialect bridge; do not rewrite HCSIR before an ADR and parity proof |
| IREE | Compiler/runtime stack with Vulkan backend | Benchmark as an optional delegate for model subgraphs; do not replace HCS Core without evidence |
| SPIRV-Tools | Validate, optimize, disassemble and minimize SPIR-V | Integrate validators/optimizers in development and CI |
| chipStar | CUDA/HIP source portability; current source tree documents native Vulkan SPIR-V backend | High-priority comparative benchmark; verify exact LLVM/Vulkan prerequisites and unsupported CUDA libraries/intrinsics |
| ZLUDA | Attempts CUDA compatibility over non-NVIDIA backends | Study design/coverage only; not a HCSUDA core dependency or universal solution |
| llama.cpp Vulkan | Practical local GGUF inference | Preferred first LLM adapter, version-pinned and isolated behind HCSUDA job/model interfaces |
| Hugging Face Diffusers | Broad image/video model ecosystem, including FLUX/Wan pipelines | Optional adapter; pin versions and keep heavy Python dependency out of HCS Core |
| ComfyUI | Node-based workflows and API integration | Optional workflow bridge; do not clone its entire UI/runtime |
| PEFT/LoRA/QLoRA | Adapter fine-tuning with lower memory | Stage after correct forward/backward kernels; distinguish CPU/external GPU training from native Vulkan training |
| AMD Radeon GPU Analyzer / vendor profilers | Shader compilation and performance inspection | Use on the target GPU; collect equivalent diagnostics from Intel/NVIDIA tools on those vendors |

### 5.4 Papers and primary technical references to keep current

The agent must verify the latest version and publication status before using a citation in a release note. Starting research queue:

- **FlashAttention-2** — IO-aware exact attention and work partitioning; useful algorithmic ideas for tiling and memory traffic. The original implementation's GPU assumptions must not be copied blindly.
- **FlashAttention-3** — asynchronous execution and low-precision attention optimizations targeted at modern NVIDIA Hopper hardware; treat as concept inspiration, not a ready-made RDNA2 Vulkan kernel.
- **QLoRA** — NF4, double quantization and paged optimizer techniques; useful for adapter fine-tuning, but quantized frozen weights and trainable adapters must remain distinct.
- **GPTQ** — post-training weight-only quantization; evaluate accuracy/perplexity versus model size and speed.
- **AWQ** — activation-aware weight quantization; evaluate per architecture and backend.
- **SmoothQuant** — activation/weight scaling for lower-precision inference; check whether its assumptions map to HCS kernel precision support.
- **Wan technical report** — architecture and training/evaluation context for Wan video generation.
- **chipStar paper (2026)** — cross-vendor CUDA/HIP portability using open standards; compare its actual Vulkan backend and coverage claims against a reproducible HCSUDA test set.
- **VBench and video-generation evaluation literature** — investigate quality, temporal consistency, motion, prompt alignment and human preference; do not evaluate video quality only by whether MP4 output exists.
- **PagedAttention/vLLM literature** — useful reference for KV-cache management and serving; adapt only after measuring the target's small-batch/single-user workload.

### 5.5 Required research outputs

Update these files (or their existing equivalents; do not create duplicate docs):

- `docs/design/SOTA_LANDSCAPE_2026.md` — current competitor/method matrix, sources, exact as-of date, tested vs claimed labels.
- `docs/research/PAPERS.md` — paper bibliography with DOI/arXiv/official URLs, publication status, key ideas, HCSUDA applicability, implementation cost.
- `docs/research/MODEL_COMPATIBILITY.md` — model/version/license/runtime/VRAM/UMA/task matrix.
- `docs/research/CUDA_COMPATIBILITY.md` — exact CUDA API/source coverage and unsupported features.
- `docs/research/VULKAN_CAPABILITY_MATRIX.md` — API/SPIR-V version, extensions, descriptors, memory, subgroup and synchronization capabilities.

---

## 6. Core runtime and Vulkan SOTA roadmap

### 6.1 Preserve the stable core

- Keep the C ABI small, explicit, versioned and language-neutral.
- Add new functions in a backward-compatible manner; use ABI versioning/feature discovery.
- Use opaque handles with defined ownership and destruction rules.
- Define thread-safety and re-entrancy for every public API.
- Never expose Vulkan handles as the only public abstraction.
- Preserve CPU fallback as the correctness oracle where practical.
- Use one source of truth for error codes and diagnostics.

### 6.2 Device capability model

Build a capability structure with at least:

- vendor/device IDs and stable device UUID when available;
- physical device name, API version, driver version and queue families;
- memory heaps/types, budget/usage where exposed, host-visible/coherent and device-local flags;
- supported SPIR-V target and required shader features;
- subgroup size/operations and scalar/vector support;
- float16/int8/dot-product/cooperative-matrix support only when queried and tested;
- descriptor limits, push-constant limits, storage-buffer limits, alignment constraints;
- timeline semaphore/synchronization features;
- extensions, format support and timestamp-query capabilities;
- UMA/discrete classification only as a heuristic backed by queried properties, never as the only memory policy.

Generate `hcsuda doctor --json` and UI capability explanations from this one capability object.

### 6.3 Memory manager upgrades

Prioritize the known limitations:

1. Add a real device-local allocation path for discrete GPUs, with explicit host-visible staging and transfer scheduling.
2. Keep an optimized host-visible/coherent path for UMA when measured to be faster and safe.
3. Use queried heap budget and conservative headroom; do not allocate to the theoretical maximum.
4. Add reusable arenas/pools, allocation accounting, fragmentation telemetry, deferred frees and lifetime tracking.
5. Make every allocation checked for overflow, alignment and device limits.
6. Implement bounded back-pressure for queued jobs and streamed data.
7. Ensure cancellation and device-loss paths release or quarantine resources safely.
8. Test huge-size requests, repeated allocation/free, allocation failure, driver reset, out-of-memory and process shutdown.

`HddRamStreamBuffer` may reduce peak resident memory for suitable sequential workloads. It does not erase the cost of random I/O, model activations, KV-cache, optimizer states, repeated transfers or GPU bandwidth. Benchmark storage streaming separately from compute.

### 6.4 Scheduler, queues, events and graphs

- Make asynchronous execution semantics explicit: submit, wait, timeout, cancel and error propagation.
- Evaluate timeline semaphores for monotonic completion tracking; retain a well-tested fallback path.
- Replace any misleading “event” implementation with documented semantics; if it polls fences, say so until a real event primitive is used.
- Promote command graphs from a linear chain to a dependency DAG only with topological validation, cycle detection, resource lifetime management and deterministic cleanup.
- Add graph capture/replay tests, branch/parallel dependency tests and cancellation tests.
- Do not claim concurrency if a backend serializes work.

### 6.5 Descriptor and dispatch correctness

- Probe actual descriptor limits and never assume the C ABI argument count maps 1:1 to one Vulkan descriptor set.
- Add argument packing, descriptor-set paging or a capability-gated indexing strategy with a deterministic fallback.
- Validate descriptor bindings and buffer ranges before dispatch.
- Check workgroup counts, local size, dispatch overflow and device limits.
- Add adversarial tests for zero-size, max-size, misaligned and unsupported dispatches.

### 6.6 Kernel portfolio

Build from correctness-critical primitives before specialized optimizations:

- copy, fill, reduce, scan, gather/scatter and vector operations;
- tiled GEMM with validated scalar baseline and multiple tile variants;
- FP32, FP16, BF16 and integer paths only where type/extension semantics are verified;
- quantized matrix-vector/matrix-matrix operations for selected GGUF formats;
- RMSNorm/LayerNorm, rotary embeddings, softmax and attention building blocks;
- fused kernels only when equivalence tests and benchmarks prove value;
- image resize, convolution, color conversion, normalization, VAE support kernels;
- video frame transforms, temporal buffers and chunk scheduling.

Use CPU reference kernels for every supported operation. For each Vulkan kernel add boundary, randomized, non-contiguous/strided where supported, precision, NaN/Inf, alignment and stress tests. Set tolerances from numeric analysis, not by loosening a failing test until it passes.

### 6.7 Shader toolchain and debugging

- Pin shader compiler/tool versions.
- Run `spirv-val` against the actual target environment.
- Run SPIR-V disassembly and retain readable compiler artifacts for failures.
- Evaluate safe `spirv-opt` passes one at a time; compare outputs and validate afterward.
- Enable Vulkan validation layers in test builds; use synchronization validation and GPU-assisted validation where reliable and available.
- Use vendor-specific profilers as diagnostic aids, not as the only correctness source.
- Preserve failing shader source, HCSIR/HCS-PIR, SPIR-V, device data and exact input seeds as test artifacts.
- Fuzz parsers, IR verifiers, shader lowering and command validation under strict resource/time limits.

---

## 7. HCSPORT: CUDA source migration to HCSIR and Vulkan SPIR-V

### 7.1 Compatibility promise

HCSPORT is a **source migration/compiler compatibility layer**, not a CUDA binary loader. State exactly which CUDA C/C++ source constructs, headers, runtime calls and libraries are implemented. An input may be:

- `translated-and-validated`;
- `translated-with-warnings`;
- `partially-translated`;
- `unsupported`;
- `rejected-as-unsafe-or-ambiguous`.

The result must include a machine-readable report with source locations, API mapping, semantic differences, precision concerns, unsupported features and generated build artifacts.

### 7.2 Recommended pipeline

`CUDA C/C++ source → Clang AST / source model → CUDA semantic normalization → HCSIR → HCSIR verifier → HCS-PIR → capability-aware optimizer → SPIR-V lowering → spirv-val → Vulkan pipeline`

A source-to-source compatibility shim can be an additional front-end/back-end, but the canonical semantics must be centralized in HCSIR/HCS-PIR. Keep a CPU reference path for translated operations.

### 7.3 Feature work in priority order

1. Core scalar/vector kernels and pointer/index semantics.
2. Memory allocation/copy/free semantics with precise host/device ownership.
3. Kernel launch syntax and launch-dimension validation.
4. Streams, events, ordering and async behavior.
5. Device properties and capability queries.
6. Shared memory/barriers with correct workgroup mapping.
7. Atomics with memory-order/scope semantics explicitly mapped.
8. Subgroups/warp primitives only where Vulkan subgroup capabilities match; otherwise generate a correct fallback or reject.
9. Template-heavy source and supported header subsets.
10. Library shims as independent projects (BLAS/FFT/RNG/primitives), each with separate compatibility and license review.

### 7.4 Hard requirements

- Preserve source locations in diagnostics.
- Never silently drop synchronization, atomics, error checks or memory copies.
- Reject unsupported inline PTX/assembly explicitly.
- Reject CUBIN/SASS as unsupported; do not pretend they are source.
- Do not load NVIDIA proprietary runtime DLLs or require an NVIDIA driver.
- Do not automatically execute translated user code outside the restricted compilation/run environment.
- Add differential tests comparing CUDA reference output on a licensed NVIDIA test machine or trusted reference fixtures, and CPU/HCSUDA output within documented tolerances.
- Keep an explicit CUDA API support matrix with tests and semantic caveats.

### 7.5 External translator evaluation

Evaluate HIPIFY, SYCLomatic, chipStar, ZLUDA and other relevant projects as separate, version-pinned experiments. In particular, chipStar now documents a native Vulkan/SPIR-V backend path, but its LLVM/Vulkan version requirements and CUDA library/intrinsic coverage must be verified. Do not embed third-party code or adopt its license without a legal/dependency review. A passing translation test on a small kernel does not prove broad compatibility.

---

## 8. `hcsinfer`: model runtime and model vault

### 8.1 Separate orchestration from engines

HCSUDA owns:

- device probing and capability routing;
- memory budget and job scheduling;
- model registry and local storage;
- reproducibility metadata;
- common job lifecycle, cancellation and progress;
- REST/MCP/UI integration;
- telemetry, logs and benchmark records.

Inference/decoding engines remain adapters behind a versioned interface. Pin engine versions and build flags. Never shell-interpolate untrusted model paths, prompts or user arguments.

### 8.2 Model manifest

Every model entry MUST have a manifest with:

- canonical model ID, display name, publisher and upstream URL;
- architecture/task and supported input/output modalities;
- immutable model revision/commit and per-file SHA-256;
- license identifier and license URL, attribution and redistribution constraints;
- weight format, tokenizer/processor, VAE/text encoder dependencies;
- precision and quantization method;
- exact backend/engine version and tested HCSUDA version;
- required and recommended RAM/VRAM/UMA budget, context/resolution/frames limits;
- tested hardware profiles, startup time, peak memory, speed and quality status;
- download provenance, file size and storage location;
- known safety/content limitations and required user acknowledgments.

Downloads must be resumable, hash-verified, size-limited, path-confined and cancellable. Never auto-run code contained in a model package.

### 8.3 Local model storage

- Support a user-selected model root (HDD/SSD); separate model weights, caches, datasets, outputs and checkpoints.
- Provide free-space estimates and per-job storage quotas.
- Use atomic downloads and atomic manifest updates.
- Deduplicate by content hash where practical.
- Do not use symlink/junction tricks to escape allowlisted directories.
- Make cache eviction explicit and never delete user source models or checkpoints without confirmation.

### 8.4 Inference engine adapters

Start with a pinned llama.cpp Vulkan adapter for GGUF local inference. Keep external CLI use contained behind a process adapter until/if a stable library interface is chosen. Capture stdout/stderr safely, timeouts, cancellation, process exit and crash state. Add a model runner contract for Diffusers/FLUX/Wan and ONNX/WinML in separate adapters.

---

## 9. LLM: local inference, small-to-large progression, training and quantization

### 9.1 Inference roadmap

1. Establish a tiny GGUF smoke test (small instruct model) that runs in CPU-only mode and, where supported, Vulkan mode.
2. Add 0.5B–2B class models as the reference-device-friendly tier, subject to current license and quantization checks.
3. Add larger model tiers only with explicit system-memory/KV-cache forecasts and honest speed estimates.
4. Add context length, batch size and KV-cache budgeting; report actual tokens/sec, prompt eval speed, first-token latency and peak memory.
5. Add streaming text generation, stop sequences, cancellation, deterministic seed where supported, conversation history and export.
6. Add OpenAI-compatible local endpoints only after schema and streaming compatibility tests pass.

### 9.2 Quantization roadmap

Support model-specific and format-specific quantization as separate capabilities:

- GGUF quant types supported by the selected llama.cpp version;
- 8-bit and 4-bit paths;
- Q4/Q5/Q8 variants only with explicit quality and kernel coverage;
- evaluate GPTQ, AWQ and SmoothQuant where the model architecture and backend support them;
- retain original weights and produce a new, separately named quantized artifact;
- include calibration dataset identity/hash and tool versions;
- measure perplexity and task-quality regressions, file size, RAM, throughput and startup time.

Never describe “4-bit” as a single universal format. Do not quantize a model if the quantizer is unsupported, the resulting file cannot be reopened, or the accuracy gate fails.

### 9.3 Training and fine-tuning progression

**Stage T0 — reference training harness**

- Implement or select a tiny decoder-only transformer (e.g. a deliberately small educational architecture).
- CPU implementation is the numerical reference.
- Reproduce deterministic forward, loss, backward gradients, optimizer updates and checkpoint/resume.
- Test each layer separately: embedding, normalization, rotary, attention, MLP, loss and optimizer.

**Stage T1 — native HCSUDA Vulkan backward path**

- Add forward/backward kernels one operation at a time.
- Compare CPU vs Vulkan intermediate tensors, gradients and parameter updates.
- Track finite values, gradient norm and convergence on a tiny known dataset.
- Test multiple seeds and checkpoint resume.
- Do not call this “LLM training support” until the documented model completes an end-to-end training run.

**Stage T2 — LoRA fine-tuning**

- Add trainable low-rank adapters for one supported base architecture.
- Verify only intended adapter parameters update.
- Test save/load/merge/export and inference equivalence.
- Provide dataset validation, split, deduplication, license/provenance and privacy warnings.

**Stage T3 — quantized adapter fine-tuning / QLoRA**

- Only after quantized inference and backward support have independent correctness gates.
- Keep quantized base weights frozen; train LoRA/adapters as defined by the method.
- Validate dequantization/scaling/gradient behavior and optimizer state separately.
- Document which quantizer/format and architecture are supported; do not assume every GPTQ/AWQ/GGUF weight format can be trained.

**Stage T4 — integrations with external ecosystems**

- Evaluate PEFT, Transformers, TRL, torchtune, Unsloth and other current tools as optional adapters.
- Distinguish external CUDA/ROCm/NVIDIA execution, CPU training, native HCSUDA Vulkan training and cloud execution in the UI and logs.
- AMD ROCm capability on newer products must not be represented as Radeon 680M Windows Vulkan training support.

### 9.4 Training UI requirements

- dataset/model selection with license display;
- validation of data format, token lengths and empty/duplicate records;
- train/validation split and seed;
- epochs, steps, batch, gradient accumulation, learning rate, optimizer and scheduler;
- adapter rank/alpha/dropout and target modules;
- quantization, checkpoint interval and resume state;
- live loss, eval loss, gradient norm, learning rate, steps/sec and memory;
- pause/cancel and recoverable checkpoints;
- export adapter, merge preview, manifest and inference smoke test.

---

## 10. Image generation and image studio

### 10.1 First model: FLUX.2 Klein

Evaluate **FLUX.2 Klein 4B** as the first image-generation integration. The official Black Forest Labs repository identifies a 4B Apache-2.0 option and describes text-to-image plus reference-image editing. Larger 9B/other FLUX.2 variants have different memory and license implications; never generalize the 4B license to every FLUX family model.

Implementation steps:

1. Verify current upstream revision, exact license files and all component licenses.
2. Pin the pipeline/runtime versions and model hashes.
3. Run a tiny known prompt on CPU/offline-compatible path if practical, then test Vulkan acceleration via the selected adapter.
4. Expose actual device, precision, quantization and offload mode.
5. Add a resource forecast for weights, text encoder, VAE, intermediate activations and output tensors.
6. Add cancellation, progress, seed, prompt, negative prompt if supported, dimensions and steps.
7. Test text-to-image and reference-image editing separately.
8. Add image safety/metadata handling, output gallery and job provenance.
9. Add LoRA loading and training only after base inference is validated.

Do not claim FLUX is natively compiled to HCSUDA Vulkan unless the actual kernels execute through HCSUDA. An external Diffusers/ComfyUI runner is an adapter, and must be labeled as such.

### 10.2 Image features to add

- text-to-image;
- image-to-image;
- inpainting/outpainting with masks;
- reference-image editing;
- tiled VAE encode/decode;
- image upscale (2x/4x) and face/detail enhancement through an explicitly licensed model;
- ControlNet/conditioning adapters where supported;
- LoRA manager, stack ordering, strength and compatibility checks;
- seed reproducibility and prompt history;
- compare view, before/after, zoom/pan, metadata and export;
- batch generation with resource-aware queueing.

A resize operation is not an AI upscaler; label them separately. Never silently replace a failed generative model with a simple resize and report success.

---

## 11. Video generation and temporal pipelines

### 11.1 Wan model strategy

Wan 2.2 is a high-value target, but it is not a realistic first default for a Radeon 680M UMA machine. Upstream documentation describes very large A14B variants and significant hardware requirements; specific tasks may require tens of gigabytes of VRAM. A 32 GB system with integrated UMA does not have 32 GB of dedicated free VRAM. Treat Wan 2.2 as a model tier to qualify, not as a guaranteed local workflow.

Start with a smaller, controlled video-generation baseline such as a small Wan-family model where its current license and resource requirements fit the test machine. The agent must verify the exact current model version and its true requirements before selecting it. Then add Wan 2.2 variants behind a separate large-model profile.

### 11.2 Video pipeline architecture

- model manifest describes text/image/video/audio conditioning;
- frame/latent chunk scheduler with bounded in-flight memory;
- temporal consistency and frame overlap policy;
- VAE decode chunking and memory back-pressure;
- optional CPU/HDD offload with measurable I/O accounting;
- FPS, duration, resolution, aspect ratio and seed configuration;
- explicit audio/video synchronization if audio is generated;
- FFmpeg/encoder adapter with pinned executable and verified codec availability;
- resumable intermediate chunks only when deterministic and safe;
- output integrity checks: frame count, duration, dimensions, codec, timestamps and audio stream.

### 11.3 Video quality tests

- fixed prompts and image-conditioning fixtures;
- temporal flicker/consistency measurements;
- prompt adherence and motion quality evaluation;
- frame diversity and scene continuity;
- VBench or other current benchmark where license and setup permit;
- human review set with blinded, versioned comparisons;
- output bitrate/size and decode validation.

A successful MP4 encode is not proof of good video generation. Distinguish “pipeline ran” from “quality validated.”

---

## 12. Audio and other multimodal extensions

Use the same model manifest, job system, adapter and resource-budget model for:

- speech-to-text (ASR);
- text-to-speech (TTS);
- audio transcription/diarization where a selected model supports it;
- image/video captioning and understanding;
- embeddings and reranking;
- multimodal chat.

Start with small, well-documented CPU-capable models and then measure Vulkan adapters. Keep audio codecs, sample rates, channels, duration limits and privacy retention explicit. Do not send recordings to cloud services by default.

---

## 13. REST API and SDK

### 13.1 API principles

- Prefix all public endpoints with `/api/v1`.
- Maintain a generated OpenAPI document from the real route/schema definitions.
- Use typed request/response models and stable error codes.
- Return a durable job ID for long-running work; do not hold one HTTP request open for minutes unless it is a defined streaming endpoint.
- Support progress through a documented SSE or WebSocket channel with reconnect/cursor behavior.
- Implement idempotency keys for job submission where a retry could create duplicate work.
- Version breaking changes; keep old routes until the deprecation window ends.
- Keep health/readiness endpoints separate from expensive diagnostics.

### 13.2 Suggested resource groups

- `/runtime`, `/devices`, `/memory`, `/capabilities`;
- `/kernels`, `/translate`, `/compile`;
- `/models`, `/model-downloads`, `/model-files`;
- `/chat`, `/completions`, `/embeddings` where implemented;
- `/images`, `/videos`, `/audio`;
- `/training`, `/quantization`;
- `/jobs`, `/jobs/{id}`, `/jobs/{id}/cancel`;
- `/benchmarks`, `/diagnostics`, `/logs`;
- `/settings`, `/health`, `/ready`.

Do not implement every route as an empty stub. Only publish schemas and endpoints backed by tested behavior.

### 13.3 API security

- loopback bind by default;
- authentication token for sensitive local actions;
- strict CORS allowlist and Origin checks;
- request size, duration, concurrency and output quotas;
- canonical path checks and allowlisted model/data directories;
- no arbitrary shell or unrestricted filesystem endpoints;
- validate MIME/content and model manifest data;
- redact secrets, prompts and private file paths from normal logs;
- explicit user consent before destructive operations or data uploads.

---

## 14. MCP: current protocol and tool design

### 14.1 Protocol migration

The current official MCP specification snapshot researched for this charter is `2026-07-28`. It introduces a stateless core, `server/discover`, request metadata in `_meta`, and revised Streamable HTTP behavior; it removes older session/GET-stream assumptions. HCSUDA's documented `2025-11-25` behavior must therefore be reviewed and migrated deliberately.

Implementation plan:

1. Inventory MCP SDK and wire implementation currently used.
2. Pin a Tier 1 SDK version that actually supports the selected protocol revision, or implement a narrowly scoped, conformance-tested transport.
3. Add `server/discover` and protocol negotiation/compatibility behavior as required by the selected revision.
4. Keep stdio support for local desktop agents.
5. Add Streamable HTTP only when Origin/Host/authentication and cancellation behavior are secure and tested.
6. For local HTTP, bind to `127.0.0.1` by default, validate `Origin`, reject invalid requests and require authentication for privileged operations.
7. If older clients must remain supported, use a clear compatibility adapter or parallel tested protocol path. Do not pretend two different protocol revisions are identical.
8. Add golden wire fixtures, SDK interoperability tests, invalid-header tests, cancellation tests and compatibility tests.

### 14.2 Tool design

Prefer small, typed and auditable tools. Suggested read-only tools:

- `hcsuda.runtime.info`
- `hcsuda.devices.list`
- `hcsuda.capabilities.get`
- `hcsuda.memory.budget`
- `hcsuda.kernels.list`
- `hcsuda.models.list`
- `hcsuda.models.inspect`
- `hcsuda.jobs.list`
- `hcsuda.jobs.get`
- `hcsuda.benchmarks.list`
- `hcsuda.diagnostics.summary`
- `hcsuda.translate.analyze`

Privileged or mutating tools (only after scope/approval design):

- `hcsuda.jobs.submit`
- `hcsuda.jobs.cancel`
- `hcsuda.models.prepare`
- `hcsuda.chat.generate`
- `hcsuda.images.generate`
- `hcsuda.videos.generate`
- `hcsuda.training.start`
- `hcsuda.quantization.preview`
- `hcsuda.quantization.export`
- `hcsuda.benchmarks.run`

### 14.3 MCP safeguards

- No generic `execute_shell`, unrestricted `read_file`, arbitrary `write_file`, or unrestricted URL fetch tool.
- Use explicit capabilities and user approvals for file writes, downloads, training, model deletion, external network use and high-cost jobs.
- Pass server-minted opaque job handles between calls; do not depend on transport sessions for application state.
- Enforce per-tool schema, size/time/memory limits, allowed paths and model allowlists.
- Return concise status, structured results and actionable error codes; avoid dumping huge logs or model outputs by default.
- Validate protocol metadata and reject unsupported protocol versions explicitly.
- Test that an unauthenticated/hostile page cannot invoke the local service through DNS rebinding or permissive CORS.

### 14.4 MCP Apps and Tasks

Evaluate MCP Apps for rich model/job/visualizer interactions and the official Tasks extension for genuinely long-running operations, but keep the native HCSUDA job API as the source of truth. Do not depend on an experimental extension without compatibility tests and a fallback.

---

## 15. UI/UX: one coherent HCSUDA Studio

### 15.1 Navigation model

The browser studio should evolve into a coherent control center with these sections (only show pages backed by working features):

- Overview;
- Devices & Capabilities;
- Memory & Performance;
- Models & Model Vault;
- Chat / LLM;
- Image Studio;
- Video Studio;
- Audio / Multimodal;
- Training & Fine-Tuning;
- Quantization;
- CUDA Translator;
- Benchmarks;
- Jobs & History;
- MCP & API;
- Diagnostics & Logs;
- Documentation & Settings.

### 15.2 UX rules

- No dead buttons, fake metrics, placeholder progress bars or demo data mixed with real device state.
- Every long-running action has queue state, progress, cancel, error detail and output location.
- Use explicit capability explanations: “not supported by this device/profile because …” rather than hiding options.
- Show estimated and actual memory, model size, storage, startup time and runtime.
- Explain local vs cloud execution at the point of action.
- Keep advanced settings discoverable without overwhelming basic workflows.
- Provide sane defaults for the reference machine and a safe “low-memory mode.”
- Ensure keyboard access, semantic labels, focus management, reduced motion and screen-reader status announcements.
- Target WCAG 2.2 AA where practical; test with keyboard and automated accessibility tools.
- Support EN/DE initially; keep strings externalized for future FR and other translations.
- Provide meaningful loading, empty, unsupported, offline, timeout, partial-failure and recovery states.
- Never display “100% complete” until output validation and finalization have succeeded.

### 15.3 Essential user flows to automate

1. First launch → detect hardware → show capability report → select model directory.
2. Download model → verify license/hash → show size and free space → cancel/resume.
3. Run chat → stream tokens → stop → save conversation.
4. Generate image → display preview → inspect metadata → rerun same seed.
5. Submit video job → show memory forecast → process chunks → encode → validate MP4.
6. Translate CUDA source → view warnings → compile → compare CPU/Vulkan output.
7. Start training → monitor loss → pause/resume → export adapter → smoke-test adapter.
8. Run benchmark → select profile → show reproducible raw results and comparisons.
9. Connect MCP client → inspect capabilities → approve a bounded job → cancel it.

Use Playwright or the project's existing E2E framework for UI smoke/regression tests. UI automation must not depend on a public cloud service.

---

## 16. Local + cloud execution architecture

Local is canonical; cloud is an optional execution target.

### 16.1 Job abstraction

Every job includes:

- immutable job ID, owner and creation timestamp;
- task/model/operation and version;
- requested placement (`local`, `remote`, `auto` only when explicitly enabled);
- required capabilities and estimated resources;
- input references and data classification;
- cancellation, timeout, retry and idempotency policy;
- status/progress/log reference;
- output references, checksums and provenance.

### 16.2 Scheduler

Select a worker only if it meets capability and policy requirements. A remote worker must advertise its device/software/model capabilities and must not receive private inputs until the user opted in. The UI must show where the job runs and what data leaves the machine.

### 16.3 Remote worker safeguards

- TLS and authenticated worker identity;
- short-lived credentials and scoped permissions;
- signed worker packages/images;
- strict egress policy and resource quotas;
- per-job data disclosure and explicit consent;
- no hidden model upload, prompt upload or dataset sync;
- encrypted transport and configured retention/deletion policy;
- audit log of job dispatch and returned artifacts.

### 16.4 Cloud parity

Cloud and local workers use the same job manifest and result schema. Do not imply identical performance or numerical output where precision/backend differs. Store placement/backend metadata with every result.

---

## 17. Test-first build → test → fix → rebuild loops

A “loop” is a controlled engineering cycle with checkpoints, not a blind endless full rebuild.

### 17.1 Required per-change loop

1. Reproduce the problem or write the smallest failing test.
2. Save the failing command, exact input, environment and output in scratchpad.
3. Identify root cause; write an ADR for architectural changes.
4. Implement the smallest coherent fix.
5. Run formatting, lint, static analysis and targeted tests.
6. Build the smallest affected target.
7. Run component tests and full relevant CTest profile.
8. Run CPU reference and Vulkan path as appropriate.
9. Run validation layers, shader validation, API/MCP/UI/security tests relevant to the change.
10. Run memory/stress/soak tests when a runtime/resource subsystem changed.
11. Compare benchmark baselines if performance is part of the change.
12. Update docs, support matrix and release notes.
13. Commit only after the tree is coherent; capture commit hash and evidence.

Every bug fix must add a regression test where feasible. Never delete or weaken a failing test merely to get a green build. If the test itself is invalid, document the reason and replace it with a correct test.

### 17.2 Test layers

- unit: parsers, IR verifier, math, allocators, serialization, model manifests;
- component: runtime, device selection, memory, scheduler, compiler pipeline;
- integration: Vulkan/CPU, model adapters, REST, MCP, CLI;
- UI E2E: first-run and essential job flows;
- correctness: CPU-reference vs Vulkan, differential translation, model-quality evaluation;
- robustness: allocation failure, malformed model/source, timeout, cancellation, device loss;
- security: path traversal, symlink escape, malformed manifests, oversized requests, injection, DNS rebinding, auth bypass;
- stress: long-running dispatch, queue back-pressure, repeated model load/unload, many allocations;
- soak: extended runtime with telemetry and no resource growth;
- platform: clean Windows install, CPU-only, AMD/Intel/NVIDIA GPU profiles, Linux/macOS only when claimed;
- packaging: signed/unsigned installation states, upgrade, rollback, uninstall and user-data preservation.

### 17.3 “Pass” semantics

- A test skipped because hardware is unavailable is `SKIPPED/NOT TESTED`, not `PASS`.
- A test not run is `NOT RUN`, never inferred from an earlier commit.
- A benchmark without environment metadata is informational only.
- A single hardware pass does not prove cross-vendor support.
- A model load test is not a generation-quality validation.
- A green CI workflow is not a replacement for a clean-machine installer test.

### 17.4 Loop stopping criteria

Stop a loop and checkpoint when:

- tests are green and there is no remaining scoped work;
- three consecutive attempts make no meaningful progress;
- the environment repeatedly fails before code is executed;
- an owner-only credential/hardware/legal decision blocks further work;
- a security or data-integrity risk is discovered;
- time/resource budget is reached.

At stop, write exact blocker, last green commit, failing command, logs and a next-action recommendation. Do not endlessly repeat the same failing build.

### 17.5 Build profiles

Maintain separate named presets/profiles for:

- Windows x64 Vulkan debug + validation;
- Windows x64 Vulkan release;
- Windows CPU-only;
- Linux CPU and Vulkan when supported;
- sanitizer/debug builds where toolchain supports them;
- UI/API/MCP test stack;
- model-adapter smoke tests that can run without downloading large models;
- hardware-in-loop tests with explicit device labels.

Use build caches, incremental targets and test selection. A scheduled full matrix can run nightly; each 2-minute heartbeat must not force a full rebuild.

---

## 18. V4 closeout and V5 delivery waves

V5 work may proceed on feature branches while V4 blockers are being resolved, but V5 must not inherit unverified V4 claims. Close shared core risks first.

### Wave 0 — Baseline and V4 truth audit

- re-run current tests from a clean working tree;
- reconcile README, stable gate, known limitations, SOTA page and CI claims;
- close/track V4 signing, clean-VM and cross-vendor blockers;
- verify installation/upgrade/uninstall and data preservation;
- no V4 stable tag until all required gates pass.

### Wave 1 — Core v5 foundations

- memory/device capability upgrades;
- synchronization and graph semantics;
- descriptor-limit handling;
- shader validation, diagnostics and capability report;
- CPU/Vulkan parity tests and benchmark harness;
- C ABI compatibility audit.

### Wave 2 — HCSPORT compiler and API/MCP

- HCSIR/HCS-PIR verifier and diagnostics;
- source translation report and unsupported construct rejection;
- differential CUDA source fixtures;
- REST v1 schemas and OpenAPI;
- MCP 2026-07-28 compatibility plan, stdio and secure Streamable HTTP where applicable;
- real jobs, cancellation and progress.

### Wave 3 — Model vault and local LLM

- manifest, license/hash verification and HDD/SSD storage;
- pinned llama.cpp Vulkan adapter;
- CPU/Vulkan small-model inference;
- OpenAI-compatible API where validated;
- chat UI and model telemetry;
- selected GGUF quantization/quality tests.

### Wave 4 — Image Studio

- FLUX.2 Klein 4B adapter with verified license and pipeline;
- text-to-image/reference edit;
- tiled decode/offload/resource forecast;
- LoRA loading;
- image upscaling and history/compare;
- native HCSUDA kernel claims only if HCSUDA actually executes the kernels.

### Wave 5 — Video Studio

- small-model video baseline;
- Wan 2.2 profile qualification and memory tests;
- temporal chunk scheduler, VAE decode and encoder integration;
- output validation and video quality evaluation;
- honest low-memory/unsupported UX.

### Wave 6 — Training and quantization

- deterministic CPU reference training;
- native Vulkan forward/backward for a narrow model;
- LoRA fine-tuning;
- checkpoint/resume and evaluation;
- QLoRA only after correctness and memory gates;
- adapter exports and model-card provenance.

### Wave 7 — Audio, multimodal, cloud worker

- small ASR/TTS and multimodal adapters;
- common job manifests;
- optional remote worker, secure consent and parity tests;
- MCP Tasks/Apps evaluation.

### Wave 8 — V5 stabilization and performance

- no new features during stabilization except critical fixes;
- full regression, fuzz, soak and packaging tests;
- cross-vendor matrix with honest support boundaries;
- performance tuning on named devices;
- security and supply-chain review;
- clean-VM QA and upgrade/uninstall tests.

### Wave 9 — Documentation/repository overhaul and release

- update README last, after reality is stable;
- publish architecture, support, model, API, MCP, benchmark and security docs;
- add missing GitHub community/automation files;
- generate SBOM, hashes and attestations;
- merge and tag only after §20 gates.

Existing V5.1–V5.5 plan milestones should be mapped to these waves, not renamed without an ADR. Keep semver and changelog consistent with actual shipped scope.

---

## 19. Repository and GitHub best-practice overhaul

Do this incrementally, avoiding large unrelated churn. Inspect what already exists first.

### 19.1 Repository structure and hygiene

- Keep root concise: README, license, notices, contributing, security, code of conduct, agent instructions and build entry points.
- Use `docs/architecture/`, `docs/design/`, `docs/research/`, `docs/testing/`, `docs/release/`, `docs/api/` and `docs/agent-scratchpad/` (or extend the current structure consistently).
- Add ADRs for major architectural decisions.
- Keep generated build outputs, local model weights, datasets, caches, credentials and transient logs out of git.
- Add/maintain `.gitignore`, `.gitattributes`, `.editorconfig`, `CODEOWNERS`, issue templates and PR templates where absent.
- Ensure the root README gives a concise value proposition, install path, supported-hardware matrix, feature status, demos, build/test commands, API/MCP links, security/reporting and license.
- Add a `SUPPORT.md` or compatibility policy if support windows need to be explicit.

### 19.2 GitHub Actions and supply chain

- Use least-privilege workflow permissions (`contents: read` by default).
- Pin third-party actions to verified full-length commit SHAs or adopt supported workflow dependency lockfiles; do not float mutable action tags without a documented exception.
- Restrict allowed actions and reusable workflows to a reviewed set.
- Use OIDC for cloud signing/deployment instead of long-lived cloud secrets where supported.
- Run tests on pull requests and protect main with required checks, up-to-date branch policy/merge queue as appropriate, and no routine bypass.
- Add dependency review, vulnerability scanning, secret scanning/push protection where available, CodeQL or equivalent static analysis and license checks.
- Generate an SPDX or CycloneDX SBOM for release artifacts.
- Generate artifact provenance/attestations for public releases where repository plan supports it; verify the attestation after publishing.
- Keep build artifacts immutable and publish SHA-256 checksums.
- Separate signing credentials from ordinary build/test jobs.
- Keep workflow logs free of secrets and private model data.

### 19.3 Pull request discipline

Every PR includes:

- problem statement and scope;
- design/ADR link for major changes;
- user-visible effect and compatibility impact;
- tests run with pass/skip/fail counts;
- benchmark evidence if performance is claimed;
- security/privacy impact;
- docs and changelog update;
- screenshots or recordings for UI changes;
- migration/rollback notes for data format/API/ABI changes.

### 19.4 Release discipline

- Use protected `main` and feature branches.
- Do not force-push shared branches or rewrite release history.
- Require green CI and required review before merge.
- Do not self-approve changes where policy requires an independent reviewer.
- Do not merge around branch protection, required status checks or security alerts.
- Tag only the exact tested commit; build release assets from that tag/commit.
- Sign installer/binaries only with authorized credentials.
- Attach SBOM, checksums, provenance and release notes.
- Verify install, upgrade, rollback and uninstall from a clean VM.

---

## 20. V5 stable release gate

A stable release is not “all tests passed once.” The release candidate must satisfy all applicable gates below and include evidence on the exact tagged commit.

| Gate | Required evidence | Blocking condition |
|---|---|---|
| G0 Scope | Published support matrix; no hidden experimental claims | Any unsupported item presented as stable |
| G1 Build | Reproducible clean builds on declared profiles | Build failure or unexplained nondeterminism |
| G2 Core correctness | Unit/integration, CPU reference and Vulkan validation | Known correctness regression or data corruption |
| G3 Memory/sync | Stress, allocation failure, cancellation, device-loss tests | Leak, deadlock, unbounded allocation or unsafe reuse |
| G4 Compiler | Translation fixtures, diagnostics and unsupported construct rejection | Silent semantic change or wrong output |
| G5 API/MCP | OpenAPI, schema, auth, protocol compatibility and security tests | Unauthenticated privileged action or protocol claim mismatch |
| G6 Models | Model manifest, license/hash, load/inference quality and resource limits | Missing license/provenance, wrong output or unsafe download |
| G7 UI/UX | Essential E2E workflows, accessibility and no dead controls | Broken critical flow or fake status |
| G8 Security | Threat model, dependency/secret scan, fuzz and path/auth tests | Unresolved critical/high security issue |
| G9 Packaging | Clean VM install/upgrade/uninstall and data-preservation | Installer failure or user data loss |
| G10 Cross-vendor | Named devices tested or clearly excluded from stable matrix | Marketing claim exceeds tested matrix |
| G11 Performance | Reproducible baselines and no unexplained severe regression | Performance claims not supported or regression beyond agreed budget |
| G12 Supply chain | SBOM, hashes, provenance and authorized signing where promised | Unverifiable/replaced artifacts or missing required signature |
| G13 Docs | README, API, models, limitations and release notes match behavior | Documentation materially misstates support |

**Defect policy:** zero known release-blocking P0/P1 defects, zero known data-loss/security-critical defects, and no untriaged crash/corruption reports in the release scope. Lower-severity issues must be triaged, documented and accepted by the release owner. “Zero bugs” cannot be mathematically guaranteed; the goal is measurable risk reduction and transparent residual risk.

### 20.1 Final release checklist

- [ ] V4 shared blockers are closed or explicitly scoped out with approval.
- [ ] V5 support matrix generated from test evidence.
- [ ] Full CI matrix passes on exact release commit.
- [ ] CPU-only and Vulkan profiles pass.
- [ ] Cross-vendor tests completed or limitations prominently stated.
- [ ] Security review and dependency/license review complete.
- [ ] All model weights are excluded from source release unless their licenses and size policy explicitly permit bundling.
- [ ] Installation/upgrade/rollback/uninstall verified on clean VM.
- [ ] Code signing performed with owner-authorized certificate where advertised.
- [ ] SBOM, checksums and provenance attached and verified.
- [ ] README and docs updated only after feature status is final.
- [ ] Changelog, tag, release notes and artifacts refer to the same commit.
- [ ] No release until required review/branch protection is satisfied.

---

## 21. Long-horizon agent sessions, 2-minute heartbeat and resumability

### 21.1 Reality and boundary

A local PowerShell loop can launch commands, write status and invoke an installed agent CLI. It cannot keep this ChatGPT conversation alive, guarantee infinite work, or send messages into this chat unless a separate authenticated automation/notification integration explicitly exists. Do not claim otherwise.

The requested two-minute interval is a **checkpoint/heartbeat**, not a requirement to rebuild the whole project every 120 seconds. Full builds are expensive and should be triggered by relevant source changes, pull requests or scheduled matrices.

### 21.2 Required heartbeat behavior

Implement or adapt a script such as `scripts/agent-session.ps1` with:

- a 120-second heartbeat interval;
- configurable maximum session duration and iteration budget;
- a process lock/PID file to prevent duplicate workers;
- stop-file and Ctrl+C handling;
- command timeouts and exponential backoff;
- durable session ID and last successful commit;
- append-only event log plus atomic JSON status file;
- resume from `docs/agent-scratchpad/SESSION.md`;
- no repeated full build when no relevant file changed;
- a final checkpoint on exit/crash/reboot;
- no secrets in command lines or logs.

At every heartbeat, record:

- ISO-8601 timestamp and session ID;
- active wave/task/branch/commit;
- last completed action;
- active process and current test/build status;
- new errors/blockers;
- next bounded action;
- whether the worker is idle, running, blocked or stopped.

### 21.3 Optional chat/notification bridge

A notification bridge may be added only if the agent runtime explicitly provides an approved connector, webhook or bot endpoint. The bridge must:

- be disabled by default;
- use secrets from the OS secret store/environment injection, not tracked files;
- send a concise status only when meaningful progress, a blocker or a release gate changes;
- avoid posting every heartbeat as spam;
- respect rate limits and user privacy;
- never send model prompts, source files, datasets or private logs by default.

Without a configured bridge, write the heartbeat to local files. Do not pretend a local log is a chat notification.

### 21.4 Bounded “limitless” operation

Use repeated resumable work sessions, not an unbounded uncontrolled process. Each session should have a defined budget (e.g. hours or a number of waves), then checkpoint and stop cleanly. The next session resumes from the scratchpad. Never start multiple build agents against the same working tree without an explicit coordination/lock protocol.

Inspect and preserve the existing `logs/limitless-loop.stop` behavior. Do not automatically launch the existing full build loop indefinitely. Refactor it only after understanding its current callers and documented semantics.

---

## 22. Agent scratchpad and durable memory

Use a dedicated `docs/agent-scratchpad/` folder. This is an engineering notebook, not a substitute for source-of-truth documentation. Scratchpad files are append-only for session logs where possible; promote resolved knowledge into permanent docs/ADRs and prune obsolete transient details during the final docs overhaul.

Required files:

- `SESSION.md` — current objective, wave, branch, commit, progress, next step and exact resume command.
- `DECISIONS.md` — resolved decisions with ADR links; do not duplicate full ADRs.
- `OPEN_QUESTIONS.md` — unresolved question register, owner dependency and due wave.
- `FAILURES.md` — reproducible bug/failure ledger with command, environment, logs, root cause, fix commit and regression test.
- `TEST_EVIDENCE.md` — exact test/build/benchmark records keyed by commit and machine profile.
- `RESEARCH_QUEUE.md` — paper/model/tool candidates, review status, source links and disposition.
- `AGENT_LOG.md` — timestamped concise progress checkpoints; never store secrets or private user data.

### 22.1 Session checkpoint template

```markdown
## YYYY-MM-DDTHH:MM:SSZ — session-id
- Branch / commit:
- Wave / issue:
- Working tree:
- Completed:
- Tests run (commands + result):
- New failures / blockers:
- Decision or ADR:
- Next bounded action:
- Resume command:
```

### 22.2 Failure ledger template

```markdown
## FAIL-YYYYMMDD-NNN — short title
- First seen on commit:
- Environment:
- Reproduction command/input:
- Expected:
- Actual:
- Logs/artifacts:
- Root cause:
- Fix commit:
- Regression test:
- Verification profiles:
- Status: open | fixed | cannot-reproduce | deferred
```

### 22.3 Evidence quality

Never write “works,” “fixed,” “SOTA,” “stable” or “all tests pass” without linking to a command, test record, commit and environment. Preserve failures, not just green results. If a hardware test is unavailable, state that it was not run.

---

## 23. Documentation overhaul — update README last

Once code and stable scope are agreed, update documentation in this order:

1. Architecture overview and layer boundaries.
2. Build prerequisites, reproducible build presets and developer setup.
3. Supported hardware/backend matrix and known limitations.
4. HCSIR/HCS-PIR and compiler/HCSPORT compatibility guide.
5. Runtime/C ABI reference and examples.
6. Model vault, model manifests, licenses and storage behavior.
7. LLM, image, video, audio and training user guides.
8. REST/OpenAPI and SDK examples.
9. MCP setup, protocol compatibility, tool catalog and security.
10. UI/UX workflows and screenshots generated from the actual release.
11. Benchmarks and methodology (with raw results/artifacts).
12. Security model, threat analysis, reporting and privacy behavior.
13. Release/install/upgrade/uninstall/rollback and troubleshooting.
14. Migration guide from previous releases.
15. README summary with feature matrix, getting started and links.

Use diagrams that match the actual code. Add a generated support matrix from machine-readable manifests/tests if feasible. Do not write promotional claims that exceed evidence. Include the brand line `made with love by hcsmedia and timfromhcs` in an appropriate project footer/credits location without making it replace licensing/attribution.

---

## 24. Definition of done for every task

A task is done only when all applicable items are true:

- [ ] The user problem and acceptance criteria are clear.
- [ ] The implementation matches existing architecture and compatibility rules.
- [ ] Error handling and resource ownership are explicit.
- [ ] Relevant tests exist, including a regression test for bug fixes.
- [ ] Tests run on the exact current commit; skipped tests are recorded honestly.
- [ ] Security/privacy implications are reviewed.
- [ ] Performance claims have reproducible measurements.
- [ ] Public API/ABI/model/format impact is documented.
- [ ] User-facing UI and documentation match actual behavior.
- [ ] Scratchpad and permanent docs are updated.
- [ ] No unrelated local changes were overwritten.
- [ ] Commit is scoped, descriptive and traceable.

The agent should prefer a smaller fully verified feature over a broad feature set that only works on the developer's machine.

---

## 25. Primary references and links

These are starting points, not permanent endorsements. Verify the current release and license before implementation.

### HCSUDA repository documents

- Repository: https://github.com/timfromhcs/HCSUDA
- V4 stable masterplan: https://github.com/timfromhcs/HCSUDA/blob/main/docs/MASTERPLAN_V4_STABLE.md
- V5 multimodal plan: https://github.com/timfromhcs/HCSUDA/blob/main/docs/PLAN_V5_MULTIMODAL.md
- Stable gate status: https://github.com/timfromhcs/HCSUDA/blob/main/docs/STABLE_GATE_STATUS.md
- Known limitations: https://github.com/timfromhcs/HCSUDA/blob/main/docs/KNOWN_LIMITATIONS.md
- SOTA landscape: https://github.com/timfromhcs/HCSUDA/blob/main/docs/design/SOTA_LANDSCAPE_2026.md
- Existing live agent coordination: https://github.com/timfromhcs/HCSUDA/blob/main/docs/AGENT_LIVE_CHANNEL.md

### Vulkan, SPIR-V and compiler

- Vulkan specification: https://registry.khronos.org/vulkan/specs/latest/html/vkspec.html
- Vulkan guide: https://docs.vulkan.org/guide/latest/
- SPIR-V specification: https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html
- SPIRV-Tools: https://github.com/KhronosGroup/SPIRV-Tools
- Vulkan validation layers: https://github.com/KhronosGroup/Vulkan-ValidationLayers
- MLIR SPIR-V dialect: https://mlir.llvm.org/docs/Dialects/SPIR-V/
- IREE: https://iree.dev/
- Radeon GPU Analyzer: https://gpuopen.com/rga/

### CUDA migration and portable GPU compute

- chipStar: https://github.com/CHIP-SPV/chipStar
- chipStar publication (2026): https://doi.org/10.1177/10943420261423001
- HIPIFY: https://github.com/ROCm/HIPIFY
- SYCLomatic: https://github.com/oneapi-src/SYCLomatic
- ZLUDA: https://github.com/vosen/ZLUDA
- LLVM: https://llvm.org/

### LLMs, training and quantization

- llama.cpp: https://github.com/ggml-org/llama.cpp
- Hugging Face Transformers: https://github.com/huggingface/transformers
- PEFT: https://github.com/huggingface/peft
- Diffusers: https://github.com/huggingface/diffusers
- QLoRA paper: https://arxiv.org/abs/2305.14314
- GPTQ paper: https://arxiv.org/abs/2210.17323
- AWQ paper: https://arxiv.org/abs/2306.00978
- SmoothQuant paper: https://arxiv.org/abs/2211.10438
- FlashAttention-2 paper: https://arxiv.org/abs/2307.08691
- FlashAttention-3 paper: https://arxiv.org/abs/2407.08608
- Unsloth: https://github.com/unslothai/unsloth

### FLUX, Wan and multimodal

- Black Forest Labs FLUX.2: https://github.com/black-forest-labs/flux2
- Hugging Face Diffusers documentation: https://huggingface.co/docs/diffusers/index
- Wan 2.2: https://github.com/Wan-Video/Wan2.2
- Wan 2.1: https://github.com/Wan-Video/Wan2.1
- ComfyUI: https://github.com/comfyanonymous/ComfyUI
- FFmpeg: https://ffmpeg.org/documentation.html
- VBench: https://github.com/Vchitect/VBench

### MCP and API

- MCP specification: https://modelcontextprotocol.io/specification/2026-07-28
- MCP changelog: https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/specification/2026-07-28/changelog.mdx
- MCP Streamable HTTP: https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/specification/2026-07-28/basic/transports/streamable-http.mdx
- OpenAPI specification: https://spec.openapis.org/oas/latest.html

### GitHub security and release integrity

- Protected branches: https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches/about-protected-branches
- Secure use of GitHub Actions: https://docs.github.com/en/actions/reference/security/secure-use
- Artifact attestations: https://docs.github.com/en/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations
- Dependency review: https://docs.github.com/en/code-security/concepts/supply-chain-security/dependency-review
- Secret scanning: https://docs.github.com/en/code-security/concepts/secret-security/about-alerts
- SPDX: https://spdx.dev/
- CycloneDX: https://cyclonedx.org/
- SLSA: https://slsa.dev/

---

## 26. Final instruction to the agent

Work in small verified waves. Begin with repository inventory, open-question mapping and SOTA source refresh. Keep the existing working architecture unless tests or measured evidence justify changing it. Fix real bugs before adding breadth. Every new model, kernel, translator feature, UI page, API route and MCP tool must be backed by an implementation, tests, resource limits, license review and honest support status.

Continue until the V5 release gates are satisfied or a concrete external blocker requires owner action. At every stop, leave the repository in a coherent state and write a precise resume checkpoint. Only then perform the final documentation/README overhaul, merge through the repository's protected workflow and publish a release from the exact tested commit. Never claim absolute buglessness, universal CUDA compatibility, universal Vulkan support or background work that the agent runtime cannot actually perform.
