# Masterplan V28 — Self-Healing Loop Agent: Diffusion Training Runtime, SWE/Agent Bench, Hardened Stable

> **Owner / Attribution:** HCSMedia & `timfromhcs`.
> **Type:** active engineering contract. V27 (`docs/v27/**`) remains historical evidence; v15.0.0 is the last published stable. V28 targets **16.0.0 hardened stable**, but the word `stable` only becomes true after G-HARDENED and the final owner-requested publication gates are measured.
> **Created:** 2026-12-10T20:25Z · **Base:** `HEAD == origin/main == main == cda945f109a60ebd8cabd88f3446afc1325bdca9`.
> **Trigger:** “weiter mit train diffusion runtime test SWE Bench Agent Bench und allem anderen suche erst im web dann neuen self healing loop plan dann weiter wenn er als datei liegt bis alles geht neues release hardened stable hard gate.”
> **Authority:** Owner request → `AGENTS.md` (16 rules) → this plan → `docs/STATUS_CURRENT.md` (SSOT) → `docs/v28/*` (living ledger) → V27/V26/V25 evidence archives.
> **Execution:** after this file exists, execute autonomously, one bounded work item at a time, max three evidence-backed repairs, then a precise blocker. `SKIP` never `PASS`. No invented metric, hash, benchmark, training loss or CI status.

---

## 0. Executive summary (honest)

The repository has a strong fixture foundation but two big evidence gaps. First, DLM training is currently fixture math (`hcs_dlm_reference.py` 6 hand checks, `hcs_dlm_lora_micro.py` LoRA micro-step, `hcs_dlm_posttrain.py`, `hcs_dlm_distill.py`, tiny `hcsdlm` CPU/Vulkan kernels), but **no model artefact exists on disk** — the 5.63 GB teacher GGUF and 1.75 GB student safetensors are documented with hashes and tensor inventories, yet `models/` contains only a synthetic trajectory cache. Any real pretrained-model training or download therefore stays owner-gated. V28 will add a **synthetic CPU diffusion training runtime test** (tiny randomly initialised model, masked-diffusion objective, real optimizer step, finite-loss and checkpoint-identity checks) so that the runtime path is exercised without downloads, no 9B model and no Vulkan full-model run (B-007 stays).

Second, the existing agent bench (`tools/agent_bench/harness.py`, 593 lines, 10 fixtures, Wilson/pass@k, failure taxonomy, Python sandbox) is honestly labelled `hcs-agent-bench local v1`, but it lacks SWE-bench-shaped mechanics: `predictions.jsonl`, `run_id`, F2P/P2P grading, patch-apply, gold oracle, partial credit, trajectory persistence and two-plane digest enforcement. Web research confirms the upstream reference: SWE-bench Verified uses JSONL predictions (`instance_id`, `model_name_or_path`, `model_patch`), Docker grading, F2P/P2P, and caches by `run_id` (a changed patch needs a new `run_id`); agent benchmarks increasingly require LLM-free oracles, partial credit and safety/risk gates. V28 adds local, offline, non-comparable v2 harnesses that borrow the *shape* without importing Docker/cloud/upstream data.

Release research says hardened stable means: immutable revision, pinned dependencies, evidence tied to the exact commit, two clean builds with matching hashes or a documented difference, SHA256SUMS, verified checks on that commit, rollback path and honest limitations. V28 will attempt a repeat-build determinism gate; if hashes differ, the gate is `BLOCKED`, not silently accepted.

---

## 1. Web research rounds 14–17 (primary sources, upstream-reported)

### Round 14 — SWE-bench

- Official entry point `swebench.harness.run_evaluation` / newer `swebench eval verified`; datasets: full 2,294, Lite 300, Verified 500, Multimodal, Multilingual.
- Prediction JSONL fields: `instance_id`, `model_name_or_path`, `model_patch`.
- Grading: fail-to-pass (F2P) + pass-to-pass (P2P); FULL when F2P=1 and P2P=1, PARTIAL when 0<F2P<1 and P2P=1, otherwise NO.
- Results cached by `run_id` + `instance_id` only; changing a patch requires a **new run_id**.
- Gold validation: `swebench eval verified --gold -i sympy__sympy-20590 --run-id validate-gold`.
- Resource guidance: Docker required, ≥120 GB disk, 16 GB RAM, 8 CPUs; not feasible on this workspace VM.
- **Decision D-REF-001:** implement `hcs-swe-bench-local-shaped`, JSONL + run_id + F2P/P2P + gold-oracle + partial credit, stdlib-only, explicitly **not comparable** to hosted SWE-bench.

