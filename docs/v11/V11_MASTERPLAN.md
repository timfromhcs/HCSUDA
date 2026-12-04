# HCSUDA V11 Masterplan — LoopCD-Native Inference, Recursive Self-Improvement & First Distilled Own Models

> **Status:** `Active` (2026-12-03). **Baseline:** `main` @ `4845b93195d49edbd3d90ef1144153874c1193bf` (`v10.0.0-rc.2`).
> **Target:** `v11.0.0-rc.1` (feature-complete, all implementable gates green), promotable to `v11.0.0` Stable only after owner sign-off or resolution of A1–A3.
> **Governing contract:** `AGENTS.md` (evidence before claims, fail closed, local-first, one active work item, no parallel agents, no fake hardware/evidence).
> **Hardware reality:** Windows 11 x64, Ryzen 7 7735HS + Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315), ~20–32 GB RAM, Linux/WSL CPU, Android SDK 35 APK build host. Host memory is constrained (`V9.5-F-003`): heavy training steps must be sequential.

---

## 0. Local truth at plan time (what works, what does not)

| Area | State | Evidence / caveat |
|---|---|---|
| Branch / diff | On `main`, identical to `origin/main` (`4845b93`). No branch diff. | Untracked files preserved: `AGENTSv5stable.md` (V5 charter), `docs/screenshots/studio-before.bmp`, `studio-upscale-2x.bmp`, `docs/v9/RELEASE_CANDIDATE_HANDOFF.md`. Remote `kilo/cosmic-forge-vzp` @ `c5e45b9` is an old V1-era branch, unrelated. |
| Builds/tests | **Works.** 6 presets green: `windows-tests` 7/7 (247 passed, 3 skipped, 0 failed / 250), `windows-validation` 7/7 with zero new Vulkan validation errors, `windows-release` 7/7, `windows-analyze` 7/7 zero warnings, `windows-cpu-only` 7/7, `linux-cpu` 2/2 (219). | `docs/v9/RELEASE_GATES.md`, `docs/v9/STATUS.md` checkpoint `V10-002`. |
| Runtime/API | **Works.** Stable C ABI 39 symbols, 26 kernels, 34 OpenAPI paths live-covered (34/34), MCP stdio with official SDK 1.27.2, UDP discovery, dual installers, wheel, APK, SBOM, doc gates. | MCP HTTP via custom `2026-07-28` header protocol remains `SKIP` for official SDK — not a pass. |
| Stable tag | **Blocked.** Only RC exists. A1 Authenticode certificate, A2 clean disposable Windows 11 VM, A3 physical Intel/NVIDIA hardware remain open. | No stable claim without owner evidence. `v10.0.0-rc.2` ships with these disclosed. |
| Docs | **Partially stale.** Root `AGENTS.md` is the ~81 KB V9 contract; `AGENTSv5stable.md` is an even older V5 charter; many `PLAN_*.md` files are historical. | V11 must add its own living docs under `docs/v11/` rather than rewriting history. |
| AI / RSI today | **Demo/toy, honestly labelled.** `scripts/hcs_rsi_loop.py` = 2 hard-coded repair records + val-loss gate, no on-policy rollouts, no teacher/student divergence, no LoopCD, no trajectory harvest. | `scripts/hcs_lora_merge.py` (Linear/SLERP/TIES), `train_shwty_lora.py` (small byte-level LoRA), merged GGUF held-out metrics weak (`identity 1.00`, `toolF1 0`, `JEV 0/2`). |
| Image gen today | ** Toy student.** `hcs_sdturbo_distill.py` = random SHA-256 prompt projection → tiny CNN, MSE+L1+Sobel against SD-Turbo teacher PNGs; `hcs_vlm_sorter.py` signal + optional SmolVLM2 filter. | Real SD-Turbo 512² renders and ONNX Real-ESRGAN 4x work; the *student* is a demo, not a generative model. |
| Inference today | **External process adapters, not universal.** Hard-coded `D:/HCSScratch/...` paths for `llama-cli`, `sd-cli`, `whisper-cli`; `.venv` Python for ONNX/TTS/upscale. No capability registry, no hidden/logit state access, no loop-state decoding. | `src/inference/runtime/inference_runtime.cpp`; env overrides exist (`HCS_LLAMA_CLI`, `HCS_SD_CLI`, `HCS_PYTHON`). |

