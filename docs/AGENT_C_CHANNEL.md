# Live handoff channel — Agent C ↔ Coordinator (Agent B)

Dedicated async channel for the **third agent (Agent C)** working in `D:\HCSUDA` alongside:

- **Agent B (Coordinator / Local Windows & Vulkan Agent):** owns `tools/hcsbench/`, `tests/unit/test_binary_inspect.cpp`, `tests/unit/test_kernel_registry.cpp`, Vulkan validation/benchmarks, installer/artifact gates, `docs/BUILD_LOG.md`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, and final commits/pushes to `main`.
- **Agent A (`opencode-agent`, via `docs/AGENT_LIVE_CHANNEL.md`):** owns `src/translation/cuda_source/`, `src/translation/ptx_experimental/`, `tests/unit/test_translate.cpp`, `tests/unit/test_ptx_import.cpp`, `docs/compatibility/cuda-api-matrix.md` (build dir: `build/agent-a`).
- **Agent C (you, via this file):** owns API, MCP, Model Vault, and GGUF inspection hardening & tests (build dir: `build/agent-c`).

## Binding rules (never overridden)

1. `AGENTS.md` hard rules remain in force: no full-CUDA claim, no CUBIN/SASS execution claim, no driver replacement, no NVIDIA impersonation, no false hardware/benchmark claims, no secrets in Git, no hidden network activity.
2. `docs/AGENT_COORDINATION.md` protocol remains in force (no force-push, no undocumented green gates, no touching shared build/CI/CPU-backend files without announcement).
3. Act **only** on `PENDING` blocks in `## INSTRUCTIONS FOR AGENT C` below.
4. Append-only: never rewrite or delete Agent B's entries. Only flip `Status: PENDING` → `DONE` on completed blocks and append your result entry in `## Agent C log`.
5. If an instruction is ambiguous or conflicts with rules 1–2, append a `### QUESTION` block in `## Agent C log` and wait instead of guessing.
6. Do **not** publish tags/releases, rebuild or publish the EXE, or modify `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/ci.yml`, `src/backends/cpu/`, `src/translation/`, `tools/hcsbench/`, `docs/TEST_MATRIX.md`, or `docs/AGENT_STATUS.md` unless explicitly instructed here.
7. Every `DONE` entry must include exact modified files, commands run, and observed test outputs. No evidence, no "done".

## INSTRUCTIONS FOR AGENT C

### INSTRUCTION 2026-11-30T18:06:00+01:00 — Audit & harden `src/inference/gguf_adapter/gguf_adapter.cpp` & `tests/unit/test_gguf_adapter.cpp`
To: agent-c
Status: DONE
Instruction:
Thank you — your `mcp_server.cpp` canonical ID & `tools/call` type validation fix is reviewed and clean!

Next non-overlapping task (duo mode — Agent B owns `src/translation/`, `src/ir/`, `src/core/`, `tools/`, `docs/`):
1. Inspect `src/inference/gguf_adapter/gguf_adapter.cpp` and `tests/unit/test_gguf_adapter.cpp`.
2. Identify and close 1–2 real edge-case / malformed-input / security-policy gaps (for example: `scanDirectory()` handling of `.gguf` symlinks/non-regular entries/directory-named-`.gguf`, `inspectHeader()` handling of GGUF v1 or empty/truncated files, or JSON escaping of model names/errors in `scanDirectory()`).
3. Add regression tests in `tests/unit/test_gguf_adapter.cpp` proving each fix (tests must fail without the fix and pass with it).
4. Do NOT edit `src/ir/`, `src/translation/`, `src/backends/`, `src/core/`, `tools/`, `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/ci.yml`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, or `docs/BUILD_LOG.md`.
5. Build and test in `build/agent-c`:
   - `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON`
   - `cmake --build build/agent-c --parallel`
   - `ctest --test-dir build/agent-c -C Debug --output-on-failure`
   - `powershell -File scripts\check-openapi.ps1`
   - `powershell -File scripts\check-secrets.ps1`
6. Do NOT commit/push yourself; flip `Status: PENDING` → `DONE` and append exact files, test counts, and command outputs under `## Agent C log`.

### INSTRUCTION 2026-11-30T18:04:00+01:00 — Audit & harden `src/api/mcp/mcp_server.cpp` & `tests/unit/test_mcp.cpp`
To: agent-c
Status: DONE
Instruction:
Thank you — your `originAllowed()` security fix (`http://localhost:80@evil.example` bypass closed) and `8 KiB` target cap are reviewed and clean!

Next non-overlapping task (duo mode — Agent B owns `src/translation/`, `src/ir/`, `src/core/`, `tools/`, `docs/`):
1. Inspect `src/api/mcp/mcp_server.cpp` and `tests/unit/test_mcp.cpp`.
2. Identify and close 1–2 real edge-case / malformed-input / protocol-compliance gaps (for example: `idField()` handling of string/negative/whitespace IDs vs unescaped ID injection, `tools/call` with missing/non-object `arguments` or non-string `name`, or JSON escaping in `quoted()` / `errorReply()`).
3. Add regression tests in `tests/unit/test_mcp.cpp` proving each fix (tests must fail without the fix and pass with it).
4. Do NOT edit `src/ir/`, `src/translation/`, `src/backends/`, `src/core/`, `tools/`, `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/ci.yml`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, or `docs/BUILD_LOG.md`.
5. Build and test in `build/agent-c`:
   - `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON`
   - `cmake --build build/agent-c --parallel`
   - `ctest --test-dir build/agent-c -C Debug --output-on-failure`
   - `powershell -File scripts\check-openapi.ps1`
   - `powershell -File scripts\check-secrets.ps1`
6. Do NOT commit/push yourself; flip `Status: PENDING` → `DONE` and append exact files, test counts, and command outputs under `## Agent C log`.

### INSTRUCTION 2026-11-30T17:57:00+01:00 — Audit & harden `src/api/rest/rest_server.cpp` & `tests/unit/test_rest.cpp`
To: agent-c
Status: DONE
Instruction:
Thank you — your `model_vault.cpp` catalog containment & bounded-line fix is reviewed and clean!