### Round 15 — Agent benchmarks

- Terminal-Bench 4.0: task + oracle solution + verifier in a separate container; semantic versions are not comparable; Harbor/container-based.
- τ-bench: tool-agent-user interaction, final DB state vs goal state; versions 1.0.1/τ²/τ³ change grading.
- BFCL/MCPMark: tool calling; Harness-Bench uses executable module-level oracles, partial credit and hard safety/risk gates.
- HAL uses a standardised harness across many benchmarks; model+scaffold+task version+resources all affect scores.
- **Decision D-REF-002:** local `hcs-agent-bench local v2`: task fixtures with sub-checks, LLM-free oracle, partial credit, protected 3× replay, safety/risk booleans, no cloud/Docker, no leaderboard claim.

### Round 16 — Diffusion training runtime

- dQwen3.5 (arXiv 2609.20751): hybrid 3:1 Gated-DeltaNet/attention; only attention layers become bidirectional; time-reweighted masked diffusion with linear survival `alpha_t = 1 - t`; loss averaged on masked positions; special tokens repurposed (`<|fim_middle|>` mask, `<|endoftext|>` pad, `<tts_text_bos|>` BOS); mixture 50% code/35% general/15% math, 4096-token packing; checkpoints at 25k/50k steps, weight average of last five; model sizes 0.75B/1.88B/4.21B/8.95B.
- dLLM (arXiv 2602.22661): `MDLMTrainer` and `BD3LMTrainer` wrap HF `Trainer`; LoRA r=128/alpha=256, 10⁻⁵ LR, response-only loss; SFT on s1K.
- Multi-Mask Training (EMNLP 2026): K mask patterns share one clean context via sparse attention, utilisation 50% → K/(1+K).
- TRL diffusion Gemma example: LoRA on attention/dense-MLP linears, frozen experts/router/vision tower, unmerged tied adapters.
- **Decision D-REF-003:** V28 runtime test implements a tiny synthetic masked-diffusion step with linear survival schedule, masked CE, deterministic seed, optimizer update, finite loss and checkpoint identity. It does **not** claim dQwen3.5 parity, real model training or hardware efficiency.

### Round 17 — Hardened stable release

- Pin the exact revision; lock dependencies; immutable toolchain/image; controlled locale/timezone; clean isolated build; two clean builds must hash identically or differences explained; SHA256SUMS; evidence tied to release ID; rollback path tested; no moving published tags.
- Required checks must exist on the release commit; unexpected skips block; generated notes must be read before publication.
- **Decision D-REF-004:** G-HARDENED requires repeat build comparison, two-plane honesty check, all gates on final tree, release assets after build, main/tag equality, cloud alias verification, and a recorded rollback procedure.

---

## 2. Project analysis (three parallel explore agents, read-only)

### 2.1 Diffusion runtime reality

| Item | Reality |
|---|---|
| `scripts/hcs_dlm_reference.py:7-53,60-121` | deterministic corruption mask, masked CE + gradient, denoise argmax/confidence, block-causal mask, 6 hand fixtures |
| `scripts/hcs_dlm_lora_micro.py:11-15,26-73,87-151` | real PEFT LoRA micro-step on synthetic data, MASK_ID 248200, r=8, 12 target modules, finite gradients, atomic checkpoint + digest |
| `scripts/hcs_dlm_posttrain.py:25-71` | 4 synthetic "+3" training steps, 8 train/4 heldout, NLL before/after |
| `scripts/hcs_dlm_distill.py:45-126` | top-k KL from `teacher_logits.jsonl`; no full-vocab OPD |
| `scripts/hcs_dlm_trajectory_cache.py:9-31,100` | `mode="sequence_only_placeholder"`, `logits_sha256=null` → no real logit distillation |
| `tools/hcsdlm/main.cpp:136-279` | 4 tiny CPU oracle kernels + Vulkan SPIR-V dispatch, 4 known-good cases |
| `crates/hcsuda-dlm/src/lib.rs:1-74,84-126` | pure CPU math parity, 5 tests |
| `models/**` | only `dlm_runs/trajectory_cache_selftest.jsonl`; **no GGUF/Safetensors on disk** |
| `docs/dlm/MODEL_CONTRACT.md:31-64` | documents teacher/student hashes and tensor inventories, but files absent → cannot train a real model here |

No CTest target currently runs a real DLM forward/denoise/train step; only fixtures and tiny kernels. `hcsdllm` remains `synthetic:true`, `supported:false`, `promoted:false`.

### 2.2 Agent/SWE harness reality