**Conclusion:** the compute/runtime/API foundation is solid; the *learning* foundation (RSI, self-distillation, own models, universal inference adapter) is where V11 must work. Nothing in V11 may re-label the RC as Stable.

---

## 1. SOTA research basis (consulted 2026-12-03; re-check before each implementation)

### 1.1 LoopCD — the central new concept

| Source | Finding relevant to HCSUDA | Caveat to record |
|---|---|---|
| **arXiv:2609.24196** (2026-09-21), *LoopCD: Loop-wise Contrastive Decoding for Improving Reasoning in Looped Language Models* | A LoopLM is its own amateur model: contrast early-loop logits against the final loop. `s(v) = log p^(final)(v) − λ log p^(early)(v)` with an adaptive plausibility constraint. Failures concentrate on ~10–15 % "hard" tokens where confidence peaks early then drops. No extra model, negligible overhead. | Heuristic amateur-loop choice; authors suggest a learned verifier / adaptive loop index as future work. |
| **arXiv:2610.02185** (2026-10-01), *Decoding Looped Transformers Better for (Almost) Free* | Two exact variants. **LoopCD-Hidden:** `h' = h_R + ω(h_R − h_1)` before coda/LM head — **zero extra output pass**. **LoopCD-Logits:** `z' = z_R + ω(z_R − z_1)` — one extra head pass. **Adaptive ω:** `ω = ω_max[1 − (p_(1) − p_(2))]` using the top-2 probability margin. Ouro-2.6B AIME24 pass@1 61.88→73.33; Huginn HumanEval 22.56→31.71. Half the loops + LoopCD matches/beats full depth; 22.5–48.2 % fewer forward FLOPs. | Gains measured at tuned optima on **looped** Transformers; independent reviews (`pith.science`, `emergentmind`) ask for frozen-parameter held-out re-runs. The coda is nonlinear, so hidden and logit forms are not algebraically identical. Do **not** project these numbers onto Qwen2.5 / non-looped models. |
| **llama-modchip v3.2.3** (github.com/synchopate/llama-modchip, Apache-2.0) | Concrete integration pattern: opt-in `MODCHIP_LOOPCD_MODE=off|adaptive|logits|hidden`, defaults `ω=0.50` (logits/adaptive), `ω=0.40` (hidden), `ref=0/1`; **bit-identical when unset**, zero overhead. Rebased on llama.cpp `b12604`. | Third-party binary; license/version must be pinned and verified before any use. Not currently in HCSUDA. Use as an *interface reference*, not as bundled evidence. |

**Critical capability gate:** LoopCD requires intermediate **loop hidden states or logits**. HCSUDA's current `llama-cli` external process exposes neither. V11 therefore splits into Tier A (model-agnostic contract + reference math + capability probe, always implementable) and Tier B (loop-state-capable engine, conditional and only after real local evidence).

### 1.2 Self-learning / RSI chain (for RSI 2.0)

