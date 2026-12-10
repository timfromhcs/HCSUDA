# V26 Decisions — evidence-backed deltas

| ID | Decision | Rationale / evidence |
|---|---|---|
| D-V26-001 | Diff target is `origin/main`, never the local `main` ref | `git rev-parse` E-02/E-03; local `main` is 30 commits behind. |
| D-V26-002 | Product version is 14.0.0 everywhere | SSOT `docs/STATUS_CURRENT.md:9-13`, CMake/header/pyproject; Cargo/SBOM reconciled (W1). |
| D-V26-003 | MinGW SIGSEGV root cause is a dangling temporary `initializer_list` from the ternary in `resolveAdapter` call site | GDB backtrace E-11 into `strlen` ← `findOnPath`; MSVC does not reproduce; fixed by stable C-array (E-13). |
| D-V26-004 | Installer entry shim is MinGW-only (`__MINGW32__`) | MinGW CRT expects `WinMain`; MSVC `wWinMain` path stays unchanged (E-15/E-16). |
| D-V26-005 | dQwen3.5 is documentation-only in this work item | CUDA/Triton requirement conflicts with Pascal cu126 pin; no model download consent; external numbers are upstream-reported. |
| D-V26-006 | V25.3 hard-gate result is historical context, not a current claim | `docs/v25/HARD_GATE.md` describes 05:25Z; today's SSOT is v14.0.0; no SKIP→PASS (W12). |
| D-V26-007 | No commit, merge, push, release, cloud deploy or Vulkan large-model run | No explicit owner instruction for these in the current request; B-007 remains halted. |

*Made with love by HCSMedia & timfromhcs.*
