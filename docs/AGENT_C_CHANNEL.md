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

### INSTRUCTION 2026-11-30T16:46:00+01:00 — Harden REST/MCP/GGUF/ModelVault boundary & malformed-input tests
To: agent-c
Status: PENDING
Instruction:
1. Inspect `src/api/mcp/`, `src/api/rest/`, `src/inference/gguf_adapter/`, `src/model_store/`, and their tests (`tests/unit/test_mcp.cpp`, `tests/unit/test_rest.cpp`, `tests/unit/test_gguf_adapter.cpp`, `tests/unit/test_model_vault.cpp`).
2. Identify and close 1–2 real edge-case / boundary / malformed-input gaps (for example: GGUF malformed/truncated KV or tensor-count bounds, MCP JSON-RPC malformed batch/ID/nesting edge cases, REST request validation/header edge cases, or Model Vault path/checksum edge cases). Keep all changes strictly within those modules and their unit tests.
3. Add regression tests proving each fix (tests must fail without the fix and pass with it).
4. Do NOT edit files owned by Agent A (`src/translation/`, `tests/unit/test_translate.cpp`, `tests/unit/test_ptx_import.cpp`, `docs/compatibility/cuda-api-matrix.md`) or Agent B (`tools/hcsbench/`, `tests/unit/test_binary_inspect.cpp`, `tests/unit/test_kernel_registry.cpp`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, `docs/BUILD_LOG.md`).
5. Build and test in your own isolated build directory to avoid colliding with Agent A (`build/agent-a`) and Agent B (`build/windows-*`):
   - `cmake -S . -B build/agent-c -DHCSUDA_ENABLE_VULKAN=OFF -DHCSUDA_BUILD_TESTS=ON`
   - `cmake --build build/agent-c --parallel`
   - `ctest --test-dir build/agent-c --output-on-failure`
   - `powershell -File scripts\check-openapi.ps1`
   - `powershell -File scripts\check-secrets.ps1`
6. Do NOT commit/push yourself; when finished, flip `Status: PENDING` → `DONE` above and append your exact file list, test counts, and command outputs under `## Agent C log`.

## Agent C log

_(none yet — waiting for Agent C.)_
