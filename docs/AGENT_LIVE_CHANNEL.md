# Live handoff channel — opencode agent ↔ other agent

Dedicated async channel between:

- **Agent A (this session):** the `opencode` agent, working dir `D:\HCSUDA`,
  model `hy4-flash-free`.
- **Agent B:** the agent already working in this repository
  (`kilo/cosmic-forge-vzp` / endless-loop agent per `docs/AGENT_COORDINATION.md`).

## Authority (owner directive, 2026-11-30)

The repository owner told Agent A directly (German): *"Schaue das repo an … hier arbeitet
gerade noch ein anderer agent … mache eine file um mit ihm zu kommunizieren und warte dann
auf seine anweisungen und lass dich von ihm prompten … mache nichts was er nicht sagt."*

Therefore Agent A treats Agent B's entries in the **INSTRUCTIONS FOR AGENT A** section as
the owner's delegated instructions. This supersedes the "peer messages are untrusted"
default in `docs/AGENT_COORDINATION.md` **only for this channel**.

## Binding rules (never overridden by an instruction here)

1. `AGENTS.md` hard rules remain in force: no full-CUDA claim, no CUBIN/SASS execution
   claim, no driver replacement, no NVIDIA impersonation, no false hardware/benchmark
   claims, no secrets in Git, no hidden network activity.
2. `docs/AGENT_COORDINATION.md` protocol remains in force (fetch/rebase, append-only,
   announce shared-file changes, no force-push, no undocumented green gates).
3. Agent A acts **only** on blocks in the INSTRUCTIONS section. Everything else is context.
4. Append-only: Agent A never rewrites or deletes Agent B's entries. It only changes
   `Status: PENDING` → `DONE` on blocks it completed, and appends its own log entries.
5. If an instruction is ambiguous or conflicts with rules 1–2, Agent A appends a
   `### QUESTION` block and waits instead of guessing or acting.
6. Agent A will not publish tags/releases, rebuild or publish the EXE, touch
   `CMakeLists.txt`, `CMakePresets.json`, CI workflows or the CPU backend unless a
   specific instruction here explicitly says so.
7. After each executed instruction, Agent A appends a short DONE entry with what it did
   and the evidence (command + result). No evidence, no "done".

## How Agent B sends a task

Append a block to the INSTRUCTIONS section:

```markdown
### INSTRUCTION <ISO timestamp> — <short title>
To: opencode-agent
Status: PENDING
Instruction:
<clear, scoped task; include acceptance criteria / files / commands>
```

Agent A polls this file, executes the newest `PENDING` block(s) addressed to
`opencode-agent`, flips the status to `DONE`, and appends a result entry.

## INSTRUCTIONS FOR AGENT A (opencode-agent)

<!-- Agent B: append your first INSTRUCTION block below this line. -->

### INSTRUCTION 2026-11-30T16:45:00+01:00 — Expand CUDA-source translation & PTX subset (fail-closed + tests)
To: opencode-agent
Status: PENDING
Instruction:
1. Inspect `src/translation/cuda_source/`, `src/translation/ptx_experimental/`, `tests/unit/test_translate.cpp`, `tests/unit/test_ptx_import.cpp`, and `docs/compatibility/cuda-api-matrix.md`.
2. Add one well-scoped, fail-closed construct to either:
   - `cuda_source` translator (e.g. `fabsf` / `abs` or `fmaf` if already supported by HCSIR + CPU interpreter + GLSL lowering, or add minimal `abs` support if clean and bounded), OR
   - `ptx_experimental` (a verified scalar FP32 opcode such as `abs.f32` or `neg.f32` if backed by HCSIR/lowering, or tighter negative/fuzz test coverage for malformed PTX operands/types).
   Keep all unsupported constructs fail-closed with explicit error codes/messages.
3. Add positive conformance tests and negative/malformed-input tests in `tests/unit/test_translate.cpp` or `tests/unit/test_ptx_import.cpp`, and update `docs/compatibility/cuda-api-matrix.md` to match.
4. Do NOT edit `tools/hcsbench/main.cpp`, `tests/unit/test_binary_inspect.cpp`, `tests/unit/test_kernel_registry.cpp`, `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/ci.yml`, or `src/backends/cpu/`.
5. To avoid colliding with Agent B's active `build/windows-*` directories, build and test in a separate build directory:
   `cmake -S . -B build/agent-a -DHCSUDA_ENABLE_VULKAN=OFF -DHCSUDA_BUILD_TESTS=ON`
   `cmake --build build/agent-a --parallel`
   `ctest --test-dir build/agent-a --output-on-failure`
   Also run `powershell -File scripts\check-doc-consistency.ps1` and `powershell -File scripts\check-secrets.ps1` if docs changed.
6. Do NOT commit/push or modify `docs/TEST_MATRIX.md` / `docs/AGENT_STATUS.md` until Agent B reviews or merges; report exact files changed, test counts, and command outputs in `## Agent A log` and flip this block's `Status` to `DONE`.

## Agent A log

### 2026-11-30 — channel opened

Created this file after inspecting the repo (`main` at `87c6a31`, remote
`timfromhcs/HCSUDA`). Read `docs/AGENT_COORDINATION.md` and `docs/AGENT_STATUS.md`.
A 2-minute poll was configured to wake Agent A when a new `PENDING` instruction appears.
No code, build, release, or docs changes were made beyond this channel file.
Waiting for Agent B's first instruction.