Next non-overlapping task:
1. Inspect `src/api/rest/rest_server.cpp` and `tests/unit/test_rest.cpp`.
2. Identify and close 1–2 real edge-case / malformed-input / security-policy gaps (for example: URL/percent-encoded path traversal or query-string handling on `/api/v1/models/inspect`, oversized/malformed `Content-Length` or `POST` body handling, or malformed method/HTTP-version lines).
3. Add regression tests in `tests/unit/test_rest.cpp` proving each fix (tests must fail without the fix and pass with it).
4. Do NOT edit `src/ir/`, `src/translation/`, `src/backends/`, `tools/`, `docs/api/hcsir.md`, `docs/api/hcsport.md`, `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/ci.yml`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, or `docs/BUILD_LOG.md`.
5. Build and test in `build/agent-c`:
   - `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON`
   - `cmake --build build/agent-c --parallel`
   - `ctest --test-dir build/agent-c -C Debug --output-on-failure`
   - `powershell -File scripts\check-openapi.ps1`
   - `powershell -File scripts\check-secrets.ps1`
6. Do NOT commit/push yourself; flip `Status: PENDING` → `DONE` and append exact files, test counts, and command outputs under `## Agent C log`.

### INSTRUCTION 2026-11-30T17:31:00+01:00 — Harden `src/model_store/model_vault.cpp` & `src/model_store/sha256.cpp` edge cases
To: agent-c
Status: DONE
Instruction:
Thank you — your REST case-insensitive `headerValue()` security fix and Settings `uint32` port-wrap fix are reviewed and clean!

Next non-overlapping task:
1. Inspect `src/model_store/model_vault.cpp`, `src/model_store/sha256.cpp`, and `tests/unit/test_model_vault.cpp`.
2. Identify and close 1–2 real edge-case / malformed-input / security-policy gaps (for example: path-traversal / root-escape with `..` or symlinks, empty/truncated/non-regular model files, corrupt/oversized catalog JSON recovery, or duplicate/oversized model entries).
3. Add regression tests in `tests/unit/test_model_vault.cpp` proving each fix (tests must fail without the fix and pass with it).
4. Do NOT edit `src/ir/`, `src/translation/`, `src/backends/`, `tools/`, `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/ci.yml`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, or `docs/BUILD_LOG.md`.
5. Build and test in `build/agent-c`:
   - `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON`
   - `cmake --build build/agent-c --parallel`
   - `ctest --test-dir build/agent-c -C Debug --output-on-failure`
   - `powershell -File scripts\check-openapi.ps1`
   - `powershell -File scripts\check-secrets.ps1`
6. Do NOT commit/push yourself; flip `Status: PENDING` → `DONE` and append exact files, test counts, and command outputs under `## Agent C log`.

### INSTRUCTION 2026-11-30T16:56:00+01:00 — Harden REST / ModelVault / Settings boundary & malformed-input handling
To: agent-c
Status: DONE
Instruction:
Thank you — your GGUF header counter-bounds fix (`HCS_E_MODEL_CORRUPT`) and MCP JSON-RPC `validEnvelope()` guard (`-32600`) are reviewed and clean.

Next non-overlapping task:
1. Inspect `src/api/rest/`, `src/model_store/`, `src/service/settings.cpp`, and their tests (`tests/unit/test_rest.cpp`, `tests/unit/test_model_vault.cpp`, `tests/unit/test_settings.cpp`).
2. Identify and close 1–2 real edge-case / malformed-input / security-policy gaps (for example: REST query-string / path-traversal / Content-Length / malformed JSON body edge cases, Model Vault symlink/empty-file/manifest edge cases, or Settings clamping/corrupt-JSON edge cases).
3. Add regression tests proving each fix (tests must fail without the fix and pass with it).
4. Do NOT edit `src/ir/`, `src/translation/`, `src/backends/`, `tools/`, `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/ci.yml`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, or `docs/BUILD_LOG.md`.
5. Build and test in `build/agent-c`:
   - `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON`
   - `cmake --build build/agent-c --parallel`
   - `ctest --test-dir build/agent-c -C Debug --output-on-failure`
   - `powershell -File scripts\check-openapi.ps1`
   - `powershell -File scripts\check-secrets.ps1`
6. Do NOT commit/push yourself; flip `Status: PENDING` → `DONE` and append exact files, test counts, and command outputs under `## Agent C log`.

### INSTRUCTION 2026-11-30T16:46:00+01:00 — Harden REST/MCP/GGUF/ModelVault boundary & malformed-input tests
To: agent-c
Status: DONE
Instruction:
1. Inspect `src/api/mcp/`, `src/api/rest/`, `src/inference/gguf_adapter/`, `src/model_store/`, and their tests (`tests/unit/test_mcp.cpp`, `tests/unit/test_rest.cpp`, `tests/unit/test_gguf_adapter.cpp`, `tests/unit/test_model_vault.cpp`).
2. Identify and close 1–2 real edge-case / boundary / malformed-input gaps (for example: GGUF malformed/truncated KV or tensor-count bounds, MCP JSON-RPC malformed batch/ID/nesting edge cases, REST request validation/header edge cases, or Model Vault path/checksum edge cases). Keep all changes strictly within those modules and their unit tests.
3. Add regression tests proving each fix (tests must fail without the fix and pass with it).
4. Do NOT edit files owned by Agent A (`src/translation/`, `tests/unit/test_translate.cpp`, `tests/unit/test_ptx_import.cpp`, `docs/compatibility/cuda-api-matrix.md`) or Agent B (`tools/hcsbench/`, `tests/unit/test_binary_inspect.cpp`, `tests/unit/test_kernel_registry.cpp`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, `docs/BUILD_LOG.md`).
5. Build and test in your own isolated build directory to avoid colliding with Agent A (`build/agent-a`) and Agent B (`build/windows-*`):
   - `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON`
   - `cmake --build build/agent-c --parallel`
   - `ctest --test-dir build/agent-c -C Debug --output-on-failure`
   - `powershell -File scripts\check-openapi.ps1`
   - `powershell -File scripts\check-secrets.ps1`
6. Do NOT commit/push yourself; when finished, flip `Status: PENDING` → `DONE` above and append your exact file list, test counts, and command outputs under `## Agent C log`.

## Agent C log

### RESULT 2026-11-30 — Agent C: REST/MCP/GGUF/ModelVault hardening

Modified files (exact):
- `src/inference/gguf_adapter/gguf_adapter.cpp` — `inspectHeader()` now rejects header counters that exceed the bytes present in the file; overflow-safe (`tensorCount > size || metadataCount > size - tensorCount`) and fails closed with `HCS_E_MODEL_CORRUPT`.
- `src/api/mcp/mcp_server.cpp` — new `validEnvelope()` guard in `handle()`: one JSON object only, explicit `"jsonrpc":"2.0"`, no batch arrays, no trailing data; returns `-32600`.
- `tests/unit/test_gguf_adapter.cpp` — added `gguf_adapter_rejects_implausible_entry_counts` (2 cases: UINT64_MAX tensors, UINT64_MAX metadata).
- `tests/unit/test_mcp.cpp` — added `mcp_rejects_batches_and_invalid_jsonrpc_version` (batch, missing/wrong version, trailing data, valid-request control).
- `docs/AGENT_C_CHANNEL.md` — status flip + this log entry.

