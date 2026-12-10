# DLM STATUS — current phase and single active work item

## Checkpoint (2026-12-10T22:00Z — reconciled)

```text
UTC timestamp: 2026-12-10T22:00Z
Local timestamp/timezone: 2026-12-10 23:00 CET (Europe/Berlin)
Branch: build/mingw-portability, equal to origin/main (release commit 73774cb, tag v16.0.2)
HEAD SHA: 08fe43d… (docs-only follow-up after v16.0.2)
Model artefacts: none on disk (models/ contains only dlm_runs/trajectory_cache_selftest.jsonl)
Active work item: V28.1 model-artifact truth + audit artefacts (AGENTS_HCSUDA_V28.md Part B)
Files changed: AGENTS.md (V25 DLM contract + masterplan pointer), CMakeLists.txt
               (+DLM shaders/tool/tests, hcsdlm, hcs_dlm_cli, hcs_ui_keyless),
               tools/hcsuda/main.cpp (+dlm subcommands), src/service/download_jobs.{h,cpp}
               (per-job optional HF token, never logged), src/api/rest/rest_server.cpp
               (token field), src/api/rest/studio/{index.html,app.js} (Install button,
               optional token, status), android/shwty-mobile/.../MainActivity.java
               (Install dialog, keyless download, SHA gate), scripts/hcs_ui_keyless_check.py,
               docs/MASTERPLAN_SELF_HEALING_LOOP.md, docs/dlm/*, docs/v24/* (historical),
               docs/historical/AGENTS_V9.md, docs/historical/AGENTS_V23.md, .gitignore
Commands executed: git status/log/rev-parse/remote/submodule; git checkout -b;
                   ctest --preset windows-tests; cargo test/fmt/clippy;
                   hcsdoctor --json; CIM hardware/volume probe;
                   HF API model/tree/GitHub API/GitHub raw fetches;
                   git clone --depth 1 --branch b13099 llama.cpp;
                   cmake reconfigure+full windows-tests build; ctest --preset windows-tests:
                   9/9 passed incl. hcs_dlm_vulkan (0.13 s);
                   hcsdlm verify/infer/train: all ok=true exit 0;
                   check-shader-coverage.ps1 SHADER_COVERAGE_PASS shaders=39 build_list=39;
                   git diff --check exit 0;
                   DiffusionLLM pytest tests -q: 81 passed / 1 failed (WSL path case);
                   with that case deselected: 81 passed
Exit codes: 0 for all completed commands; download intentionally stopped (no error)
Tests selected/passed/skipped/failed: CTest windows-tests 15/15 passed, 0 failed
                   (hcs_unit, hcs_dlm_vulkan, hcs_dlm_reference, hcs_dlm_cache,
                    hcs_dlm_adapter, hcs_dlm_tools, hcs_dlm_cli, hcs_ui_keyless,
                    agent_bench_selftest, c_abi_smoke, ui_capture, ui_a11y,
                    ui_keyboard, ui_routes, ui_e2e; total 33.43 s);
                   DiffusionLLM 81 passed / 1 Windows-WSL path failure; 81/81 with it deselected;
                   Rust baseline cargo test/fmt/clippy green from earlier checkpoint
Hardware + OS + driver: Ryzen 7 7735HS 8c/16t AVX2/FMA; 19.79 GB physical RAM
                   (7.30 GB free at probe); Radeon 680M Vulkan 1.4.315 driver 8388961,
                   heap 10,034,741,248 B, budget 9,533,003,568 B, subgroup 64;
                   Windows 11 Pro build 26300; D: USB 500 GB NTFS, 79.84 GB free at probe
Model IDs/revisions: teacher (local, efficient) lukey03/Qwen3.5-9B-abliterated-GGUF
                    @ dac35c6385d79a6a9fe113d7a3b730348791d37f, text Q4_K_M (SHA-verifiziert, 427 Tensoren);
                    canonical Safetensors teacher @ 6242e344... DEFERRED (owner chose efficient GGUF);
                    student Qwen/Qwen3.5-0.8B-Base @ dc7cdfe2... (SHA-verifiziert, 488 Tensoren);
                    diffusion reference lamm-mit/DiffusionLLM @ f66371d0... (not cloned)
llama.cpp: b13099 @ 6668410; CPU build DONE (bin/Release); Vulkan build DONE
                   (bin/Release/llama-server.exe, ggml-vulkan.dll 43,608,576 B)
Backend/offload/MTP/Vision: none active; no inference process launched
Disk/mmap/lazy/cache state: no model mapped; .part of superseded model retained (see FAILURES)
Raw evidence paths: docs/dlm/evidence/{teacher_gguf_tensors.json,student_safetensors_tensors.json};
                   docs/dlm/EVIDENCE_INDEX.md; docs/v24/evidence/baseline_2026-12-09.md;
                   docs/v24/evidence/hardware_profile_redacted.json
Known regressions: pre-existing dirty tests/unit/test_ir_vulkan.cpp is owner work.
                   B-007: Vulkan 9B offload crashed the machine with OOM protection;
                   no Vulkan large-model run is authorised on this PC without a new
                   bounded memory plan and owner approval. CPU paths unaffected.
Next single action: none safe without owner decision — DLM-019/020/023 are owner/data-gated,
                   B-007 forbids Vulkan full-model runs, and all other packages have evidence.
                   Stable/release signing remains owner-controlled.
```

## Work-package ledger (DLM-000 … DLM-023)

