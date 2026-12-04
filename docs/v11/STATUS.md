# HCSUDA V11 Status

## Checkpoint `V11-006` — training-free image recycling wired into distillation

- **Timestamps:** `2026-12-03T10:55:00Z` / `2026-12-03T11:55:00+01:00`.
- **Work item:** `V11-4-1` — model-agnostic signal+diversity candidate recycling (training-free) and integration into the SD-Turbo student pipeline.
- **Files changed:** `scripts/hcs_image_recycle.py` (new), `tests/inference/test_hcs_image_recycle.py` (new, 5 tests), `scripts/hcs_sdturbo_distill.py` (`--recycle`, pre-sorter filter, report field).
- **Tests run (exit 0):** `python -B tests/inference/test_hcs_image_recycle.py -v` → **5/5**; `python -B -m py_compile` on both scripts; `git diff --check` clean.
- **Live run:** `hcs_sdturbo_distill.py --recycle --steps 2` on the existing 512² teacher pool → recycling selected 4 distinct teachers, rejected both synthetic bad images (`signal_score_below_min`), pairwise dHash distances 478–567, `collapse_detected:false`; VLM sorter accepted 4/rejected 2; student PSNR `11.02 → 12.64 dB` over 2 steps. Checkpoint/comparison/report written to temp dir, not Git.
- **Honesty:** method is explicitly labelled `training_free_signal_and_diversity_recycling`, **not** EMPURPLE diffusion-latent recycling (`sd-cli` exposes no latents). The student remains a toy CNN; PSNR over 2 steps is a smoke metric, not a generative-quality claim.
- **Failure classification:** `SOURCE_REGRESSION` — dHash stored as decimal string then parsed base-2; collapse flag off-by-one; multi-line JSON printed to stdout but parsed as one line from the subprocess. All fixed and re-run green.
- **Next single work item:** `V11-1-3`/`V11-5` — REST/Studio adapter/LoopCD/RSI controls with truthful disabled states, OpenAPI sync and E2E evidence.
- **Blockers:** A1/A2/A3; Tier B engine; larger local teacher (owner opt-in).

## Checkpoint `V11-005` — first distilled student model (experimental, honest teacher scale)

- **Timestamps:** `2026-12-03T10:30:00Z` / `2026-12-03T11:30:00+01:00`.
- **Work item:** `V11-3` — bounded forward-KL student distillation pipeline with provenance and an honest teacher-scale claim.
- **Files changed:** `scripts/hcs_distill_student.py` (new), `scripts/hcs_rsi2.py` (`shared_suffix_positions`, `teacher_relationship`), `tests/inference/test_hcs_rsi2.py` (+1 test).
- **Tests run (exit 0):** `python -B tests/inference/test_hcs_rsi2.py` → **11/11**; `python -B -m py_compile scripts/hcs_distill_student.py`; `git diff --check` clean.
- **Live bounded run:** `python -B scripts/hcs_distill_student.py --data D:/HCSModels/train/shwty_data/train.jsonl --out <temp> --steps 2 --alpha 0.5` → exit 0, 137.97 s, 94 records (93 train / 1 held-out), losses `[2.76786, 3.92152]`, KL `[0.95565, 3.60537]`, held-out loss `2.84002 → 2.63740`. Checkpoint + tokenizer + report written to temp dir (not in Git).
- **Honesty gate:** measured `student_params 494,032,768`, `teacher_params 502,830,976`, ratio `1.0178` → `teacher_is_larger:false`, claim `same_size_or_smaller_specialized_teacher`. **No "distilled from a larger model" claim.** A genuinely larger HF teacher is not installed locally; downloading one requires owner opt-in (AGENTS.md rule 19).
- **Failure classification:** `SOURCE_REGRESSION` (variable `out` shadowed the output directory) and `TEST_ORACLE_DEFECT` (suffix fixture). Both fixed; refactored alignment helper re-verified with a live 2-step RSI distillation run (KL `[15.15, 13.83]`, gate still refuses promotion).
- **Next single work item:** `V11-4-1` — EMPURPLE-style training-free latent recycling + fixed-prompt image metrics.
- **Blockers:** A1/A2/A3; larger local teacher (owner opt-in); Tier B loop-state engine.

## Checkpoint `V11-004` — privileged self-distillation inside the RSI gradient step

