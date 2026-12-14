# Test matrix

Environment: Windows 11 Pro 10.0.26200, Intel Xeon E5-1620 (4C/8T), 15.93 GiB RAM,
NVIDIA Quadro P400 (Vulkan 1.4.312, driver 582.78) + Tesla P4 (TCC, compute),
MSVC (RelWithDebInfo) + MinGW lanes; measured 2026-12-14 for v17.0.0.

Run: `ctest --preset windows-tests --output-on-failure`
Last result: **23/23 CTest targets passed; 281 C++ tests passed, 0 failed** (2026-12-14, v17.0.0 final sweep on `feat/v29-platform-lane`: `windows-release` 23/23 targets (281 passed, 4 skipped, 285 selected in `hcs_tests`), `windows-cpu-only` 22/22; Rust workspace green incl. no-shim SKIP path. Historical: 2026-12-05, `10.2.0-rc.3`, `feat/v19-rust-cuda-clone`; V19 sweep: `windows-tests` 7/7 (252 passed incl. 4 new V19-006 bitwise tests), `windows-validation` 7/7, `windows-release` 7/7, `windows-cpu-only` 7/7, `linux-cpu` 2/2 (224 passed, 0 failed, GCC/WSL). Rust workspace: 48 tests green, `cargo clippy -D warnings` clean, `cargo fmt --check` clean. Real end-to-end: Rust FFI smoke dispatches built-in `vecadd_f32` through `hcsuda_shim.dll` on the Radeon 680M Vulkan device — 64/64 values correct. `check_crash_recovery.py` `CRASH_RECOVERY_PASS` and `check_cancel_timeout.py` PASS, 0 orphans. The runner selected 255 tests and skipped 3 cases (2 Windows symlink skips plus one filesystem-dependent symlink fixture). Previous 10.1.0 sweep (2026-12-05): `windows-tests` 248/251 (`7/7`), `windows-validation` 248/251 (`7/7`), `windows-release` 248/251 (`7/7`), `windows-analyze` 248/251 (`7/7`, Debug), `windows-cpu-only` 217/246 (`7/7`), `linux-cpu` 220/246 (`2/2`, GCC 15.2/WSL). Additional CTest targets: `hcs_c_abi_smoke` (strict C11 ABI consumer, 39 functions), `hcs_ui_capture`, `hcs_ui_a11y`, `hcs_ui_keyboard` (40 Tab presses), `hcs_ui_routes` (9 Studio tabs via CDP) and `hcs_ui_e2e` (interactive browser workflows + 200%-zoom + `390x844` mobile reflow). Plus `tests/reliability/check_crash_recovery.py` (`CRASH_RECOVERY_PASS`, 0 orphans) and `tests/scripts/test_pipeline_scripts.py` (`5/5 OK`).
Wave 2 6-profile sweep (`V9-065`): `windows-tests` **238/241** (7/7), `windows-cpu-only` **207/236** (7/7), `windows-release` 7/7, `windows-validation` 7/7 (`hcs_tests`, `hcs_c_abi_smoke`, `hcsbridge-rest`), `windows-analyze` 7/7 (`hcs_tests`, `hcs_c_abi_smoke`, `hcsbridge-rest`), and `linux-cpu` **210/236** (2/2). Commit-linked baseline logs are in `artifacts/v9/d4aae3e/tests/`.
The [session evidence](agent-scratchpad/TEST_EVIDENCE.md) records the exact profiles, commands and earlier Linux test results.
`V9-035` re-ran `linux-cpu` in Ubuntu WSL (CMake 4.2.3, Ninja 1.13.2, GCC 15.2.0): configure/build exit 0 and `ctest --preset linux-cpu` 1/1, 203 passed, 26 skips, 0 failures (229 selected); log in `artifacts/v9/d4aae3e/tests/linux-cpu.log`. The single `-Wparentheses` warning in `src/cli/args.h:78` was made explicit with parentheses and rebuilt with zero warnings.
`V9-038`/`V9-039` added `tests/fixtures/kernels/{vecadd_f32,reduce_sum_f32,matmul_f32}.manifest.json` (schema v1 with shape, precision, dispatch, backend coverage and limits) and `kernel_manifest_matches_registry`; JSON validity was checked with Python stdlib.
The bounded `scripts/agent-session.ps1` writes two-minute checkpoints and reuses the legacy build lock and stop file.

| ID | Test | Backend | Result | What it proves |
|---|---|---|---|---|
| API-09 | api_enumerates_builtin_kernels | C ABI | PASS | additive hcsEnumerateKernels reports 25 built-in kernels (re-verified with `hcsbench --list-kernels`, `total=25`), struct_size validation and small-buffer failure path |
| API-17 | `hcs_c_abi_smoke` + `scripts/check_c_abi_manifest.py` | strict C11 | PASS | Pure C11 consumer (`tests/unit/c_abi_smoke.c`, public headers only) compiled on MSVC `/std:c11` & GCC `-std=c11 -Werror`, exercises all 39 `hcs*` C ABI symbols + `struct_size` rejections + re-init; `C_ABI_MANIFEST_PASS api_version=1 functions=39` |
| INF-01 | image_request_validation_and_command_builder | inference runtime | PASS | `validateImageRequest` rejects strength outside [0,1] and `--strength` without `--init-img`; `buildImageCommand` emits `--init-img/--strength`, `--lora-model-dir`, `--vae-tiling`, `--diffusion-fa` only when requested; new regression, green on all profiles |
| INF-02 | agent_smoke_result_is_json_safe_and_fails_closed | inference runtime | PASS | 3-task smoke eval fails closed without a backend, escapes a quote in the model filename and labels itself `3-prompt-local-smoke-not-swe-bench`; new regression |
| INF-03 | process_argument_quoting_escapes_trailing_backslashes_and_quotes | inference runtime | PASS | Windows command-line quoting doubles backslashes only directly before a `"` and before the closing quote; old naive escaping turned a path ending in `\` (e.g. `C:\`) into an escaped closing quote and broke `llama-cli`/`sd-cli` invocations. Proven red with the old implementation, green with the fix |
| INF-04 | inference_adapters_fail_closed_on_missing_backends_and_digests | inference runtime | PASS | Missing external adapter binaries (`llama-cli`, `whisper-cli`, `sd-cli`, TTS ONNX) and mismatched model digests reject execution cleanly with structured error messages (`V9-065`) |
| INF-05 | inference_tts_timeout_kills_slow_child | inference runtime | PASS | Configurable `timeout_seconds` on `SttRequest` and `TtsRequest` terminates hung child processes on deadline and fails closed without hanging callers (`V9-065`) |
| DOC-02 | SOTA landscape research + masterplan | docs | PASS | `docs/design/SOTA_LANDSCAPE_2026.md` cites 2026 sources for local runtimes, CUDA portability layers and WebGPU; `docs/MASTERPLAN_V4_STABLE.md` defines the gates to stable `v4.0.0` including owner-only A1–A3 |
| WHEEL-01 | wheel build + isolated install from clean staged-index export (`V9-047`) | Python 3.14 / pip 26.2.2 | PASS | `pip wheel .\python --no-deps --no-build-isolation` built `hcsuda-9.0.0rc1-py3-none-any.whl`; isolated `--target` install imported from the target; `platform_info()` reported `package_version=9.0.0-rc.1, system=Windows, machine=AMD64, native_loaded=False`; Q8_0 roundtrip passed; METADATA now states pure-Python fallback; evidence `artifacts/v9/d4aae3e/python/wheel-smoke.md` |
| API-01 | version_identity | — | PASS | ABI version, error strings, unknown-code fallback |
| API-02 | init_requires_once | — | PASS | init/shutdown lifecycle, double-init rejected, idempotent shutdown |
| API-03 | enumerate_devices_reports_real_hardware | both | PASS | ≥1 device, CPU always present, non-empty names, non-zero ids |
| API-04 | invalid_arguments_are_rejected | both | PASS | null checks, caps query, base-compute bit |
| API-05 | kernel_lookup_is_strict | CPU | PASS | unknown kernel → `HCS_E_KERNEL_NOT_FOUND`, message + correlation id |
| API-06 | buffer_bounds_are_checked | CPU | PASS | upload/download/clear range validation |
| API-07 | dispatch_requires_matching_context | CPU | PASS | ABI size check, zero group count rejected, buffer arity |
| DOC-03 | `scripts/check-doc-consistency.ps1` + `tests/release/test_doc_consistency.ps1` | durable state | PASS | Current gate: `DOC_CONSISTENCY_PASS version=9.0.0-rc.1 tag=v9.0.0-rc.1 tests=238/241` and `DOC_GATE_REGRESSION_PASS`; regex updated to accept any CTest target count |
| DOC-01 | scripts/check-doc-consistency.ps1 | durable state | PASS (historical) | Historical check: version 4.0.0, tag v4.0.0-rc.2, 212/212 tests and artifact SHA-256 `21000b45…` agree across README, AGENT_STATUS, TEST_MATRIX, STABLE_GATE_STATUS, KNOWN_LIMITATIONS, RELEASE_NOTES and RELEASE_CHECKLIST |
| API-08 | scripts/check-openapi.ps1 | API contract | PASS | OpenAPI 3.1.0 parsed, version 1.0.0, 22 paths incl. 8 required endpoints, `/api/v1/studio/tts` and documented 429 rate-limit behaviour |
| API-13 | tests/api/test_rest_framing.py | loopback HTTP | PASS | HTTP framing, auth, origin/rate limits, experimental loopback MCP, translation jobs, and `OPENAPI_LIVE_ROUTES_PASS covered=22/22` (all 22 `openapi.json` paths + auth/400/403/405 checks over live sockets) |
| API-14 | tests/mcp/test_stdio.py + tests/mcp/test_sdk.py | MCP stdio | PASS | Framing, legacy and modern negotiation, official SDK 1.27.2, 12 tools |
| API-15 | tests/api/test_rest_framing.py (`mcp_http_local_client`) | MCP over local HTTP | PASS | Stdlib client performs discover/tools-list/tools-call with documented headers; `MCP_HTTP_LOCAL_CLIENT_PASS` |
| API-16 | test_rest_framing.py --with-sdk | Official SDK over local HTTP | SKIP | SDK 1.27.2 cannot negotiate the experimental 2026-07-28 header protocol; explicit SKIP, not a SDK PASS |
| CLEAN-01 | staged-index export to temp + `windows-tests --fresh` | clean file set | PASS | `git checkout-index -a` export without the two untracked toy models; configure/build exit 0, 25 shaders embedded, ctest 3/3 at `V9-046` (current 4/4) and 230/233 unit tests at that time (current tree 231/234 after later fixtures); MSB8029 warnings only because the export is under TEMP; evidence `artifacts/v9/d4aae3e/build/clean-export.md` |
| CV-02 | clean Vulkan out-of-tree build after CMake fixture refactor | full build | PASS | fresh `build/clean-verify-vk` (VS 17 2022 x64, RelWithDebInfo): 25 shaders + 2 HCSIR fixtures compiled by glslc, 2/2 CTest targets, 134/134 HCS tests, installer target built |
| CV-01 | clean out-of-tree build (re-run 2026-11-29) | full build | PASS | fresh `build/clean-verify` configure + build + `ctest -C Debug`: 25 shaders compiled by glslc, 2/2 CTest targets, 113/113 HCS tests. Build-Test-Fix: MSVC C4456 (shadowed loop variable) in hcsbench was corrected; final build emitted no warnings |
| ART-01 | scripts/check-artifact.ps1 | release artifact | PASS | installer SHA-256 matches published checksum, no secret-like patterns in binary, no static imports of `nvcuda.dll`/`nvrtc.dll`/`cudart64`/`vulkan-1.dll` (dumpbin inspected) |
| LEG-01 | license and SBOM presence (2026-11-28) | repository | PASS | LICENSE, NOTICE, THIRD_PARTY_NOTICES, SECURITY, CONTRIBUTING, CODE_OF_CONDUCT, CITATION all present and non-empty; `docs/release/sbom.json` parses with 5 components |
| WEB-01 | WebGPU/WASM browser demo | static site + WASM | PASS (WASM path) | WASM module (2398 bytes) exposes twenty-one kernel references; Node gate `test-wasm.mjs` passes all twenty-one; headless Chrome browser check passes via `?backend=wasm`; public Vercel alias serves index/app.js/kernel.wasm with 200 and a live headless `histogram_u32` run via URL params returned PASS; configurable params, JSON/CSV export, canvas visual and labelled race game. **WebGPU execution path is not verified by headless CI because no adapter is exposed there**; the page reports that explicitly and marks results FAIL/Not available rather than faking them. Explicitly a standalone demo |
| CPU-01 | cpu_vecadd_matches_reference | CPU | PASS | 1000 elements (non-multiple of 64), alpha 2.5, rel 1e-5 |
| CPU-02 | cpu_scale_matches_reference | CPU | PASS | 4096 elements, negative alpha |
| CPU-03 | cpu_reduce_matches_reference | CPU | PASS | 8 groups over 10000 elements, rel 1e-4 |
| CPU-04 | cpu_matmul_matches_reference | CPU | PASS | 37×31×29 odd dimensions, rel 1e-5 |
| CPU-05 | cpu_vecadd_large_parallel_run | CPU | PASS | 1 Mi element, thread-parallel AVX2 path |
| CPU-06 | cpu_rejects_undersized_buffers | CPU | PASS | no out-of-bounds writes, clamped to smallest bound |
| VK-07 | vulkan_dispatch_rejects_more_buffers_than_bindings | Vulkan | PASS | descriptor layout requests 4 bindings (Vulkan guaranteed minimum); dispatch with 5 buffers returns HCS_E_INVALID_ARGUMENT; validation layers clean |
| VK-01 | vulkan_device_report_is_truthful | Vulkan | PASS | caps sane; heap 9569.9 MiB, budget 9091.4 MiB reported by driver |
| VK-02 | vulkan_vecadd_matches_cpu_reference | Vulkan | PASS | 65536 elements vs double reference, rel 1e-5 |
| VK-03 | vulkan_reduce_matches_cpu_reference | Vulkan | PASS | 100000 elements, 64 groups, rel 2e-4 |
| VK-04 | vulkan_matmul_matches_cpu_reference | Vulkan | PASS | 64³ tiled matmul vs double reference, rel 1e-4 |
| VK-05 | vulkan_memory_cap_is_enforced | Vulkan | PASS | 4 MiB cap rejects 16 MiB allocation with `HCS_E_OUT_OF_MEMORY` |
| VK-06 | vulkan_pipeline_cache_persists_across_contexts | Vulkan | PASS | a context with a configured cache directory writes a bounded, device-keyed `hcs-pipeline-*.bin` blob; corrupt/stale files are rejected by magic/key/size checks. `hcsbench --cache-dir <temp>` wrote a real 16,260-byte blob |
| IR-01 | ir_vecadd_matches_reference | interpreter | PASS | 1000 invocations (not a multiple of `local_size`) match a double reference, rel 1e-5 |
| IR-24 | ir_min_max_use_ieee_fmin_semantics | interpreter | PASS | `min`/`max` follow IEEE 754 fmin/fmax and return the non-NaN operand; C++ std::min(NaN,1) would return NaN, so the CUDA `min(a,b)` translation is pinned to the documented semantics |
| IR-02 | ir_branch_and_select_execute | interpreter | PASS | `gt` + `branch` + constants; 3 blocks execute in source order, 257 invocations |
| IR-03 | ir_rejects_unknown_version | interpreter | PASS | `hcsir 2` → `HCS_E_UNSUPPORTED_API_VERSION`, diagnostic carries line 1 |
| IR-04 | ir_rejects_unknown_opcode | interpreter | PASS | unknown opcode → `HCS_E_UNSUPPORTED_FEATURE` |
| IR-05 | ir_rejects_undefined_value | interpreter | PASS | undefined operand → `HCS_E_INVALID_ARGUMENT` |
| IR-06 | ir_rejects_type_mismatch | interpreter | PASS | `add f32, u32` rejected; no implicit conversion |
| IR-07 | ir_rejects_missing_terminator | interpreter | PASS | block without terminator rejected |
| IR-21 | ir_glsl_lowering_emits_division | IR/GLSL | PASS | HCSIR \div\ verified and lowered to a real GLSL \/\ operator |
| IR-08 | ir_rejects_unknown_branch_target | interpreter | PASS | branch to non-existent label rejected |
| IR-09 | ir_rejects_oversized_source | interpreter | PASS | >1 MiB source → `HCS_E_SECURITY_POLICY` |
| IR-10 | ir_rejects_out_of_bounds_access | interpreter | PASS | 1024 invocations over 8 elements → `HCS_E_INVALID_ARGUMENT`, no OOB access |
| IR-11 | ir_rejects_unbound_buffer | interpreter | PASS | missing buffer binding rejected |
| IR-12 | ir_rejects_zero_and_huge_invocation_counts | interpreter | PASS | 0 is a no-op; 4M+1 → `HCS_E_SECURITY_POLICY` |
| IR-13 | ir_glsl_lowering_emits_compute_shader | lowering | PASS | emitted GLSL has the right local size, buffers, push constants, bounds checks and intrinsics |
| IR-14 | ir_glsl_lowering_is_deterministic | lowering | PASS | two lowerings of the same module are byte-identical |
| IR-15 | ir_glsl_lowering_rejects_barrier | lowering | PASS | barrier → `HCS_E_UNSUPPORTED_FEATURE`, no partial output |
| IR-16 | ir_glsl_lowering_rejects_uncompiled_module | lowering | PASS | uncompiled module / null output rejected |
| IR-17 | build-time generated shader compiles | `glslc` | PASS | `hcscc` lowers `tests/fixtures/ir/vecadd.hcsir`; `glslc --target-env=vulkan1.1 -O` produces SPIR-V during `cmake --build` |
| IR-18 | hcsir_generated_spirv_runs_on_vulkan | Vulkan | PASS | HCSCC-generated SPIR-V loaded via the experimental program API; 4096 invocations match the HCSIR reference within 2e-5 |
| IR-25 | build-time second HCSIR fixture (vecminmax) | \hcscc\ + \glslc\ | PASS | min/max/lowering module emits 1027-byte GLSL and compiles to SPIR-V during cmake --build; build fails on lowering regression |
| IR-19 | hcsir_program_rejects_invalid_spirv | Vulkan | PASS | bad magic → `HCS_E_SPIRV_INVALID`; unaligned/null input → `HCS_E_INVALID_ARGUMENT` |
| IR-21 | `ir_negative_diagnostics_carry_source_lines` | HCSIR verifier | PASS | Nine malformed IR cases (unknown opcode, undefined value, type mismatch, missing terminator, unknown branch target, invalid buffer name, duplicate buffer index, unsupported parameter type, unsupported buffer type) each return the documented code and `HCSIR line N: <reason>` diagnostics; no source change needed |
| IR-20 | hcsir_program_is_unsupported_on_cpu_backend | CPU | PASS | CPU returns `HCS_E_UNSUPPORTED_FEATURE` instead of pretending to decode SPIR-V |
| IR-21 | ir_serialization_roundtrip_preserves_semantics | IR | PASS | binary serialize → deserialize → serialize is byte-identical; both modules execute identically |
| IR-22 | ir_serialization_rejects_corrupt_modules | IR | PASS | bad magic, truncation, trailing bytes, version bump and null output rejected with correct codes |
| IR-23 | ir_deserialize_fuzz_is_bounded | IR | PASS | 200 seeded random byte strings accepted/rejected safely |
| FL-01 | flow_async_dispatches_and_event_wait | Vulkan | PASS | 8 async dispatches on one flow; event wait observes fence status before explicit sync; final output matches |
| FL-02 | flow_two_flows_are_independent | Vulkan | PASS | two flows with different alphas, synchronized in reverse order, both results correct |
| FL-03 | flow_event_timeout_and_validation | Vulkan | PASS | idle-flow event is immediately satisfied; null flow/event misuse rejected |
| FL-04 | flow_cpu_backend_completes_immediately | CPU | PASS | CPU flow/event complete synchronously with zero timeout |
| FL-05 | flow_event_wait_timeout_path | mock flow | PASS | a backend flow whose counter never advances yields `HCS_E_TIMEOUT` |
| FL-06 | device_loss_invalidates_context_and_rejects_stale_handles | runtime / mock backend | PASS | `HCS_E_DEVICE_LOST` from dispatch or flow sync/event wait invalidates owning `hcsContext`, fails closed on all subsequent buffer/flow/event/kernel/graph/program ops, and destroys stale handles safely |
| FL-07 | device_loss_allows_clean_recreation_and_reinit | runtime + Vulkan/CPU | PASS | after a lost context is destroyed and `hcsShutdown()`/`hcsInit()` runs, a fresh context on the real backend computes `vecadd_f32` cleanly |
| VAL-01 | full unit suite under validation layers | Vulkan + validation | PASS | `VK_LAYER_KHRONOS_validation` enabled explicitly; 96/96 tests, no validation errors |
| GR-01 | graph_runs_on_cpu_backend | CPU | PASS | 2-node linear DAG with dependency, replayed on a flow, both outputs verified |
| GR-02 | graph_runs_on_vulkan_backend | Vulkan | PASS | same DAG executes on the Radeon 680M and matches the CPU result |
| GR-03 | graph_rejects_invalid_dependencies | CPU | PASS | empty graph, future dependency, zero group count, >8 dependencies all rejected |
| GR-04 | graph_add_node_validates_context | CPU | PASS | null kernel/dispatch and null graph rejected |
| KREG-01 | kernel_registry_matches_documented_names | CPU | PASS | all 25 advertised built-in kernel names resolve through hcsKernelCreate; guards against stale documentation claims |
| KREG-02 | kernel_manifests_match_registry | CPU / JSON | PASS | all 25/25 built-in kernels (`tests/fixtures/kernels/*.manifest.json`) match `hcsEnumerateKernels`, dtype (`f32`/`u32`), `local_size_x` and verified CPU/Vulkan test IDs |
| KC-26 | scale_edge_cases_match_reference | both | PASS | `scale_f32` over prime `n=1009` with `-0.0`, subnormal `1e-40`, `+Inf`, `-Inf` on CPU and Vulkan |
| KC-27 | reduce_and_dot_singleton_and_prime_match_reference | both | PASS | `dot_f32` + `reduce_final_f32`, `reduce_max_f32`/`final`, `reduce_min_f32`/`final` on `n=1` singleton and prime `n=997` across 4 groups on CPU and Vulkan |
| KC-01 | scan_cpu_odd_size_matches_reference | CPU | PASS | n=10000, 64 chunks: exclusive prefix per chunk |
| KC-02 | scan_vulkan_odd_size_matches_reference | Vulkan | PASS | same input/shape on Radeon 680M matches the reference after the lane-mask fix |
| KC-03 | scan_single_element | both | PASS | n=1, groups=1 |
| KC-04 | transpose_cpu_odd_dimensions | CPU | PASS | 37x29 row-major transpose |
| KC-05 | transpose_vulkan_odd_dimensions | Vulkan | PASS | same odd dimensions on the GPU |
| KC-06 | transpose_single_element_and_tile_edge | both | PASS | 1x1 and 17x16 tile boundary |
| KC-07 | reduce_final_cpu_matches_reference | CPU | PASS | 37 partial sums vs double reference, rel tolerance 2e-4 |
| KC-08 | reduce_final_vulkan_matches_reference | Vulkan | PASS | same odd group count on Radeon 680M; generated SPIR-V validated by glslc and validation layers |
| KC-09 | global_scan_cpu_matches_reference | CPU | PASS | n=10001, 64 chunks, four-stage GPU-style pipeline matches a double exclusive prefix |
| KC-10 | global_scan_vulkan_matches_reference | Vulkan | PASS | same shape on Radeon 680M with glslc-validated `scan_add_offsets` SPIR-V |
| KC-11 | histogram_cpu_matches_reference | CPU | PASS | 5000 u32 values, all 256 bins match the host reference |
| KC-12 | histogram_vulkan_matches_reference | Vulkan | PASS | same data on Radeon 680M; single workgroup avoids bin-reset races, group count >1 is rejected |
| KC-13 | scan_chunk_larger_than_workgroup | both | PASS | n=10000, 4 groups → 2500-element chunks processed in ten 256-element blocks per workgroup |
| KC-14 | histogram_rejects_multiple_workgroups | both | PASS | `group_count_x=2` returns `HCS_E_INVALID_ARGUMENT` on CPU and Vulkan, matching the documented single-workgroup contract |
| KC-15 | matadd_cpu_matches_reference | CPU | PASS | 37x29 row-major elementwise add vs reference |
| KC-16 | matadd_vulkan_matches_reference | Vulkan | PASS | same odd dimensions on Radeon 680M, glslc-validated matadd.comp |
| KC-17 | matrix_sub_and_scale_match_reference | both | PASS | 17x13 matsub and matscale vs CPU reference; fixed a Vulkan binding bug where matscale wrote into the matsub output |
| KC-18 | matvec_matches_reference | both | PASS | 37x29 row-major matrix-vector product vs CPU reference, tolerance 2e-4 |
| KC-19 | gemm_matches_reference | both | PASS | 17x13x11 row-major GEMM with alpha=2/beta=0.5 vs double-precision host reference, tolerance 2e-3; fixed CPU push-constant offsets 16/20 to match the shader |
| KC-20 | dot_matches_reference | both | PASS | 1001-element dot product via four partials and reduce_final vs double-precision host reference, tolerance 5e-3 |
| KC-21 | reduce_max_matches_reference | both | PASS | 1001-element two-stage max reduction vs std::max_element on CPU and Vulkan |
| KC-22 | reduce_min_matches_reference | both | PASS | 1001-element two-stage min reduction vs std::min_element on CPU and Vulkan |
| KC-23 | clamp_matches_reference | both | PASS | 1001-element clamp to [-2.5, 3.5] vs host reference on CPU and Vulkan |
| KC-24 | binary_vec_kernels_match_reference | both | PASS | 1001-element sub/mul/div native kernels vs host reference on CPU and Vulkan |
| KC-25 | fill_and_copy_match_reference | both | PASS | 1001-element fill, copy and clear (fill with zero) verified on CPU and Vulkan |
| PORT-01 | hcsport_scan_reports_constructs_without_claiming_translation | scanner | PASS | line/column findings, manual vs unsupported, JSON states `translated:0` |
| PORT-02 | hcsport_rejects_binary_and_oversized_input | scanner | PASS | NUL bytes, >4 MiB, empty and null inputs rejected |
| PORT-03 | hcsport_plain_host_code_has_no_findings | scanner | PASS | plain C++ produces an empty report |
| PORT-04 | hcsport --convert CLI (manual, 2026-11-28) | CLI | PASS | `hcsport --convert tests/fixtures/cuda/vecadd.cu --output <temp>` emits a valid `hcsir 1` module with kernels/buffers/const/local_size |
| MV-01 | sha256_matches_known_vectors | model store | PASS | empty input, "abc", and split updates match FIPS vectors |
| MV-02 | model_vault_imports_and_persists_gguf | model store | PASS | GGUF v3 import, q4_k_m hint, SHA-256, persistence, removal |
| MV-03 | model_vault_rejects_unsafe_and_corrupt_inputs | model store | PASS | outside-root path, missing file, corrupt GGUF version, unknown format |
| MV-04 | model_vault_scan_detects_changes | model store | PASS | checksum and note updated after the file changes |
| MCP-01 | mcp_initialize_negotiates_protocol | MCP | PASS | protocol 2025-11-25, tools capability, server info |
| MCP-02 | mcp_notification_has_no_reply | MCP | PASS | notifications/initialized produces no stdout message |
| MCP-03 | mcp_tools_list_exposes_only_safe_read_only_tools | MCP | PASS | seven read-only tools; no shell/file/download tool |
| MCP-04 | mcp_tools_call_returns_real_runtime_data | MCP | PASS | status, device list and memory budgets from the live runtime |
| MCP-05 | mcp_rejects_unknown_methods_and_tools | MCP | PASS | -32601 for unknown method and unknown tool |
| MCP-06 | mcp_rejects_malformed_and_oversized_messages | MCP | PASS | -32600 for empty, missing method, deep nesting and >1 MiB |
| MCP-07 | mcp_list_models_returns_safe_metadata_only | MCP | PASS | registered tool returns \configured\/\models\ and never exposes filesystem paths; no model files are opened |
| MCP-08 | mcp_compatibility_report_is_static_and_safe | MCP | PASS | read-only tool returns the CUDA migration subset and explicit unsupported list; no file access or code execution |
| MCP-09 | mcp_inspect_model_never_exposes_paths | MCP | PASS | safe model_id lookup returns metadata only and no filesystem paths; unconfigured catalog fails closed |
| MCP-10 | mcp_distinguishes_parse_error_and_invalid_params | MCP | PASS | non-JSON input returns -32700 (parse error) instead of -32600, and `tools/call` without a `name` returns -32602 (invalid params) instead of -32601; unknown tool names still yield -32601 and valid traffic/notifications are unchanged (fails on the old code) |
| REST-01 | rest_health_is_public_and_local_only | REST handler | PASS | public health, nosniff header |
| REST-02 | rest_requires_random_bearer_token | REST handler | PASS | 64-hex unique token, deterministic mutation check, 401 on bad/missing token |
| REST-03 | rest_rejects_cross_origin_oversized_and_traversal | REST handler | PASS | 403 cross-origin, 413 >64 KiB, 400 traversal, 404 unknown routes |
| REST-04 | rest_returns_real_runtime_data | REST handler | PASS | device list and memory budget from live runtime |
| REST-05 | live loopback request (manual) | REST server | PASS | health=200, unauthorized=401, devices=200 with Radeon 680M + CPU |
| REST-06 | rest_rate_limits_requests_per_process | REST handler | PASS | 120 requests/window accepted, 121st → 429 `rate_limited`; window resets; pure callers unlimited; health stays 200 while exhausted |
| REST-09 | rest_translation_scan_is_authenticated_and_memory_only | REST | PASS | authenticated in-memory CUDA scan returns classification with no filesystem access; empty body rejected with 400 |
| REST-08 | rest_compatibility_endpoint_is_authenticated_and_static | REST | PASS | new /api/v1/compatibility route requires the bearer token and returns the static CUDA migration subset without file access |
| REST-07 | rest_models_endpoint_returns_safe_metadata | REST handler | PASS | authenticated `GET /api/v1/models` returns `configured`/`models` with no paths; unauthenticated request is 401; documented in OpenAPI. Live loopback smoke: health=ok, models.configured=false, models.count=0, unauthenticated=401 |
| PTX-01 | ptx_import_lowers_supported_scalar_subset | PTX importer | PASS | .version 7.0/.target sm_80 with add.f32/sub.f32 lowered to verified HCSIR and compiled |
| PTX-02 | ptx_import_rejects_unknown_and_malformed | PTX importer | PASS | empty/binary/no-version/unknown-version/opcode fail closed with no output |
| PTX-03 | ptx_import_rejects_unsupported_target | PTX importer | PASS | sm_100a rejected with actionable diagnostic |
| GGUF-01 | gguf_adapter_inspects_header_without_inference | GGUF adapter | PASS | header v3/272 tensors/30 metadata parsed; toJson reports runnable=false and backend=not_configured; load fails closed |
| GGUF-03 | gguf_adapter_scans_directory_with_checksums | GGUF adapter | PASS | bounded non-recursive scan emits SHA-256/header JSON, ignores non-GGUF and missing dir fails; real run over D:\\HCSUDA\\models verified 6/6 files |
| GGUF-04 | gguf_adapter_scan_does_not_follow_symlinks | GGUF adapter | PASS | a symlink inside the model directory is skipped, so the inventory cannot read or hash files outside the configured root; fails on the old code, skips cleanly where symlinks are unavailable |
| GGUF-02 | gguf_adapter_rejects_bad_and_missing_files | GGUF adapter | PASS | missing file=IO, bad magic/version=MODEL_CORRUPT |
| GGUF-03 | gguf_adapter_scan_keeps_distinct_names_for_control_characters | GGUF adapter | PASS | inventory JSON escapes control characters as `\t`/`\n`/`\uXXXX` instead of replacing them with spaces; four distinct model files no longer collapse onto one reported name (fails on the old code) |
| PTX-04 | ptx_import_mov_is_a_bit_copy | PTX importer | PASS | `mov.f32` aliases the source instead of emitting `add x, zero`; regression proof: the test fails with the old lowering (`-0.0 + 0.0 == +0.0`) and passes with the fix |
| REST-11 | rest_model_inspect_is_authenticated_and_path_scoped | REST | PASS | authenticated GET of configured model dir only; 401 without token, 409 unconfigured, 200 with SHA-256 inventory and runnable=false |
| REST-10 | rest_translation_scan_keeps_shared_security_guards | REST | PASS | the new `/api/v1/translation/scan` route still rejects path traversal in the target (400), a cross-origin browser request (403) and a >64 KiB body (413) before the scanner runs |
| REST-12 | rest_empty_token_fails_closed | REST | PASS | an unconfigured (empty) bearer token now returns 401 instead of skipping authentication entirely; the previous `if (!config.token.empty())` guard exposed every protected route without a token (fails on the old code) |
| REST-13 | rest_studio_tts_validates_auth_and_allowlist | REST | PASS | `POST /api/v1/studio/tts` enforces bearer auth (401), JSON validation (400), empty/oversized text rejection (400) and voice allowlist rejecting `../evil` (400); browser E2E verifies `"tts_mode":"neural"` via Kokoro-82M |
| TR-08 | translate_min_max_shapes_match_cpu_reference | translator | PASS | \min(a[i],b[i])\ and \max(...)\ lowered to HCSIR min/max, compiled and executed vs std::min/max over 257 elements |
| TR-01 | translate_vecadd_subset_produces_runnable_hcsir | translator | PASS | fixture → HCSIR → compile → interpreter over 1001 elements matches CPU reference |
| TR-02 | translate_fma_variant_uses_fma_opcode | translator | PASS | scalar-factor variant emits `fma` |
| TR-03 | translate_fails_closed_on_unsupported_constructs | translator | PASS | atomics/no-kernel/null input rejected with no partial output |
| TR-04 | translate_elementwise_shapes_match_cpu_reference | translator | PASS | vecsub/vecmul/vecdiv/vecscale/fma/axpby translated, compiled and executed vs CPU reference over 257 elements; operation field verified |
| TR-07 | translate_scalar_broadcast_shapes | translator | PASS | five broadcast forms (A+alpha, alpha+A, A-alpha, A*alpha, A/alpha) translated, compiled and executed vs CPU reference over 257 elements |
| TR-09 | translate_rejects_semantic_changing_guards | translator | PASS | `if (i <= n)`, `if (0) { ... }` and `if (flag) { ... }` are rejected instead of being silently dropped into an unconditional kernel; the documented `i < n` guard and the guard-free form still translate (fails on the old code) |
| TR-06 | translate_row_major_2d_kernel_flattens_index | translator | PASS | 2-D blockIdx.y/blockIdx.x kernel flattened to row-major HCSIR and executed vs CPU reference over 7x5 elements; index_model reported |
| BIN-01 | binary_inspect_rejects_invalid_and_oversized | binary inspector | PASS | null/empty/unknown inputs fail closed; >64 MiB rejected with `HCS_E_SECURITY_POLICY` |
| BIN-04 | binary_inspect_classifies_known_headers (ELF fields) | binary inspector | PASS | synthetic 64-bit ELF with e_machine 0x00B2 and embedded sm_80 token classified correctly; JSON exposes elf_class/elf_machine/sm_target |
| BIN-03 | binary_inspect_caps_embedded_payloads | binary inspector | PASS | 40 synthetic ELF/PTX payloads capped at 32 each; truncated ELF header classified as unknown without out-of-bounds read |
| BIN-02 | binary_inspect_classifies_known_headers | binary inspector | PASS | ELF/CUBIN, fatbin and textual PTX classified with version/target and `executable:false`; bounded embedded ELF/PTX counts verified on a synthetic fatbin; CLI JSON verified on synthetic `.ptx`/`.cubin` |
| UI-01 | rest_serves_self_contained_local_ui | UI | PASS | self-contained HTML with live data calls (dashboard, devices, memory, models, settings), no remote resources, explicit unavailable state |
| UI-02 | live browser UI fetch (manual) | UI + REST | PASS | GET /ui/ -> 200 text/html, 4381 bytes from the running service |
| INS-03 | `tests/installer/test_per_user_sandbox.ps1` | per-user sandbox | PASS | Two install cycles with `LOCALAPPDATA`/`APPDATA` redirected to TEMP; fake vault hash and sentinel preserved after reinstall and uninstall; `vulkan-1.dll` hash unchanged; evidence `artifacts/v9/d4aae3e/install/per-user-sandbox.md` |
| INS-01 | tests/installer/test_installer.ps1 | installer | PASS | staged install, file checks, installed hcsdoctor --json, uninstall, Vulkan loader intact (re-run 2026-11-29 on the rc.11 15-kernel build: INSTALLER_TEST_PASS) |
| INS-02 | full single-EXE setup run (manual) | installer | PASS | previous EXE (SHA-256 8A7C7857…337A9E) installed, installed `hcsdoctor --json` reported version 0.1.0 and 2 real devices; after the version bump the 1.0.0 EXE (43A875BA…32E) was rebuilt/scanned and `test_installer.ps1`/`test_upgrade.ps1` re-run PASS |
| INS-03 | tests/installer/test_upgrade.ps1 | installer | PASS | in-place reinstall keeps user files, binaries still run, uninstall removes only HCSUDA files (re-run 2026-11-29 on the rc.11 build: UPGRADE_TEST_PASS) |
| INS-04 | cross-version upgrade (manual, real EXEs) | installer | PASS | setup built from commit b81457e installed first, current setup upgraded it; user sentinel preserved, upgraded hcsdoctor reports real devices, uninstall clean |
| SEC-03 | `scripts/check_supply_chain.py` + `check-secrets.ps1` + `check-artifact.ps1` | repository / artifact | PASS | CycloneDX 1.5 with 5 components, 6 notice files, secret scan 311 tracked files, installer SHA-256 + forbidden-import scan; only allowed tracked binary is `webgpu-demo/kernel.wasm` after untracking two toy-model `.bin` files (local copies preserved) |
| SEC-02 | `model_vault_catalog_rejects_dotdot_with_verified_flag` + `model_vault_add_rejects_symlink_outside_root` | model vault | PASS / SKIP | `..` catalog path with forged verified/runnable flags dropped before `scan()`, outside file preserved, forged remove rejected; symlink variant skipped where filesystem forbids symlinks (passed on Linux WSL). Evidence: `artifacts/v9/d4aae3e/security/model-vault-paths.md` |
| SEC-01 | scripts/check-secrets.ps1 | repository | PASS | all tracked files scanned (2026-11-29), no credential patterns in code (dummy tokens only in docs/tests) |
| REL-02 | `tests/reliability/check_cancel_timeout.py` | loopback REST + MCP stdio | PASS | 8 bounded 62,400-byte jobs queued, target DELETE → 202, final state `cancelled`, unknown job 404, MCP stdio exit 0, 0 orphan processes; 5s socket timeout |
| SOAK-05 | `tests/reliability/soak_local_apis.ps1` (bounded, 20 cycles) | loopback REST + MCP stdio | PASS | 20 REST server lifecycles x 3 health requests (all 200), 10 MCP stdio sessions (all pass), 0% working-set growth against last-10 median; raw JSON `artifacts/v9/d4aae3e/reliability/local-api-soak.json` |
| SOAK-01 | 60-minute bounded soak | Vulkan | PASS (stability) | 1610 iterations, 0 failures; all vecadd samples verified. Median vecadd drifted 0.12 ms -> 0.37 ms with outliers to 15.5 ms; cause not diagnosed (thermal/system load), so no performance claim is made |
| SOAK-02 | `scripts/soak.ps1` reproducible bounded soak | Vulkan | PASS | 1-min smoke: 24 iterations, 0 failures. Full 60-min run: **1418 iterations, 0 failed runs, 0 unverified rows** (`logs/soak-20261128-123740.log`, `.summary.json`). Command: `powershell -File scripts\soak.ps1 -Minutes 60 -Device 0` |
| SOAK-03 | rc.15 regression soak (2 min, bounded) | Vulkan | PASS | 46 iterations, 0 failed runs, 0 unverified rows on the 21-kernel build (`logs/soak-20261129-104239.log`, `.summary.json`). Command: `powershell -File scripts/soak.ps1 -Minutes 2 -Device 0` |
| CI-01 | hosted GitHub Actions runs `46526542600` (CI, 9/9 jobs) and `46526542620` (Python Wheels, 3/3 jobs) on commit `0137462` | CI | PASS | both `completed success` on the commit that contains this cycle's code and docs; CI includes Vulkan tests, validation layers, CPU-only, Linux portable gate, installer, static analysis, contract gates and WASM; wheels built on Windows, Ubuntu and macOS. `46522549795` (9/9 on `3d9516f`) and older runs are historical. URL https://github.com/timfromhcs/HCSUDA/actions/runs/46526542600 |
| CI-02 | hosted CI for the review cycle (runs 713-736) | CI | PASS | every commit from the portability/Vulkan/REST/MCP/translator review cycle is green on hosted CI, including the Windows x64 matrix, CPU-only, validation layers, installer+artifact scan, contract gates, WASM gate, MSVC /analyze and the Linux portable CPU-only job; verified on the public Actions page, not assumed |
| SA-01 | windows-analyze preset (MSVC /analyze) | static analysis | PASS | zero warnings in project-owned core code after heap-allocating the SHA-256 file buffer |
| SET-01 | settings_defaults_are_safe | settings | PASS | safe defaults: auto backend, no cap, port 8710, no telemetry/start-on-login |
| SET-02 | settings_persist_and_reset | settings | PASS | JSON persist/reload for 5 fields plus reset to defaults |
| SET-03 | settings_reject_invalid_values | settings | PASS | invalid policy/port/threads/theme/prefetch and traversal paths rejected atomically |
| SET-04 | settings_recover_from_corrupt_file | settings | PASS | corrupt stored settings → error + defaults |
| SET-06 | settings_save_is_atomic_and_keeps_previous_file_on_failure | settings | PASS | save() replaces the file atomically and leaves no `.tmp`; the previous version removed the target before renaming, so a failed rename destroyed the only copy (fails on the old code). Same defect fixed in the model-vault catalog writer |
| SET-05 | rest_settings_roundtrip_and_validation | REST | PASS | authenticated GET/POST/reset with 400 on invalid values |
| UI-03 | settings controls in local UI | UI | PASS | Save/Reset buttons wired to the real settings endpoints |
| UI-04 | real console screenshot (manual, 2026-11-28) | UI + REST | PASS | headless Chrome captured `docs/screenshots/ui-dashboard.png` from a live server; shows real Radeon 680M + CPU devices, queried memory budgets and persisted settings |
| UI-06 | `hcs_ui_keyboard` CTest target (CDP Tab traversal, dependency-aware skip) | live UI 1280x900 | PASS | 40 bounded Tab presses; 26 distinct focusable controls, all with accessible names, `solid` outlines and in-viewport bounds; `artifacts/v9/d4aae3e/accessibility/keyboard-traversal.json` |
| UI-07 | `hcs_ui_routes` CTest target (CDP 6-tab route sweep, dependency-aware skip) | live UI 1280x800 | PASS | All 6 Studio tabs clicked via CDP, live hydration checked (`#error` empty), `aria-pressed` and visible panels verified, 6 PNGs saved & inspected; `artifacts/v9/d4aae3e/screenshots/route-sweep.json` |
| UI-08 | `hcs_ui_e2e` CTest target (CDP interactive workflows + 200%-zoom reflow, isolated APPDATA) | live UI 1280x800 & 640x400@2x | PASS | Overview refresh, Studio autofit/image-edit/QLoRA/TTS, CUDA positive+job+negative fail-closed, 12-tool MCP table, Settings save/reload/reset, and 200%-zoom reflow (`scrollWidth=640 <= innerWidth=640`); `artifacts/v9/d4aae3e/screenshots/e2e/e2e-workflows.json` |
| UI-05 | `hcs_ui_capture` (CTest) | UI + REST | PASS | automated test starts the local service on a free loopback port, captures the live console with headless Chrome/Edge, validates PNG signature and >=10 KB; skips cleanly when no browser is installed. 2/2 CTest targets pass in both `windows-tests` and `windows-cpu-only` |
| STR-01 | stress_repeated_cpu_dispatch_reuses_buffers | CPU | PASS | 2000 synchronous dispatches reusing the same buffers |
| STR-02 | stress_async_flow_many_submissions | Vulkan | PASS | 500 async submissions on one flow, chunked fence wait, verified output |
| STR-03 | fuzz_bounded_parsers_reject_random_input | parsers/API | PASS | 200 seeded random inputs through HCSIR, scanner, MCP and REST handlers |
| PORT-LX-01 | portable CPU-only build + CPUID regression | GCC 14 / Linux | PASS | `cmake --preset linux-cpu`, full build, `ctest --preset linux-cpu` and 117/117 HCS tests green; fixed MSVC-only `<intrin.h>`/`<malloc.h>`/`_aligned_malloc` usage, added GCC/Clang CPUID + OSXSAVE detection and per-function AVX2 target attribute; `hcsdoctor --json` now reports a real CPU vendor/brand instead of "Generic x86-64 CPU"/"Unknown"; new regression test `cpu_device_reports_queried_identity` fails before and passes after the fix; an extra `-Wall -Wextra -Werror` build exposed and fixed an unused `mib()` helper in `hcsbench`, then passed clean |

## Not yet covered (explicit gaps)

| Area | Status | Planned wave |
|---|---|---|
| HCSIR parser/verifier/interpreter | **tested** (IR-01..IR-12) | 4 |
| Async flows, events and linear HCSGraph DAGs | **tested** (FL-01..05, GR-01..04) | 5 |
| Scan and transpose | **tested** (KC-01..KC-06) | 6 |
| CUDA source scan + six-shape elementwise translation incl. 2-D indexing and binary inspection | **tested** (PORT-01..03, TR-01..06, BIN-01..02) | 7 |
| PTX textual importer | **Experimental** scalar subset implemented and tested (PTX-01..04); generic PTX and CUBIN/SASS unsupported | 7 |
| Model catalog / checksum / path safety | **tested** (MV-01..04); `hcsinfer` adapter is experimental (INF-01/02), storage stays `runnable:false` in the stable catalog | 8 |
| MCP stdio protocol conformance | **tested** (MCP-01..09) | 9 |
| Browser UI served locally | **tested** (UI-01..05); automated capture exists but needs a browser at runtime | 10 |
| Installer staged + reference-machine install/uninstall + in-place and cross-version upgrade | **tested** (INS-01..04); clean VM still not tested | 11 |
| SOAK-04 | rc.29 regression soak (2 min, bounded) | Vulkan | PASS | 37 iterations, 0 failed runs, 0 unverified rows with the 36-row benchmark set (`logs/soak-20261129-140752.log`, `.summary.json`) |
| Stress/fuzz (2000 CPU, 500 GPU submissions, 200 fuzz inputs) + 60-min soak | **tested** (STR-01..03, SOAK-01) | 12 |
| Intel/NVIDIA Vulkan hardware | **not verified** | requires hardware |
| Vulkan validation layers run | **PASS** via `ctest --preset windows-validation` (212/212 tests, `VK_LAYER_KHRONOS_validation` explicitly enabled, zero errors) | 5 |

| BENCH-09 | `scripts/check_bench_table.py` | README vs raw JSON | PASS | `BENCH_TABLE_PASS rows=8`; README table exactly equals `scripts/generate_v9_bench_table.py` output from V9 raw baselines; speedup label corrected to CPU/Vulkan and timing labelled `wall_clock_submit_and_wait` |
## Benchmark evidence

Commands (exact):

```
build\windows-tests\RelWithDebInfo\hcsbench.exe --device 0 --reps 25 --warmup 5
build\windows-tests\RelWithDebInfo\hcsbench.exe --device 1 --reps 25 --warmup 5
```

Results: see `README.md` and `benchmarks/baselines/radeon680m-2026-11-25.json`.
`matvec_f32` and `gemm_f32` (2026-11-29, `--mat 256 --reps 5 --warmup 2 --json`) are recorded with
full methodology in `benchmarks/baselines/radeon680m-2026-11-29-matvec.json` and
`radeon680m-2026-11-29-gemm.json`; all four rows are `verified:true`. Build-Test-Fix: the first GEMM
benchmark run failed because `beta=0.5` accumulated C across warmup/repetition dispatches while
the reference assumed one update; `beta=0` makes the benchmark idempotent and the ignored
`--mat-size` flag was corrected to `--mat`. hcsbench exports summary statistics only, so no
per-repetition raw samples exist for this build.
`dot_f32`, `fill_f32` and `copy_f32` were added later; their methodology is in
`benchmarks/baselines/radeon680m-2026-11-29-dot.json` and
`radeon680m-2026-11-29-fill-copy.json` and `radeon680m-2026-11-29-clamp.json` and `radeon680m-2026-11-29-binary-vec.json` and `radeon680m-2026-11-29-matrix-elementwise.json`, all rows `verified:true`. The current `hcsbench --list-kernels` prints 25 built-in kernels (`total=25`); the exact number of emitted benchmark rows depends on the selected workloads and must be read from the run, not assumed.
Post-change smoke on 2026-11-28 (`--reps 5 --warmup 2 --json`): all six rows report
`verified:true`. This required two fixes: a `std::max` float/double deduction error in the new
verification helper, and an invalid benchmark configuration for `scan_f32` (groups=256 on
1 Mi elements exceeded the kernel's 256-elements-per-chunk limit; now `groups=ceil(n/256)`).
Vecadd samples are verified against a host double-precision reference on every run.
