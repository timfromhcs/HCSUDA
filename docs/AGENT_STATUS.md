# Agent status

Updated: 2026-11-30 (release candidate; Waves 0–13 implemented, only external blockers remain).
Limitless Work loop active: `docs/LIMITLESS_WORK_PLAN.md`, continuous build/test via
`scripts/loop-build-test.ps1`, 2-minute chat pulse.

## Environment (measured, not assumed)

| Item | Value |
|---|---|
| OS | Windows 11 Pro 10.0.26200 |
| CPU | AMD Ryzen 7 7735HS, 8C/16T |
| GPU | AMD Radeon(TM) Graphics (680M), device id 0x1681, integrated UMA |
| Driver | 32.0.21043.12001, Vulkan 1.4.315 |
| Vulkan loader | `C:\Windows\System32\vulkan-1.dll` |
| Vulkan SDK | 1.4.357.0 (`glslc`, headers) |
| Compiler | MSVC 19.44.35228 (VS 2022 Community 17.14) |
| CMake / Ninja | 4.4.0 / 1.13.2 |
| Qt | not installed |
| Inno Setup | not installed |
| WebView2 runtime | present |
| RAM / free disk | 32 GB / 233 GB (D:) |

## Wave status

| Wave | Scope | Status | Notes |
|---|---|---|---|
| 0 | Reconnaissance, project contract, build skeleton | **Done** | MSVC + Vulkan SDK verified; presets build |
| 1 | Core API + CPU reference backend | **Done** | 84 registered tests, all passing (81 in CPU-only build) |
| 2 | Vulkan discovery + diagnostics | **Done** | `hcsdoctor` reports real 680M caps/budget |
| 3 | Minimal Vulkan compute | **Done** | vecadd/scale/reduce/matmul verified vs CPU |
| 4 | HCSIR/HCS-PIR verifier + compiler path | **Done** | parser, verifier, CPU interpreter, GLSL lowering, generated SPIR-V executing on Vulkan; experimental program API |
| 5 | HCSFlow/HEvent/HCSGraph async | **Done** | async flows, HEvent, bounded linear HCSGraph; validation profile green; fence batches verified by stress tests |
| 6 | Math kernels + tuning | **Done** | reduce, matmul, scan, transpose verified on CPU + Vulkan; benchmark rows recorded; histogram/image primitives deliberately out of V1 scope |
| 7 | CUDA source migration (`hcsport`) | **Scope reduced** | scanner + one conformance-tested vecadd translation; PTX/CUBIN explicitly out of V1 (`docs/release/v1-scope.md`) |
| 8 | Model vault + GGUF (llama.cpp Vulkan) | **Scope reduced** | catalog/checksum/path safety tested; GGUF inference explicitly omitted from V1 (`docs/release/v1-scope.md`) |
| 9 | REST API + MCP server | **Done for V1 scope** | MCP stdio, local-only REST with token auth, OpenAPI 3.1 and settings endpoints; model/benchmark/translation endpoints out of V1 scope |
| 10 | Desktop UI | **Done for V1 scope** | local browser UI with live data + persisted settings; native Qt/WebView2 shell and screenshots explicitly out of V1 scope |
| 11 | Installer (one EXE) | **Done on reference machine** | native single EXE, silent per-user install, install/uninstall + same-version AND cross-version upgrade tested (INS-01..04); clean VM unverified |
| 12 | Stress/security/performance hardening | **Done for V1 scope** | stress/fuzz, 60-min soak, validation layers, secret scan and MSVC /analyze pass |
| 13 | Docs, CI, release candidate | **Partial** | OpenAPI, SBOM, scope doc, public repo pushed, `v1.0.0-rc.30` GitHub Release published; clean VM and signing still external |

## Implemented surface

* C ABI v1: init/shutdown, enumeration, `hcsGetDevice`, caps, memory budget, contexts,
  buffers, flows, kernels, dispatch, structured errors, version identity.
* CPU backend: scalar + AVX2/FMA with runtime CPUID gate, bounded thread use, deterministic
  clamping to the smallest bound.
* Vulkan backend: dynamic loader, capability probing (incl. subgroup size and memory budget),
  host-visible coherent buffers, compute pipelines, synchronous dispatch, device-loss mapping,
  and a bounded, device-fingerprinted on-disk `VkPipelineCache` configured via settings.