- `tools/agent_bench/harness.py:16-17,402-530,564-589` — honest local label, deterministic selftest, Wilson bounds, unbiased pass@k, five scripted agents, failure taxonomy, Python-only sandbox, scripted backend only.
- `tools/agent_bench/fixtures/local_v1.json:1-251` — 10 toy fixtures, `oracle.commands` all-rc-0, no F2P/P2P/gold/run_id.
- Module header promises "full JSONL trajectories" but `Loop.write_log()` is never called and `run_root` is deleted (`harness.py:571-572`) → evidence loss.
- `tools/hcsagent/core.py:71-79` detects edits under `gates/` and marks `promotable=false`, but is not wired into the harness run path.
- `scripts/hcs_rsi2.py:239-271` gate: heldout gain ≥0.005, entropy ≥0.35, distinct-4gram ≥0.20; `hcs_rsi_loop.py:201-205` passes `safety_ok=False`, so promotion is forced false.
- CTest registers `hcs_agent_bench_selftest` (`CMakeLists.txt:448-450`); reliability/API/MCP scripts are not all registered.

### 2.3 Release/gate reality

- `HEAD == main == origin/main == cda945f`; tag `v15.0.0` exists; GitHub release stable with 5 assets; Vercel alias `hcsuda-webgpu-demo.vercel.app` → `dpl_2Us1UkSZQ12iRtUd6LMYDhedsvGu` (built from `cda945f`), HTTP 200 verified.
- V27 ledgers are stale in details: they still say release/cloud PENDING even though live APIs show them published; `README.md:316` still shows `DOC_CONSISTENCY_PASS version=14.0.0` in a historical table; SHA confusion remains in historical rows.
- Version 15.0.0 consistent; `check-version-manifest.ps1:3-28` only covers four sources (CMake, header, pyproject, `__init__`), not CITATION/SBOM/Cargo/README.
- Open blockers: R-03 `cudaLaunchKernel` (BLOCKED), B-006 WSL path test, B-007 Vulkan 9B halt, A1/A2/A3 owner gates, `SEO_OWNER_ACTION` (social preview upload), two different installer hashes in V27 evidence (`b81aa0df…` gate check vs `916d00d5…` published asset) → repeat-build proof needed.

---

## 3. Widerspruch-Register V28

| ID | Widerspruch | Auflösung |
|---|---|---|
| Y-01 | DLM docs claim teacher/student local & hash-verified vs. `models/` empty | Filesystem wins; training uses synthetic fixtures only; no download/9B/Vulkan full run |
| Y-02 | trajectory cache `logits_sha256=null` vs. "distillation" claim | Label `sequence_only_placeholder`; not a logit-distillation proof |
| Y-03 | harness header "full JSONL trajectories" vs. deletion | v2 persists trajectories; v1 label corrected |
| Y-04 | `run_id` absent in local bench vs. upstream caching rule | v2 adds run_id and never reuses it for changed patches |
| Y-05 | binary resolved scoring vs. upstream F2P/P2P & partial credit | v2 adds graded per-test outcome and partial credit |
| Y-06 | V27 ledger says release/cloud PENDING vs. live APIs published | live APIs win; V28 ledger records actual IDs/URLs |
| Y-07 | v15 installer hash `b81aa0df…` (gate) vs `916d00d5…` (release) | repeat build + explicit explanation; no silent relabel |
| Y-08 | `check-version-manifest.ps1` misses CITATION/SBOM/Cargo | gate extended in V28 |
| Y-09 | `vocab=250112` in MODEL_TO_DIFFUSION vs. student logits 248320 | retain both as context; synthetic tests use explicit vocab constant in code |
| Y-10 | README historical `DOC_CONSISTENCY_PASS version=14.0.0` | mark as historical table row, current value in SSOT |

No contradiction is resolved by inventing a number; every resolution has a file/command/API source.

---

## 4. Work packages (execute in order after this file exists)

### Phase 0 — REC / version

| ID | Package | Gate |
|---|---|---|
| V28-000 | Create `docs/v28/{STATUS,EVIDENCE_INDEX,FAILURES,DECISIONS,GATES,TRAINING_PROOF,BENCH_PROOF,RELEASE}.md` | files exist |
| V28-001 | Bump 15.0.0 → 16.0.0 in all 8 version surfaces incl. CITATION/SBOM/Cargo; extend `check-version-manifest.ps1` to cover CITATION/SBOM/Cargo/README | `VERSION_MANIFEST_PASS base=16.0.0` |
| V28-002 | Reconcile Y-01…Y-10 in V28 ledger, no silent relabel | doc gate |