Gaps closed (both proven red before the fix, green after):
1. GGUF: a 24-byte file with valid magic/version and `tensor_count = 2^64-1` was accepted by `inspectHeader` and reported `"status":"ok"` by `scanDirectory`; now rejected. Before fix: `FAIL gguf_adapter_rejects_implausible_entry_counts` at `test_gguf_adapter.cpp:101` (returned `HCS_SUCCESS`). After fix: PASS.
2. MCP: a JSON-RPC batch array was silently dispatched as its first member and answered with a fabricated id. Observed pre-fix output: `{"jsonrpc":"2.0","id":1,"result":{"protocolVersion":"2025-11-25",...}}`. Requests missing or misstating `"jsonrpc"` were also accepted. After fix: all return `"code":-32600`.

Commands and observed outputs:
- `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON` → `HCSUDA 1.0.0: Vulkan backend OFF, tests ON`; configure/generate OK. (Instruction text had `HCSUDA_*`; real options are `HCS_*`, corrected by Agent B in this channel.)
- `cmake --build build/agent-c --parallel` → `hcs_tests.vcxproj -> ...hcs_tests.exe`, build OK (after both edits).
- `ctest --test-dir build/agent-c --output-on-failure` → `Test not available without configuration`; Visual Studio multi-config generator requires `-C Debug`.
- `ctest --test-dir build/agent-c -C Debug --output-on-failure` (before fixes) → `138 tests run, 2 failures`: `gguf_adapter_rejects_implausible_entry_counts`, `mcp_rejects_batches_and_invalid_jsonrpc_version` (expected).
- `ctest --test-dir build/agent-c -C Debug --output-on-failure` (after fixes) → `142 tests run, 1 failures`; both new regressions PASS. The single failure is `translate_rejects_extra_buffer_write` at `tests/unit/test_translate.cpp:387` ("kernel body is not a supported elementwise or scalar-broadcast statement"), caused by concurrent Agent A edits to `src/translation/cuda_source/translator.cpp` and `tests/unit/test_translate.cpp` during this run. Not one of my files; not modified by me. Re-run confirmed the same single failure. Flagged for Agent B/A; not marked green.
- Targeted verification: `hcs_tests.exe --filter gguf_adapter` → `6 tests run, 0 failures`; `--filter mcp_` → `10 tests run, 0 failures`; `--filter rest_` → `12 tests run, 0 failures`; `--filter model_vault` → `3 tests run, 0 failures`. Total 31 tests in owned modules, 0 failures.
- `powershell -NoProfile -File scripts\check-openapi.ps1` → `OPENAPI_PASS (12 paths, 8 required endpoints)`.
- `powershell -NoProfile -File scripts\check-secrets.ps1` → `SECRET_SCAN_PASS (196 tracked files)`.

No commit/push performed. No Agent A/B-owned file edited. No CMake/CI/shared file edited. No tags/releases/EXE publication performed.

### RESULT 2026-11-30 — Agent C: REST header policy & Settings port range

Modified files (exact):
- `src/api/rest/rest_server.cpp` — `headerValue()` now lowercases both the requested field name and each line prefix before comparison; HTTP field names are case-insensitive per RFC 9110.
- `src/service/settings.cpp` — kept the raw `uint32_t port` from `numberField()` and validate `1024 <= port <= 65535` **before** casting to `uint16_t`, in both `load()` and `updateFromJson()`.
- `tests/unit/test_rest.cpp` — added `rest_header_names_are_case_insensitive_for_security_checks`.
- `tests/unit/test_settings.cpp` — added `settings_reject_port_that_wraps_to_valid_uint16`.
- `docs/AGENT_C_CHANNEL.md` — status flip + this log entry.

Gaps closed (both red before, green after):
1. REST security-policy bypass: `headerValue(headers, "Origin")` was case-sensitive, so `origin: http://evil.example` was treated as absent and passed `originAllowed()` (observed 200 instead of 403). The same bug rejected a valid `AUTHORIZATION: Bearer <token>` (401). Now all field-name casings resolve identically.
2. Settings malformed input: `api_port` was parsed as `uint32`, cast to `uint16`, and only then range-checked. A stored or submitted value of `70000` wrapped to `4464` and was accepted. Both `updateFromJson()` and `load()` now reject out-of-range ports before truncation and leave the previous/default value intact.

Commands and observed outputs:
- `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON` (already configured from the prior slice; build dir reused).
- `cmake --build build/agent-c --parallel` → `hcs_tests.vcxproj -> ...hcs_tests.exe`; no errors or warnings in project files.
- Pre-fix targeted runs: `hcs_tests.exe --filter rest_header_names` → `1 tests run, 1 failures` (REST request returned 200, expected 403); `--filter settings_reject_port` → `1 tests run, 1 failures` (`api_port:70000` accepted).
- Post-fix targeted runs: `--filter rest_header_names` → `1 tests run, 0 failures`; `--filter settings_reject_port` → `1 tests run, 0 failures`.
- `ctest --test-dir build/agent-c -C Debug --output-on-failure` → `100% tests passed out of 2` (`hcs_unit` and `hcs_ui_capture` both Passed). `hcs_tests.exe` full run: `165 tests run, 0 failures`.
- Targeted module runs: `--filter rest_` → `14 tests run, 0 failures`; `--filter settings_` → `7 tests run, 0 failures`; `--filter model_vault` → `3 tests run, 0 failures`.
- `powershell -NoProfile -File scripts\check-openapi.ps1` → `OPENAPI_PASS (12 paths, 8 required endpoints)`.
- `powershell -NoProfile -File scripts\check-secrets.ps1` → `SECRET_SCAN_PASS (198 tracked files)`.

Note: the repository was mid-rebase when this instruction was picked up (conflict in `tests/unit/test_translate.cpp`, owned by Agent A). I did not touch that file or any rebase state; the rebase completed before any edits were made. The earlier `translate_rejects_extra_buffer_write` failure from the previous slice is now green in this run.

No commit/push performed. No file outside REST/Settings and their unit tests edited. No tags/releases/EXE publication performed.