* Built-in kernels: `vecadd_f32`, `scale_f32`, `reduce_sum_f32`, `reduce_final_f32`,
  `matmul_f32`, `scan_f32`, `scan_add_offsets_f32` (global scan pipeline), `transpose_f32`,
  `histogram_u32` (256 bins, single workgroup), `matadd_f32`/`matsub_f32`/`matscale_f32` (row-major elementwise ops), `matvec_f32`.
* Tools: `hcsdoctor`, `hcsbench`, `hcscc`, `hcsport`, `hcsbridge-mcp`, `hcsbridge-rest`, native single-file setup; SPIR-V compiled at build time by `glslc` and embedded.
* HCSIR v1: bounded parser, verifier, CPU interpreter and versioned binary serialization
  with canonical round-trip and fuzz-tested deserialization for the elementwise subset
  (`load`/`store`/`add`/`sub`/`mul`/`fma`/`min`/`max`/comparisons/`select`/`branch`/`jump`),
  with `const` declarations and source-line diagnostics. Internal only — not in the C ABI.
* HCSCC: lowers verified HCSIR to GLSL 450 compute shaders (state-machine CFG, bounds
  checks, push constants); the build compiles the generated shader with `glslc`.
* Experimental program API: HCSCC-generated SPIR-V can be loaded into a Vulkan pipeline
  and dispatched. The CPU backend reports this as unsupported rather than decoding SPIR-V.
* Async HCSFlow: per-submission Vulkan command buffers, descriptor sets and fences; flows
  own in-flight work and support timeout-aware synchronize. HEvent is a flow-order marker
  backed by fence status; the CPU backend provides the same semantics synchronously.
* Experimental bounded HCSGraph: nodes added in topological order, dependencies must be
  earlier nodes, compile validates, run replays sequentially on one flow. No parallel DAG
  scheduling is claimed.
* Math kernels: exclusive chunked scan (256-lane workgroup scan with lane masking) and
  16x16 tiled transpose, each with a CPU reference and odd-size/boundary tests.
* Services: local-only REST with random bearer token, rate limit and settings persistence, MCP
  stdio with seven read-only tools (including safe model-catalog metadata), self-contained browser
  UI with live data.
* Tests: 182 HCS unit/integration tests plus an automated live-UI capture test (`hcs_ui_capture`),
  covering API contract, CPU/Vulkan correctness, memory caps, HCSIR accept/reject/serialize,
  generated GLSL + GPU execution, flows/events/graphs, scan/transpose, CUDA scan/translation,
  catalog/checksums, REST/MCP/UI, settings, stress/fuzz and installer gates.

## Verification summary

Validation layers are wired into `windows-validation` and pass with zero errors. Hosted CI passed
all seven jobs on commit c5f3d4c. On 2026-11-28 all three local profiles were re-verified green:
`windows-tests` 96/96, `windows-cpu-only` 93/93, `windows-validation` 96/96 with zero validation
errors. A process-wide REST rate limit (120 requests / 10 s, HTTP 429) was added and tested
(REST-06). `ctest` presets now exist for all profiles. `hcsport --convert` was exercised end-to-end
(PORT-04) and a real UI screenshot was captured from the live REST service (UI-04/UI-05). A bounded,
device-fingerprinted on-disk `VkPipelineCache` is now implemented and tested (VK-06), configured
through the existing settings value without changing the stable C ABI. HCSIR binary serialization
remains available (IR-21..23) but is not used as a runtime module cache.

## Remaining external blockers

See `docs/KNOWN_LIMITATIONS.md` and `docs/release/v1-scope.md`. Only external items remain:
clean-VM testing, code signing (no certificate) and cross-vendor hardware verification (only
Radeon 680M + CPU tested). The GitHub Release `v1.0.0-rc.30` was published with owner approval.
Cross-version upgrade is verified on the reference machine (INS-04).

## Current identity (2026-11-29)

Binary/CMake version is `1.0.0`; the published release candidate is `v1.0.0-rc.30`. Stable `v1.0.0`
is **not** claimed: code signing, a clean-VM install test and cross-vendor GPU verification remain
external blockers (A1-A3 in `docs/PLAN_NEXT_STABLE.md`). CUDA migration covers thirteen tested
elementwise source shapes, 1-D and row-major 2-D indexing, plus bounded binary inspection; CUBIN/SASS execution stays Unsupported.