- **Work item:** `V11-2-4` — teacher-view divergence now part of the training objective.
- **Files changed:** `scripts/hcs_rsi_loop.py` (frozen teacher copy, `--distill-alpha`, `--no-distill`, shared-suffix alignment, schema v3), `tests/inference/test_hcs_rsi_loop.py` (new, 4 tests).
- **Tests run:** `python -B tests/inference/test_hcs_rsi_loop.py` → 4/4; `python -B tests/inference/test_hcs_rsi2.py` → 11/11.
- **Live smoke:** privileged 4-record fixture, 2 steps → `distill.steps=2`, `teacher_views=2`, `kl_values=[15.15,13.83]`, val loss `4.80 → 2.16`; gate refused promotion on entropy floor. Objective = SFT CE + 0.5·KL(teacher‖student) on the shared assistant suffix; teacher is a frozen copy of the same adapter conditioned on `[privileged] Verified fix`.
- **Scope:** OPSD-style privileged self-distillation, **not** ELPSD/LoopCD extrapolated-loop teacher (needs Tier B). No claim of general quality improvement.

## Checkpoint `V11-003` — RSI 2.0 integrity core + real RSI loop wiring

- **Timestamps:** `2026-12-03T10:05:00Z` / `2026-12-03T11:05:00+01:00`.
- **Branch / HEAD:** `main` @ `4845b93` (no commit; owner approval required).
- **Work item:** `V11-2-1` + `V11-2-2/3` — replace the 2-record toy RSI loop with harvested, redacted, family-disjoint trajectories, teacher-view/divergence helpers, collapse metrics and a fail-closed promotion gate.
- **Files changed:** `scripts/hcs_rsi2.py` (new), `tests/inference/test_hcs_rsi2.py` (new), `scripts/hcs_rsi_loop.py` (modified: `--traces`, `--split-manifest`, `--margin`, schema v2, provenance, gate).
- **Tests actually run (exit 0):** `python -B tests/inference/test_hcs_rsi2.py -v` → **10/10 pass**; `python -B scripts/hcs_rsi2.py --self-test` → `ok:true` (split shared_families all 0, fkl_self 0, gate_ok true, gate_bad false); `python -B -m py_compile` on all four V11 scripts; `git diff --check` clean.
- **Live smoke (bounded, local hardware):** `python -B scripts/hcs_rsi_loop.py --traces <temp 4-record JSONL> --split-manifest ... --val-jsonl ... --steps 2 --report <temp>` → exit 0, `elapsed_sec 15.4`, `jev_filtered_traces 2`, `val_loss 6.55372 → 3.45647`, source SHA `5f8141f3…`, split families overlap all zero. **Gate refused promotion:** `{"promote":false,"heldout_gain":3.097247,"reasons":["entropy 0.0004 below floor 0.35"]}` — the new collapse control works and the old unconditional promotion path is gone.
- **Failure classification:** three initial failures in this slice were `TEST_ORACLE_DEFECT`/`SOURCE_REGRESSION` in my new code — (1) Windows-path regex needed an explicit drive-letter form, (2) Bearer pattern required a longer token, (3) `PeftModel.generate` shape error and `ids` 2-D tensor handling in `collapse_evidence`. All fixed and re-run green; no pre-existing code was broken.
- **Honest scope:** the trainer still performs bounded LoRA SFT steps; teacher-view divergence (OPSD/ELPSD) is implemented as reusable math in `hcs_rsi2.py` but **not yet wired into the gradient step** (next item). The smoke traces are synthetic fixtures, explicitly labelled; no claim of real harvested production traces yet. PEFT emits a benign config warning about newer LoRA keys.
- **Next single work item:** `V11-2-4` — wire `teacher_view`/`loopcd_teacher`/`divergence` into the training objective with a frozen teacher and add collapse/negative regression tests for the loop script.
- **Blockers:** A1/A2/A3; Tier B loop-state engine.

## Checkpoint `V11-002` — unified inference adapter contract

- **Timestamps:** `2026-12-03T09:50:00Z` / `2026-12-03T10:50:00+01:00`.
- **Work item:** `V11-1-2` — one contract for all local inference backends with capability + unsupported reporting, fail-closed resolution.
- **Files changed:** `scripts/hcs_inference_adapters.py` (new), `tests/inference/test_hcs_inference_adapters.py` (new).
- **Tests actually run (exit 0):** `python -B tests/inference/test_hcs_inference_adapters.py -v` → **6/6 pass**; `python -B scripts/hcs_inference_adapters.py --self-test` → `{"count":7,"llama_loopcd_supported":false,"llama_unsupported_has_reason":true,"looped_capability_supported":true,"ok":true}`; `git diff --check` clean.
- **Behavior:** 7 adapters (`llama`, `llama-mtmd`, `sd`, `whisper`, `onnx-upscale`, `tts`, `loopcd-looped`) with `{loop_states, hidden_access, logits_access, streaming, cancel}`, env overrides (`HCS_LLAMA_CLI`, `HCS_SD_CLI`, `HCS_PYTHON`, …), PATH and pinned-path resolution. Unknown adapters raise; missing backends report structured unsupported reasons. All current CLI backends are LoopCD-ineligible; the capability-only looped adapter is eligible but unusable without a real engine.
- **Next single work item:** `V11-1-3` — wire the probe into `hcsinfer`/REST/Studio with disabled-and-explained controls (no dead UI).
- **Blockers:** A1/A2/A3; Tier B engine.