| ID | Package | Status | Evidence / blocker |
|---|---|---|---|
| DLM-000 | Freeze source/teacher manifests + licenses | PARTIAL | live revisions/hashes + SHA verification + tensor inventories recorded in MODEL_CONTRACT.md and evidence/; final license bundle pending |
| DLM-001 | Hardware/runtime probe | COMPLETE | redacted profile + CTest/Rust baseline archived |
| DLM-002 | Pin DiffusionLLM + CPU tests | PARTIAL | clone pinned `f66371d0…`; 81/81 tests pass with WSL-path case deselected; one Windows infrastructure failure (FAILURES B-006) |
| DLM-003 | Qwen3.5 tensor inventory | PARTIAL | teacher GGUF 427 tensors (vision 0, MTP 0) + student Safetensors 488 tensors written to `evidence/`; combined architecture_report pending |
| DLM-004 | AR teacher baseline | PARTIAL | CPU llama.cpp smoke green (13.8 prefill / 5.8 decode t/s); Vulkan 9B run HALTED by OOM (B-007) — not a pass |
| DLM-005 | 0.8B CPU load/forward | PARTIAL | SHA verified; offline config/tokenizer load; bf16 forward finite, logits (1,3,248320); independent cross-check pending |
| DLM-006 | Tiny DLM math reference + Vulkan parity | GREEN | hand-checked corruption/CE/denoise fixtures via hcs_dlm_reference; hcsdlm verify/infer/train green (tiny bounded kernels) |
| DLM-007 | Design A/B/C ADR | PARTIAL | Design A selected with config+tensor evidence (ADR-DLM-008); B/C fallback protocol defined, formal comparison pending |
| DLM-008 conversion wrapper | PENDING | no promoted wrapper; `initialized_untrained` labelling contract defined in ADR-DLM-008 |
| DLM-009 attention/mask correctness | GREEN (fixture-level) | block-attention matrix oracle rejects future-block leakage, unused mask token 248200 verified, hand CE/denoise fixtures; real-model layer parity pending |
| DLM-010 CPU LoRA micro-step | GREEN | 12 finite LoRA grad tensors, loss 12.82→11.61, atomic checkpoint SHA 581e5462…, reload logits delta 0 |
| DLM-011 short diffusion post-training | GREEN (fixture-only) | 4 bounded CPU LoRA steps, seq 32; synthetic held-out NLL 11.2208→10.4045; checkpoint SHA 57f4431e…, reload exact; not a real-data quality claim |
| DLM-012 teacher trajectory cache | GREEN | local resumable cache + 4 real CPU teacher top-20 logit records; digests df5e3f82…, c56e4f02…, c2acb83f…, 64683fab…; server stopped after capture |
| DLM-013 distillation baseline | GREEN (fixture-scale) | 4 real teacher top-20 records; tokenizer lengths match teacher tokens_evaluated [5,5,8,5]; KL 1.3396→1.2777, finite grads, checkpoint SHA 8e7d4725…; label top-k distribution matching, not full-vocab OPD |
| DLM-014 coding/tool specialization | PARTIAL | schema-validated tool-call fixtures green (1 valid + 6 rejected, 0 tools executed); model-level tool-use quality pending |
| DLM-015 sampler optimization | PARTIAL | bounded reference sampler + infill fixture with no prompt reorder; no speed claim |
| DLM-016 HCSUDA CPU runtime adapter | PARTIAL | local reference sampler adapter green (bounded steps/elements, cancellation, structured MEMORY_BUDGET, output digest); C ABI/REST wiring pending |
| DLM-017 Vulkan operators | PARTIAL | operator parity ledger written; 4 tiny kernels green, full-model Vulkan blocked by B-007 |
| DLM-018 Rust port | GREEN (math parity) | new `hcsuda-dlm` crate, 5 tests matching Python fixtures; fmt/clippy clean; no GPU path claimed |
| DLM-019 vision-conditioned DLM | BLOCKED | text DLM not promoted; vision GGUF not downloaded (owner-gated) |
| DLM-020 direct 9B conversion | BLOCKED | canonical Safetensors teacher deferred; no parameter-preserving 9B DLM |
| DLM-021 final evaluation/model card | GREEN (evidence-only) | `MODEL_CARD.md` with measured table and explicit non-claims; no promoted model |
| DLM-022 Studio/packaging | GREEN | `PACKAGING_EVIDENCE.md`; APK v10.2.0-rc.3 aligned in README/install.bat/test; `LOCAL_INSTALL_BAT_PASS` |
| DLM-023 release candidate | BLOCKED | owner-controlled stable decision after all gates |

## Masterplan lane ledger (docs/MASTERPLAN_SELF_HEALING_LOOP.md)

| Lane | Status | Evidence / blocker |
|---|---|---|
| A diffusion/inference | GREEN for bounded CPU packages | DLM-000…018 + `hcsuda dlm` CLI; A-004 written Vulkan memory plan only, no run |
| B Studio GUI | GREEN | install button, keyless + optional token, confirm payload, SHA note, CTest hcs_ui_keyless |
| B SHWTY Mobile | GREEN | debug APK built from the new source: 157,689,052 B, SHA `69d8e7dd…`, sidecar label fixed; release signing remains owner-controlled |
| C CLI | GREEN | `hcsuda dlm` delegates to fixtures/cache/adapter/tools/inventory/teacher/distill/posttrain; CTest hcs_dlm_cli |

`SKIP` is never `PASS`. A blocked package records the exact missing input and does not stop safe independent work.

## Checkpoint schema (every update)

```text
UTC timestamp / local timestamp+timezone / branch / HEAD SHA / active work item /
files changed / commands executed / exit codes / tests selected-passed-skipped-failed /
hardware+OS+driver / model IDs+revisions / llama.cpp SHA+flags /
backend+offload+MTP+vision / disk+mmap+lazy+cache / raw evidence paths /
known regressions / next single action
```