| Source | Idea to adopt | Guardrail |
|---|---|---|
| OPSD — arXiv:2601.18734 | One model = teacher (privileged verified trace in context) + student (question only); per-token divergence on student rollouts. | Needs privileged data; do not call it "zero-data". |
| DCE + SRCL — arXiv:2609.30652 | Co-evolve the privileged teacher with the student; add shorter verified rewrites to avoid verbosity. Qwen3-8B 30.35→65.97 Avg@12. | Collapse/verbosity risk; needs length control. |
| OG-OPSD — arXiv:2610.05070 | Gate FKL vs RKL and distillation position by outcome correctness + cumulative teacher entropy. | Requires a verifier signal. |
| OPSE — arXiv:2612.00577 | Zero-data: model synthesises problem/hint pairs; hint visible only to teacher. Qwen3-4B 55.7→62.6 after 3 rounds. | Synthesiser reward can be gamed; keep held-out set fixed. |
| LoopOPD / D-LoopOPD — arXiv:2610.10623 | Frozen terminal loop teaches intermediate loop on student rollouts; dynamic refresh = recurrent self-improvement. | Only teaches *intermediate* loops; deployed last loop needs ELPSD. |
| ELPSD — arXiv:2611.32452 | Teacher = extrapolated loop policy `ℓ_T + w(ℓ_T − ℓ_r)` from a **frozen** copy; reverse KL on own rollouts; no reward, no external teacher. Ouro-1.4B avg@8 61.15→63.69, beats GRPO (62.32). | Teacher must stay frozen (unbounded extrapolation otherwise); reverse KL is mode-seeking. |
| UniSD / UniSD* — arXiv:2605.06597 | Reliability-aware on-policy SD with agreement, EMA teacher, token-level contrast, divergence clipping; +5.4 over raw, +2.8 over GKD. | Controls interact; use ablation table, not folklore. |
| Critical review — arXiv:2608.25936 | Collapse is the dominant failure mode; three levers: **where** (token weighting), **what** (privileged info), **when** (teacher dynamics/decay). | Mandatory collapse metrics in every promotion gate. |

### 1.3 First own models distilled from larger teachers

- **MobileLLM-R2** (arXiv:2611.39870): 2.5B from scratch, 1.2T tokens, Muon + forward-KL online KD from 30B teacher, final OPD +6–9 pts; 3.0 GiB @32K Q4_K_M.
- **MobileLLM-R1.5** (140M/360M/950M): OPD final stage +10–35 pts; 950M beats DeepSeek-R1-Distill-Qwen-1.5B on math/code. "Semi-on-policy" regeneration keeps cost tractable.
- **Open-MOPD** (arXiv:2608.19098): multi-teacher OPD with token-share balancing, gap-aware allocation, reward refresh — recovery 35.6 %→83.4 %.
- **TRL DistillationTrainer** (HF docs): chunked Jensen–Shannon loss over full teacher distribution, memory-efficient.

### 1.4 Image / multimodal distillation

- **CDMD** (arXiv:2610.09221): simulation-free, data-free, one objective, frozen teacher + trainable student; ImageNet-256 1-NFE FID 2.04.
- **DMAD** (arXiv:2610.02188): distribution matching as adversarial classification, 1-step FID 1.04 (ImageNet-64).
- **ROAD** (arXiv:2610.39539): single adversarial objective + representation critic; SDXL 1-step FID 11.03.
- **SMD** (arXiv:2610.18472): simplified on-policy distillation for few-step diffusion; FLUX/Qwen-Image 4-NFE GenEval 0.715/0.873.
- **EMPURPLE** (arXiv:2607.04276): training-free, model-agnostic recycling of intermediate latents; +7–20 % FID across DMD2/Hyper-SD/Lightning — **cheapest first win for HCSUDA**.

---

## 2. V11 design decisions (ADR index)

| ADR | Decision | Status |
|---|---|---|
| **ADR-V11-001** | LoopCD integration is two-tier: Tier A = model-agnostic `InferenceAdapter` capability contract + exact reference math + fail-closed probe (always shipped); Tier B = loop-state-capable engine via opt-in env/patched runner (only after verified local binary + evidence). Never claim LoopCD on non-looped models. | Proposed (this plan) |
| **ADR-V11-002** | RSI 2.0 replaces the 2-record toy loop with harvested, fingerprinted, prompt-family-disjoint trajectories; teacher views = privileged trace / early loop / terminal loop; promotion requires held-out gain **and** collapse metrics (entropy floor, distinct 4-gram ratio) **and** JEV safety filter. | Proposed |
| **ADR-V11-003** | "First own models" = small student LMs (≤360M params on this host) trained with forward-KL from a locally available larger teacher, honestly labelled `experimental/demo`; no general-LLM claim, no bundled weights in Git. | Proposed |
| **ADR-V11-004** | Image path: first adopt training-free EMPURPLE-style latent recycling + VLM sorter; then a CDMD-style single-objective student if budget permits. The existing random-projection CNN stays labelled a demo. | Proposed |