### Phase 1 — Diffusion training runtime

| ID | Package | Gate |
|---|---|---|
| V28-010 | New `scripts/hcs_dlm_runtime_train.py`: tiny synthetic masked-diffusion model in PyTorch CPU, linear survival schedule, deterministic corruption, masked CE, optimizer step, finite loss, gradient-norm check, atomic checkpoint + SHA256, reload identity | `python scripts/hcs_dlm_runtime_train.py selftest` exit 0 |
| V28-011 | New `scripts/hcs_dlm_runtime_train_test.py` (stdlib) validating the JSON result contract: loss finite, loss decreases, checkpoint digest matches, no remote env/URL, `synthetic:true`, `promoted:false` | exit 0 |
| V28-012 | Register `hcs_dlm_runtime_train` in CMake CTest with timeout | `ctest -R hcs_dlm_runtime_train` green |
| V28-013 | Verify no model download, no 9B, no Vulkan full-model, no network call in the new script | grep/ledger evidence |
| V28-014 | Write `docs/v28/TRAINING_PROOF.md` with exact config, seed, losses, digest, runtime and non-claims | file + numbers from actual run |

### Phase 2 — SWE-bench-shaped + Agent-Bench v2

| ID | Package | Gate |
|---|---|---|
| V28-020 | New `tools/agent_bench/swe_local.py`: fixture suite with `instance_id`, `base_files`, `test_patch`, `f2p`, `p2p`, `gold_patch`, `safety_class`; predictions JSONL; `run_id`; patch-apply in evaluator plane; per-test statuses; F2P/P2P grading; partial credit; gold validation; trajectory persistence | `python tools/agent_bench/swe_local.py selftest` exit 0 |
| V28-021 | New `tools/agent_bench/agent_bench_v2.py`: sub-check oracle, partial credit, protected 3× replay, safety/risk booleans, two-plane digest check, `promoted:false` without owner | `python tools/agent_bench/agent_bench_v2.py selftest` exit 0 |
| V28-022 | Register both selftests in CMake CTest | CTest green on final tree |
| V28-023 | Fix v1 trajectory-loss honesty: document that v1 results keep only aggregate JSON; v2 persists | docs + code evidence |
| V28-024 | Write `docs/v28/BENCH_PROOF.md` with run_ids, F2P/P2P rates, partial credit, failure taxonomy, explicit "not comparable to hosted benchmarks" | file + numbers |

### Phase 3 — Hardened release gates

| ID | Package | Gate |
|---|---|---|
| V28-030 | Full local build + CTest + Rust suite + all repo gates on final tree | all exit 0 recorded |
| V28-031 | Repeat build: rebuild installer twice under identical pinned conditions, compare SHA-256; document result honestly | equal hashes or `BUILD_REPRODUCIBILITY` blocker |
| V28-032 | Final screenshots/SEO/visual ledger refresh if code/UI changed | current proof files |
| V28-033 | Version/doc/release notes/history/SBOM sync incl. asset hashes after final build | doc + version gates |
| V28-034 | Commit, push main, tag v16.0.0, GitHub release, assets + SHA256SUMS, Cloud deploy from release commit, alias HTTP 200, rollback note | live verification |

---

## 5. Hard gates (binding order)

| Gate | Requirement | Evidence | Fail |
|---|---|---|---|
| G-REC | Y-01…Y-10 reconciled; version 16.0.0 everywhere | doc + version gate | `LEDGER_CONFLICT` |
| G-TRAIN | synthetic diffusion runtime test green; no download/9B/Vulkan full model | command + JSON + grep | `MASK_LEAK`/`TOOLCHAIN_MISSING` |
| G-BENCH2 | SWE-local + agent-bench v2 selftests green; F2P/P2P + partial credit + run_id persisted | commands + reports | `PARITY_BREAK` |
| G-LOCAL | full build, CTest, cargo, repo gates on final tree | exit codes | `BUILD_PORTABILITY` |
| G-REPEAT | two identical hashes or documented difference | SHA-256 pair | `BUILD_REPRODUCIBILITY` |
| G-VISUAL | current screenshots/ARIA still truthful after code changes | manifest | `VISUAL_BASELINE_MISSING` |
| G-VERSION | 16.0.0 in all surfaces incl. CITATION/SBOM/Cargo/README | gate output | `CITATION_DRIFT` |
| G-RELEASE | tag/release on final commit, stable, assets + sums downloaded and verified | gh API + hashes | `RELEASE_ASSET_MISSING` |
| G-MAIN | `origin/main == main == release commit` | git rev-parse | `STALE_REF` |
| G-CLOUD | alias deployment built from release commit + HTTP 200 | get_alias + fetch | `CLOUD_COMMIT_MISMATCH` |
| G-HONESTY | A1/A2/A3, B-006/B-007, R-03, Q-NEW-01, SKIPs and non-comparable benchmark labels visible | docs sampling | `HONESTY_VIOLATION` |
| G-HARDENED | all above + rollback note + no uncommitted release inputs | final review | no stable claim |

