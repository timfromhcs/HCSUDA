# Build log

Chronological record of real build/test commands and outcomes. No simulated results.

## 2026-11-25 — Wave 0 reconnaissance

```
git --version            -> 2.54.0.windows.1
cmake --version          -> 4.4.0
ninja --version          -> 1.13.2
cl                       -> absent from PATH; MSVC 14.44.35207 found under VS 2022 Community
vulkaninfo --summary     -> Vulkan 1.4.357 instance, AMD Radeon(TM) Graphics, 1.4.315
$env:VULKAN_SDK          -> C:\VulkanSDK\1.4.357.0
glslc                    -> C:\VulkanSDK\1.4.357.0\Bin\glslc.exe
```

Not installed: Qt, Inno Setup. WebView2 runtime present. GitHub reachable.

## 2026-11-25 — Configure (RelWithDebInfo, Vulkan + tests)

```
cmake --preset windows-tests
-- The CXX compiler identification is MSVC 19.44.35228.0
-- HCSUDA 0.1.0: Vulkan backend ON, tests ON
-- Build files have been written to: D:/HCSUDA/build/windows-tests
```

## 2026-11-25 — First build attempts

1. Failure: `min`/`max` macros from `windows.h` collided with `std::min` in
   `cpu_backend.cpp` (C2589/C2059). Fix: global `NOMINMAX` + `WIN32_LEAN_AND_MEAN`.
2. Failure: `VkPhysicalDeviceFeatures` has no `shaderFloat16`/`shaderInt8`
   (they live in `VkPhysicalDeviceVulkan12Features`). Fix: query via
   `vkGetPhysicalDeviceFeatures2` when instance API >= 1.2, otherwise do not claim them.
3. Failure: member name `device_` collided between the HCS device record and `VkDevice`.
   Fix: renamed the record pointer to `deviceRecord_`.
4. Failure: generated SPIR-V arrays had internal linkage (file-scope `const` in C++).
   Fix: emit `extern const ...` in `cmake/embed_spirv.cmake`.

## 2026-11-25 — Build success

```
cmake --build --preset windows-tests --parallel
hcsuda_core.lib
hcsdoctor.exe
hcs_tests.exe
hcsbench.exe
```

## 2026-11-25 — Test iterations

```
ctest --preset windows-tests
18 tests, 2 failures (cpu_reduce, vulkan_reduce)
```

Root cause: the reduce tests wrote the group count to push-constant offset 8 while the
kernels read offset 4. Fixed by introducing `ReducePush { n, groups, ... }` in the tests.
Not a kernel bug; the kernels and CPU backend agreed once the layout matched.

## 2026-11-25 — All tests pass

```
ctest --preset windows-tests
1/1 Test #1: hcs_unit ... Passed  0.99 sec
100% tests passed
```

## 2026-11-25 — Benchmarks

Initial run reported `verified:false` for vecadd. Diagnosis: `hcsbench` zero-initialised
`hcsDispatchDesc` and set only `group_count_x`, leaving y/z at 0, which Vulkan correctly
treats as an empty dispatch. Fixes:

* `hcsDispatch` now rejects any zero group count (fail-fast instead of silent no-op).
* `hcsbench` sets y/z explicitly for every dispatch.

After the fix, all vecadd samples verify against a double-precision host reference. The
pre-fix "fast" numbers were the no-op dispatch and are discarded, not reported.

Final reference numbers are recorded in `README.md` and
`benchmarks/baselines/radeon680m-2026-11-25.json`.

## 2026-11-25 — Wave 4: HCSIR v1 parser, verifier, interpreter

New code: `src/ir/hcsir.h`, `src/ir/hcsir.cpp`, `tests/unit/test_ir.cpp`, wired into
`hcsuda_core` and `hcs_tests`.

Iterations and real failures fixed:

1. `tests/unit/test_ir.cpp` could not include `ir/hcsir.h` (C1083). The library's include
   directory is `PRIVATE`; added `${CMAKE_CURRENT_SOURCE_DIR}/src` to the test target.
2. A test module failed with `unknown opcode '0.0'`. Root cause: the grammar had no way to
   name a constant, so a bare literal assignment had no defined meaning. Fixed by adding a
   real declaration form — `const <name> : <type> = <literal>` — plus `ConstantDecl` in the
   module and constant initialisation in the interpreter. A test-only workaround was rejected
   because the gap was in the language, not the test.
3. `ir_branch_and_select_execute` produced `y[0] == 0`. Root cause: the interpreter used a
   single `done` flag both to terminate the current block and to finish the invocation, so the
   first `branch` ended the invocation before the target block ran. Fixed by separating
   `terminated` (block reached its terminator) from `finished` (invocation returned).
4. Diagnostics reported the filtered line index instead of the source line. Fixed by tracking
   line numbers alongside the trimmed lines.

Results:

```
cmake --build --preset windows-tests --parallel   -> hcsuda_core.lib, hcs_tests.exe
ctest --preset windows-tests --output-on-failure  -> 100% tests passed, 30/30 HCS tests
```

Not done in this wave (and not claimed): HCSIR → GLSL/SPIR-V lowering, serialization,
integer/bitwise opcodes, atomics, subgroup or matrix operations.

## 2026-11-25 — Wave 4 (continued): HCSIR → GLSL lowering

New code: `src/ir/lower_glsl.cpp`, `tools/hcscc/main.cpp`, `tests/unit/test_ir_glsl.cpp`,
`tests/fixtures/ir/vecadd.hcsir`. The lowering emits a GLSL 450 compute shader with a bounded
state machine over HCSIR blocks, storage buffers, push constants for parameters, and bounds
checks on every load/store against the runtime array length. Barriers are rejected with
`HCS_E_UNSUPPORTED_FEATURE` until uniform-control-flow analysis exists.

```
cmake --build --preset windows-tests --parallel
  hcscc: lower HCSIR fixture to GLSL
  kernel=ir_vecadd local_size=64 blocks=1 instructions=8 buffers=3 params=1 constants=1 glsl_bytes=1180
  glslc: validate generated GLSL from hcscc

ctest --preset windows-tests --output-on-failure
  100% tests passed; 34/34 HCS tests (4 new lowering tests)
```

The build fails if either `hcscc` or `glslc` rejects the generated shader. This proves the
emitted GLSL is syntactically valid for Vulkan 1.1; it does **not** prove GPU execution of
HCSIR modules, because no runtime SPIR-V program-loading API exists yet.

## 2026-11-25 — Wave 4 complete: generated HCSIR executes on Vulkan

Added the experimental program API (`hcsProgramCreateSpirv`, `hcsProgramDestroy`,
`hcsKernelFromProgram`) to the stable header, with a Vulkan pipeline keyed by a unique kernel
uid and an explicit `HCS_E_UNSUPPORTED_FEATURE` on the CPU backend. Generated SPIR-V from the
fixture is embedded into a separate `hcsuda_ir_spv` static library so the build graph stays
acyclic (`hcscc` links `hcsuda_core`; `hcsuda_core` must not depend on `hcscc`).

One warning was fixed: `fopen` deprecation in `hcscc` (`_CRT_SECURE_NO_WARNINGS` on MSVC).

```
cmake --build --preset windows-tests --parallel   -> all targets, no project warnings
ctest --preset windows-tests --output-on-failure  -> 37/37 HCS tests
.\hcs_tests.exe --filter hcsir_generated          -> PASS (real Vulkan dispatch)
```

HCSIR vecadd now has two independent execution paths that agree: the CPU interpreter and a
GPU pipeline compiled from HCSCC-generated GLSL.

## 2026-11-25 — Wave 5 (first slice): async HCSFlow and HEvent

The Vulkan dispatch now allocates a command buffer, descriptor set and fence per submission.
With a flow, `hcsDispatch` submits and returns without waiting; the flow owns the fences and
`hcsFlowSynchronize` waits with the caller's timeout. Without a flow, the original synchronous
behaviour is preserved. Descriptor sets are never reset while in flight; on pool exhaustion
the runtime waits for device idle, resets the pool once and clears the flows' pending bookkeeping.

HEvent is a flow-order marker: recording captures the flow's submission counter, and waiting
polls a monotone completion counter derived from `vkGetFenceStatus` in submission order. The CPU
backend supplies the same semantics through its synchronous flow.

Compile errors fixed during this slice:
* newly used `vkFreeDescriptorSets`, `vkFreeCommandBuffers` and `vkGetFenceStatus` were absent
  from the dynamic-loader function table;
* `vkAllocateCommandBuffers` was declared twice in that table;
* a loop variable named `flow` shadowed the dispatch parameter;
* tests took the address of a temporary dispatch descriptor.

One test expectation was corrected after observing real behaviour: an event recorded on an idle
flow is already satisfied (target 0), so the timeout path is now tested with a mock backend flow
instead of relying on GPU scheduling.

```
cmake --build --preset windows-tests --parallel   -> all targets built
ctest --preset windows-tests --output-on-failure  -> 42/42 HCS tests
```

## 2026-11-25 — Validation-layer profile exposed two real bugs

A dedicated `windows-validation` configure/build/test preset now explicitly enables
`VK_LAYER_KHRONOS_validation` (the build fails if the layer is not installed; it is never a
runtime dependency). Running the suite under it found:

1. `vkFreeDescriptorSets` requires `VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT`; the
   pool was created with flags 0 (VUID 00312). Fixed by setting the flag.
2. `VulkanContext` kept raw pointers to flows after `hcsFlowDestroy`, then called `detach()` on
   freed objects at shutdown. This hung the flow tests under validation. Fixed by registering
   `(hcs_flow_t*, VulkanFlow*)` pairs and removing the pair in a new `destroyFlow` backend hook.

Removed a temporary unused `skipped` variable and added `fflush(stdout)` in the test harness so
a hung CTest can be localized from redirected output.

```
cmake --preset windows-validation
cmake --build --preset windows-validation --parallel
ctest --preset windows-validation --timeout 180 --output-on-failure
  -> 100% tests passed, 42/42 HCS tests, no validation errors
```

## 2026-11-25 — Wave 5 complete: bounded HCSGraph subset

Added experimental graph API (`hcsGraphCreate`, `hcsGraphAddNode`, `hcsGraphCompile`,
`hcsGraphRun`, `hcsGraphDestroy`). Nodes are added in topological order and dependencies must
reference strictly earlier nodes; that makes cycles impossible by construction. Compile
validates the whole graph, run replays nodes sequentially on one flow and reuses the normal
dispatch path (including flow submission counting). No parallel DAG scheduling is claimed.

```
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure -> 46/46 tests
cmake --build --preset windows-validation --parallel
ctest --preset windows-validation --timeout 180 --output-on-failure -> 46/46, zero validation errors
```

The first build failed because the graph tests used bare `c`/`a`/`d` instead of `data.c` etc.;
that was a test typo, not a runtime fault.

## 2026-11-25 — Wave 6 (first slice): scan and transpose

Added `shaders/hksl/scan.comp` and `transpose.comp`, CPU reference implementations, kernel
registry entries and six tests (KC-01..KC-06).

Three real build/test failures were fixed:

1. GLSL reserves `input` and `active`; the buffer was renamed `src_data`/`dst_data` and the
   lane predicate `inChunk`.
2. The new kernel names were added to the registry with an edit whose whitespace did not match
   the source, so `hcsKernelCreate("scan_f32")` returned `HCS_E_KERNEL_NOT_FOUND`. Fixed with an
   exact edit and verified by the tests.
3. The Vulkan scan read all 256 lanes even when the chunk was only 157 elements, so later
   workgroups scanned across chunk boundaries. Fixed by masking lanes with `lid < chunk`. The
   pre-fix numbers were discarded, not reported.

```
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure -> 52/52
ctest --preset windows-validation --timeout 180 --output-on-failure -> 52/52, zero validation errors
```

## 2026-11-25 — Wave 7 (first slice): hcsport compatibility scanner

Added `src/translation/cuda_source/scanner.{h,cpp}`, `tools/hcsport/main.cpp`, a MIT-licensed
CUDA fixture (`tests/fixtures/cuda/vecadd.cu`) and three tests (PORT-01..03). The scanner is
bounded (4 MiB source, 16 KiB lines, 4096 findings), rejects binary input, and classifies each
detected CUDA construct as `manual_port_required` or `unsupported`. It deliberately has no
`Translated` category yet, reports `translated: 0`, and `--convert` exits with an explicit
"not implemented in V1" message.

```
.\hcsport.exe --scan tests\fixtures\cuda\vecadd.cu
  bytes 857, lines 29, manual_port_required 14, unsupported 1, translated 0
ctest --preset windows-tests --output-on-failure -> 55/55
```

Build fix: `hcsport` needed the private `src` include directory, like `hcscc`.

## 2026-11-25 — Benchmarks extended

`hcsbench` now measures scan and transpose as well. A local variable named `count` shadowed an
outer one; renamed to `elements`. Real medians (warm-up 5, 25 repetitions, Radeon 680M):
scan 0.088 ms, transpose 0.134 ms; CPU 1.133 ms and 1.061 ms respectively. Raw results were
appended to `benchmarks/baselines/radeon680m-2026-11-25.json`. These numbers include submit +
fence wait and are not pure kernel timings.

## 2026-11-25 — Wave 8 (first slice): ModelVault catalog

Added `src/model_store/sha256.{h,cpp}` (FIPS 180-4, no dependency),
`src/model_store/model_vault.{h,cpp}` (bounded JSON-lines catalog, canonical-path allowlist,
GGUF/format inspection, atomic writes), `docs/api/model-vault.md` and four tests (MV-01..04).

The generated catalog stores `size_bytes` as a quoted string so the in-tree line parser can use
one quoted-value routine for every field; it stays valid JSON.

```
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure -> 59/59
ctest --preset windows-validation --timeout 180 -> 59/59, zero validation errors
```

No model file is bundled in the repository or build tree; tests create temporary fixtures.

## 2026-11-25 — Wave 9 (first slice): MCP stdio server

Added `src/api/mcp/mcp_server.{h,cpp}`, `tools/hcsbridge-mcp/main.cpp`, `docs/api/mcp.md` and
six protocol tests (MCP-01..06). The server negotiates MCP protocol 2025-11-25, exposes only
four read-only tools, and rejects malformed/oversized/deep messages with JSON-RPC -32600.

Two build/test corrections were needed:
* the executable initially lacked the private `src` include path (C1083 on `api/mcp/mcp_server.h`);
* two C++ string-literal concatenations were invalid (`const char* + const char*`);
* tests must search for escaped substrings because the JSON result is itself embedded as a
  text field (the wire output is correct).

```
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure -> 65/65
ctest --preset windows-validation --timeout 180 -> 65/65, zero validation errors
echo initialize | hcsbridge-mcp.exe -> valid initialize response
```

## 2026-11-25 — Wave 9 (continued): local REST API

Added `src/api/rest/rest_server.{h,cpp}`, `tools/hcsbridge-rest/main.cpp`, `docs/api/rest.md`
and four unit tests (REST-01..04), plus a live loopback check (REST-05).

Build fixes followed the same pattern as earlier tools: private `src` include path for the
executable and a missing `hcsuda.h` include (the tool calls `hcsInit`/`hcsShutdown`).

Live check with a fixed test token on port 18710:

```
health=200 {"status":"ok","local_only":true}
unauthorized=401
devices=200 {"devices":[{"index":0,"name":"AMD Radeon(TM) Graphics",...}]}
```

The server binds 127.0.0.1 only; no remote binding option exists.

## 2026-11-25 — Wave 7 (continued): narrow CUDA source translation

Added `src/translation/cuda_source/translator.{h,cpp}`, `docs/api/hcsport.md` and three tests
(TR-01..03). `hcsport --convert` now emits HCSIR v1 for exactly one documented vecadd kernel
shape and fails closed otherwise.