## Review of the loop agent's slices (2026-11-29, this session)

Independently built and tested the remote branch (GCC 14, no Vulkan): **123/123 tests green**,
including the agent's `ptx_import.cpp`, `rest_server.cpp` scan route and their tests. Findings:

* **Fixed — PTX `mov.f32`:** the importer lowered `mov.f32` to `add x, zero`, which is not a bit
  copy (`-0.0 + 0.0 == +0.0`, and a NaN input would be canonicalized). It now aliases the source
  register. Regression PTX-04 fails on the old code and passes now.
* **Verified — REST scan:** auth, Origin check, rate limit and the 64 KiB body cap are all applied
  before the scanner. Added REST-10 so those shared guards cannot regress silently.
* **Reviewed — GGUF adapter (`hcsgguf`):** header-only inspection, `runnable:false`,
  `backend:not_configured`, `load()` fails closed with `HCS_E_UNSUPPORTED_FEATURE`. Correct and
  honestly scoped. I tried an extra "non-regular file" guard and removed it again: the test was not
  discriminating because `file_size()` already rejects the only real cases, so it would have been
  an unproven change.
* **Verified — documentation:** PTX is described as Experimental with an explicit opcode whitelist
  and no CUBIN/SASS claim; `docs/PLAN_NEXT_FRONT_2026.md` marks CUDA training/finetuning as out of
  scope with a reason. No overstated claim found.

## Portability cycle (2026-11-29, this session)

No branch diff existed: `kilo/cosmic-forge-vzp` and `main` were both at `27777fc` with a clean tree.
The CPU backend now builds with GCC/Clang as well as MSVC (guarded MSVC headers, portable aligned
allocation, GCC/Clang CPUID + OSXSAVE detection, per-function AVX2 target attribute). A `linux-cpu`
preset and hosted CI job were added. Real local evidence: configure + build + `ctest --preset
linux-cpu` = **117/117** HCS tests, zero failures (PORT-LX-01), with a new regression test for CPU
identity detection. Windows/Vulkan claims are unchanged and still rely on the reference-machine
evidence. The published release remains `v1.0.0-rc.30`: `gh` authentication is invalid, so no new
tag or GitHub Release was fabricated; Git's credential helper pushed the session branch and the
branch was fast-forward merged into `main` at `acda97a` after rebasing over the CI loop's commits.
Hosted CI on the merged tip later completed successfully: run `46292923235` (commit `4af9462`) passed all 9 jobs including the Linux portable CPU-only gate. Next-agent steps are in `docs/HANDOFF_PLAN.md`.

## 2026-11-30 — Agent C acting-lead status (main and peer agents offline)