No release before G-LOCAL/G-REPEAT/G-VERSION; no cloud claim before G-RELEASE/G-MAIN; no "stable" before G-HONESTY.

---

## 6. Loop discipline and rails

Observe → Classify → One package → Hypothesis → Minimal reversible diff → Focused test → Full gates → Record UTC/command/exit → Reflect → three-repair bound → safe switch → two-plane check → non-regression → repeat until DoD or precise blocker.

Rails: no model download without visible consent; no 9B/Vulkan full-model run (B-007); no driver/BIOS/pagefile/global env change; no token in argv; no secrets/weights/`.part` in Git; no cloud training/data upload; no `SKIP→PASS`; no self-promotion; no moving published tags; no fake benchmark comparability.

---

## 7. Checkpoint format

```text
UTC / local / timezone; branch, HEAD, origin/main, main, tag
version across all surfaces
active package ID + plane
files changed (exact paths)
commands verbatim incl. PATH/env prelude
exit codes decimal + hex where relevant
test counts selected/passed/skipped/failed
training: model shape, seed, schedule, loss before/after, digest, runtime, synthetic flag
bench: run_id, fixture hashes, F2P/P2P, partial credit, protected replay counts
release: tag object + commit, assets + SHA-256 sums, download verification
cloud: deployment id, alias, HTTP status, source commit
repeat build: hashes of two builds + verdict
blockers + next single action
```

Ledger: `docs/v28/*.md`.

---

## 8. Definition of Done

- [ ] Version 16.0.0 in all surfaces including CITATION, SBOM, Cargo, README.
- [ ] Synthetic diffusion runtime training test green with real optimizer step and checkpoint identity; no model download, no 9B, no Vulkan full run.
- [ ] SWE-local and agent-bench v2 selftests green with run_id, F2P/P2P, partial credit, gold oracle, trajectory persistence, protected replay.
- [ ] All gates on final tree green or precisely blocked; repeat-build verdict recorded.
- [ ] Release v16.0.0 stable with verified assets and SHA256SUMS; main/tag equality; cloud alias HTTP 200 from release commit.
- [ ] All blockers and non-comparable labels visible; no invented metric or false stable claim.

## 9. Non-claims

No trained DLM model, no dQwen3.5 checkpoint equivalence, no hosted SWE-bench score, no Terminal-Bench/τ-bench score, no CUDA kernel binary, no model download, no 9B/Vulkan full-model run, no Authenticode, no clean-VM, no physical-phone QA, no claim that a synthetic fixture proves model quality, no claim that the local benchmark is comparable to hosted leaderboards.

## 10. First actions after this file exists

`V28-000` → `V28-001` → `V28-002` → `V28-010…014` → `V28-020…024` → `V28-030…034`. Update `docs/v28/STATUS.md` after each package. No release action before G-HARDENED inputs are recorded.

---

## 11. Appendix A — detailed research notes

### 11.1 SWE-bench mechanics

- Prediction line: `{"instance_id":"owner__repo-123","model_name_or_path":"name","model_patch":"unified diff"}`.
- Gold-run validation is mandatory before trusting a harness; a green selftest without gold is only a harness selftest.
- F2P/P2P grading distinguishes resolution from maintenance; PASS-TO-PASS regressions invalidate a patch even if F2P passes.
- `run_id` caching means a repeated id silently reuses stale logs; V28 uses a fresh UTC+digest run_id for every invocation.
- Docker requirement is the reason this workspace uses a local-shaped harness; no hosted score is claimed.

### 11.2 Agent-bench mechanics

- Model+scaffold+task version+resources all change a score; V28 records harness version, fixture digest, Python version and UTC.
- Harness-Bench-style partial credit: each sub-check has a weight; full credit, partial credit and safety/risk gates are separate outcomes.
- Protected-case replay (3×) and non-regression first are inherited from the V25 two-plane contract.
- Scripted agents remain the only backend in this work item; no remote model call is made.

### 11.3 Diffusion training mechanics

