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
Status: PENDING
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