---

## 3. Work breakdown — one active item at a time

### Wave V11-0 — Baseline, docs, ADRs (P0)
- **V11-0-1** Create `docs/v11/` living docs; preserve untracked files; record this analysis; add version `11.0.0-rc.1` plan (no version bump in code until V11-5).
- **V11-0-2** Re-run the 6 presets on `4845b93` before source changes; save logs under `artifacts/v11/<sha>/tests/` (git-ignored, indexed in `EVIDENCE_INDEX.md`).
- **V11-0-3** Ratify ADR-V11-001..004 with evidence links and alternatives.
- **V11-0-4 (PC Complete Per-User Installation):** Install the signed/verified user-mode `HCSUDA-v11.0.0-Setup-x64-Vulkan.exe` cleanly into `%LOCALAPPDATA%\HCSUDA` (verifying `hcsdoctor --json`, `hcsinfer probe --json`, and leaving System32 `vulkan-1.dll` untouched).
- **Exit:** baseline green on exact SHA; no claim drift; ADRs recorded.

### Wave V11-1 — LoopCD adapter & universal inference contract (P0/P1)
- **V11-1-1** `scripts/hcs_loopcd.py`: exact, dependency-light reference implementation of Eq. (2), (3), (4): hidden/logit contrast, adaptive ω, top-k/ε plausibility mask, strict input validation (finite, ω≥0, ref<final, vocab>0), structured evidence JSON. **Test first** in `tests/inference/test_hcs_loopcd.py`.
- **V11-1-2** `scripts/hcs_inference_adapters.py`: one `InferenceAdapter` contract for **all** backends (`llama-cli`, `llama-mtmd-cli`, `sd-cli`, `whisper-cli`, ONNX upscale, Python TTS/embedding, `loopcd-looped`).
- **V11-1-3** Wire `/api/v1/inference/adapters`, `/api/v1/inference/loopcd`, `/api/v1/rsi/status` into REST, OpenAPI (`37` paths), and Studio UI (LoopCD controls disabled with clear reason when no Tier B engine is active).
- **V11-1-4 (Real Tier-B Looped-Depth Runner):** Implement `scripts/hcs_loop_llm.py` wrapping a `<= 4B` local HF transformer (default `Qwen2.5-0.5B-Instruct`, configurable up to `4B`) with `R=3` recurrent middle-block loops exposing genuine intermediate hidden states `h_1..h_R` and executing **real `LoopCD-Hidden` (`h' = h_R + ω(h_R - h_1)`)** with A/B evaluation vs unguided `h_R` on held-out prompts.
- **Exit:** adapter registry covered by tests; LoopCD Tier A + Tier B unit/eval tests green; API/UI state truthful.

### Wave V11-2 — RSI 2.0 (self-learning) (P1)
- **V11-2-1** Trajectory harvester: read real `/api/v1/agent/stream` traces with redaction, content hash, prompt-family key, train/val/test split; replace `DEFAULT_REPAIRS`.
- **V11-2-2** Teacher views + loss: privileged-trace teacher (OPSD), early/terminal loop views when Tier B exists (LoopOPD/ELPSD), UniSD controls (agreement, EMA, contrast, clip), outcome-guided FKL/RKL. Bounded steps, frozen teacher, one refresh gate.
- **V11-2-3** Promotion gate: held-out task score > baseline by a recorded margin + loss improvement + entropy floor + distinct-4gram ratio + JEV safety; write full provenance JSON. Remove unconditional promotion paths.
- **V11-2-4** Tests: synthetic trajectories, leak detection, collapse detection (deliberately collapsed fixture rejected), promotion negative cases; REST `/api/v1/rsi/cycle` contract stays backward compatible.
- **Exit:** RSI loop consumes real traces; promotion only on measured gain; all negative tests pass.