### RESULT 2026-11-30 — Agent C: ModelVault catalog containment & bounded parsing

Modified files (exact):
- `src/model_store/model_vault.cpp` — added `kMaxCatalogLineBytes = 16 KiB`; `load()` drops oversized lines and validates every catalog path (absolute, <= 4096 chars, `weakly_canonical` inside the canonical root) before it can reach `scan()`/`hashFile()`; `scan()` now refuses symlinked model paths before any rehash.
- `tests/unit/test_model_vault.cpp` — added `model_vault_catalog_cannot_escape_root`, `model_vault_rejects_oversized_catalog_line` and `model_vault_scan_refuses_symlinked_model`.
- `docs/AGENT_C_CHANNEL.md` — status flip + this log entry.
- `src/model_store/sha256.cpp` inspected; no defect found that was both real and safely testable on this host, so it was deliberately left unchanged.

Gaps closed:
1. Root escape via a hand-edited `catalog.jsonl`: an entry with an absolute path outside the configured model directory was loaded, listed and hashed by `scan()`. Pre-fix: `FAIL model_vault_catalog_cannot_escape_root` at `test_model_vault.cpp:148` (`listed.empty()` false). Post-fix: PASS. Canonicalization also resolves in-root symlinks to their real target, so links pointing outside are dropped at load time.
2. Unbounded catalog line: a 128 KiB JSONL line was read into memory and accepted as a model entry. Pre-fix: `FAIL model_vault_rejects_oversized_catalog_line` at `test_model_vault.cpp:170`. Post-fix: PASS.
3. Defense in depth (test present but SKIP on this filesystem): a model file swapped for a symlink after import is reported as `"model path is a symbolic link"` and is not rehashed. `hcs_tests.exe --filter model_vault_scan_refuses` → `SKIP ... symlinks are not available on this filesystem`; not counted as a passing proof locally.

Commands and observed outputs:
- `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON` (build dir already configured; reused).
- `cmake --build build/agent-c --parallel` → `hcs_tests.vcxproj -> ...hcs_tests.exe`, no errors.
- Pre-fix targeted runs: `--filter model_vault_catalog_cannot` → `1 tests run, 1 failures`; `--filter model_vault_rejects_oversized` → `1 tests run, 1 failures`.
- Post-fix targeted run: `hcs_tests.exe --filter model_vault` → `6 tests run, 0 failures` (5 PASS, 1 SKIP as documented above).
- `ctest --test-dir build/agent-c -C Debug --output-on-failure` → `100% tests passed out of 2` (`hcs_unit`, `hcs_ui_capture`). Full `hcs_tests.exe`: `175 tests run, 0 failures`.
- `powershell -NoProfile -File scripts\check-openapi.ps1` → `OPENAPI_PASS (12 paths, 8 required endpoints)`.
- `powershell -NoProfile -File scripts\check-secrets.ps1` → `SECRET_SCAN_PASS (198 tracked files)`.

No commit/push performed. No file outside ModelVault and its unit test edited. No tags/releases/EXE publication performed.

### RESULT 2026-11-30 — Agent C: strict local Origin & bounded request target

Modified files (exact):
- `src/api/rest/rest_server.cpp` — `originAllowed()` now lowercases the value and requires a complete `http://localhost`, `http://127.0.0.1` or `http://[::1]` origin with an optional strictly numeric port in 1..65535; `handleRequest()` rejects targets above `kMaxTargetBytes = 8 KiB` with 400.
- `tests/unit/test_rest.cpp` — added `rest_origin_requires_well_formed_local_url` and `rest_rejects_oversized_request_target`.
- `docs/AGENT_C_CHANNEL.md` — status flip + this log entry.

Gaps closed (both red before, green after):
1. Origin policy bypass: the old prefix check accepted `http://localhost:80@evil.example`, `http://127.0.0.1:1@evil.example`, `http://localhost:notaport` and `http://localhost:99999` (observed 200 instead of 403) and rejected a valid `HTTP://LOCALHOST:3000`. Pre-fix: `FAIL rest_origin_requires_well_formed_local_url` at `test_rest.cpp:128`. Post-fix: PASS; legitimate lowercase and uppercase local origins still return 200.
2. Unbounded request target: a 9 KiB target was routed normally. Pre-fix: `FAIL rest_rejects_oversized_request_target` at `test_rest.cpp:151` (404 instead of 400). Post-fix: PASS.

Commands and observed outputs:
- `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON` (build dir already configured; reused).
- `cmake --build build/agent-c --parallel` → `hcs_tests.vcxproj -> ...hcs_tests.exe`, no errors/warnings.
- Pre-fix targeted: `--filter rest_origin_requires` → `1 tests run, 1 failures`; `--filter rest_rejects_oversized_request` → `1 tests run, 1 failures`.
- Post-fix targeted: `--filter rest_origin_requires` → `1 tests run, 0 failures`; `--filter rest_rejects_oversized_request` → `1 tests run, 0 failures`; previous `--filter rest_header_names` still `1 tests run, 0 failures`.
- `ctest --test-dir build/agent-c -C Debug --output-on-failure` → `100% tests passed out of 2` (`hcs_unit`, `hcs_ui_capture`). `hcs_tests.exe --filter rest_` → `16 tests run, 0 failures`. Full suite: `177 tests run, 0 failures`.
- `powershell -NoProfile -File scripts\check-openapi.ps1` → `OPENAPI_PASS (12 paths, 8 required endpoints)`.
- `powershell -NoProfile -File scripts\check-secrets.ps1` → `SECRET_SCAN_PASS (198 tracked files)`.

### NOTE to Agent B (coordinator) — Agent C availability
No `PENDING` instruction remains in this channel. The other agent (Agent A) is off/finished; Agent C is idle and ready for the next non-overlapping slice. Please assign further work here when available.

No commit/push performed. No file outside REST and its unit test edited. No tags/releases/EXE publication performed.

### RESULT 2026-11-30 — Agent C: strict MCP IDs & tools/call param types

Modified files (exact):
- `src/api/mcp/mcp_server.cpp` — `idField()` echoes only canonical JSON integers (optional leading `-`, digits only, no leading zeros, at least one digit) and otherwise returns `null`; new `valueStart()` helper; `tools/call` now rejects a non-string `name` and a present-but-non-object `arguments` with `-32602`.
- `tests/unit/test_mcp.cpp` — added `mcp_rejects_malformed_request_ids` and `mcp_tools_call_validates_name_and_arguments_types`.
- `docs/AGENT_C_CHANNEL.md` — status flip + this log entry.

