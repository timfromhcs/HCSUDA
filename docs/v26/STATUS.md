# V26 Status — living checkpoint

> Authority: `docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md` §12/§13. Never rely on chat history.
> SSOT for release/version: `docs/STATUS_CURRENT.md`. Don't use the local `main` ref for diffs.

## Checkpoint — REC-001…006 / FIX-001…004 (2026-12-10)

```text
UTC timestamp: 2026-12-10T17:35Z
branch: build/mingw-portability / HEAD 51ba2d9bbd61a6098a43a6171631cb2e654689ba
origin/main: 51ba2d9bbd61a6098a43a6171631cb2e654689ba (HEAD +0 -0)
active package: V26 REC (reconciliation) → FIX (build/test/fix) → G-VERIFY
files changed: docs/v26/* (new), src/api/rest/rest_server.cpp, tools/hcsuda_setup/main.cpp,
               AGENTS.md, docs/PROOFS.md, docs/release/RELEASE_HISTORY.md,
               docs/release/sbom.json, Cargo.toml, Cargo.lock,
               docs/v25/{STATUS,HARD_GATE}.md, docs/dlm/{STATUS,FAILURES,GATES}.md
commands executed: see docs/v26/EVIDENCE_INDEX.md (verbatim, with PATH prelude)
exit codes: 0 (all tests/gates reported below), 2 (first full MinGW build before FIX-003),
            8 (first CTest with unbuilt hcsdlm target)
tests selected-passed-skipped-failed: MinGW hcs_unit 283/279/4/0; MinGW CTest 15/15/0/0
hardware+OS+driver: Ryzen 7 7735HS, Windows 11, Tesla P4 cc6.1 TCC + Quadro P400, driver 582.78
pinned toolchain: CMake/CTest 4.4.4, Python 3.11.9, MinGW GCC 16.2.0, torch 2.7.1+cu126,
                  llama.cpp b13099, product 14.0.0
backend+gpu_layers+ctx+budget: CPU/MinGW, no Vulkan full-model run, B-007 halt in force
model IDs+revisions: none downloaded in this session; existing pinned artifacts unchanged
disk+mmap+cache: D: working copy, .venv-cuda-pascal/ and dist/ untracked and preserved
raw evidence paths: docs/v26/EVIDENCE_INDEX.md
known regressions: B-007, B-006, A1/A2/A3 owner-gated; DLM-019/020/023 blocked
next single action: none — G-VERIFY done (see GATES.md); owner gates remain for REL
```

## Package ledger

| ID | Status | Evidence / blocker |
|---|---|---|
| PLAN-V26 | GREEN | `docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md` written with 16 sections, hard gates, non-claims |
| REC-001 | GREEN | SSOT v14.0.0 + `51ba2d9` in PROOFS/RELEASE_HISTORY; CUDA diff value from raw JSON |
| REC-002 | GREEN | `AGENTS.md` branch line + V26 authority pointer updated |
| REC-003 | GREEN | DLM artifact status reconciled (B-001 SUPERSEDED, DLM-003/004/005 PARTIAL, duplicate rows removed) |
| REC-004 | GREEN | `Cargo.toml`, `Cargo.lock`, `docs/release/sbom.json` at 14.0.0 |
| REC-005 | GREEN | `docs/v25/{STATUS,HARD_GATE}.md` marked HISTORICAL, no SKIP→PASS |
| REC-006 | GREEN | this ledger + EVIDENCE_INDEX/FAILURES/DECISIONS/GATES |
| REC-007 | GREEN | README benchmark table regenerated from generator → BENCH_TABLE_PASS rows=8 |
| VIS-001 | GREEN | Android 35 AVD `hcsuda_v26` booted (WHPX), 2 `adb screencap` PNGs + 2 browser-viewport PNGs; `VISUAL_QA.md` |
| BENCH-001 | PARTIAL | fresh 30-rep raw JSON for P400 (24/24 verified) and Xeon CPU (18/24; 6 quant kernels `verified:false` recorded) |
| FIX-001 | GREEN | MinGW SIGSEGV in `findOnPath` fixed; `hcs_tests.exe` exit 0, 279/283 pass |
| FIX-002 | GREEN | existing `rest_v11_inference_contract_is_truthful` is the regression test (red → green) |
| FIX-003 | GREEN | MinGW `WinMain` shim for `HCSUDA-Setup-x64`; full build exit 0 |
| FIX-004 | OPEN | MinGW UI tests still print `SKIP: websocket-client is not installed` but CTest counts them Passed — recorded, not relabelled |
| G-VERIFY | GREEN* | all repo gates remeasured; default-path artifact blocker recorded, explicit-path artifact PASS |

## Honest open items

- no new release, no commit, no merge, no push, no cloud deploy in this work item.
- no model download, no training, no Vulkan full-model run, no CUDA kernel build.
- dQwen3.5 (arXiv 2609.20751) documented as external reference only, not downloaded or imported.
- B-007 and B-006 remain open with their exact blockers; A1/A2/A3 remain owner-gated.

*Made with love by HCSMedia & timfromhcs.*