## Checkpoint `V11-001` — LoopCD reference math + fail-closed capability gate

- **Timestamps:** `2026-12-03T09:30:00Z` / `2026-12-03T10:30:00+01:00`.
- **Branch / HEAD:** `main` @ `4845b93` (unchanged; no commit made — commits require explicit owner request).
- **Work item:** `V11-1-1` — exact LoopCD hidden/logit/adaptive math, plausibility mask, capability probe, self-test CLI.
- **Files changed:** `scripts/hcs_loopcd.py` (new), `tests/inference/test_hcs_loopcd.py` (new), `docs/v11/STATUS.md`.
- **Tests actually run (exit 0):** `python -B tests/inference/test_hcs_loopcd.py -v` → **10/10 pass**; `python -B scripts/hcs_loopcd.py --self-test` → `{"ok":true,"identity":true,"extrapolates":true,"probe":{"supported":true,...}}`; `git diff --check` clean.
- **Failure classification:** two initial failures were `TEST_ORACLE_DEFECT` (wrong expected ω=0.05/0.505 instead of 0.03/0.495; wrong epsilon threshold for the masked decode). Assertions corrected; implementation unchanged. No production defect found.
- **Honest scope:** Tier A math only. No quality/speed claim; current external `llama-cli` reports `loop_states:false` and is rejected by the probe. Tier B remains externally blocked pending a pinned loop-state-capable engine.
- **Next single work item:** `V11-1-2` — unified `InferenceAdapter` capability registry for all backends.
- **Blockers:** A1/A2/A3; Tier B engine.

## Checkpoint `V11-000` — plan authored from local truth + SOTA research

- **Timestamps:** `2026-12-03T09:13:30Z` / `2026-12-03T10:13:30+01:00`.
- **Branch / baseline / HEAD:** `main` @ `4845b93195d49edbd3d90ef1144153874c1193bf` (= `origin/main`), identical tree; no branch diff.
- **Work item:** `V11-0-1` — analyse repo state, reconcile plans, research LoopCD / LoopCD-Hidden / self-learning / distillation SOTA, author `docs/v11/V11_MASTERPLAN.md`.
- **Untracked files preserved (not touched):** `AGENTSv5stable.md`, `docs/screenshots/studio-before.bmp`, `docs/screenshots/studio-upscale-2x.bmp`, `docs/v9/RELEASE_CANDIDATE_HANDOFF.md`.
- **Files changed:** `docs/v11/V11_MASTERPLAN.md`, `docs/v11/STATUS.md`.
- **Local findings:** `v10.0.0-rc.2`; 6 presets green (247/250 Windows, 219 Linux CPU); 34/34 OpenAPI paths; MCP stdio SDK 1.27.2; 26 kernels; A1–A3 still open → RC only. Root `AGENTS.md` = stale V9 contract; `AGENTSv5stable.md` = older V5 charter. Current RSI (`scripts/hcs_rsi_loop.py`) = 2 hard-coded repairs + val-loss gate; image student = random-projection toy CNN; inference = external CLI adapters with hard-coded paths and no loop-state access.
- **Research evidence (URLs recorded in masterplan §1):** LoopCD arXiv:2609.24196 & 2610.02185 (LoopCD-Hidden `h'=h_R+ω(h_R−h_1)`, LoopCD-Logits `z'=z_R+ω(z_R−z_1)`, adaptive `ω=ω_max[1−(p1−p2)]`); llama-modchip v3.2.3 opt-in env pattern; OPSD 2601.18734, DCE+SRCL 2609.30652, OG-OPSD 2610.05070, OPSE 2612.00577, LoopOPD 2610.10623, ELPSD 2611.32452, UniSD 2605.06597, collapse review 2608.25936; MobileLLM-R2/R1.5, Open-MOPD; CDMD 2610.09221, DMAD 2610.02188, ROAD 2610.39539, SMD 2610.18472, EMPURPLE 2607.04276.
- **Tests run:** none yet for V11 (plan-only item). Baseline re-run is `V11-0-2`.
- **Known regressions / unverified:** none introduced. LoopCD performance numbers are **paper results on looped models**, not HCSUDA results; non-looped Qwen2.5 must fail closed.
- **Failure IDs:** none.
- **Next single work item:** `V11-1-1` — implement and test the dependency-light LoopCD reference (`scripts/hcs_loopcd.py`, `tests/inference/test_hcs_loopcd.py`).
- **Blockers:** A1/A2/A3; Tier B needs a pinned, locally verified loop-state-capable engine. Independent work (Tier A, RSI 2.0, adapters, docs) remains possible.