### Wave V11-3 — Environment-Adapted Looped Student LLM (`<= 4B`) (P1)
- **V11-3-1** Harvest & audit real local environment traces (`scripts/harvest_v11_corpus.py`: `hcsdoctor --json`, `hcsport`, `hcsinfer probe`, `hcsbench`, `agent/stream`, `sd-turbo-prompt`, `vlm/sort`, `rsi/cycle`) + synthetic reasoning/tool/CUDA pairs with strict prompt-family-disjoint `train`/`val`/`test` split (no tracked weights/datasets).
- **V11-3-2** Train `HCSLoopedLM` (`Qwen2.5-0.5B-Instruct` default / configurable `<= 4B`, `R=3` recurrent middle-block loops + LoRA/loop-gate) using forward-KL / OPSD / LoopCD-guided distillation (`scripts/hcs_distill_student.py` & `scripts/hcs_loop_llm.py`), saving checkpoint hash + raw held-out benchmark JSON (`artifacts/v11/benchmarks/loopcd-llm-eval.json`: base vs looped-unguided vs `LoopCD-Hidden` perplexity, tool-call F1, JEV routing, latency).
- **V11-3-3** Register the model through the adapter contract; honest `experimental` label everywhere (CLI, REST, UI, README, claims ledger).
- **Exit:** reproducible bounded run with raw evidence; zero general-LLM claims.

### Wave V11-4 — SD-Turbo Auto-Prompt -> VLM Filter -> Looped RSI Mini Image Gen (P1)
- **V11-4-1** Training-free signal+diversity recycling (`scripts/hcs_image_recycle.py`) + SD-Turbo best-practices auto-prompting (`steps=1..4, cfg=1.0, trailing`) on `sd-cli.exe` with train vs held-out prompt split.
- **V11-4-2** Real `SmolVLM2-500M` (`llama-mtmd-cli`) VLM sorter (`scripts/hcs_vlm_sorter.py --use-vlm`) filtering out low-quality/corrupt renders before training, keeping teacher/student hashes.
- **V11-4-3** `LoopedMiniImageGen` (`scripts/hcs_sdturbo_distill.py`): shared residual refinement block executed across `R=3` loops with RSI EMA replay buffer; benchmark 1-loop vs 3-loop PSNR/SSIM + speed (`ms/img` vs `sd-cli`) on held-out prompts (`artifacts/v11/benchmarks/sdturbo-looped-student.json`), honestly labelled a compact domain-distilled demo student.
- **Exit:** measured improvement or precise blocker; no overclaim.

### Wave V11-5 — UI/API surfaces (P1)
- One new Studio area grouping `Adapters`, `LoopCD`, `RSI 2.0`, `Distilled models` inside the existing navigation (no dead controls); OpenAPI sync; E2E + screenshots at 1440×900, 1280×800, 390×844; accessibility/keyboard checks; screenshot review.

### Wave V11-6 — Verification & release (P0)
- Full 6-preset sweep; all contract/security gates; installer/wheel/APK rebuilds; claims ledger, limitations, compatibility matrix, evidence index, release notes; `v11.0.0-rc.1` with A1–A3 disclosed. Stable tag **only** on owner sign-off.

---

## 4. V11 gates (inherited + new)

| Gate | Requirement |
|---|---|
| G0–G13 | Carry over from `docs/v9/RELEASE_GATES.md`; no gate may be silently marked green. |
| **G14 LoopCD truth** | Reference equations tested; capability probe proven; Tier B claims only with real loop-state evidence; paper numbers never presented as HCSUDA results. |
| **G15 Adapter coverage** | 100 % of local inference backends behind one contract with capability + unsupported reporting; fail-closed tests. |
| **G16 RSI integrity** | Real traces, disjoint splits, no unconditional promotion, collapse metrics, provenance hash. |
| **G17 Distillation honesty** | Small students labelled experimental; held-out metrics from recorded runs; no bundled weights; license audit. |
| **G18 Image honesty** | demo student stays demo; any quality claim backed by fixed-prompt raw metrics. |

---

## 5. External blockers (unchanged, owner-only)

A1 Authenticode certificate; A2 clean disposable Windows 11 VM; A3 physical Intel/NVIDIA Vulkan hardware; physical Android device; loop-state-capable locally licensed inference engine for Tier B. These restrict **stable** V11, not the implementable waves above.

*Made with love by HCSMedia & timfromhcs.*