* **Repository:** local `main` and `origin/main` both at `67939b2` (clean, pushed). It contains
  `9a60fcc` (PTX min/max/fma + strict version parsing), `adeeace` (MCP canonical integer IDs +
  `tools/call` argument-type validation) and `67939b2` (REST/MCP/settings/GGUF/translation input
  hardening plus honest docs). `gh` is authenticated as `timfromhcs`; repo remote is
  `https://github.com/timfromhcs/HCSUDA.git`. One open GitHub issue (#1, agent coordination).
* **Agents:** main / loop agent is offline; Agent A is offline. Its only `PENDING` instruction
  (2-D row-major translation edge cases) was taken over and completed by Agent C and is logged
  in `docs/AGENT_LIVE_CHANNEL.md`. Agent C has no `PENDING` blocks left; six consecutive scoped
  slices were completed and logged in `docs/AGENT_C_CHANNEL.md`.
* **README currency:** the badge (`v1.0.0-rc.31`), "198/198 native tests (Vulkan profile)",
  capability matrix, scope reductions and non-affiliation text still match the code and
  `docs/release/v1-scope.md`.
  No full-CUDA, CUBIN/SASS-execution or GGUF-inference claim was found.
* **Web/open-question check:** the MCP specification has a newer published revision
  `2026-07-28` that supersedes the pinned `2025-11-25` revision and removes the
  `initialize` handshake. V1 deliberately keeps `2025-11-25` for stdio client compatibility;
  the migration is recorded as a post-V1 decision in `docs/KNOWN_LIMITATIONS.md`.
* **Current local gates:** CPU-only   `build/agent-c`, `194 tests run, 0 failures`; Vulkan-enabled
  `build/agent-c-vk`, `198 tests run, 0 failures`; validation preset `windows-validation`,
  `198 tests run, 0 failures` with the Vulkan validation layer enabled; all `ctest` 2/2;
  `OPENAPI_PASS`, `SECRET_SCAN_PASS`. No commit, tag, EXE rebuild or release was published
  by this slice.
* **Remaining blockers unchanged:** signing certificate, clean-VM QA and cross-vendor GPU QA.
* **Hosted CI check:** run `46503186911` on `a77cdd0` (`origin/main`) completed **9/9 jobs
  success**, including the Linux portable CPU-only gate after the fixture was made portable.

## 2026-11-30 — V3.0.0-rc.1 Control Center, Train-from-Scratch, J-Space & GGUF Editor

* **Release candidate:** `v3.0.0-rc.2` (product version `3.0.0`).
* **V3.1 Control Center UI:** `src/api/rest/ui_page.cpp` upgraded to OLED-dark V3 Control Center.
* **V3.2 Train-from-Scratch:** `hcs::train::trainFromScratchRandomInit` + `hcsinfer train-scratch`
  (Xavier random init + synthetic curriculum, `76.68 ms` / 30 steps on Radeon 680M Vulkan).
* **V3.3 J-Space & GGUF Editor:** `src/inference/gguf_editor` + `hcsgguf --tensors` (`272` tensors
  inspected on `SmolLM2-135M-Q4_K_M.gguf`) + `JSpaceProjector` top-K SAE & activation steering.
* **Gates:** `windows-tests` **207/207** (2/2 CTest), `windows-cpu-only` **203/203** (2/2 CTest),
  `windows-validation` (2/2 CTest, zero Vulkan validation errors). Cloud: <https://hcsuda-webgpu-demo.vercel.app> (HTTP 200).
* **CUDA Compat & L40S Reference:** Expanded `include/hcsuda/hcsuda_cuda_compat.h` with
  `cudaMemcpyAsync`, `cudaGetLastError`, and the opt-in CUDA Driver API subset (`cuInit`,
  `cuDeviceGet`, `cuCtxCreate`, `cuMemAlloc`, `cuMemcpyHtoD`, `cuMemcpyDtoH`, `cuCtxSynchronize`).
  Recorded external NVIDIA L40S CUDA 12 reference in `benchmarks/baselines/nvidia-l40s-cuda12-reference.json`.

* **New module:** `src/memory/hdd_ram_buffer.h` / `src/memory/hdd_ram_buffer.cpp` implements
  `HddRamStreamBuffer` (bounded RAM ring/staging budget checked against `hostAvailableMemory()`,
  overflow-safe `quantizedByteSize()`, chunked HDD reads, live `F16`/`Q8_0`/`Q4_0` quantize &
  dequantize, and optional `hcsBuffer` staging), wired into `hcsinfer stream-quant` and
  `tests/unit/test_hdd_ram_quant.cpp`.
* **Fixed (`inference_runtime.cpp`):** resolved relative model/input/output paths with
  `std::filesystem::absolute` before invoking external tools (`llama-cli`, `sd-cli`,
  `whisper-cli`) whose working directory is the tool's binary folder.
* **Small-to-large model validation (`hcsinfer` on Radeon 680M Vulkan):**
  - `SmolLM2-135M-Q4_K_M.gguf` (`--max-tokens 16 --ctx 512`): Prompt `23.7 t/s`, Generation `88.8 t/s`.
  - `Qwen3-1.7B-Q4_K_M.gguf` (`--max-tokens 16 --ctx 512`): Prompt `34.0 t/s`, Generation `58.8 t/s`.
  - `hcsinfer stream-quant` (`--ram-mb 64 --fmt q4_0`): `SmolLM2-135M-Q4_K_M.gguf` (1 MiB chunk,
    `41.90 ms`, peak RAM 1 MiB); `Qwen3-1.7B-Q4_K_M.gguf` (2 MiB chunk, `56.28 ms`, peak RAM 2 MiB).
  - `hcsinfer train --steps 20`: `Vulkan` (`AMD Radeon(TM) Graphics`), `71.40 ms`.