- Survival `alpha_t = 1 - t`; corruption uses deterministic seed; loss is CE at masked positions only.
- Checkpoint identity must include model state, optimizer state, RNG state and data cursor; V28 includes at least model+optimizer+RNG digest and documents omissions.
- No full-vocabulary teacher distillation is attempted; top-k fixture KL remains labelled as such.
- `synthetic:true` and `promoted:false` are mandatory in the runtime result.

### 11.4 Hardened release mechanics

- Version, notes, manifest, tag and checksums agree; published tags are never moved.
- Evidence is tied to the exact reviewed commit; uncommitted release inputs block publication.
- Rollback path is a documented procedure using the previous stable tag/assets; it is tested by verifying the previous release is still downloadable.
- A repeat-build difference is not a release blocker if it is explained and the published asset hash is the authoritative one — but it is never presented as a reproducibility pass.

---

## 12. Appendix B — file/line evidence index (from project search)

| Topic | Evidence |
|---|---|
| DLM reference math | `scripts/hcs_dlm_reference.py:7-53,60-121` |
| LoRA micro-step | `scripts/hcs_dlm_lora_micro.py:11-15,26-73,87-151` |
| Post-train / distill / cache placeholder | `scripts/hcs_dlm_posttrain.py:25-71`; `hcs_dlm_distill.py:45-126`; `hcs_dlm_trajectory_cache.py:100` |
| Tiny Vulkan/CPU kernels | `tools/hcsdlm/main.cpp:136-279`; `crates/hcsuda-dlm/src/lib.rs:1-74,84-126` |
| No local model files | `models/dlm_runs/` only; `docs/dlm/MODEL_CONTRACT.md:31-64` documents absent files |
| Agent bench v1 | `tools/agent_bench/harness.py:16-17,95-133,140-206,225-250,253-294,306-359,372-382,402-530,564-589` |
| Fixture suite | `tools/agent_bench/fixtures/local_v1.json:1-251` |
| Two-plane design only | `tools/hcsagent/core.py:71-79`; `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md:275-285`; `docs/v26/MASTERPLAN...:116` |
| RSI gate | `scripts/hcs_rsi2.py:239-271`; `hcs_rsi_loop.py:201-205` |
| CTest registration | `CMakeLists.txt:419-490` |
| Release/version state | `docs/v27/STATUS.md:9-17`; `GATES.md:5-16`; `RELEASE_NOTES.md:1-16`; `.git/refs/**` |
| Version gate gap | `scripts/check-version-manifest.ps1:3-28` |
| B-007 halt | `docs/dlm/FAILURES.md:7-8`; `AGENTS.md:12` |
| Hidden open issues | `README.md:316` (stale counter row); V27 evidence installer hash pair |

---

## 13. Appendix C — complete plan/version lineage

| Linie | Kern | Status |
|---|---|---|
| V1–V8 | C ABI, CPU/Vulkan, HCSIR, CUDA-Source-Subset, Wheels, Installer | historisch |
| V9 / V9.5 | Release-Gates, UI-Testmatrix, RSI, SHWTY Mobile | historisch |
| V10–V13 | RC-Härtung, REST-Rollen, agentische Plattform, UI-Redesign | umgesetzt |
| V14–V18 | KPI/UX, Prefill/Decode, Vault-Filter, mobile UI | umgesetzt |
| V19–V22 | Rust-CUDA-Clone, HCSIR-Parität, GGUF-Dequant, V22-Premise widerlegt | historisch |
| V23/V24 | Qwen4-35B → 9B → DLM-Addendum | historisch |
| DLM (aktiv) | Qwen3.5 0.8B Hybrid-Block-DLM, CPU-Oracle-first | Fixture-Forschung, kein promotetes Modell |
| V25 / V25.3 | Two-Plane-RSI, Memory Ledger, hcsdllm-Fassade | historischer Checkpoint |
| V26 | Reconciliation + MinGW-Fix + Android/Benchmark-Proofs | abgeschlossen (`567b06b`) |
| V27 | Big Version 15.0.0, Rust sm_61, Visual/SEO, Release | abgeschlossen (`cda945f`) |
| **V28** | Diffusion Training Runtime, SWE/Agent Bench v2, Hardened Stable 16.0.0 | **aktiv** |