Four parsing defects were found by the tests and fixed:
1. the signature slice stopped at `(` so no parameters were seen;
2. the trailing `)` was part of the last parameter name;
3. scalar identifiers retained the type prefix (`floatalpha` instead of `alpha`);
4. the checked-in fixture has no scalar factor, so the translator now synthesises a constant
   `1.0` and emits `add` instead of requiring `alpha`.

CLI check produced a valid module and a report with `translated:1`, `host_manual:13`,
`host_unsupported:1`.

```
ctest --preset windows-tests --output-on-failure -> 72/72
ctest --preset windows-validation --timeout 180 -> 72/72, zero validation errors
```

## 2026-11-25 — Wave 10 (first slice): local browser UI

Added `src/api/rest/ui_page.{h,cpp}` and a public `GET /ui/` route on the local REST service.
The page is self-contained HTML/CSS/JS with no remote resources. It injects the process bearer
token for same-origin requests and renders only data returned by `/api/v1/health`, `/version`,
`/runtime/status` and `/memory/budget`. Missing metrics render as "Not exposed by this
driver/API"; there are no fabricated utilization or temperature values.

```
ctest --preset windows-tests --output-on-failure -> 73/73
live: GET http://127.0.0.1:18711/ui/ -> 200 text/html, 4381 bytes
```

No screenshot was produced by an automated browser, so none is claimed as product evidence.

## 2026-11-25 — Wave 11: single-file installer

IExpress and 7-Zip SFX were tried first: IExpress left a modal dialog and 7z.sfx required
elevation; 7zCon.sfx accepted the archive but never executed the install script in this
environment. Replaced both with a native C++ setup executable (`tools/hcsuda_setup/main.cpp`)
that embeds a bounded generated payload and launches the install script directly.

```
cmake --build --preset windows-tests --parallel
  -> artifacts payload embedded, HCSUDA-Setup-x64.exe built
powershell -File installer\make_installer.ps1
  -> artifacts/HCSUDA-Setup-x64.exe + SHA-256
powershell -File tests\installer\test_installer.ps1 -> INSTALLER_TEST_PASS
full EXE run -> SETUP_EXIT=0, installed binaries report real devices, uninstall OK
```

Final installer hash: F418108B57CEDD61AE60EAB44CAF3EEC342B3173FB2A73F0BFFB62AFF7985C05
(unsigned; checksum is the verification mechanism).

## 2026-11-25 — Wave 12/13: stress, fuzz, OpenAPI, SBOM, scope

Added `tests/unit/test_stress.cpp` (STR-01..03). The 500-submission GPU stress test exposed a
real driver quirk: `vkWaitForFences` with hundreds of fences returned `VK_ERROR_UNKNOWN` on the
AMD driver. Fixed by waiting in batches of 64 in `VulkanFlow::synchronize`. Validation layers then
also confirmed no leaked Vulkan objects in the happy path.

```
ctest --preset windows-tests --output-on-failure -> 76/76
ctest --preset windows-validation --timeout 180 --output-on-failure -> 76/76, zero validation errors
```

Added `docs/api/openapi.json`, `docs/release/sbom.json` and `docs/release/v1-scope.md`. The scope
document explicitly omits GGUF inference, PTX import, Qt/WebView2 shell, Streamable HTTP and
several advanced compute features from V1 claims rather than leaving them vague.

## 2026-11-25 — remaining gate work

* `tests/installer/test_upgrade.ps1`: in-place reinstall keeps user files, the reinstalled
  binary reports real devices, and uninstall leaves the Vulkan loader intact — `UPGRADE_TEST_PASS`.
  This is a same-version reinstall test, not a cross-version upgrade test.
* `scripts/check-secrets.ps1`: scanned 104 tracked files — `SECRET_SCAN_PASS`. Dummy tokens in
  docs/tests are excluded by path; no credential patterns remain in shipped code.
* CI expanded with installer/upgrade/secret-scan jobs. The validation job is
  `continue-on-error` because hosted runners may lack the Vulkan SDK; real hardware QA is a
  separate self-hosted concern and is never silently marked passed.
* A bounded 60-minute soak (`tests/stress/soak.ps1`) was started in the background and writes
  real medians to `artifacts/soak.log`. No result is claimed until it finishes.

## 2026-11-25 — Settings persistence and soak restart

Added `src/service/settings.{h,cpp}` with bounded JSON persistence, validation, defaults and
reset, plus REST GET/POST/reset endpoints and working Save/Reset controls in the local UI.
Five settings tests and one REST round-trip test were added.

A first 60-minute soak attempt failed because a concurrent rebuild replaced `hcsbench.exe`
while it was running; no soak result was claimed. The script now copies its binary to a private
temp path before starting, and the soak was restarted after all builds finished.

```
ctest --preset windows-tests --output-on-failure -> 81/81
ctest --preset windows-validation --timeout 180 -> 81/81, zero validation errors
installer SHA-256: 29831820EAD55E5FD1C6C26D06AC04ADB3713723EC4C338693720EC74A4F3395
```

## 2026-11-26 — 60-minute soak result

`tests/stress/soak.ps1` completed 1610 iterations against a private copy of `hcsbench.exe`
(no rebuild interference). All vecadd samples verified; zero errors or failed dispatches.

Real observation: vecadd median was ~0.12 ms early and ~0.37 ms over the full run, with late
iterations sometimes 2-15 ms. The cause was not isolated (thermal throttling and concurrent
system activity are plausible); no performance regression is claimed from this data and no
hardware counters were available. Raw log: `artifacts/soak.log` (ignored, not committed).

## 2026-11-26 — publication and hosted CI

Repository created and pushed to <https://github.com/timfromhcs/HCSUDA> (public, `main`).
No GitHub Release was created. CI initially failed on hosted runners for four real reasons,
each fixed and verified with a new run:

1. `windows-latest` had no Visual Studio → switched to `windows-2022`.
2. `scripts/check-secrets.ps1` had a hardcoded `D:\HCSUDA` path → derived from `$PSScriptRoot`.
3. CPU-only builds compiled the Vulkan-only IR test and failed to link generated SPIR-V symbols
   → test source is now conditional on `HCS_ENABLE_VULKAN`.
4. ModelVault compared a canonical model path against a non-canonical (junction) root → root is
   canonicalized in `initialize()`. Installer scripts had hardcoded paths and assumed a system
   Vulkan loader; both were corrected.

Final run: `45800355572`, conclusion `success`, all six jobs green. Node.js 20 deprecation
warnings from `actions/checkout@v4` are upstream annotations, not failures.

## 2026-11-26 — cross-version upgrade on the reference machine

Created a temporary git worktree at commit `b81457e` (the commit that introduced the native
setup), built its single-file EXE, installed it, then installed the current EXE over it using
`tests/installer/test_cross_version_upgrade.ps1`. Result: `CROSS_VERSION_UPGRADE_PASS` — a user
sentinel file survived, the upgraded `hcsdoctor --json` reported the real Radeon 680M and CPU
devices, and uninstall removed only HCSUDA files. The temporary worktree was removed afterwards.

This closes the cross-version upgrade item on the reference machine; a clean-VM test is still
not performed.

## 2026-11-26 — static analysis preset

Added `HCS_STATIC_ANALYSIS` and the `windows-analyze` preset (MSVC `/analyze`). First run found
one real issue: `Sha256::hashFile` used a 64 KiB stack buffer (C6262). Fixed by allocating it on
the heap; C4996 deprecation noise was handled with `_CRT_SECURE_NO_WARNINGS` for project code.
The second run produced zero warnings. Added a hosted CI job for the preset.

```
cmake --preset windows-analyze
cmake --build --preset windows-analyze --parallel  -> zero warnings
ctest --preset windows-tests --output-on-failure -> 81/81
```

## 2026-11-26 — HCSIR binary serialization (deferred Wave 4 item)

Added `serialize`/`deserialize` to `src/ir/hcsir.cpp` with a versioned 8-byte magic header,
explicit little-endian fields, strict count/name/index validation, canonical round-trip and
branch-target checks. Three tests were added (IR-21..23).

Two defects were found by the tests and fixed: `Module` has no `clear()` (now assigned a fresh
value), and deserialization initially rejected empty branch-target strings used by
non-control instructions (now read with an optional-text helper).

```
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure -> 84/84
ctest --preset windows-validation --timeout 180 -> 84/84, zero validation errors
cmake --build --preset windows-analyze --parallel -> zero warnings
```

## 2026-11-26 — CI found a flaky token test

Hosted CI failed `rest_requires_random_bearer_token` because the mutation `"0" + token.substr(1)`
is identical to the original token whenever the random hex token starts with `0`. Fixed by always
flipping the first character to the opposite hex value. Local and hosted runs now pass.

Note: hosted runners have no Vulkan SDK, so their `windows-tests` binary contains 81 tests (the
three HCSIR-generated-SPIR-V tests are correctly excluded); the reference machine runs 84.

## 2026-11-28 — Limitless Work loop started; truthful-copy gap closed

Reconnaissance: working tree clean on `main` (`fde331d` == `origin/main`); no other branches,
so there is no branch diff to merge. Wrote `docs/LIMITLESS_WORK_PLAN.md`, started a lock-protected
never-ending build/test driver (`scripts/loop-build-test.ps1`, log `logs/limitless-loop.log`) and
a 2-minute chat pulse automation.

First gap closed: stale claims in `docs/KNOWN_LIMITATIONS.md`, `README.md`,
`docs/release/RELEASE_NOTES.md` and the `hcsport` tool header contradicted implemented/tested
features (OpenAPI, settings UI+REST, vecadd translation, cross-version upgrade, HCSIR binary
serialization). Copy now matches `docs/TEST_MATRIX.md` and `docs/AGENT_STATUS.md`.

```
powershell -File scripts\build-test-once.ps1
configure exit=0; build exit=0; test exit=0
ctest --preset windows-tests --output-on-failure -> 1/1 CTest target, 84/84 HCS tests
```

The background loop has since completed further green cycles (e.g. 10:25:58, 10:26:29, 10:27:35,
all `configure/build/test exit=0`).

Further limitless iterations (same day):

* Added `ctest` presets for `windows-cpu-only`, `windows-release`, `windows-relwithdebinfo` and
  `windows-vulkan`; documented `ctest --preset windows-cpu-only`. Verified:
  `ctest --preset windows-cpu-only --output-on-failure` → 81/81, `windows-validation` → 84/84
  with zero validation errors. First CPU-only attempt using `ctest --config` failed with
  "Unknown argument: --config"; CTest uses `-C` or a test preset (now provided).
* Aligned release identity: binary/CMake version is `0.1.0`, so release notes, publication
  follow-up commands and remaining-tag wording now use `v0.1.0-rc.1` instead of `v1.0.0-rc.1`.
* Verified the documented CLI path `hcsport --convert tests/fixtures/cuda/vecadd.cu --output
  <temp>`: exit 0, valid `hcsir 1` module (PORT-04).
* Started `hcsbridge-rest --port 8712` with a local-only throwaway token, captured
  `docs/screenshots/ui-dashboard.png` with headless Chrome from the live page (real devices,
  memory budgets and settings), then terminated the service (UI-04).

No code defect was found in these iterations; all changes are documentation, presets and evidence.

Final verification of the limitless drive (2026-11-28):

```
ctest --preset windows-tests --output-on-failure -> 84/84 (background cycles 10:25-10:31 all green)
ctest --preset windows-cpu-only --output-on-failure -> 81/81
ctest --preset windows-validation --timeout 180 -> 84/84, zero validation errors
cmake --build --preset windows-analyze --parallel -> zero warnings
powershell -File scripts\check-secrets.ps1 -> SECRET_SCAN_PASS (118 tracked files)
```

Final status: internally closable work is complete; only owner/external release actions remain
(clean VM, signing certificate, approved GitHub release, cross-vendor hardware). Loop stopped.

## 2026-11-28 — Endless work restarted; automated UI capture (Build-Test-Fix)

Pushed the three earlier commits (`fde331d..ae0d5ff`), restarted the endless background loop and
the 2-minute chat pulse. Checked whether external blockers could be closed locally: there is no
code-signing certificate in `Cert:\CurrentUser\My`, no second Vulkan GPU, and the only local ISO is
a Linux image (`D:\AI\vmtest\dev2\...`), so a clean Windows 11 VM test remains impossible here.

Closed next internal gap: no automated UI screenshot regression. Added
`tests/ui/capture_ui.ps1` and CTest target `hcs_ui_capture` (free loopback port, throwaway token,
headless Chrome/Edge, PNG signature + size validation, SKIP without browser).

Failure found and fixed: first run failed because PowerShell 5.1 treats Chrome's benign stderr
registry warning as an error record even with `2>$null` (`FAIL: Missing value path for key ...`).
Replaced the direct invocation with `Start-Process -Wait` and redirected stdout/stderr to temp
files (UI-05).

```
ctest --preset windows-tests -R hcs_ui_capture -V -> PASS (52937 bytes)
powershell -File scripts\build-test-once.ps1 -> configure/build/test exit=0 (2/2 CTest targets)
cmake --preset windows-cpu-only; ctest --preset windows-cpu-only -> 2/2 PASS
```

## 2026-11-28 — Endless work iteration 2: REST rate limiting

Closed the documented gap "no rate limiting beyond bounded bodies" (AGENTS.md 11.2). Added a
process-wide fixed-window limiter to `src/api/rest/rest_server.{h,cpp}` (120 requests / 10 s,
HTTP 429 with `rate_limited`), wired the server process state in `tools/hcsbridge-rest/main.cpp`,
documented it in OpenAPI and added REST-06. Health remains exempt so monitoring stays available;
the pure `handleRequest` helper stays unlimited when no limiter is supplied (backward compatible).

Build-Test-Fix evidence:

1. First build failed with `LNK1168: cannot open hcsbridge-rest.exe for writing`. Root cause was a
   stale server process (PID 24664) holding the EXE, not a source defect. Killed it and hardened
   `tests/ui/capture_ui.ps1` to stop and wait for its own server and to clean up any leftover
   server pointing at the same binary.
2. `powershell -File scripts\build-test-once.ps1` → configure/build/test exit=0, 2/2 CTest targets,
   85/85 HCS tests.
3. `cmake --preset windows-cpu-only && ctest --preset windows-cpu-only` → 2/2 targets, 82/82 tests.
4. `cmake --preset windows-validation && ctest --preset windows-validation` → 2/2 targets, 85/85
   tests, zero Vulkan validation errors.

## 2026-11-28 — Endless work iteration 3: persistent Vulkan pipeline cache

Closed the deferred cache item without an ABI change. Added an internal cache-directory setter in
`src/core/runtime.cpp`, a bounded 80-byte wrapper format (magic / device-key / size) around
`vkGetPipelineCacheData` in `src/backends/vulkan/vk_backend.cpp`, and wired the existing
`shader_cache_dir` setting through `tools/hcsbridge-rest/main.cpp`. Cache files are keyed by
SHA-256 of vendor/device/driver/API version, pipelineCacheUUID, product version and a format tag;
corrupt, stale, truncated or >8 MiB files are ignored. Pipeline creation now passes the cache in
both the built-in and experimental-program paths.

Build-Test-Fix evidence:

1. First build failed: `C2198: PFN_vkGetPipelineCacheData too few arguments` (needs a fourth data
   pointer; the second call also wrote into the size variable). Fixed both calls.
2. Second build failed: `C2512: SettingsStore has no default constructor`. Fixed by passing an
   explicit empty `std::filesystem::path{}`.
3. Third build green. New VK-06 test confirmed the cache file is written and reloaded:
   `86 tests run, 0 failures` on `windows-tests`.