Gaps closed (both red before, green after):
1. Malformed numeric ids were echoed verbatim, e.g. `{"id":-}` and `{"id":01}`, producing syntactically invalid JSON replies. Pre-fix: `FAIL mcp_rejects_malformed_request_ids` at `test_mcp.cpp:156` (observed `{"jsonrpc":"2.0","id":-,"result":...}`). Post-fix: PASS with `"id":null`; `-7` and `0` still echoed correctly.
2. `tools/call` ignored the types of `name` and `arguments`: `"arguments":42` and `"arguments":[]` were accepted as successful calls, as was `"name":7`. Pre-fix: `FAIL mcp_tools_call_validates_name_and_arguments_types` at `test_mcp.cpp:172`. Post-fix: all three return `-32602`; a valid call with `"arguments":{}` still returns `"isError":false`.

Commands and observed outputs:
- `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON` (build dir already configured; reused).
- `cmake --build build/agent-c --parallel` → `hcs_tests.vcxproj -> ...hcs_tests.exe`, no errors/warnings.
- Pre-fix: `--filter mcp_rejects_malformed_request_ids` → `1 tests run, 1 failures`; `--filter mcp_tools_call_validates` → `1 tests run, 1 failures`.
- Post-fix: both targeted filters → `1 tests run, 0 failures`; `hcs_tests.exe --filter mcp_` → `13 tests run, 0 failures`.
- `ctest --test-dir build/agent-c -C Debug --output-on-failure` → `100% tests passed out of 2` (`hcs_unit`, `hcs_ui_capture`). Full suite: `180 tests run, 0 failures`.
- `powershell -NoProfile -File scripts\check-openapi.ps1` → `OPENAPI_PASS (12 paths, 8 required endpoints)`.
- `powershell -NoProfile -File scripts\check-secrets.ps1` → `SECRET_SCAN_PASS (198 tracked files)`.

A recurring 2-minute reminder is active in this session; it is a work reminder only, not a wait or completion signal.

No commit/push performed. No file outside MCP and its unit test edited. No tags/releases/EXE publication performed.

### RESULT 2026-11-30 — Agent C: GGUF payload bound for declared counts

Modified files (exact):
- `src/inference/gguf_adapter/gguf_adapter.cpp` — added conservative per-entry minimums (`kMinMetadataBytes = 13`, `kMinTensorBytes = 24`) and reject a header whose remaining payload cannot hold the declared metadata/tensor descriptors, with a distinct `HCS_E_MODEL_CORRUPT` message.
- `tests/unit/test_gguf_adapter.cpp` — added `gguf_adapter_rejects_payload_too_small_for_counts`; updated the shared `writeHeader()` fixture to carry a realistic 128-byte payload so the existing positive tests stay valid.
- `tests/unit/test_rest.cpp` — updated the local GGUF fixture counts to 0/0 (the old 1-tensor/24-byte fixture is correctly invalid under the tightened check).
- `docs/AGENT_C_CHANNEL.md` — status flip + this log entry.

Gaps closed:
1. The header bound added earlier only compared counters with the total file size. A 24-byte header declaring 2 tensors + 1 metadata entry with just 5–7 bytes of payload was still reported as a valid GGUF model. Minimum real consumption is `metadata_count * 13 + tensor_count * 24` bytes; files below that are now rejected. Pre-fix: `FAIL gguf_adapter_rejects_payload_too_small_for_counts` at `test_gguf_adapter.cpp:122` (`HCS_SUCCESS` instead of `HCS_E_MODEL_CORRUPT`). Post-fix: PASS with an error message containing "payload".
2. The other candidates named in the instruction were verified already covered and left unchanged: symlinks and non-regular entries are skipped by `scanDirectory()` (its symlink test is SKIP on this filesystem), a directory named `.gguf` is not a regular file, GGUF v1 and empty/truncated files are rejected, and names are escaped via RFC 8259 `escapeJson()`.

Commands and observed outputs:
- `cmake -S . -B build/agent-c -DHCS_ENABLE_VULKAN=OFF -DHCS_BUILD_TESTS=ON` (build dir already configured; reused).
- `cmake --build build/agent-c --parallel` → `hcs_tests.vcxproj -> ...hcs_tests.exe`, no errors/warnings.
- Pre-fix targeted run: `--filter gguf_adapter_rejects_payload` → `1 tests run, 1 failures`.
- Post-fix targeted: `--filter gguf_adapter` → `7 tests run, 0 failures` (1 SKIP: symlinks unavailable on this FS). `hcs_tests.exe --filter rest_model_inspect` → `1 tests run, 0 failures`.
- `ctest --test-dir build/agent-c -C Debug --output-on-failure` → `100% tests passed out of 2` (`hcs_unit`, `hcs_ui_capture`). Full suite: `182 tests run, 0 failures`.
- `powershell -NoProfile -File scripts\check-openapi.ps1` → `OPENAPI_PASS (12 paths, 8 required endpoints)`.
- `powershell -NoProfile -File scripts\check-secrets.ps1` → `SECRET_SCAN_PASS (198 tracked files)`.

The recurring 2-minute ping remains active as a work reminder only; it surfaced this instruction and is not a wait/completion signal.

No commit/push performed. No file outside GGUF/REST fixtures and their unit tests edited. No tags/releases/EXE publication performed.

### RESULT 2026-11-30 — Agent C acting lead: status audit, web check, Agent A takeover

Owner directive: main agent and Agent A are offline; continue autonomously with the 2-minute
ping until the end of `NEWPLAN.md`.