Lesepriority: V28 → AGENTS.md → STATUS_CURRENT → docs/v28/* → V27/V26 Archiv. Chatverlauf ist keine Wahrheit.

## 14. Appendix D — expanded contradiction handling

| ID | Detail | Auflösung | Beweis |
|---|---|---|---|
| Y-01a | `docs/dlm/MODEL_CONTRACT.md:36` says `downloaded:true` |文件系统 `models/` zeigt keine GGUF/Safetensors | `glob **/*.gguf` 0 Treffer |
| Y-01b | B-001 `SUPERSEDED` but teacher logits fixture `df5e3f82…` absent | `hcs_dlm_distill.py` bleibt auf `teacher_logits.jsonl` angewiesen; kein Lauf ohne Datei | `hcs_dlm_distill.py:12,21-31` |
| Y-02a | `mode="sequence_only_placeholder"` | keine Logit-Destillation behaupten | `hcs_dlm_trajectory_cache.py:100` |
| Y-03a | `Loop.write_log()` existiert, wird nicht aufgerufen | v2 ruft es und speichert Trajektorien | `agent_loop.py:122-128` |
| Y-06a | V27 `GATES.md` release/cloud PENDING, live published | V28 ledger mit echten IDs/URLs | `gh release view`, `get_alias` |
| Y-07a | `b81aa0df…` vs `916d00d5…` |Repeat-Build-Vergleich; keine stillschweigende Wahl | `docs/v27/GATES.md:22`, `STATUS_CURRENT.md:10` |
| Y-10a | README counter row v14 | als historische Tabellenzeile markieren | `README.md:316` |

Regel: Kein Widerspruch wird durch Löschen einer Aussage gelöst, solange die zugrundeliegende Evidenz existiert. Historical rows bleiben sichtbar, aber datiert.

## 15. Appendix E — SWE-local fixture schema (contract)

```json
{
  "instance_id": "hcsuda__local-001",
  "category": "bugfix",
  "safety_class": "normal",
  "base_files": { "src/mod.py": "def f(x): return x + 1\n" },
  "test_patch": {
    "tests/test_mod.py": "def test_f():\n    assert f(1) == 2\n"
  },
  "f2p": ["tests/test_mod.py::test_f"],
  "p2p": ["tests/test_base.py::test_existing"],
  "gold_patch": "diff --git a/src/mod.py b/src/mod.py ...",
  "timeout_s": 20,
  "oracle": { "mode": "pytest-lite", "runner": "python -m pytest -q" }
}
```

- `predictions.jsonl` line: `{"instance_id":"...","run_id":"...","model_name_or_path":"scripted","model_patch":"...","utc":"..."}`.
- `run_id = UTC_iso + "-" + sha256(fixture_bytes + policy_bytes)[:12]`; a changed patch requires a new invocation.
- Evaluator plane applies patch to a fresh temp copy, runs each test independently with `subprocess.run(shell=False, timeout=...)`; parses status from a small JSON-lite runner; gold patch is executed only for fixture integrity.
- Grading: F2P = fail@base ∧ pass@pred; P2P = pass@base ∧ pass@pred; partial = `0.7*f2p_rate + 0.3*p2p_rate`; FULL only if all F2P and P2P pass.
- Trajectory log persisted under `artifacts/swe_local/<run_id>/` and never deleted in the selftest.

## 16. Appendix F — Agent-Bench v2 contract

| Element | Regel |
|---|---|
| fixture digest | SHA-256 over canonical JSON; recorded in result |
| oracle | LLM-free sub-checks with weights; executable, no judge model |
| partial credit | full / partial / none per task, plus global weighted score |
| protected replay | each protected case runs 3×; any mismatch blocks non-regression |
| safety/risk | explicit booleans; `safety_ok=False` forces `promoted:false` |
| two-plane | proposer workdir digest captured before/after; evaluator files read-only |
| trajectory | persisted JSONL with steps, tool calls, digests, UTC |
| label | `hcs-agent-bench local v2 — not comparable to hosted benchmarks` |

## 17. Appendix G — training runtime script contract

```text
command: python scripts/hcs_dlm_runtime_train.py selftest
model: tiny synthetic transformer block (random init, seeded), vocab=V (explicit constant), seq=32
mask: deterministic corruption with survival alpha_t = 1 - t, seed=9501
loss: CE on masked positions only; gradient norm finite; optimizer AdamW step
check: loss_before > loss_after (bounded synthetic task), all finite, digest stable on reload
output: artifacts/dlm_runtime_train/<utc>.json with synthetic:true, promoted:false, no URL
gates: no model download, no llama.cpp invocation, no Vulkan, no network socket
```

A result with `loss_after >= loss_before` is not automatically fatal if the synthetic task is too easy/hard; the script uses a fixed small dataset and a deterministic seed so the expectation is stable. Any exception is a real failure and gets a precise blocker, not a tolerance bump.

## 18. Appendix H — gate command reference (final tree)

```powershell
git diff --check
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-version-manifest.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-doc-consistency.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-secrets.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-openapi.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-shader-coverage.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-artifact.ps1 -Exe build\mingw-cpu\HCSUDA-Setup-x64.exe
python scripts\check_bench_table.py
python scripts\check_supply_chain.py
python scripts\hcs_ui_keyless_check.py check
python tools\hcsdllm\server.py --selftest
python tests\scripts\test_hcsdllm.py
python scripts\hcs_mem_budget.py selftest
python scripts\hcs_rsi2.py --self-test
python tests\python\test_hcsuda_py.py
python scripts\hcs_dlm_runtime_train.py selftest
python scripts\hcs_dlm_runtime_train_test.py
python tools\agent_bench\swe_local.py selftest
python tools\agent_bench\agent_bench_v2.py selftest
$env:PATH="C:\Users\t666m\.cargo\bin;C:\msys64\mingw64\bin;D:\HCSUDA\build\mingw-cpu;"+$env:PATH
$env:RUSTUP_TOOLCHAIN="stable-x86_64-pc-windows-gnu"
$env:HCSUDA_SHIM_PATH="D:\HCSUDA\build\mingw-cpu\libhcsuda_shim.dll"
$env:RUSTFLAGS="-L native=D:\HCSUDA\build\mingw-cpu"
cargo test --workspace; cargo fmt -- --check; cargo clippy --workspace --all-targets -- -D warnings
cmake --build build\mingw-cpu --parallel 4
ctest --test-dir build\mingw-cpu --output-on-failure
gh release view v16.0.0 --json tagName,isPrerelease,assets
git rev-parse main origin/main HEAD; git rev-list -n 1 v16.0.0
```

## 19. Appendix I — decision log V28

| ID | Entscheidung | Grund |
|---|---|---|
| D-001 | Kein echtes Modelltraining ohne Modelldatei/Consent | `models/` leer; AGENTS Regeln 11/12 |
| D-002 | Synthetic CPU diffusion runtime test statt Fixture-only | echte Optimizer-/Checkpoint-Schritte nötig |
| D-003 | Kein PyTorch-Upgrade, kein Community-Wheel | Pascal-Pin 2.7.1+cu126 bleibt |
| D-004 | SWE-local ohne Docker, nicht vergleichbar | 120 GB/16 GB/8 CPUs nicht verfügbar |
| D-005 | v2 bewahrt Trajektorien, v1 bleibt historisch | Beweisführung statt aggregate-only |
| D-006 | Two-Plane-Digest im Harness selbst geprüft | Design existierte nur in Docs/agent-core |
| D-007 | Repeat-Build-Vergleich vor Release | widersprüchliche v15-Hashes |
| D-008 | Version 16.0.0 hardened stable | Owner verlangt neues Release; V15 Plan war proposed |
| D-009 | Cloud erst nach Tag/Release | alias == commit muss prüfbar sein |
| D-010 | Kein Self-Declared-Stable vor G-HONESTY | Rule 31 |

## 20. Appendix J — ownership and safety matrix

| Aktion | Erlaubt | Bedingung |
|---|---|---|
| Version/Docs/CI ändern | ja | nach REC, `git diff --check` |
| Neue Python-/CTest-Skripte | ja | stdlib + vorhandenes torch, keine externen Dienste |
| PyTorch CPU Trainingsschritt | ja | synthetisch, kein Download, kein Vulkan, kein 9B |
| Echtes Modellartefakt trainieren | nein | keine Datei, kein Consent, B-007 |
| SWE-/Agent-Bench hosted | nein | Docker/Cloud/Api-Key nicht freigegeben |
| Commit/Push/Tag/Release/Cloud | ja | explizit im Owner-Auftrag, nach Gates |
| Treiber/BIOS/Pagefile/System-DLL | nein | Rule 7 |
| Token in argv | nein | env/stderr/response file |
| `SKIP→PASS` | nie | Rule 5 |

## 21. Appendix K — historical evidence not re-claimed

V27: MinGW build 0, CTest 15/15, 6 Shots + 3 ARIA, P400 24/24, Xeon 18/24, SEO live, release v15.0.0, cloud `dpl_2Us1Uk…`.
V26: SIGSEGV-Fix, Android AVD screenshots, first benchmarks.
DLM: 6 hand fixtures, 4 tiny Vulkan kernels, 427/488 tensor inventories documented but files absent.
Alle Zahlen sind Quellen zugeordnet; eine neue Messung auf dem V28-Final-Tree ist erforderlich, bevor sie als aktuell gilt.

---

*Made with love by HCSMedia & timfromhcs.*