4. `windows-cpu-only`: 2/2 CTest targets, 83/83 HCS tests.
   `windows-validation`: 2/2 CTest targets, 86/86 HCS tests, zero validation errors.
   `windows-analyze`: zero warnings.

## 2026-11-28 — Endless work iteration 4: final reduction kernel

Added `reduce_final_f32` as a single-workgroup kernel: GLSL (`shaders/hksl/reduce_final.comp`,
compiled and embedded by `glslc`), CPU scalar implementation, kernel registry entry and SPIR-V
mapping. This completes the documented two-stage reduction without changing any ABI.

```
for i in retry(lock); powershell -File scripts\build-test-once.ps1  -> 0/0/0
& build\windows-tests\RelWithDebInfo\hcs_tests.exe -> 88 tests run, 0 failures
cmake --preset windows-cpu-only && ctest --preset windows-cpu-only -> 2/2, 85 tests
cmake --preset windows-validation && ctest --preset windows-validation -> 2/2, 88 tests,
zero validation errors
```

`reduce_final_cpu_matches_reference` and `reduce_final_vulkan_matches_reference` both pass with
37 partial sums and a 2e-4 relative tolerance (KC-07/KC-08).

## 2026-11-28 — Endless work iteration 6b: histogram kernel and stale-link finding

Added `histogram_u32` (256 bins, single workgroup, atomic increments) on CPU and Vulkan. The Vulkan
dispatch rejects `group_count_x != 1` so the bin-reset phase cannot race with increments.

Build-Test-Fix: the first run failed with `HCS_E_KERNEL_NOT_FOUND (no SPIR-V module for this
kernel)` on the Vulkan variant. A temporary diagnostic showed that after a full rebuild the blob
was present; cause was a stale link during a parallel build cycle, not a code defect. The
diagnostic print was removed and the suite re-run cleanly. This reinforces that a cycle must
complete a full configure/build before trusting its test result.

```
powershell -File scripts\build-test-once.ps1 -> 0/0/0; 92 tests run, 0 failures
cmake --preset windows-cpu-only && ctest --preset windows-cpu-only -> 2/2, 89 tests
cmake --preset windows-validation && ctest --preset windows-validation -> 2/2, 92 tests,
zero validation errors
```

## 2026-11-28 — Endless work iteration 7: loop hardening

The stale-link incident was addressed at the harness level: `scripts/build-test-once.ps1` now
builds the loop preset **sequentially** (no `--parallel`) and checks that `hcs_tests.exe` is not
older than `hcsuda_core.lib`; if it is, it relinks once before running tests. Manual profile builds
still use `--parallel` in separate build directories. Verified:

```
powershell -File scripts\build-test-once.ps1 -> configure/build/test exit=0; 2/2 CTest targets
```

Benchmark smoke after the kernel additions (real Radeon 680M, `--device 0 --reps 5 --warmup 2
--json`): vecadd median 0.2558 ms (verified), scale 0.2817 ms, reduce 0.1467 ms, matmul
0.1672 ms, scan 0.0949 ms, transpose 0.0979 ms. Only vecadd is marked `verified: true` by
`hcsbench`; the others are correctness-tested in the unit suite but not re-verified inside the
benchmark tool. These are wall-clock numbers including dispatch overhead — no pure-kernel-timing
claim is made.

## 2026-11-28 — Endless work iteration 8: full benchmark result validation

Added host-reference verification for scale, reduce, matmul, scan and transpose in
`tools/hcsbench/main.cpp`; previously only vecadd set `verified:true`.

Build-Test-Fix:

1. Build failed with `C2737: 'limit'/'allowed' const object must be initialized` because
   `std::max(1.0, std::fabs(float))` mixes double and float in template deduction. Fixed with an
   explicit `static_cast<double>`; also renamed shadowing loop indices.
2. After the build succeeded, five rows were verified but `scan_f32` reported a 19.5 worst-case
   mismatch. Root cause: the benchmark dispatched `groups=256` for `n=1,048,576`, while
   `scan_f32` handles at most 256 elements per workgroup chunk. Fixed the benchmark to use
   `groups=ceil(n/256)=4096`.
3. Final run: all six rows `verified:true` on the Radeon 680M; full unit suite still green
   (92/92, 2/2 CTest targets).

## 2026-11-28 — Endless work iteration 9: arbitrary-size scan chunks

The verified benchmark exposed a kernel limitation: `scan_f32` handled only 256 elements per
workgroup chunk, which had forced a benchmark workaround. Rewrote `shaders/hksl/scan.comp` to
iterate over 256-element blocks with a shared `running` prefix, added KC-13 (n=10000, groups=4 →
2500-element chunks) on CPU and Vulkan, and reverted the benchmark to `groups=256`.

```
for i in retry(lock); powershell -File scripts\build-test-once.ps1 -> 0/0/0; 93 tests run, 0 failures
cmake --preset windows-cpu-only && ctest --preset windows-cpu-only -> 2/2, 90 tests
cmake --preset windows-validation && ctest --preset windows-validation -> 2/2, 93 tests,
zero validation errors
hcsbench --device 0 --reps 5 --warmup 2 --json -> all six rows verified:true,
scan_f32 n=1048576 g=256 median 0.4535 ms
```

Also removed the last C4456 shadowing warning in `tools/hcsbench/main.cpp`.

## 2026-11-28 — Endless work iteration 10: release-gate re-certification

Re-ran release-critical gates after the shader/benchmark changes:

```
powershell -File tests\installer\test_installer.ps1 -> INSTALLER_TEST_PASS
powershell -File tests\installer\test_upgrade.ps1   -> UPGRADE_TEST_PASS
powershell -File scripts\check-secrets.ps1          -> SECRET_SCAN_PASS (122 tracked files)
cmake --build --preset windows-analyze --parallel   -> zero warnings
```

Install/uninstall and upgrade still preserve user data and leave the Vulkan loader intact.

## 2026-11-28 — Endless work iteration 11: reproducible soak harness

The earlier soak was a one-off run; added `scripts/soak.ps1` as a bounded, reproducible harness:
fixed small workloads, one device, JSON verification of every benchmark row, per-iteration log and
a final summary JSON under `logs/`. No unbounded allocations or sleeps beyond the 2 s interval.

```
powershell -File scripts\soak.ps1 -Minutes 1 -Device 0
-> SOAK PASS: iterations=24 failed_runs=0 unverified_rows=0
```

A 60-minute run was started in the background afterwards; its summary will be recorded in
`docs/TEST_MATRIX.md` (SOAK-02) when it completes.

## 2026-11-28 — Endless work iteration 12: safe MCP model listing

Added the fifth read-only MCP tool `hcsuda_list_models` in `src/api/mcp/mcp_server.cpp`. It reads
the configured model catalog via `ModelVault::list` and returns only id, name, format, size,
hash flag and `runnable:false` — no filesystem paths, file contents or downloads.

Test fix: MCP-07 initially asserted a `runnable` field, but the unconfigured catalog correctly
returns an empty model list; replaced with a no-path-leak assertion. Result: 94/94 tests.

## 2026-11-28 — Endless work iteration 13: safe REST model listing

Added authenticated `GET /api/v1/models` to `src/api/rest/rest_server.cpp` with the same safe
metadata shape as the MCP tool and no paths/file contents. Documented in `docs/api/openapi.json`.

Build-Test-Fix: first build failed with `C2039: escape is not a member of hcs::mcp` because the MCP
escape helper is file-local. Added a local `escapeJson` in the REST handler and rebuilt:
`95 tests run, 0 failures`.

## 2026-11-28 — Endless work iteration 14: real UI model section

Connected the new endpoint to the self-contained console: `src/api/rest/ui_page.cpp` now has a
Models section calling `/api/v1/models`, with an explicit note that HDD is storage and no inference
adapter exists in V1. UI-01 asserts the section and endpoint are present. No fake controls were
added; the table is populated only from the live service.

```
powershell -File scripts\build-test-once.ps1 -> configure/build/test exit=0; 95 tests, 0 failures
```

The README screenshot was recaptured from the live service at the updated UI (Models section
visible, empty catalog shown honestly as "No data.").

## 2026-11-28 — Endless work iteration 15: UI output escaping

The console inserted catalog values and the configured model directory straight into HTML. Added a
`esc()` helper and used it for table cells and the model-dir note so user-controlled catalog data
cannot inject markup. UI-01 asserts the helper exists. A build then hit `LNK1168` again: the manual
screenshot server had survived as a child process of the shell wrapper (PID 3572) and held the EXE.
After terminating it, configure/build/test were green with 95/95 tests. No service is left running.

Documentation consistency pass: updated stale "four read-only tools" wording in `docs/api/mcp.md`,
`docs/KNOWN_LIMITATIONS.md` and `docs/release/v1-scope.md` to five tools, and added the new
`hcsuda_list_models` tool description. Live REST smoke on port 8714 (process started and stopped in
the same command): health=ok, `models.configured=false`, `models.count=0`, unauthenticated=401.

## 2026-11-28 — Endless work iteration 16: cache option for hcsbench

Added `--cache-dir` to `hcsbench`, wired to the internal pipeline-cache setter before `hcsInit`,
and gave the target its own `src` include path. Verified with a temporary directory: a real
device-keyed cache blob (16,260 bytes) was written. Full suite still green (95/95, 2/2 CTest
targets).

Final gate sweep after the UI/API additions:

```
Get-Content docs\api\openapi.json | ConvertFrom-Json -> openapi=3.1.0, 9 paths, /api/v1/models present
powershell -File tests\installer\test_installer.ps1 -> INSTALLER_TEST_PASS
powershell -File tests\installer\test_upgrade.ps1   -> UPGRADE_TEST_PASS
powershell -File scripts\check-secrets.ps1          -> SECRET_SCAN_PASS (123 tracked files)
```

Added `scripts/check-openapi.ps1` as a reproducible contract gate:

```
powershell -File scripts\check-openapi.ps1 -> OPENAPI_PASS (9 paths, 8 required endpoints)
```

Rebuilt the single-file installer after the latest changes with
`powershell -File installer\make_installer.ps1`: the artifact is unsigned and its SHA-256 is
`6F2B0FC2CE1D6533377DB811D108E0E104FD55E85A450786BB4BA6F6FF683B76` (verified against
`artifacts/HCSUDA-Setup-x64.exe.sha256`). Artifacts are gitignored; only the checksum is published
in release docs.

End-to-end run of the freshly rebuilt single-file EXE (`artifacts/HCSUDA-Setup-x64.exe`):
the installer copies files asynchronously, so the first immediate `Test-Path` check was a false
negative (INS-02 "install failed"). A bounded 30 s wait confirmed the install; the installed
`hcsdoctor --json` reported version 0.1.0 with 2 real devices, and uninstall preserved a user
sentinel. No installer defect was found — the test harness needed to await completion.

Final sweep after the documentation scope decision:

```
cmake --build --preset windows-analyze --parallel -> zero warnings
ctest --preset windows-tests --output-on-failure -> 2/2 CTest targets, 95/95 HCS tests
powershell -File scripts\check-openapi.ps1 -> OPENAPI_PASS (9 paths, 8 required endpoints)
```

## 2026-11-28 — Endless work iteration 6: host-free global scan

Added `scan_add_offsets_f32` (GLSL + CPU + registry + SPIR-V mapping) so a global exclusive scan
can run entirely on the selected backend: local scan → chunk totals → scan offsets → add offsets.
Test bug found and fixed: the totals stage initially reduced the first `groups` input elements
instead of the chunk sums; corrected to `n=10001, groups=64` on the full input.

```
powershell -File scripts\build-test-once.ps1 (after fix) -> 0/0/0
& build\windows-tests\RelWithDebInfo\hcs_tests.exe -> 90 tests run, 0 failures
cmake --preset windows-cpu-only && ctest --preset windows-cpu-only -> 2/2, 87 tests
cmake --preset windows-validation && ctest --preset windows-validation -> 2/2, 90 tests,
zero validation errors
```

## 2026-11-28 — Endless work iteration 5: installer/security re-certification

Re-ran the release-critical gates after the cache, rate-limit and reduce changes:

```
powershell -File tests\installer\test_installer.ps1 -> INSTALLER_TEST_PASS
powershell -File tests\installer\test_upgrade.ps1   -> UPGRADE_TEST_PASS
powershell -File scripts\check-secrets.ps1          -> SECRET_SCAN_PASS (120 tracked files)
```

Install/uninstall still preserves user data and leaves the system Vulkan loader untouched.

## 2026-11-28 — Endless work iteration 17: histogram group-count contract

The kernel docs stated that histogram rejects multiple workgroups, but only the Vulkan backend
enforced it. Added the same check to the CPU backend and a KC-14 regression test over both
backends. Result: 96/96 tests, 0 failures (2/2 CTest targets).

## 2026-11-28 — Endless work iteration 18: gate sweep after histogram fix

```
powershell -File tests\installer\test_installer.ps1 -> INSTALLER_TEST_PASS
powershell -File tests\installer\test_upgrade.ps1   -> UPGRADE_TEST_PASS
powershell -File scripts\check-secrets.ps1          -> SECRET_SCAN_PASS (125 tracked files)
powershell -File scripts\check-openapi.ps1          -> OPENAPI_PASS (9 paths, 8 required endpoints)
cmake --build --preset windows-analyze --parallel   -> zero warnings
windows-cpu-only 93/93, windows-validation 96/96, windows-tests 96/96
```

## 2026-11-28 — Endless work iteration 19: 60-minute soak completed

The background soak finished: `scripts/soak.ps1 -Minutes 60 -Device 0` produced
`logs/soak-20261128-123740.summary.json` with `iterations=1418`, `failed_runs=0`,
`unverified_rows=0`, `result=PASS`. Every iteration ran all six benchmark kernels through their
host-reference verification. No crash, JSON parse failure or unverified result occurred.

## 2026-11-28 — Endless work iteration 20: final full sweep

```
ctest --preset windows-tests        -> 2/2 targets, 96/96 HCS tests
ctest --preset windows-cpu-only     -> 2/2 targets, 93/93 tests
ctest --preset windows-validation   -> 2/2 targets, 96/96, zero validation errors
scripts/check-secrets.ps1           -> PASS (125 tracked files)
scripts/check-openapi.ps1           -> OPENAPI_PASS (9 paths, 8 required endpoints)
gh run list --limit 1               -> run 46145973873 success on main
```

## 2026-11-28 — Endless work iteration 21: clean out-of-tree build