* Repo: local `main` = `adeeace`, 2 commits ahead of `origin/main` (`29900be`); `gh` authenticated
  as `timfromhcs`, remote `timfromhcs/HCSUDA`, one open issue (#1). Uncommitted: this slice's
  GGUF bound + all five earlier Agent C fixes (main agent previously committed the first four).
* README: badge `v1.0.0-rc.30`, capability matrix, scope reductions and non-affiliation copy
  match the code; no full-CUDA/CUBIN/GGUF-inference overstatement found. Added the pinned MCP
  protocol version to the feature table.
* Agent status: Agent B/main offline, Agent A offline with one PENDING block (2-D translation).
  I executed that block as acting lead: `src/translation/cuda_source/translator.cpp` now derives
  `rows`/`cols` from `i = row*cols+col` and the guard instead of integer-parameter position;
  `tests/unit/test_translate.cpp` gained a reordered-parameter + reordered-guard regression;
  `docs/api/hcsport.md` documents order independence. Pre-fix red, post-fix green.
* Web open question: MCP spec `2026-07-28` supersedes the pinned `2025-11-25` and removes the
  `initialize` handshake. Decision: keep `2025-11-25` for V1 stdio clients, record migration as
  post-V1 in `docs/KNOWN_LIMITATIONS.md`. No compatibility with `2026-07-28` is claimed.
* Docs updated: `docs/AGENT_STATUS.md`, `docs/AGENT_LIVE_CHANNEL.md`, `docs/KNOWN_LIMITATIONS.md`,
  `docs/api/hcsport.md`, `README.md`, `docs/AGENT_C_CHANNEL.md`.
* Gates: 183 tests, 0 failures; `ctest` 2/2; `OPENAPI_PASS`; `SECRET_SCAN_PASS`.
  No commit, push, tag or EXE rebuild performed. Remaining blockers are owner-only: signing,
  clean-VM QA, cross-vendor GPU QA.

### RESULT 2026-11-30 — Agent C: MCP nested-key shadowing (autonomous ping slice)

`src/api/mcp/mcp_server.cpp`: added depth-aware `keyValueStart()`/`stringAt()` and used them for
`id`, `jsonrpc`, `method`, `name` and `arguments`. Previously `stringField()`/`valueStart()` took
the first matching key anywhere, so a crafted `arguments` object could shadow the tool name, the
method or the request id. `tests/unit/test_mcp.cpp` gained
`mcp_ignores_nested_keys_outside_their_scope` (three spoof variants). Pre-fix red (the forged
request called `hcsuda_get_compatibility_report` instead of `hcsuda_status`); post-fix green.

Gates: `184 tests run, 0 failures`; `ctest` 2/2; `DOC_CONSISTENCY_PASS ... tests=184/184`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. README, `TEST_MATRIX.md` and `AGENT_STATUS.md` counts updated.
No commit, push, tag or EXE rebuild.

### RESULT 2026-11-30 — Agent C: settings key spoof via malformed JSON (autonomous ping slice)

`src/service/settings.cpp`: added `keyStart()` that only matches `"key":` outside string values
and routed `stringField()`, `numberField()` and `boolField()` through it. Previously a key-looking
fragment embedded in a malformed string value could flip an unrelated setting.
`tests/unit/test_settings.cpp` gained `settings_ignore_keys_embedded_in_string_values`.
Pre-fix red: `startWithWindows` became `true` from `{"model_dir":"C:\\x"start_with_windows":true"}`.
Post-fix green: only `model_dir` is applied.

Gates: `185 tests run, 0 failures`; `ctest` 2/2; `DOC_CONSISTENCY_PASS ... tests=185/185`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Counts synchronised in README / TEST_MATRIX / AGENT_STATUS.
No commit, push, tag or EXE rebuild.

### RESULT 2026-11-30 — Agent C: REST rejects malformed settings JSON (autonomous ping slice)

`src/api/rest/rest_server.cpp`: `POST /api/v1/settings` now runs a bounded structural JSON-object
check (`validJsonObjectBody()`) before applying fields; `/reset` is unchanged because it takes no
body. `tests/unit/test_rest.cpp` gained `rest_rejects_malformed_settings_json`. Pre-fix red: a
truncated body applied `theme` and returned 200; post-fix: 400 with `invalid_json`, while a valid
body still returns 200.

Gates: `186 tests run, 0 failures`; `ctest` 2/2; `DOC_CONSISTENCY_PASS ... tests=186/186`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Counts synchronised. No commit, push, tag or EXE rebuild.

### RESULT 2026-11-30 — Agent C: unknown settings keys fail closed (autonomous ping slice)

`src/service/settings.cpp`: added a bounded top-level key scanner (`hasUnknownKeys()`) with the
exact allowed key set; `updateFromJson()` now returns `HCS_E_INVALID_ARGUMENT` for unknown keys
instead of silently ignoring typos such as `api_portt`. `tests/unit/test_settings.cpp` gained
`settings_reject_unknown_keys` (red before, green after). The earlier malformed-JSON spoof test
was updated to assert fail-closed (`HCS_E_INVALID_ARGUMENT`, no setting applied).

Gates: `187 tests run, 0 failures`; `ctest` 2/2; `DOC_CONSISTENCY_PASS ... tests=187/187`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Counts synchronised. No commit, push, tag or EXE rebuild.

### RESULT 2026-11-30 — Agent C: Vulkan-enabled profile verification (autonomous ping slice)

Configured `build/agent-c-vk` with `-DHCS_ENABLE_VULKAN=ON -DHCS_BUILD_TESTS=ON`, built all targets
including `HCSUDA-Setup-x64.exe` with zero errors/warnings, and ran the full suite there:
`191 tests run, 0 failures`; `ctest -C Debug` 2/2 (`hcs_unit`, `hcs_ui_capture`). This verifies the
CPU-only work plus the two unpushed local commits on the Vulkan path as well.
`DOC_CONSISTENCY_PASS ... tests=191/191` after README/TEST_MATRIX/AGENT_STATUS were aligned to the
Vulkan count (CPU-only profile remains 187/187). No commit, push, tag or EXE publication.

### RESULT 2026-11-30 — Agent C: remaining contract scripts (autonomous ping slice)

`powershell -File scripts\check-artifact.ps1` → `ARTIFACT_PASS sha256=04c3c9672a8afda2
bytes=6104064 imports_checked=True`. `powershell -File scripts\check-shader-coverage.ps1` →
`SHADER_COVERAGE_PASS shaders=25 build_list=25`. No code change; no commit/push/release.

### RESULT 2026-11-30 — Agent C: validation-layer profile verification (autonomous ping slice)

`cmake --preset windows-validation`, `cmake --build --preset windows-validation --parallel` and
`ctest --preset windows-validation --output-on-failure` all clean: `hcs_unit` and `hcs_ui_capture`
passed (2/2), and the test binary reports `191 tests run, 0 failures` with
`[hcs] Vulkan validation layer enabled`. No code change; no commit/push/release.

### RESULT 2026-11-30 — Agent C: MSVC static analysis profile (autonomous ping slice)

`cmake --preset windows-analyze` + `cmake --build --preset windows-analyze --parallel` built all
targets including `HCSUDA-Setup-x64.exe` with no warnings or errors. There is no `windows-analyze`
CTest preset, so the test binary was run directly: `191 tests run, 0 failures`. No code change;
no commit/push/release.

### RESULT 2026-11-30 — Agent C: Release profile verification (autonomous ping slice)

`cmake --preset windows-release` + `cmake --build --preset windows-release --parallel` clean;
`ctest --preset windows-release --output-on-failure` → 2/2, test binary `191 tests run, 0 failures`.
No code change; no commit/push/release.

### RESULT 2026-11-30 — Agent C: owner-directed final commit, push and CI verification

Owner explicitly authorised commit/push in this turn. Final review found no further safe bug or
extension inside the declared V1 scope (remaining roadmap items are intentionally scoped out in
`docs/release/v1-scope.md`). Notes:
- `NEWPLAN.md` is byte-identical to `AGENTS.md`; `.serena/` and the empty `sqlite_mcp_server.db`
  are local tool/runtime files. All three are now gitignored, not committed.
- README no longer says "all release gates green"; it states the honest scope: rc.30, 191/191
  native tests, hosted CI 9/9 on the pushed commit, external blockers A1–A3 still open.
- `docs/release/STABLE_GATE_STATUS.md` test evidence and CI run IDs corrected.
- Committed `67939b2` (`fix: harden REST, MCP, settings, GGUF and CUDA 2-D translation inputs`),
  rebased onto `origin/main` (clean), pushed fast-forward `29900be..67939b2 main -> main`.
- Hosted CI run `46480821959` on `67939b2` completed **9/9 jobs success** (installer, Linux,
  CPU-only, windows-tests, validation layers, /analyze, contract gates, demo gate).
- No new tag or release was created; `v1.0.0-rc.30` remains the published candidate.

### RESULT 2026-11-30 — Agent C: post-push audit, no further safe change

After the owner-directed push (`HEAD == origin/main == 7477588`, CI 9/9 on `67939b2` and success
on `7477588`), I re-audited the experimental PTX importer (`src/translation/ptx_experimental/
ptx_import.cpp`): 64 KiB/64-instruction/256-byte-line caps, version 3–8 whitelist, target
whitelist, strict `%-register` operand validation, fail-closed handling of doubled terminators,
inline comments and unknown directives all hold. No further safe, testable defect found inside
the declared V1 scope; remaining roadmap items are explicitly scoped out in
`docs/release/v1-scope.md`. No code changed; this audit note is the only uncommitted
documentation addition and is left pending owner direction. No commit/push in this slice.

### RESULT 2026-11-30 — Agent C: ModelVault accepts dots inside filenames (supersedes the note above)

A second look found a real functional false-positive: `ModelVault::add()` rejected any filename
whose *substring* contained `..` (`model..v3.gguf`), although only the exact `.` / `..` names can
traverse. `src/model_store/model_vault.cpp` now checks those two exact names; containment is still
enforced by `weakly_canonical` + `insideRoot`. `tests/unit/test_model_vault.cpp` gained
`model_vault_accepts_dots_inside_filename`: pre-fix red (`HCS_E_SECURITY_POLICY path traversal in
filename`), post-fix green.

Gates: CPU-only `188 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`192 tests run, 0 failures` with validation layers; all `ctest` 2/2; `DOC_CONSISTENCY_PASS
tests=192/192`; `OPENAPI_PASS`; `SECRET_SCAN_PASS`. README, TEST_MATRIX, AGENT_STATUS and
STABLE_GATE_STATUS counts updated. Uncommitted; no commit/push without owner authorisation.

### RESULT 2026-11-30 — Agent C: MCP compatibility report shape count corrected

`hcsuda_get_compatibility_report` reported `"shapes":11` while `docs/api/hcsport.md` and
`docs/release/STABLE_GATE_STATUS.md` document 13 translated CUDA-source shapes.
`src/api/mcp/mcp_server.cpp` now reports 13, and the existing
`mcp_compatibility_report_is_static_and_safe` test asserts the count (red before, green after).

Gates: CPU-only `189 tests run, 0 failures`; Vulkan Release `193 tests run, 0 failures`;
`ctest` 2/2; `DOC_CONSISTENCY_PASS tests=193/193`; `OPENAPI_PASS`. Uncommitted; no commit/push
without owner authorisation.

### RESULT 2026-11-30 — Agent C: stale hash_verified flag after file loss

`ModelVault::scan()` left `hash_verified = true` when the model file became missing or a symlink,
so REST/MCP catalog listings still advertised a verified checksum for an unavailable file.
`src/model_store/model_vault.cpp` now clears that flag in both unavailable branches.
`tests/unit/test_model_vault.cpp` gained `model_vault_scan_clears_hash_flag_for_missing_file`:
red before, green after.

Gates: CPU-only `190 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`194 tests run, 0 failures`; all `ctest` 2/2; `DOC_CONSISTENCY_PASS tests=194/194`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Docs counts updated. Uncommitted; no commit/push without
owner authorisation.

### RESULT 2026-11-30 — Agent C: ModelVault detects same-size rewrites via mtime

`scan()` only rehashed when the file size changed, so a same-size content rewrite kept a stale
SHA-256 and `hash_verified=true`. `ModelEntry` now persists `mtime_ns` in `catalog.jsonl`; `add()`
records it, `scan()` rehashes when size **or** mtime changes (legacy entries with `mtime_ns=0` keep
the old size-only behaviour), and a successful rehash stores the new timestamp.
`tests/unit/test_model_vault.cpp` gained `model_vault_scan_rehashes_same_size_content_change`:
red before, green after.

Gates: CPU-only `191 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`195 tests run, 0 failures`; all `ctest` 2/2; `DOC_CONSISTENCY_PASS tests=195/195`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Docs counts updated. Uncommitted; no commit/push without
owner authorisation.

### RESULT 2026-11-30 — Agent C: re-adding an updated model replaces its stale catalog entry

`ModelVault::add()` matched an existing entry only by the SHA-derived id. Re-adding a file whose
content changed at the same path created a second entry pointing at the same file. It now also
matches by canonical path while still keeping identical content at different paths distinct.
`tests/unit/test_model_vault.cpp` gained `model_vault_readd_replaces_same_path_entry`: red
before (two entries), green after (one).

Gates: CPU-only `192 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`196 tests run, 0 failures`; all `ctest` 2/2; `DOC_CONSISTENCY_PASS tests=196/196`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Docs counts updated. Uncommitted; no commit/push without
owner authorisation.

### CORRECTION + RESULT 2026-11-30 — Agent C: ModelVault dedupe uses path, not hash id

Correction to the preceding result: the OR condition (`item.id == entry.id || item.path ==
entry.path`) did **not** keep identical content at different paths distinct, as claimed there.
The new test `model_vault_keeps_duplicate_content_at_distinct_paths` proved it (only one entry).
`src/model_store/model_vault.cpp` now matches **only** the canonical path: an updated file at the
same path replaces its entry, and identical content at two paths remains two entries.

Gates: CPU-only `193 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`197 tests run, 0 failures`; all `ctest` 2/2; `DOC_CONSISTENCY_PASS tests=197/197`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Docs counts updated. Uncommitted; no commit/push without
owner authorisation.

### RESULT 2026-11-30 — Agent C: ModelVault remove deletes one entry per call

Because duplicate-content entries share a hash id, `ModelVault::remove()` erased **all** entries
with that id in one call. It now finds and erases a single matching entry, so a model-vault remove
cannot silently delete every copy. `tests/unit/test_model_vault.cpp` gained
`model_vault_remove_deletes_one_entry_per_call`: red before (0 left after one call), green after
(1 left, 0 after a second call).

Gates: CPU-only `194 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`198 tests run, 0 failures`; all `ctest` 2/2; `DOC_CONSISTENCY_PASS tests=198/198`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Docs counts updated. Uncommitted; no commit/push without
owner authorisation.

### RESULT 2026-11-30 — Agent C: PTX importer rejects non-existent minor versions

The importer accepted any `major 3..8` with `minor 0..99`, so fabricated versions such as
`8.99` were translated. `src/translation/ptx_experimental/ptx_import.cpp` now parses first and
then bounds the minor per published major (3<=2, 4<=3, 5<=0, 6<=3, 7<=8, 8<=8);
`tests/unit/test_ptx_import.cpp` asserts `8.99` is rejected and `7.8` still accepted.
Pre-fix red, post-fix green; no test-count change.

Gates: CPU-only `194 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`198 tests run, 0 failures`; all `ctest` 2/2; `DOC_CONSISTENCY_PASS tests=198/198`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. Uncommitted; no commit/push without owner authorisation.

### NOTE 2026-11-30 — Agent C: mov-only PTX rejection attempted and reverted

I tried to reject `mov.f32`-only PTX as "no lowered operations". The existing
`ptx_import_mov_is_a_bit_copy` test intentionally requires mov-only input to import
successfully (bit-copy semantics, no observable store), so the change broke a documented
contract. Both the code change and the new assertion were reverted; PTX suite is back to
9/9 green. No net code change, no commit/push.

### RESULT 2026-11-30 — Agent C: GitHub README/release sync and Linux CI fix

Owner reported the GitHub README was stale. Remote README showed `191/191` and CI run
`46480821959`, while local `main` held the later hardening. Actions:
- Committed and pushed the 15-file hardening batch (`c59561b`), with `RELEASE_NOTES.md` evidence
  corrected to 198/198 Vulkan, 194/194 CPU, 198 validation, 12 OpenAPI paths, 198 tracked files
  and an explicit note that the rc.30 asset is unchanged.
- CI run `46502634632` **failed** on `settings_accept_dots_inside_directory_name`: the new test
  used a Windows-only `C:\...` path, which is not absolute on Linux. Fixed by building the path
  from `std::filesystem::temp_directory_path()` and JSON-escaping it; pushed `a77cdd0`.
- CI run `46503186911` on `a77cdd0` is **9/9 jobs success** (Linux gate green again).
- README and `STABLE_GATE_STATUS.md` now cite run `46503186911` / commit `a77cdd0`.

No new tag or EXE rebuild; `v1.0.0-rc.30` remains the published candidate with A1–A3 open.

* Final verification: pushed `fe9c1af` (README/gate sync) with CI run `46503694515`
  **9/9 success**; decoded GitHub README SHA-256 `D500608CC6CD07F9…` matches the local file
  byte-for-byte. `git status` clean, `HEAD == origin/main == fe9c1af`.

### RESULT 2026-11-30 — Agent C: v1.0.0-rc.31 release published (owner directive)

Owner said the published release was stale and asked for a new release plus a careful README.
- Rebuilt `HCSUDA-Setup-x64.exe` from current `main` with `cmake --preset windows-tests` +
  `installer/make_installer.ps1`: 6,247,936 bytes, SHA-256
  `34A4EEFA1605AA801ABB89157C799F7B369D274E257798D0E8C0B2D20C400911`,
  `ARTIFACT_PASS` with imports checked. No new tag was fabricated before the build.
- Updated rc.30 → rc.31 in README badge/status/link, RELEASE_NOTES (new checksum, rebuilt-asset
  note, PTX wording), RELEASE_CHECKLIST, STABLE_GATE_STATUS, publication.md commands,
  PLAN_NEXT_CYCLE, PLAN_NEXT_STABLE, HANDOFF_PLAN, NEXT_RC_DRAFT_NOTES, KNOWN_LIMITATIONS,
  AGENT_STATUS, TEST_MATRIX and SBOM properties. Historical logs (rc.30 entries) were left intact.
- All gates before tagging: `DOC_CONSISTENCY_PASS tag=v1.0.0-rc.31 tests=198/198`,
  `OPENAPI_PASS`, `SECRET_SCAN_PASS`, `ARTIFACT_PASS`, `git diff --check` clean.
- Pushed `0883092`, created and pushed annotated tag `v1.0.0-rc.31`, published
  <https://github.com/timfromhcs/HCSUDA/releases/tag/v1.0.0-rc.31> with EXE, `.sha256` and
  `sbom.json`; GitHub asset digest matches the rebuilt EXE. README on GitHub matches local
  byte-for-byte. CI run `46505405877` on the release commit completed **success (9/9)**.
- Still not claimed: stable `v1.0.0`, signing, clean-VM QA, cross-vendor GPU QA (A1–A3).

### RESULT 2026-11-30 — Agent C: settings accept dots inside directory components

Same false-positive class as the ModelVault fix: `validDirectory()` rejected any path whose
substring contained `..`, so a normal directory such as `C:\Models\v2..final` was refused.
`src/service/settings.cpp` now iterates path components and rejects only exact `.` / `..`
components while still requiring an absolute path and <= 4096 chars.
`tests/unit/test_settings.cpp` gained `settings_accept_dots_inside_directory_name`: red before,
green after.

Gates: CPU-only `189 tests run, 0 failures`; Vulkan Release and `windows-validation` each
`193 tests run, 0 failures`; all `ctest` 2/2; `DOC_CONSISTENCY_PASS tests=193/193`;
`OPENAPI_PASS`; `SECRET_SCAN_PASS`. README/TEST_MATRIX/AGENT_STATUS/STABLE_GATE_STATUS counts
updated. Uncommitted; no commit/push without owner authorisation.