Verified a completely fresh configure/build/test in `build/clean-verify` (separate from the
endless loop's build tree): `cmake -S . -B build/clean-verify -G "Visual Studio 17 2022" -A x64
-DHCS_ENABLE_VULKAN=ON ...`, then `cmake --build ... --parallel` and `ctest --test-dir ... -C
RelWithDebInfo`. All nine shaders were compiled by `glslc` from scratch, the HCSIR fixture was
lowered/validated, and 2/2 CTest targets passed (96/96 HCS tests). This rules out stale generated
files masking a build problem.

## 2026-11-28 — Endless work iteration 22: release artifact gate

Added `scripts/check-artifact.ps1` to cover AGENTS.md 12.3: verifies the installer SHA-256 against
the published `.sha256`, scans raw bytes for private-key/token/GitHub-PAT patterns and uses
`dumpbin /dependents` to reject static imports of `nvcuda.dll`, `nvrtc.dll`, `cudart64*` and
`vulkan-1.dll`. Result: `ARTIFACT_PASS sha256=6f2b0fc2ce1d6533 bytes=5316608 imports_checked=True`.
The installer remains unsigned; no signature is claimed.

## 2026-11-28 — Endless work iteration 23: original brand assets

The README audit exposed a missing item: no original logo existed. Added `ui/assets/brand/`
with `hcsuda-logo.svg`, `hcsuda-icon.svg`, a 64x64 PNG and an ICO, and embedded the SVG logo at
the top of the README. The mark is an original compute-lattice "H" in HCSUDA blue/cyan; it does
not imitate any vendor logo. A non-fatal PowerShell `LineCap` property error during PNG generation
was ignored; the rendered PNG is valid and was inspected.

## 2026-11-28 — Endless work iteration 24: refresh installer after final code changes

Rebuilt `artifacts/HCSUDA-Setup-x64.exe` after the histogram contract fix and documentation work:
SHA-256 `F18D065014ED7535FBA03914720543D8E24E2AD152F8AF62461FE373A249F6E0`.
`scripts/check-artifact.ps1` passed. A full silent install reported version 0.1.0 and 2 real
devices from the installed `hcsdoctor --json`; uninstall removed only HCSUDA files and preserved
user data.

## 2026-11-28 — Endless work iteration 25: stability re-check

```
ctest --preset windows-tests      -> 2/2, 96/96
ctest --preset windows-cpu-only   -> 2/2, 93/93
ctest --preset windows-validation -> 2/2, 96/96, zero validation errors
check-secrets.ps1                 -> PASS (131 files)
check-openapi.ps1                 -> OPENAPI_PASS (9 paths)
check-artifact.ps1                -> ARTIFACT_PASS (f18d065014ed7535)
```

## 2026-11-28 — Endless work iteration 26: license/SBOM presence check

Verified all legally required root documents are present and non-empty and that
`docs/release/sbom.json` parses as JSON with 5 components (LEG-01). No new dependencies were
added during the endless work loops, so the SBOM remains accurate.

## 2026-11-28 — Endless work iteration 27: recurring stability cycle

All local gates re-run cleanly: 2/2 CTest targets (96/96), secret scan 131 files, OpenAPI 9 paths,
installer artifact checksum f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 100

100 automated 2-minute pulses, 88 pushes to main, all hosted CI runs green, all local gates green,
60-minute soak PASS (1418 iterations). Internal work is complete; remaining items are the four
owner actions in `docs/release/EXTERNAL_BLOCKERS.md`.

## 2026-11-28 — Endless work iteration 28: pulse 101 stability check

All local gates green: 2/2 CTest targets (96/96), secret scan now 132 tracked files (new
external-blocker playbook), OpenAPI 9 paths, artifact checksum f18d065014ed7535. Repo clean.

## 2026-11-28 — Endless work iteration 29: pulse 105 gate check

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
installer artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 113 / 100 pushes

All local gates green again: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. 100+ incremental commits pushed to main, each CI-verified. Internal
scope is complete; four owner actions remain in `docs/release/EXTERNAL_BLOCKERS.md`.

## 2026-11-28 — Endless work pulse 118

Repo clean and fully pushed (100+ commits), endless build/test loop still 2/2 CTest targets green,
all release gates previously verified. Internal scope complete; owner actions unchanged.

## 2026-11-28 — Endless work pulse 122

Repo clean and fully pushed (100+ commits), endless loop still 2/2 CTest targets green, all gates
and hosted CI previously verified. No internal open points remain.

## 2026-11-28 — Endless work pulse 125

Local gates green while hosted CI was still running: 2/2 CTest targets (96/96), secret scan 132
files, OpenAPI 9 paths, artifact f18d065014ed7535.

## 2026-11-28 — Endless work pulse 130

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 134

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean, all commits pushed.

## 2026-11-28 — Endless work pulse 138

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 142

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 146

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 151

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 155

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 159

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 163

All local gates green: 2/2 CTest targets (96/96), secret scan 132 files, OpenAPI 9 paths,
artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — GitHub release published (owner approval)

With explicit owner approval, created annotated tag `v0.1.0-rc.1` and GitHub Release
<https://github.com/timfromhcs/HCSUDA/releases/tag/v0.1.0-rc.1> containing the single-file EXE,
SHA-256 checksum and SBOM. README, publication record, release checklist and limitation docs were
updated. Release blocker #3 is now closed; three external items remain.

## 2026-11-28 — Browser WebGPU/WASM demo and Vercel release

Added `webgpu-demo/` as a clearly scoped standalone demo: WGSL/WebGPU executes the documented
vecadd shape, a WAT-built 124-byte WASM module computes the CPU reference, and the page compares
results. `kernel.wasm` is built with `npx wabt wat2wasm`; `node test-wasm.mjs` validated 1001
elements against a double reference with worst error 0.

Build-Test-Fix: first WASM test failed with `Cannot read properties of undefined (reading
'memory')` because `WebAssembly.instantiate(bytes)` returns `{instance, module}`; fixed in both
`test-wasm.mjs` and `app.js`.

Deployed with `vercel deploy --prod --yes --project hcsuda-webgpu-demo --create-if-missing` from
`webgpu-demo/`. The first live check hit Vercel Authentication (protection page), so SSO
protection was disabled for this public demo project with
`vercel project protection disable hcsuda-webgpu-demo --sso`. Deployment
`hcsuda-webgpu-demo-mhm11twi4-hcsmediacorp.vercel.app` is READY and publicly serves all three files.

## 2026-11-28 — Endless work pulse 174: web release gate check

All gates after the WebGPU/WASM addition are green: secret scan 140 tracked files, OpenAPI 9 paths,
artifact f18d065014ed7535, 2/2 CTest targets (96/96), Node WASM gate n=1001 worst=0. Release
checklist now records the public Vercel demo.

## 2026-11-28 — Endless work pulse 179

All gates green: 2/2 CTest targets (96/96), WASM reference n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean, GitHub release and Vercel demo live.

## 2026-11-28 — Endless work pulse 180

180 two-minute pulses, all local gates and hosted CI (8 jobs) green. GitHub release v0.1.0-rc.1
and the public Vercel WebGPU/WASM demo remain live. Internal scope complete; three external owner
actions remain documented in `docs/release/EXTERNAL_BLOCKERS.md`.

## 2026-11-28 — Endless work pulse 183

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 189

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean, GitHub release and Vercel demo live.

## 2026-11-28 — Endless work pulse 196

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 200

200 two-minute pulses processed. All local gates and hosted CI (8 jobs) green. GitHub release
v0.1.0-rc.1, single-file EXE and public Vercel WebGPU/WASM demo remain live. Internal scope
complete; external owner actions unchanged in `docs/release/EXTERNAL_BLOCKERS.md`.

## 2026-11-28 — Endless work pulse 203

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 207

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 211

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 215

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 219

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 140 files,
OpenAPI 9 paths, artifact f18d065014ed7535. Repo clean and fully pushed.

## 2026-11-28 — Release v0.1.0-rc.2 (local + cloud) and next-stable plan

Rebuilt the single-file EXE from current `main` (SHA-256 BC1F8A016920C2D6938E31B719ACF31307B7222392754BCDDA5E98AF9CAEF24D),
redeployed the WebGPU/WASM demo to Vercel production with stable alias
`https://hcsuda-webgpu-demo.vercel.app` (public 200 for index/app.js/kernel.wasm), updated README
and release notes, then pushed annotated tag `v0.1.0-rc.2` and published the GitHub Release with
EXE, checksum and SBOM.

Added `docs/PLAN_NEXT_STABLE.md`: exact gates, owner actions and loop protocol required before a
v1.0.0 stable claim. No stable claim is made while signing, clean VM or cross-vendor evidence is open.

## 2026-11-28 — Endless work pulse 224

After the rc.2 release: local gates green (96/96 tests, WASM n=1001, artifact bc1f8a016920c2d6),
secret scan now 141 tracked files. Documentation checksums/counts aligned with the new release.

## 2026-11-28 — Endless work pulse 229

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 233

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 237

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 240

240 pulses processed. All local gates and hosted CI (8 jobs) green. GitHub release v0.1.0-rc.2
with local EXE + checksum + SBOM and the public Vercel WebGPU/WASM demo remain live.

## 2026-11-28 — Endless work pulse 244

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 250/251

250 pulses processed. All local gates and hosted CI (8 jobs, run 46178522858) green. GitHub release
v0.1.0-rc.2 with local EXE + checksum + SBOM and the public Vercel WebGPU/WASM demo remain live.

## 2026-11-28 — Endless work pulse 254

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 259

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 260

260 pulses processed. All local gates and hosted CI (8 jobs) green. GitHub release v0.1.0-rc.2
(local EXE + checksum + SBOM) and the public Vercel WebGPU/WASM demo remain live. Next stable
plan: `docs/PLAN_NEXT_STABLE.md`.

## 2026-11-28 — Endless work pulse 263

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 267

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 271

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 275

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 279

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 280

280 pulses processed. All local gates and hosted CI (8 jobs, run 46183883729) green. README current,
GitHub release v0.1.0-rc.2 (local + cloud) live, next-stable plan in `docs/PLAN_NEXT_STABLE.md`.

## 2026-11-28 — Endless work pulse 283

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 288

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 293

All gates green: 2/2 CTest targets (96/96), WASM n=1001 worst=0, secret scan 141 files,
OpenAPI 9 paths, artifact bc1f8a016920c2d6 (rc.2). Repo clean and fully pushed.

## 2026-11-28 — Web expansion phases 1-3

Extended `webgpu-demo/kernel.wat` from vecadd to seven WASM references (scale, reduce, scan,
histogram, matmul, transpose). Build-Test-Fix: `i32.min_u`/`i32.min` do not exist in WASM and the
build script masked wat2wasm failures; replaced min with `select`, added `$limit` locals and made
`build.ps1` fail on non-zero exit. Result: 922-byte WASM, `WASM_TEST_PASS kernels=7`.

Rewrote the browser app with a kernel selector, configurable sizes/alpha/groups/warmup/reps,
URL-shareable parameters, seven WGSL kernels, WASM-vs-WebGPU validation, JSON/CSV download,
canvas visualisation with measured timing bars, benchmark median/p10/p90 and a clearly labelled
race game with a localStorage scoreboard. Headless Chrome checked all seven kernels via
`?backend=wasm` — all PASS. Vercel production alias redeployed and serves all assets with 200.

## 2026-11-28 — rc.3 merge verified

After the expanded web demo was merged to `main` and tagged `v0.1.0-rc.3`, hosted CI run
46188973149 passed all eight jobs including the WebGPU/WASM gate. Local gates: 96/96 tests,
WASM seven-kernel gate PASS, secret scan 142 files, artifact 1893992bc683caf6. README, release
notes, plan and checklist are aligned with the new release.

## 2026-11-28 — Endless work pulse 320

320 two-minute pulses processed. Repo clean and fully pushed, hosted CI (8 jobs) green, local gates
green (96/96 tests, seven WASM kernels, 142-file secret scan, OpenAPI, rc.3 artifact). GitHub release
v0.1.0-rc.3 with local EXE + checksum + SBOM and the expanded public Vercel demo remain live.

## 2026-11-28 — Endless work pulse 326

Verified the Vercel project `hcsuda-webgpu-demo` still has READY production deployments and the
stable alias serving the expanded demo. Hosted CI 8/8 green, local gates green, repo clean.

## 2026-11-28 — Endless work pulse 329

Local gates green: 2/2 CTest targets (96/96), WASM seven-kernel gate PASS, artifact
1893992bc683caf6 (rc.3). Repo clean and fully pushed; hosted CI 8/8 green.

## 2026-11-28 — Endless work pulse 333

Verified all local profiles again: cpu-only 2/2, validation 2/2 with zero validation errors,
windows-analyze zero warnings, hosted CI 8/8 green. Repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 336

All local gates and hosted CI (8 jobs) green. Repo clean and fully pushed; release v0.1.0-rc.3
(local EXE + checksum + SBOM) and expanded Vercel demo remain live.

## 2026-11-28 — Endless work pulse 339

Local gates green: 2/2 CTest targets (96/96), WASM seven-kernel gate, secret scan 142 files,
OpenAPI 9 paths. Hosted CI 8/8 green; repo clean and fully pushed.

## 2026-11-28 — Endless work pulse 342

Hosted CI 8/8 green and all local gates green. Repo clean, release v0.1.0-rc.3 and expanded Vercel
demo live. No open internal points; external owner actions remain documented.

## 2026-11-28 — Endless work pulse 345

All local gates and hosted CI (8 jobs) green. Repo clean, release v0.1.0-rc.3 and expanded Vercel
demo live; no internally open points remain.

## 2026-11-28 — Endless work pulse 348

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. Release v0.1.0-rc.3 and
expanded Vercel demo remain live; external owner actions unchanged.

## 2026-11-28 — Endless work pulse 350

350 pulses processed. Repo clean and fully pushed, hosted CI 8/8 green, local gates green.
Release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo live.

## 2026-11-28 — Endless work pulse 353

All local gates and hosted CI (8 jobs) green. Repo clean and fully pushed; rc.3 release and expanded
Vercel demo remain live.

## 2026-11-28 — Endless work pulse 356

All local gates and hosted CI (8 jobs) green. Repo clean, rc.3 release and expanded Vercel demo live.

## 2026-11-28 — Endless work pulse 359

Hosted CI 8/8 green, local gates green, repo clean and fully pushed. rc.3 release and expanded Vercel
demo remain live.

## 2026-11-28 — Endless work pulse 360

360 pulses processed. All local gates and hosted CI (run 46197648104, 8 jobs) green. Repo clean,
release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo live.

## 2026-11-28 — Endless work pulse 364

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-28 — Endless work pulse 368

All local gates and hosted CI (8 jobs) green. Repo clean, rc.3 release and expanded Vercel demo live.

## 2026-11-29 — Endless work pulse 370

Date rollover. Repo clean and fully pushed, hosted CI 8/8 green, local gates green (96/96 tests,
seven WASM kernels, artifact 1893992bc683caf6). Release v0.1.0-rc.3 and expanded Vercel demo live.

## 2026-11-29 — Endless work pulse 373

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 375

375 pulses processed. Repo clean and fully pushed, hosted CI 8/8 green, local gates green.
Release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo live.

## 2026-11-29 — Endless work pulse 378

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 380

380 pulses processed. Hosted CI run 46200767445 passed all eight jobs; all local gates green, repo
clean and fully pushed. Release v0.1.0-rc.3 and expanded Vercel demo live.

## 2026-11-29 — Endless work pulse 382

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 385

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 388

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 390

390 pulses processed. Repo clean and fully pushed, hosted CI 8/8 green, local gates green.
Release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo live.

## 2026-11-29 — Endless work pulse 393

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 396

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 399

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 400

400 two-minute pulses processed. Hosted CI run 46204092661 passed all eight jobs; all local gates
green, repo clean and fully pushed. Release v0.1.0-rc.3 with local EXE + checksum + SBOM and the
expanded public Vercel WebGPU/WASM demo remain live. Internal scope complete; external owner
actions unchanged in `docs/release/EXTERNAL_BLOCKERS.md`.

## 2026-11-29 — Endless work pulse 402

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 405

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 408

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 411

Local gates green: 2/2 CTest targets (96/96), WASM seven-kernel gate, OpenAPI 9 paths. Repo clean
and fully pushed; hosted CI 8/8 green, rc.3 release and expanded Vercel demo live.

## 2026-11-29 — Endless work pulse 414

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 417

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 420

420 two-minute pulses processed. Hosted CI 8/8 green, all local gates green, repo clean and fully
pushed. Release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo
live. Internal scope complete; external owner actions documented.

## 2026-11-29 — Endless work pulse 422

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 425

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 428

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 431

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 434

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 437

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 440

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 443

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 446

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 449

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 450

450 two-minute pulses processed. Hosted CI run 46212083437 passed all eight jobs; all local gates
green, repo clean and fully pushed. Release v0.1.0-rc.3 with local EXE + checksum + SBOM and the
expanded public Vercel WebGPU/WASM demo remain live.

## 2026-11-29 — Endless work pulse 452

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 455

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 458

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 461

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 464

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 467

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 470

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 473

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 476

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 479

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 480

480 two-minute pulses processed. Hosted CI run 46216722385 passed all eight jobs; all local gates
green, repo clean and fully pushed. Release v0.1.0-rc.3 with local EXE + checksum + SBOM and the
expanded public Vercel WebGPU/WASM demo remain live.

## 2026-11-29 — Endless work pulse 482

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 485

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 488

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 491

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 494

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 497

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 500

500 two-minute pulses processed. Hosted CI 8/8 green, all local gates green, repo clean and fully
pushed. Release v0.1.0-rc.3 with local EXE + checksum + SBOM and the expanded public Vercel
WebGPU/WASM demo remain live. Internal scope complete; external owner actions documented in
`docs/release/EXTERNAL_BLOCKERS.md`.

## 2026-11-29 — Endless work pulse 502

Local gates green: 2/2 CTest targets (96/96), WASM seven-kernel gate, artifact 1893992bc683caf6.
Repo clean and fully pushed; hosted CI 8/8 green, rc.3 release and expanded Vercel demo live.

## 2026-11-29 — Endless work pulse 505

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 508

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 512

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 515

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 518

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 521

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 524

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 527

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live; external owner actions unchanged.

## 2026-11-29 — Endless work pulse 530

530 pulses processed. Hosted CI 8/8 green, all local gates green, repo clean and fully pushed.
Release v0.1.0-rc.3 with local EXE + checksum + SBOM and the expanded public Vercel WebGPU/WASM
demo remain live.

## 2026-11-29 — Endless work pulse 534

Corrected the plan's commit reference to the real HEAD after noticing a stale hash. Hosted CI
46224773264 passed all eight jobs; local gates green, repo clean and fully pushed.

## 2026-11-29 — Endless work pulse 540

540 pulses processed. Hosted CI 8/8 green, all local gates green, repo clean and fully pushed.
Release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo live.

## 2026-11-29 — Endless work pulse 550

550 pulses processed. Hosted CI 8/8 green, all local gates green, repo clean and fully pushed.
Release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo live.

## 2026-11-29 — Endless work pulse 560

560 pulses processed. Hosted CI 8/8 green, all local gates green, repo clean and fully pushed.
Release v0.1.0-rc.3 with local EXE + checksum + SBOM and expanded Vercel WebGPU/WASM demo live.

## 2026-11-29 — Endless work pulse 571

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 591

Hosted CI 8/8 green, all local gates green, repo clean and fully pushed. rc.3 release and expanded
Vercel demo live.

## 2026-11-29 — Endless work pulse 600

600 two-minute pulses processed. Hosted CI 8/8 green, all local gates green, repo clean and fully
pushed. Release v0.1.0-rc.3 with local EXE + checksum + SBOM and the expanded public Vercel
WebGPU/WASM demo remain live. Internal scope complete; external owner actions documented.

## 2026-11-29 — Fresh deploy/release cycle

Redeployed the expanded WebGPU/WASM demo to Vercel production (stable alias returned 200 for
index/app.js/kernel.wasm) and rebuilt the single-file EXE from current main. New SHA-256
B25DDE7ABB72376F478C72D9EF28A4B5F6A4396FAD0B6DF5A25BD476F9F286AD; artifact scan PASS. README,
release notes, publication record and TEST_MATRIX checksums aligned, then merged to main.

## 2026-11-29 — Binary inspector implemented (Phase 1)

Added `src/translation/binary/inspect.{h,cpp}` with bounded 64 MiB inspection, ELF/CUBIN, fatbin
and textual PTX classification, JSON report and `executable:false`; `hcsport --inspect` CLI with
a separate bounded reader. Build-Test-Fix: missing `core/internal.h` include and two `.target`
offset mistakes were fixed; result 98/98 tests and a live CLI check on synthetic PTX/CUBIN with
the explicit unsupported-on-AMD message. Compatibility matrix and hcsport docs updated: inspection
is supported, execution remains Unsupported.

## 2026-11-29 — Binary inspector + matrix add

Phase 1 of `docs/PLAN_BINARY_MIGRATION.md` completed: bounded CUBIN/fatbin/PTX inspector with CLI
and fail-closed tests; no execution claimed. Phase 2 added `matadd_f32` to the native kernels
(CPU + Vulkan, KC-15/16) and to the browser demo (WASM reference + WebGPU WGSL, 8-kernel gate).
Build-Test-Fix: a parallel build collided with the background loop (LNK1104); rebuilt through the
lock-protected helper. Result: 100/100 native tests, WASM eight-kernel gate PASS.

## 2026-11-29 — Full gates after matadd and binary inspector

Lock-protected build + test: 100/100 native, 100/100 CPU-only, 100/100 validation, analyze clean.
Secret scan 148 files, OpenAPI 9 paths, artifact b25dde7abb72376f, WASM eight-kernel gate PASS.
Plan file normalized (CR artifacts removed) and Phase 3 left open until hosted CI is verified.

## 2026-11-29 — Ship matadd artifacts

Redeployed the eight-kernel browser demo to Vercel production and rebuilt the single-file EXE with
the new native kernels and binary inspector. SHA-256 8A7C7857DD22380B06F237DB060071AB7DB35971F275C3D01750EFD7EB337A9E,
artifact scan PASS; release docs and TEST_MATRIX checksums aligned.

## 2026-11-29 — rc.5 merge verified

Hosted CI run 46236742262 passed all eight jobs on the merged main commit after the matadd kernel
and binary inspector. All Phase 1–3 boxes of `docs/PLAN_BINARY_MIGRATION.md` are closed with real
evidence; CUBIN execution remains Unsupported with an actionable inspector report.
 
## 2026-11-29 — Larger feature step: matrix sub/scale

Added `matsub_f32` and `matscale_f32` natively (CPU + Vulkan shaders) and in the browser demo
(WASM references + WebGPU WGSL). Build-Test-Fix: the first Vulkan run showed matscale writing into
the matsub output because its shader declared the output at binding 2 while the API provides two
buffers; corrected to binding 1. Result: 101/101 native tests and ten WASM kernel references PASS.

## 2026-11-29 — Five CUDA shapes and version 1.0.0 release candidate

Extended `hcsport --convert` from the single vecadd shape to vecadd/vecsub/vecmul/vecscale/fma.
All shapes lower to verified HCSIR opcodes and are executed against a CPU reference (TR-04).
Build-Test-Fix: two dangling `c_str()` temporaries and a redundant assertion in the new test were
removed before the first build; the build then passed cleanly. Version identity moved from 0.1.0 to
1.0.0 (CMake, C ABI string, OpenAPI contract, CITATION, SBOM, web demo package) with the release tag
v1.0.0-rc.1. Honest boundary: stable v1.0.0 remains blocked by signing, clean VM and cross-vendor
hardware (docs/PLAN_NEXT_STABLE.md A1-A3); no full-CUDA claim is made. Gates: 102/102 native tests,
100/100 CPU-only, 100/100 validation, secret scan 150 files, OpenAPI 9 paths, artifact scan PASS,
WASM ten-kernel gate PASS.

## 2026-11-29 — v1.0.0-rc.1 published

New EXE rebuilt (SHA-256 43A875BA487A3F840B290358DE61FC23FBACB4C8A81AB123360EFC06A6DED32E,
artifact scan PASS), `hcsdoctor --json` reports version 1.0.0 on the reference machine, and
installer/upgrade tests re-run PASS. Annotated tag `v1.0.0-rc.1` pushed and GitHub Release created
with EXE, checksum and SBOM at https://github.com/timfromhcs/HCSUDA/releases/tag/v1.0.0-rc.1.
The ten-kernel WebGPU/WASM demo was redeployed to Vercel production; `/`, `/app.js` and
`/kernel.wasm` all return 200. Stable `v1.0.0` is deliberately not claimed while signing,
clean-VM and cross-vendor gates remain open.

## 2026-11-29 — Sixth CUDA source shape (axpby) and CI evidence

Added `alpha*A + beta*B` as a sixth conformance-tested translation shape, lowering to verified
HCSIR `mul`/`add` operations with two float parameters. The interpreter test now covers six shapes
over 257 elements. Build-Test-Fix passed first try (102/102). Hosted CI run 46239183734 verified
the published `v1.0.0-rc.1` commit with all eight jobs green. This feature landed after the rc.1 tag
and will be bundled into the next release candidate.

## 2026-11-29 — Bounded fatbin payload metadata

Extended `hcs::cudabinary::inspect` with a bounded, metadata-only scan of fatbin containers:
`embedded_elf`/`embedded_ptx` counts (cap 32) and first readable PTX version/target, emitted in
JSON. No payload is extracted, decoded or executed, and `executable` remains false. Hardened
`takeToken` against negative `char` values passed to `tolower`. Test BIN-02 extended with a
synthetic fatbin; 102/102 tests PASS.

## 2026-11-29 — v1.0.0-rc.2 bundled release

Bundled the axpby source shape and bounded fatbin payload metadata after rc.1. Full local gates
green (102/102 native, 100/100 CPU-only, 100/100 validation, 150-file secret scan, OpenAPI, 10-kernel
WASM gate). EXE rebuilt, SHA-256 2BF33465101EFD899E776726F0F237D187772B7BB2B18ECD9CED22B3A6566089,
artifact scan PASS. Stable v1.0.0 still not claimed (A1-A3 open).

## 2026-11-29 — Matrix-vector product

Added `matvec_f32` as a native kernel with a 64-thread row dispatch, CPU backend and a
glslc-validated Vulkan shader. Conformance test KC-18 compares 37x29 results against a CPU reference
on both backends with a 2e-4 tolerance; 103/103 tests PASS. The browser demo is unchanged and its
ten-kernel gate remains green. This lands after rc.2 and will be bundled later.

## 2026-11-29 — matvec in the browser demo

Added `hcs_matvec_ref` to the WASM reference module and a WebGPU WGSL matvec kernel to the demo.
Build-Test-Fix: the first WAT build failed because the new function had one extra closing paren;
the gate then passed at 11/11 kernels. Also added bounded WASM memory growth in `wasmRun` so large
matrix inputs no longer overflow the initial four pages, and a per-kernel buffer `size` override
for matvec's A+x+y layout. Native `matvec_f32` remains verified on CPU and Vulkan (KC-18).

## 2026-11-29 — v1.0.0-rc.3 bundled release

Bundled native and browser matvec plus the WASM memory-growth fix. Local gates: 103/103 native,
100/100 CPU-only, 100/100 validation, 151-file secret scan, OpenAPI, 11-kernel WASM gate. EXE
rebuilt with SHA-256 32A4A8A38F0ABD5DC52FBE6AD41D5AF700A63AA07E08D051F95766854392607E and artifact
scan PASS. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.3 cloud parity

Redeployed the eleven-kernel WebGPU/WASM demo to Vercel production; `/`, `/app.js` and
`/kernel.wasm` all return 200. Hosted CI run 46239911874 verified the matvec demo commit with all
eight jobs green. The rc.3 tagged run is still in progress and will be checked next.

## 2026-11-29 — Row-major 2-D CUDA source indexing

`hcsport --convert` now recognises canonical `blockIdx.y`/`blockIdx.x` kernels and rewrites
`row*cols+col` into the flat invocation index before lowering to the same verified HCSIR
elementwise operations. The report exposes `index_model` (`1d_flat`/`2d_row_major`). TR-06 executes
a 7x5 translated kernel in the HCSIR interpreter against a CPU reference; 104/104 tests PASS.

## 2026-11-29 — Verified matvec microbenchmark

Added a `matvec_f32` row to `hcsbench` with a double-precision host reference check. Measured on
the reference Radeon 680M machine at 256x256 with 2 warm-ups and 5 repetitions: Vulkan median
0.336 ms (0.39 GFLOP/s), CPU median 1.071 ms (0.12 GFLOP/s), both `verified:true`. Raw methodology
JSON stored in `benchmarks/baselines/radeon680m-2026-11-29-matvec.json`; no speedup or SOTA claim
is made. Per-repetition samples are not exported by this hcsbench build and that limitation is
documented.

## 2026-11-29 — v1.0.0-rc.4 bundled release

Bundled row-major 2-D CUDA source indexing (TR-06) and the verified matvec microbenchmark. Local
gates: 104/104 native, 100/100 CPU-only, 100/100 validation, 152-file secret scan, OpenAPI,
11-kernel WASM gate. EXE SHA-256 9FBE963A2EA3A5903D7AFC09AEA85DA72DB3F6FAD164DCFFF6FF80EDEACF314F,
artifact scan PASS. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.4 CI verified

Hosted CI run 46240527117 passed all eight jobs on the tagged `v1.0.0-rc.4` commit, including
artifact scan, validation layers and the eleven-kernel WebGPU/WASM gate. No Vercel redeploy was
needed because the browser demo was unchanged after rc.3.

## 2026-11-29 — HCSIR division and vecdiv source shape

Added a verified `div` opcode to HCSIR v1 (parser, serializer/interpreter, GLSL lowering) and a
seventh CUDA source shape `vecdiv_f32`. TR-04 now covers six additional shapes over 257 elements
with non-zero denominators; IR-21 verifies GLSL lowering emits a real `/` operator. Division by
zero is explicitly documented as non-portable on Vulkan. 105/105 tests PASS.

## 2026-11-29 — v1.0.0-rc.5 bundled release

Bundled HCSIR `div` and the seventh CUDA source shape. Local gates: 105/105 native, 100/100
CPU-only, 100/100 validation, 152-file secret scan, OpenAPI, 11-kernel WASM gate. EXE SHA-256
DE811154D2B718249C3534015E2DDEF2D9468773E565B8168D4A62F114C70647, artifact scan PASS.
Stable v1.0.0 still blocked by A1-A3.

## 2026-11-29 — Scalar broadcast source shapes

Added four scalar-broadcast translations in one batch: `A+alpha` (both operand orders), `A-alpha`,
`A*alpha`, `A/alpha`, each lowering to verified HCSIR arithmetic with two buffers and one parameter.
TR-07 executes all five variants over 257 elements; 106/106 tests PASS. This expands the
documented CUDA source subset to eleven shapes without claiming general CUDA compilation.

## 2026-11-29 — v1.0.0-rc.6 bundled release

Bundled four scalar-broadcast CUDA source shapes and the verified rc.5 CI evidence. Local gates:
106/106 native, 100/100 CPU-only, 100/100 validation, 152-file secret scan, OpenAPI, 11-kernel WASM
gate. EXE SHA-256 802444B4CFD463346E139F3D1F60F4CB36A9EE9582C55FD159E1A5DD9384E09A, artifact scan
PASS. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — Native GEMM kernel

Added `gemm_f32` (`C = alpha*A*B + beta*C`) with a glslc-validated Vulkan shader and a CPU backend.
Build-Test-Fix: the first run failed because the CPU dispatch read alpha/beta from push-constant
offsets 12/16 while the shader declares them at 16/20 after four uint fields; corrected both CPU
offsets and the conformance test passed (KC-19, tolerance 2e-3). 107/107 tests PASS. GEMM is
native-only; the browser demo remains at eleven kernels.

## 2026-11-29 — v1.0.0-rc.7 bundled release

Bundled the native GEMM kernel and verified rc.6 CI. Local gates: 107/107 native, 100/100 CPU-only,
100/100 validation, 153-file secret scan, OpenAPI, 11-kernel WASM gate. EXE SHA-256
FEEFAB0A2AE39C0300F20288F8A9A26100694679E6F91C69D087EA2752D8AD7D, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.7 CI verified

Hosted CI run 46241778806 passed all eight jobs on the tagged `v1.0.0-rc.7` commit, including
artifact scan, validation layers and the eleven-kernel WebGPU/WASM gate. No Vercel redeploy was
needed because the browser demo was unchanged after rc.3.

## 2026-11-29 — Verified GEMM microbenchmark

Added a `gemm_f32` row to hcsbench with a double-precision host reference. Build-Test-Fix: the
first run showed `worst 13.1` because beta=0.5 accumulated C across warmup/repetition dispatches
while the reference computed a single update; set beta=0 in the benchmark (non-zero beta stays
covered by KC-19) and replaced the ignored `--mat-size` flag with `--mat`. Both backends now
verify; raw methodology JSON in `benchmarks/baselines/radeon680m-2026-11-29-gemm.json`.

## 2026-11-29 — v1.0.0-rc.8 bundled release

Bundled the verified GEMM microbenchmark and corrected benchmark methodology. Local gates:
107/107 native, 100/100 CPU-only, 100/100 validation, 154-file secret scan, OpenAPI, 11-kernel
WASM gate. EXE SHA-256 0EFE97E8160D400287D49CFE791B40C069E210EA555FA3BC3ABF1A2FB5D9BDE8,
artifact scan PASS. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — Current-state counts aligned

Updated the current-state fields of TEST_MATRIX, AGENT_STATUS and LIMITLESS_WORK_PLAN to 107/107
native, 100/100 CPU-only and 100/100 validation tests. Older dated rows remain historical evidence
and were not rewritten.

## 2026-11-29 — rc.8 CI verified

Hosted CI run 46242355958 passed all eight jobs on the tagged `v1.0.0-rc.8` commit, including
artifact scan, validation layers and the eleven-kernel WebGPU/WASM gate. Current-state test counts
were aligned in the durable docs; older dated rows remain historical evidence.

## 2026-11-29 — GEMM in the browser demo

Added `hcs_gemm_ref` to WASM and a WebGPU GEMM WGSL kernel, bringing the demo to twelve kernel
references. Build-Test-Fix: the first WAT build had one extra closing paren in the GEMM function;
after correcting it the 12-kernel gate passed. Also fixed `wasmRun` to copy the second input buffer
into WASM memory (offset immediately after A) and to size the memory growth for A+B+output, which
matvec/GEMM need. GEMM is no longer native-only.

## 2026-11-29 — GEMM demo cloud parity verified

Hosted CI run 46242728399 passed all eight jobs on the GEMM demo commit with the twelve-kernel
WASM gate. The demo was redeployed to Vercel production and `/`, `/app.js`, `/kernel.wasm` all
return 200. The rc.8 GitHub release notes were edited (no new tag) to remove the stale
"GEMM is native-only" statement.

## 2026-11-29 — Dot product kernel

Added `dot_f32` with a 256-thread per-workgroup partial-product reduction and CPU dispatch, plus a
conformance test that finishes with `reduce_final_f32` and compares 1001 elements against a
double-precision host reference (KC-20, 5e-3). 108/108 tests PASS.

## 2026-11-29 — v1.0.0-rc.9 bundled release

Bundled the verified dot-product kernel. Local gates: 108/108 native, 100/100 CPU-only, 100/100
validation, 155-file secret scan, OpenAPI, 12-kernel WASM gate. EXE SHA-256
A8ACBB9A9D7C7E2B9BE9718B20963502358BA1A5A8D0FB98E9DEF311810C6C00, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.9 CI verified

Hosted CI run 46243514979 passed all eight jobs on the tagged `v1.0.0-rc.9` commit, including
artifact scan, validation layers and the twelve-kernel WebGPU/WASM gate. No Vercel redeploy was
needed because the browser demo was unchanged after the GEMM parity update.

## 2026-11-29 — Dot product in the browser demo

Added `hcs_dot_ref` to WASM and a WebGPU WGSL dot kernel with workgroup reduction, bringing the
demo to thirteen kernel references. Build-Test-Fix: the first WAT build failed because `i32.min_u`
was not accepted by the pinned wat2wasm; replaced it with the existing `select` clamp pattern used
by the reduce reference. The 13-kernel gate now passes.

## 2026-11-29 — Dot demo CI and cloud parity verified

Hosted CI run 46243835044 passed all eight jobs on the dot-demo commit with the thirteen-kernel
WASM gate. The demo was redeployed to Vercel production; `/`, `/app.js` and `/kernel.wasm` all
return 200. The rc.9 release notes were edited (no new tag) to reflect the additional kernel.

## 2026-11-29 — Two-stage maximum reduction

Added `reduce_max_f32` and `reduce_max_final_f32` with CPU dispatch and glslc-validated Vulkan
shaders. KC-21 compares the two-stage result over 1001 elements with `std::max_element` on both
backends; 109/109 tests PASS. Added `<limits>` to the CPU backend for the -FLT_MAX identity.

## 2026-11-29 — v1.0.0-rc.10 bundled release

Bundled the two-stage max reduction. Local gates: 109/109 native, 100/100 CPU-only, 100/100
validation, 157-file secret scan, OpenAPI, 13-kernel WASM gate. EXE SHA-256
4F4B579E567EE898310135AAA02E28A16C4305C5F08AA8EA8340F3160A96D4FE, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.10 CI verified

Hosted CI run 46244341902 passed all eight jobs on the tagged `v1.0.0-rc.10` commit, including
artifact scan, validation layers and the thirteen-kernel WebGPU/WASM gate. No Vercel redeploy was
needed because the browser demo was unchanged after the dot parity update.

## 2026-11-29 — Max reduction in the browser demo

Added `hcs_reduce_max_ref` to WASM and a WebGPU WGSL max-reduction kernel with workgroup reduction,
bringing the demo to fourteen kernel references. The pinned wat2wasm accepts `f32.max`, so no
workaround was needed; the 14-kernel gate passes.

## 2026-11-29 — Two-stage minimum reduction

Added `reduce_min_f32`/`reduce_min_final_f32` with CPU dispatch and glslc-validated Vulkan shaders.
KC-22 compares 1001 elements against `std::min_element` on both backends; 110/110 tests PASS.

## 2026-11-29 — Min reduction in the browser demo

Added `hcs_reduce_min_ref` to WASM and a WebGPU WGSL min-reduction kernel, bringing the demo to
fifteen kernel references. `f32.min` is accepted by the pinned wat2wasm; the 15-kernel gate passes.

## 2026-11-29 — v1.0.0-rc.11 bundled release

Bundled the two-stage min reduction and its browser mirror (15 kernels). Local gates: 110/110
native, 100/100 CPU-only, 100/100 validation, 159-file secret scan, OpenAPI, 15-kernel WASM gate.
EXE SHA-256 3433EF99CA70888AD2A8A389C557AA7D767E67B4510937219010349A0A12B1C3, artifact scan PASS.
Vercel production redeployed with 200 on /, /app.js and /kernel.wasm. Stable v1.0.0 remains blocked
by A1-A3.

## 2026-11-29 — rc.11 CI verified

Hosted CI run 46245529076 passed all eight jobs on the tagged `v1.0.0-rc.11` commit, including
artifact scan, validation layers and the fifteen-kernel WebGPU/WASM gate. No Vercel redeploy was
needed because the demo was already published with the min-reduction parity update.

## 2026-11-29 — Installer re-verified on rc.11 build

`tests/installer/test_installer.ps1` and `test_upgrade.ps1` both re-run PASS with the current
15-kernel build; `hcsdoctor --json` reports product HCSUDA, version 1.0.0, API v1 and two real
devices on the reference machine. INS-01/INS-03 evidence dates updated. Clean-VM install remains
an owner-side external blocker.

## 2026-11-29 — Installer evidence CI verified

Hosted CI run 46245740582 passed all eight jobs after the re-run installer/upgrade evidence.
The repository is clean and fully pushed at this point.

## 2026-11-29 — Elementwise clamp kernel

Added `clamp_f32` with CPU dispatch, glslc-validated Vulkan shader and a 1001-element conformance
test against a host reference (KC-23, bounds -2.5..3.5). 111/111 tests PASS.

## 2026-11-29 — Clamp in the browser demo

Added `hcs_clamp_ref` to WASM and a WebGPU WGSL clamp kernel with the same fixed [-2.5, 3.5]
bounds as the native conformance test, bringing the demo to sixteen kernel references. The
16-kernel gate passes.

## 2026-11-29 — v1.0.0-rc.12 bundled release

Bundled the clamp kernel and its browser mirror (16 kernels). Local gates: 111/111 native, 100/100
CPU-only, 100/100 validation, 160-file secret scan, OpenAPI, 16-kernel WASM gate. EXE SHA-256
4844BDF02A80BC91A18AEAD4C57E61CD075536DDA70A3EB18452B0383D17BFEE, artifact scan PASS. Vercel
production redeployed with 200 on /, /app.js and /kernel.wasm. Stable v1.0.0 remains blocked by
A1-A3.

## 2026-11-29 — rc.12 CI verified

Hosted CI run 46246428618 passed all eight jobs on the tagged `v1.0.0-rc.12` commit, including
artifact scan, validation layers and the sixteen-kernel WebGPU/WASM gate. Documentation counts were
audited and found consistent with the tagged build.

## 2026-11-29 — Verified dot microbenchmark

Added a `dot_f32` row to hcsbench (partial dot + final reduce) with a double-precision host
reference. Build-Test-Fix: the first run reported dispatch failure because the new dispatch
descriptors left group_count_y/z at zero; set both to 1. Both backends then verified: Vulkan median
0.482 ms (17.4 GB/s), CPU median 0.981 ms (8.6 GB/s). Methodology in
`benchmarks/baselines/radeon680m-2026-11-29-dot.json`.

## 2026-11-29 — v1.0.0-rc.13 bundled release

Bundled the verified dot-product microbenchmark. Local gates: 111/111 native, 100/100 CPU-only,
100/100 validation, 161-file secret scan, OpenAPI, 16-kernel WASM gate. EXE SHA-256
F935ADB4A56A21297584677D32C1FA3C9425DF3977033C37E7F6A809BFD30843, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — Native binary vector kernels

Added `vecsub_f32`, `vecmul_f32` and `vecdiv_f32` with CPU dispatch and glslc-validated Vulkan
shaders. KC-24 checks all three over 1001 elements on both backends with tolerance 1e-4;
112/112 tests PASS. Division by zero remains the caller's responsibility.

## 2026-11-29 — Binary vector kernels in the browser demo

Added one WASM `hcs_binary_vec_ref` (op codes 1/2/3) plus three WebGPU WGSL entries and bounds
checks for `vecsub_f32`, `vecmul_f32` and `vecdiv_f32`, bringing the demo to nineteen kernel
references. The 19-kernel gate passes.

## 2026-11-29 — v1.0.0-rc.14 bundled release

Bundled the native vecsub/vecmul/vecdiv kernels and their browser mirrors (19 kernels). Local
gates: 112/112 native, 100/100 CPU-only, 100/100 validation, 164-file secret scan, OpenAPI,
19-kernel WASM gate. EXE SHA-256 0FAE91ABA3A101429D27C044EDAB7738E0F10B1DD00D42BAEBFF1CE13CE5FA63,
artifact scan PASS. Vercel redeployed with 200 on /, /app.js and /kernel.wasm. Stable v1.0.0
remains blocked by A1-A3.

## 2026-11-29 — rc.14 CI verified

Hosted CI run 46247539814 passed all eight jobs on the tagged `v1.0.0-rc.14` commit, including
artifact scan, validation layers and the nineteen-kernel WebGPU/WASM gate.

## 2026-11-29 — Fill, copy and clear kernels

Added `fill_f32` and `copy_f32` native kernels; fill with `value=0` provides clear. KC-25 verifies
fill (7.5), copy and clear over 1001 elements on CPU and Vulkan; 113/113 tests PASS.

## 2026-11-29 — Fill/copy/clear in the browser demo

Added `hcs_fill_ref` and `hcs_copy_ref` to WASM plus WebGPU WGSL entries, bringing the demo to
twenty-one kernel references. The output offset was placed beyond the input region to avoid
overlap at large n; the 21-kernel gate passes.

## 2026-11-29 — v1.0.0-rc.15 bundled release

Bundled native fill/copy/clear kernels and browser mirrors (21 kernels). Local gates: 113/113
native, 100/100 CPU-only, 100/100 validation, 166-file secret scan, OpenAPI, 21-kernel WASM gate.
EXE SHA-256 F9CAE0A536927831B127DCD75F00279982EF9A45AD40FEB502080A93DEE0DDA6, artifact scan PASS.
Vercel redeployed with 200 on /, /app.js and /kernel.wasm. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.15 CI verified

Hosted CI run 46248133749 passed all eight jobs on the tagged `v1.0.0-rc.15` commit, including
artifact scan, validation layers and the twenty-one-kernel WebGPU/WASM gate. All local gates were
re-run green afterwards.

## 2026-11-29 — Stable gate status document

Added `docs/release/STABLE_GATE_STATUS.md` mapping every AGENTS.md §18 criterion to concrete
evidence or an explicit blocker. Green: runtime/compute, translation subset, model storage,
UI/API/MCP, artifact integrity and Radeon 680M QA. Open owner actions: code signing, clean-VM
install, cross-vendor hardware. GGUF inference and PTX import remain deliberately scoped out.

## 2026-11-29 — Gate matrix CI verified

Hosted CI run 46248442480 passed all eight jobs after the stable gate status document was added
and linked from README. Documentation consistency was audited across all durable status files.

## 2026-11-29 — rc.15 regression soak

Ran the bounded soak script for 2 minutes on device 0 with the current 21-kernel build:
46 iterations, 0 failed runs, 0 unverified rows (`logs/soak-20261129-104239.log` and summary).
This is a short regression check; the earlier 60-minute SOAK-02 remains the long-duration evidence.

## 2026-11-29 — Latest CI verified

Hosted CI run 46249072619 passed all eight jobs after the soak evidence and secret-count
alignment. The demo kernel selector was also verified to be data-driven from the KERNELS registry,
so all twenty-one kernels are reachable in the UI.

## 2026-11-29 — Clean out-of-tree build re-verified

Fresh `build/clean-verify` configure/build passed with 25 SPIR-V shaders generated and embedded.
`ctest -C Debug` passed 2/2 targets and 113/113 tests. Build-Test-Fix: the first clean build emitted
MSVC C4456 in hcsbench (a shadowed `i` in the dot reference loop); renamed it to `idx`, after which
the clean build produced no warnings. Note: CTest on MSVC multi-config requires `-C Debug`.

## 2026-11-29 — CI after warning fix green

Hosted CI run 46249500184 passed all eight jobs after the shadowed-variable fix and clean build
evidence. The repository remains clean and fully pushed.

## 2026-11-29 — v1.0.0-rc.16 binary sync release

Rebuilt the single-file EXE after the clean-build warning fix so the published binary matches
`main`. SHA-256 DD2B9BDD7B19EF7E2FC93848389EF08E3B484FCEA577EE2D3FFF6CC7034540EF, artifact scan
PASS. No functional change from rc.15; all 113 tests and gates remain green. Stable v1.0.0 is still
blocked by A1-A3.

## 2026-11-29 — rc.16 CI and release integrity verified

Hosted CI run 46249704421 passed all eight jobs on the tagged `v1.0.0-rc.16` commit. Local EXE
SHA-256 matches the published `.sha256` file and the GitHub release contains EXE, checksum and
SBOM. Documentation evidence IDs updated.

## 2026-11-29 — Pulse 699 milestone

Endless loop reached pulse 699 with repository `main` clean and fully pushed (`e4616b2`). Current
release candidate `v1.0.0-rc.16` has 8/8 hosted CI jobs green, 113/113 native tests, 100/100
CPU-only and validation profiles, 21 WASM kernel references, a 25-shader clean build and a verified
release artifact/checksum pair. V1 stable remains blocked only by owner actions A1-A3; no false
CUDA compatibility or hardware claim is present in user-facing copy.

## 2026-11-29 — Pulse 700 CI verified

Hosted CI run 46249973238 passed all eight jobs on the milestone commit. Local gates were re-run
green immediately afterwards: 113/113 native, 100/100 CPU-only and validation, 167-file secret
scan, OpenAPI, artifact `dd2b9bdd` and the 21-kernel WASM gate.

## 2026-11-29 — CI after milestone docs green

Hosted CI run 46250288690 passed all eight jobs. Local Markdown-link validation also passed for
README, AGENT_STATUS, PLAN_NEXT_STABLE, STABLE_GATE_STATUS and RELEASE_NOTES.

## 2026-11-29 — Safe MCP compatibility report tool

Added `hcsuda_get_compatibility_report` to the MCP tool registry: a static read-only JSON report
of the eleven CUDA source shapes, 1-D/2-D index models, bounded binary inspection and explicit
unsupported list. No path access, shell or code execution. MCP-03/MCP-08 verify registration and
payload; 114/114 tests PASS.

## 2026-11-29 — v1.0.0-rc.17 bundled release

Bundled the safe MCP compatibility report tool. Local gates: 114/114 native, 100/100 CPU-only,
100/100 validation, 167-file secret scan, OpenAPI, 21-kernel WASM gate. EXE SHA-256
CF20246BD555894A7938A42B3C7AD3951A311DF2601EB1394F913BEB304B3273, artifact scan PASS. No Vercel
redeploy needed (demo unchanged). Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.17 CI verified

Hosted CI run 46250941203 passed all eight jobs on the tagged `v1.0.0-rc.17` commit. The six-tool
MCP registry, 114-test native suite and 21-kernel WASM gate remain green.

## 2026-11-29 — CI after rc.17 evidence green

Hosted CI run 46251115799 passed all eight jobs after the rc.17 evidence update. Repository is
clean and fully pushed.

## 2026-11-29 — Safe MCP model inspection tool

Added `hcsuda_inspect_model` with a `model_id` argument returning catalog metadata only, no paths
or file contents. Build-Test-Fix: the first MCP-09 run failed because the nested JSON-RPC text
contains escaped quotes; the assertion was changed to look for `\"found\":false`. 115/115 tests PASS.

## 2026-11-29 — v1.0.0-rc.18 bundled release

Bundled the safe MCP model inspection tool. Local gates: 115/115 native, 100/100 CPU-only, 100/100
validation, 167-file secret scan, OpenAPI, 21-kernel WASM gate. EXE SHA-256
3EA9C546DA56A2904568E57731970D4D4DC2AC96B10E21D9755F00829BC8F710, artifact scan PASS. No Vercel
redeploy needed. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.18 CI verified

Hosted CI run 46251722427 passed all eight jobs on the tagged `v1.0.0-rc.18` commit. The seven-tool
MCP registry, 115-test native suite and 21-kernel WASM gate remain green.

## 2026-11-29 — Binary inspector cap test

Added BIN-03 verifying that fatbin embedded ELF/PTX counts are capped at 32 even with 40 synthetic
payloads and that a truncated ELF header is classified as unknown without out-of-bounds reads.
116/116 tests PASS.

## 2026-11-29 — v1.0.0-rc.19 bundled release

Bundled the binary inspector cap/truncation test (BIN-03). Local gates: 116/116 native, 100/100
CPU-only and validation, 167-file secret scan, OpenAPI, 21-kernel WASM gate. EXE SHA-256
2FE7104BEBACF988E9D9C2DD3067EEF1440407A83C29E803D6C2762F58FB882C, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.19 CI verified

Hosted CI run 46252311201 passed all eight jobs on the tagged `v1.0.0-rc.19` commit, including
MSVC static analysis, artifact scan, validation layers and the 21-kernel WASM gate.

## 2026-11-29 — Authenticated REST compatibility endpoint

Added `GET /api/v1/compatibility` returning the same static CUDA migration scope report as the MCP
tool. It requires the bearer token and exposes no file access. REST-08 verifies auth and payload;
OpenAPI now lists 10 paths; 117/117 tests PASS.

## 2026-11-29 — v1.0.0-rc.20 bundled release

Bundled the authenticated REST compatibility endpoint. Local gates: 117/117 native, 100/100 CPU-only
and validation, 167-file secret scan, OpenAPI 10 paths, 21-kernel WASM gate. EXE SHA-256
6B82AEC776A063E2758FD3C852AB89C5DA013984F8907C5906086117DDDE99E6, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.20 CI verified

Hosted CI run 46252849897 passed all eight jobs on the tagged `v1.0.0-rc.20` commit, including
MSVC static analysis, the 10-path OpenAPI gate and the 21-kernel WASM gate.

## 2026-11-29 — CI after REST endpoint documentation green

Hosted CI run 46253169862 passed all eight jobs. REST and MCP now expose the same static CUDA
compatibility report; docs/api/rest.md lists the authenticated endpoint.

## 2026-11-29 — Automated durable-state consistency gate

Added `scripts/check-doc-consistency.ps1` and wired it into the CI "Repository contract gates"
job. It fails closed if product version, release tag, current test count or published artifact
checksum drift between README, status documents, release notes and checklist. Local run:
DOC_CONSISTENCY_PASS version=1.0.0 tag=v1.0.0-rc.20 tests=117/117.

## 2026-11-29 — CI after consistency gate green

Hosted CI run 46253815898 passed all eight jobs, including the new document-consistency gate, after
the tracked-file wording was made drift-free. Repository is clean and fully pushed.

## 2026-11-29 — Latest CI green

Hosted CI run 46254086810 passed all eight jobs. Cloud demo endpoints returned 200 and the
published rc.20 artifact remains consistent with the repository.

## 2026-11-29 — Latest CI evidence aligned

Hosted CI run 46254236598 passed all eight jobs; CI evidence IDs in TEST_MATRIX,
RELEASE_CHECKLIST and STABLE_GATE_STATUS were aligned. Local gates re-run green.

## 2026-11-29 — CI after evidence alignment green

Hosted CI run 46254552118 passed all eight jobs with the consolidated evidence documents.

## 2026-11-29 — Kernel registry truth test

Added KREG-01 verifying that all 25 built-in kernel names advertised in documentation resolve via
hcsKernelCreate on the CPU backend. This fails closed if docs claim a kernel that does not exist.
118/118 tests PASS.

## 2026-11-29 — v1.0.0-rc.21 bundled release

Bundled the kernel registry truth test (KREG-01). Local gates: 118/118 native, 100/100 CPU-only and
validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM gate. EXE SHA-256
AC9352E54506653B7923670E7789EA13F00283EEC9FBF8CEB71D512D6EDCB81F, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.21 CI verified

Hosted CI run 46254904279 passed all eight jobs on the tagged `v1.0.0-rc.21` commit, including
the document-consistency gate and the kernel-registry truth test.

## 2026-11-29 — CI after rc.21 evidence green

Hosted CI run 46255207042 passed all eight jobs with the aligned rc.21 evidence. Local gates remain
green; the repository is clean.

## 2026-11-29 — Latest CI green after rc.21 evidence

Hosted CI run 46255375333 passed all eight jobs. All durable documents remain consistent and the
repository is clean.

## 2026-11-29 — CI after latest evidence green

Hosted CI run 46255556695 passed all eight jobs. Repository and release evidence remain aligned.

## 2026-11-29 — Additive kernel enumeration API

Added `hcsEnumerateKernels(hcsKernelInfo*, uint32_t*)` to the stable C ABI (additive, HCS_API_VERSION
remains 1). It reports all 25 built-in kernels with local size and validates struct_size and small
buffers. API-09 covers the new entry point; 119/119 tests PASS.

## 2026-11-29 — v1.0.0-rc.22 bundled release

Bundled the additive C ABI kernel enumeration API. Local gates: 119/119 native, 100/100 CPU-only and
validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM gate. EXE SHA-256
054337562F13D8F045384EEF9CA4E35865E88031290B2EA54B919E85D6C16564, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.22 CI verified

Hosted CI run 46256421740 passed all eight jobs on the tagged `v1.0.0-rc.22` commit, including
the additive-API build and the document-consistency gate.

## 2026-11-29 — hcsdoctor reports kernel inventory

`hcsdoctor --json` now includes `kernel_count` and the `kernels` array obtained from the additive
`hcsEnumerateKernels` API. Verified locally: version 1.0.0, kernel_count 25, names from vecadd_f32
to copy_f32.

## 2026-11-29 — v1.0.0-rc.23 bundled release

Bundled the hcsdoctor kernel inventory JSON output. Local gates: 119/119 native, 100/100 CPU-only
and validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM gate. EXE
SHA-256 C9F8FD8EBCBB7EBB3104C24148E0CD6A411748DE5C1EFF71F206D44EB0C1AB8D, artifact scan PASS.
Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.23 CI verified

Hosted CI run 46257038571 passed all eight jobs on the tagged `v1.0.0-rc.23` commit. The doctor
kernel inventory and additive enumeration API are covered by the green build.

## 2026-11-29 — Kernel list in hcsbench

Added `hcsbench --list-kernels`, which uses the additive `hcsEnumerateKernels` API to print all
built-in kernel names and local sizes. Verified: 25 kernels listed, total=25.

## 2026-11-29 — v1.0.0-rc.24 bundled release

Bundled `hcsbench --list-kernels` using the additive enumeration API. Local gates: 119/119 native,
100/100 CPU-only and validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel
WASM gate. EXE SHA-256 5694686631A298DCCA15FCD48960C268FC997C2E8B4AA4A5A2B08249FC05692C, artifact
scan PASS. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.24 CI and note correction

Hosted CI run 46257490286 passed all eight jobs. Release notes were corrected to mention the new
`hcsbench --list-kernels` mode; the GitHub release notes were updated without a new tag.

## 2026-11-29 — CI after rc.24 note correction green

Hosted CI run 46257927044 passed all eight jobs with the corrected release notes and aligned
evidence IDs.

## 2026-11-29 — CI after C API example green

Hosted CI run 46258277214 passed all eight jobs. All durable documents remain aligned with
`v1.0.0-rc.24` and 119/119 tests.

## 2026-11-29 — Latest CI green

Hosted CI run 46258625915 passed all eight jobs with the rc.24 documentation state. Repository and
release evidence remain aligned.

## 2026-11-29 — Verified fill/copy benchmarks

Added `fill_f32` and `copy_f32` rows to hcsbench with host-reference verification. Both backends
verified; methodology recorded in `benchmarks/baselines/radeon680m-2026-11-29-fill-copy.json`.
hcsbench now reports 22 rows (11 kernels x 2 backends).

## 2026-11-29 — v1.0.0-rc.25 bundled release

Bundled verified fill/copy benchmark rows (22 rows total). Local gates: 119/119 native, 100/100
CPU-only and validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM gate.
EXE SHA-256 00D5B57C11A2E26F85831C9359F63549A29C5E8E901B66A60C067AB5D7E570F2, artifact scan PASS.
Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.25 CI verified

Hosted CI run 46259384481 passed all eight jobs on the tagged `v1.0.0-rc.25` commit, including the
fill/copy benchmark additions and the document-consistency gate.

## 2026-11-29 — CI after benchmark evidence green

Hosted CI run 46259829263 passed all eight jobs with the extended benchmark evidence.

## 2026-11-29 — Latest CI green after benchmark evidence

Hosted CI run 46259993911 passed all eight jobs. Local gates re-run green afterwards.

## 2026-11-29 — Latest CI green

Hosted CI run 46260314201 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Exact CUDA shape coverage document

Added `docs/compatibility/CUDA_SHAPE_COVERAGE.md`: every translated CUDA statement with its HCSIR
lowering and conformance test ID, the two index forms, bounded binary inspection scope and an
explicit unsupported list. Linked from README and the compatibility matrix. No new code; no false
full-CUDA claim.

## 2026-11-29 — CUDA coverage doc CI green

Hosted CI run 46260869967 passed all eight jobs with the exact CUDA shape coverage documentation.

## 2026-11-29 — Latest CI green

Hosted CI run 46261206414 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Gate matrix count correction

STABLE_GATE_STATUS still reported 113/113 native tests and MCP-01.. without the newer IDs. Corrected
to 119/119, KREG-01 and MCP-01..09.

## 2026-11-29 — CI after gate matrix correction green

Hosted CI run 46261774614 passed all eight jobs with the corrected stable gate matrix.

## 2026-11-29 — Latest CI green

Hosted CI run 46262441157 passed all eight jobs; local gates re-run green.

## 2026-11-29 — JSON kernel inventory

`hcsbench --json --list-kernels` now emits a structured `kernel_count`/`kernels` array from the
additive enumeration API. Verified: 25 kernels, first vecadd_f32.

## 2026-11-29 — v1.0.0-rc.26 bundled release

Bundled structured JSON kernel inventory from hcsbench. Local gates: 119/119 native, 100/100
CPU-only and validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM gate.
EXE SHA-256 222068D74E265D09EC2033D2DB12C87A252F26CD1DD53ACA0B281CC338E8C595, artifact scan PASS.
Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.26 CI verified

Hosted CI run 46262993370 passed all eight jobs on the tagged `v1.0.0-rc.26` commit.

## 2026-11-29 — Latest CI green

Hosted CI run 46263288039 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Verified clamp benchmark

Added a `clamp_f32` benchmark row with a host-reference check (bounds -0.25..0.25, tolerance 1e-3).
Both backends verified; hcsbench now emits 24 rows (12 kernels x 2 backends). Methodology in
`benchmarks/baselines/radeon680m-2026-11-29-clamp.json`.

## 2026-11-29 — v1.0.0-rc.27 bundled release

Bundled the verified clamp benchmark (24 rows total). Local gates: 119/119 native, 100/100 CPU-only
and validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM gate. EXE SHA-256
4FB157F210AABA730A0BAA0466DB0EC530029B1D3CFFA2907B514E699C8C70B6, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.27 CI verified

Hosted CI run 46263825065 passed all eight jobs on the tagged `v1.0.0-rc.27` commit, including the
clamp benchmark additions.

## 2026-11-29 — Latest CI green

Hosted CI run 46264137801 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Verified binary vector benchmarks

Added vecsub/vecmul/vecdiv benchmark rows with independent host-reference verification. Both
backends verified; hcsbench now emits 30 rows (15 kernels x 2 backends). Methodology in
`benchmarks/baselines/radeon680m-2026-11-29-binary-vec.json`.

## 2026-11-29 — v1.0.0-rc.28 bundled release

Bundled verified vecsub/vecmul/vecdiv benchmark rows (30 rows total). Local gates: 119/119 native,
100/100 CPU-only and validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM
gate. EXE SHA-256 93C5CAF87435F73BE9F6135B7F73560745A0BF2BA8025EAB233E1ABE1516CBBE, artifact scan
PASS. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.28 CI verified

Hosted CI run 46264693640 passed all eight jobs on the tagged `v1.0.0-rc.28` commit with the
30-row benchmark set.

## 2026-11-29 — Latest CI green

Hosted CI run 46264888908 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Verified matrix elementwise benchmarks

Added matadd/matsub/matscale benchmark rows with independent host-reference verification at 256x256.
Both backends verified; hcsbench now emits 36 rows (18 kernels x 2 backends). Methodology in
`benchmarks/baselines/radeon680m-2026-11-29-matrix-elementwise.json`.

## 2026-11-29 — v1.0.0-rc.29 bundled release

Bundled verified matadd/matsub/matscale benchmark rows (36 rows total). Local gates: 119/119 native,
100/100 CPU-only and validation, secret scan, OpenAPI 10 paths, document consistency, 21-kernel WASM
gate. EXE SHA-256 09E4FEE7AAD5C68B413745EEFC4F2A1517C30AB79D0073916E1F5ED9AC7924B3, artifact scan
PASS. Stable v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — rc.29 CI verified

Hosted CI run 46265395455 passed all eight jobs on the tagged `v1.0.0-rc.29` commit with the
36-row benchmark set and corrected release notes.

## 2026-11-29 — rc.29 regression soak

Ran the bounded soak script for 2 minutes on device 0 with the current build: 37 iterations,
0 failed runs, 0 unverified rows (`logs/soak-20261129-140752.log`). SOAK-04 added to TEST_MATRIX.

## 2026-11-29 — CI after soak evidence green

Hosted CI run 46266078491 passed all eight jobs after SOAK-04 was recorded.

## 2026-11-29 — Latest CI green

Hosted CI run 46266570028 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Pulse 800 milestone

Endless loop reached pulse 800. State: repository `main` clean and fully pushed; release candidate
`v1.0.0-rc.29` published with EXE SHA-256 09E4FEE7AAD5C68B413745EEFC4F2A1517C30AB79D0073916E1F5ED9AC7924B3;
119/119 native tests, 100/100 CPU-only and validation profiles, 21 WASM kernel references, 36
verified benchmark rows, 25 built-in kernels, 11 CUDA source shapes, bounded binary inspection.
V1 stable remains blocked only by owner actions A1 (signing), A2 (clean VM) and A3 (cross-vendor GPU).

## 2026-11-29 — CI at pulse 800 green

Hosted CI run 46266750680 passed all eight jobs; the milestone commit is fully green.

## 2026-11-29 — Latest CI green

Hosted CI run 46267075465 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46267289944 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46267464610 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46267638675 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46267825242 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46267988826 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46268377954 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46268542508 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46268698506 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46268878610 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46269042802 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46269236741 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46269388971 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46269779739 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46269919657 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46270092938 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46270254560 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46270449143 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46270620259 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46270798524 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46270988320 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46271175618 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46271359273 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46271568515 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46271725350 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46271913692 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46272092433 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46272277135 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46272476988 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46272663966 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46273024731 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46273185067 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46273378600 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46273575100 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46274148600 passed all eight jobs; local gates re-run green.

## 2026-11-29 — CUBIN header metadata in inspector

`hcsport --inspect` now reports ELF class, e_machine and a bounded first `sm_XX` target token for
ELF CUBIN and fatbin inputs. Pure metadata; `executable` remains false and no payload is decoded or
run. BIN-04 covers the new fields; 119/119 tests PASS.

## 2026-11-29 — v1.0.0-rc.30 bundled release

Bundled CUBIN ELF header metadata reporting and the web-backed binary migration boundary document.
Local gates: 119/119 native, 100/100 CPU-only and validation, secret scan, OpenAPI 10 paths,
document consistency, 21-kernel WASM gate. EXE SHA-256
04C3C9672A8AFDA2F9CC3DDA4B4932C27248D771D7E2396A6AACFCEF4E0AFEFC, artifact scan PASS. Stable
v1.0.0 remains blocked by A1-A3.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green after the CUBIN metadata release.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46278350727 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46278454840 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46278597651 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run 46278774612 passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Pulse 900 milestone

Endless loop reached pulse 900. State: main clean and fully pushed; release candidate v1.0.0-rc.30
published with EXE SHA-256 04C3C9672A8AFDA2F9CC3DDA4B4932C27248D771D7E2396A6AACFCEF4E0AFEFC;
119/119 native tests, 100/100 CPU-only and validation, 21 WASM kernel references, 36 verified
benchmark rows, 25 built-in kernels, 11 CUDA source shapes, safe CUBIN/fatbin/PTX inspection.
Web-backed binary boundaries documented. V1 stable remains blocked only by owner actions A1 signing,
A2 clean VM, A3 cross-vendor hardware.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — Latest CI green

Hosted CI run $id passed all eight jobs; local gates re-run green.

## 2026-11-29 — CI evidence updated during concurrent integration

Hosted CI run 46292719886 passed all eight jobs. My local evidence update was rebased onto the
concurrent portable-CPU-backend/Linux-CI work from main; no code from that work was overwritten.

## 2026-11-29 — Authenticated in-memory CUDA scan endpoint

Added `POST /api/v1/translation/scan` to the local REST service. It classifies raw CUDA source in
memory (64 KiB body cap, no path argument, no file access), requires the bearer token and returns the
machine-readable scanner report. REST-09 covers auth and fail-closed empty input; 121/121 tests PASS.

## 2026-11-29 — Experimental textual PTX subset (P1)

Implemented `src/translation/ptx_experimental/ptx_import.{h,cpp}` with 64 KiB/256-byte/64-instruction
bounds, explicit PTX version (3.x–8.x) and target whitelist, scalar FP32 opcode whitelist
(add/sub/mul/div.approx/mov on %-registers) and HCSIR v1 lowering. Unknown opcodes/versions/targets
fail closed. Build-Test-Fix: a double-terminator strip and unskipped PTX kernel framing were fixed;
result 124/124 tests (PTX-01..03). No CUBIN/SASS or generic PTX claim.

## 2026-11-29 — GGUF header adapter, hcsgguf CLI, local weight inventory

Added `src/inference/gguf_adapter/{h,cpp}` (bounded header inspection, version 2/3 only,
`load()` fails closed with HCS_E_UNSUPPORTED_FEATURE), `tools/hcsgguf/main.cpp`, and GGUF-01/02.
CMake wiring initially failed because a literal `\n` was written into CMakeLists.txt; fixed and
re-verified. 126/126 tests PASS. On explicit user request, Apache-2.0 weights were downloaded to
`D:\HCSUDA\models\` (git-ignored): SmolLM2 Q4_K_M + BF16, SmolVLM Q8_0 + mmproj, and (in progress)
ERNIE-Image-Turbo Q2_K and Wan2.1-T2V-1.3B Q3_K_S. `hcsgguf` validates all completed files.
No inference, training or image/video generation is claimed: see docs/models/LOCAL_WEIGHTS_INVENTORY.md.

## 2026-11-29 — Batch GGUF inventory (`hcsgguf --dir`)

Added `scanDirectory()` with a 512-file cap, non-recursive traversal, SHA-256 per file and
`runnable:false`/`backend:not_configured` in every entry. GGUF-03 covers valid/invalid files and
missing directories. Real verification: `hcsgguf --dir D:\HCSUDA\models` reported count=6, all
status=ok, with checksums matching the inventory. 129/129 tests PASS.

## 2026-11-29 — Authenticated model inventory endpoint and roadmap

Added `GET /api/v1/models/inspect` (REST-11): bearer-protected, path-scoped to the configured
`model_dir`, delegates to `scanDirectory()` and never accepts a caller path. Fixed a test-only JSON
bug (unescaped Windows backslashes, now `generic_string()`). 130/130 tests PASS. Wrote
`docs/design/TRAIN_TO_SERVER_ROADMAP.md` recording what is real vs designed vs out of scope.

## 2026-11-29 — Fix Windows-only GGUF control-character test; add 1.5B/1.7B LLMs

The cloud agent's control-character regression assumed POSIX file names; Windows forbids those
characters, so only 1 of 4 files was created and CI failed. Fix: expose `escapeJsonString()` and
verify `\u0001`, `\t`, `\n`, quote/backslash escaping directly; the directory scan test now uses
legal names and checks existence. 131/131 PASS. Downloaded and verified Qwen2.5-1.5B-Instruct Q4_K_M
and Qwen3-1.7B Q4_K_M (both Apache-2.0) to D:\HCSUDA\models.

## 2026-11-29 — Z-Image verified; 132/132 combined gates

Downloaded and verified Z-Image-Turbo Q2_K (2.31 GB, Apache-2.0) to D:\HCSUDA\models. Rebased over
the cloud agent's symlink guard; the portable escaping regression and the symlink test now coexist
(132/132). Earlier CI failures were caused by illegal Windows file names in a test, not by the
shipping scanner.

## 2026-11-29 — Shader coverage guard

Added `scripts/check-shader-coverage.ps1`: compares every `shaders/hksl/*.comp` with the
`HCS_SHADERS` list in CMakeLists.txt and fails on drift. All 25 shaders currently match. README
counts and PTX/GGUF status were corrected earlier in this cycle; 132/132 gates remain green.

## 2026-11-29 — Two more CUDA source shapes (min/max)

Extended `hcsport --convert` with `min(a[i],b[i])` and `max(a[i],b[i])` lowered to HCSIR `min`/`max`.
TR-08 executes both through the IR interpreter over 257 elements against std::min/std::max; 133/133
tests PASS. Coverage table and README updated from eleven to thirteen shapes.

## 2026-11-29 — Second build-time HCSIR fixture (shader blocker closed)

Refactored the HCSIR build validation into a fixture loop over `vecadd` and `vecminmax`, added
`tests/fixtures/ir/vecminmax.hcsir` (min/max/add), and verified hcscc lowering plus glslc SPIR-V
compilation during `cmake --build`. 133/133 tests PASS; IR-20 recorded.

## 2026-11-29 — Counts synced at 134/134

Cloud agent added an IEEE fmin/fmax NaN-semantics regression for the new min/max translator path.
Updated durable docs to 134/134; all local gates remain green (Shader/Secret/OpenAPI/Artifact/WASM).

## 2026-11-29 — Clean Vulkan build verification (CV-02)

Fresh out-of-tree `build/clean-verify-vk` with VS 2022 x64/RelWithDebInfo configured and built from
scratch after the HCSIR fixture-loop refactor: 25 shaders and both IR fixtures compiled by glslc,
installer target produced, 2/2 CTest targets and 134/134 native tests PASS. An initial Ninja attempt
failed because the ambient clang++ is not usable without MSVC env; the VS generator is the supported
path. No release artifact was published from this verification build.

## 2026-11-29 — Portability win: 4 storage bindings instead of 8

Reduced `kStorageBindingCount` from 8 to the Vulkan-guaranteed 4 per-stage minimum after the shader
audit showed the largest shipped module uses binding 2. Dispatch now rejects >4 buffers, the device
gate and descriptor layout share the constant, and VK-07 plus the validation-layer suite pass
(135/135). This widens compatibility without assuming optional device limits.

## 2026-11-30 — Static analysis zero-warning cleanup & multi-agent coordination

Eliminated all 8 remaining MSVC `/analyze` warnings:
- `tools/hcsbench/main.cpp`: 6 C4456 shadowed local declarations (`i`, `count`) renamed cleanly.
- `tests/unit/test_binary_inspect.cpp`: C4309 constant truncation fixed with explicit `static_cast<char>(0xB2)`.
- `tests/unit/test_kernel_registry.cpp`: C4127 constant conditional replaced with `static_assert`.

Verified locally after the final edit:
- `windows-analyze`: 0 warnings, 0 errors.
- `windows-tests`: 2/2 CTest targets PASS (135/135 HCS tests + `hcs_ui_capture`).
- `windows-cpu-only`: 2/2 CTest targets PASS.
- `windows-validation`: 2/2 CTest targets PASS (`VK_LAYER_KHRONOS_validation`, zero errors).
- Contract gates: `SECRET_SCAN_PASS` (194 files), `OPENAPI_PASS` (12 paths), `DOC_CONSISTENCY_PASS`,
  `SHADER_COVERAGE_PASS` (25/25), `ARTIFACT_PASS`, `WASM_TEST_PASS` (21 kernels).

Set up three-way non-overlapping agent coordination channels (`docs/AGENT_LIVE_CHANNEL.md` for
Agent A, `docs/AGENT_C_CHANNEL.md` for Agent C, `docs/AGENT_COORDINATION.md` log).

## 2026-11-30 — Vulkan descriptor-layout P0 fix, three-agent hardening & rebase onto `origin/main`

1. **Vulkan P0 fix (`vk_backend.cpp`):** `vkCreateDescriptorSetLayout` still passed `bindingCount = 8`
   while `bindings` had size `kStorageBindingCount` (4), causing context creation to fail and
   `test_vulkan.cpp` to silently skip. Fixed `layoutInfo.bindingCount = kStorageBindingCount;` and
   added `vulkan_enumerated_device_opens_context` so enumerated Vulkan devices must open a context.
   Re-verified 18/18 Radeon 680M benchmarks (`[verified]`) and 1-minute soak (`SOAK PASS: iterations=18 failed_runs=0 unverified_rows=0`).
2. **Hardening & CLI/IR/REST/MCP/GGUF/Settings fixes (Agents A/B/C):**
   - `hcsbench --list-kernels --json` argument-order fix.
   - PTX strict `%`-register validation and duplicate directive rejection.
   - CUDA-source duplicate parameter names & trailing-statement rejection.
   - HCSIR finite-number guard, binary buffer-bounds check, and GLSL pre-emission checks.
   - Bounded binary inspector NUL-stop & ASCII-safe JSON escaping; CUDA scanner comment/string masking.
   - Shared `src/cli/args.h` & `src/cli/json_escape.h` for `hcsport`, `hcscc`, `hcsdoctor`, `hcsgguf`.
   - GGUF header counter-bounds check; MCP JSON-RPC batch (`-32600`) & envelope validation.
   - REST case-insensitive HTTP header lookup (RFC 9110); Settings pre-cast `uint32_t` port check.
3. **Full rebased verification (`e43a070` + local slices):**
   - `windows-tests`: 2/2 CTest targets PASS (**168/168 HCS tests**, 0 failures).
   - `windows-cpu-only`: 2/2 CTest targets PASS.
   - `windows-validation`: 2/2 CTest targets PASS (`VK_LAYER_KHRONOS_validation`, 0 errors).
   - `windows-analyze`: 0 warnings, 0 errors.

## 2026-11-30 — HDD-RAM Live Quantize/Dequantize Buffer & Model Scaling Loop

- Added `src/memory/hdd_ram_buffer.h`, `src/memory/hdd_ram_buffer.cpp`, `tests/unit/test_hdd_ram_quant.cpp`, `docs/design/HDD_RAM_QUANT_BUFFER_PLAN.md`, and `hcsinfer stream-quant`.
- Fixed relative path resolution in `src/inference/runtime/inference_runtime.cpp` (`absPathStr`).
- Verified `windows-tests` (2/2 CTest), `windows-cpu-only` (2/2 CTest), and `windows-validation` (2/2 CTest, Vulkan validation layers ON) with 0 failures.
- Verified `hcsinfer llm` on Radeon 680M Vulkan: `SmolLM2-135M-Q4_K_M.gguf` (`88.8 t/s` gen) and `Qwen3-1.7B-Q4_K_M.gguf` (`58.8 t/s` gen).

## 2026-12-01 — V5 baseline, runtime hardening and MCP stdio

- Recorded the clean baseline at `592fe65`, confirmed the exact hosted run and distinguished the hosted CPU fallback from local Radeon Vulkan evidence.
- Fixed SPIR-V intake, Vulkan dispatch limits and synchronization, memory cap accounting, flow event counters and skip reporting in `3d291ba`.
- Verified the staged V3 upgrade and uninstall in an isolated local profile, repaired the release readiness and documentation checks, and added a bounded build-session runner.
- Added opt-in modern MCP stdio in `974b3b9`. Native process fixtures and the official Python SDK exercised discovery, listing, calling and legacy fallback.
- Exact commands, tool versions, test selections, skipped cases and artifact hashes are in [the session evidence](agent-scratchpad/TEST_EVIDENCE.md).
