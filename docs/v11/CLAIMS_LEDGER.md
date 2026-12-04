# V11 Claims Ledger

| Claim | Status | Evidence / limit |
|---|---|---|
| LoopCD reference math (hidden/logit contrast, adaptive ω, plausibility mask) implemented | **verified** | `tests/inference/test_hcs_loopcd.py` 10/10; `hcs_loopcd.py --self-test` |
| HCSUDA gains the paper-reported LoopCD quality/FLOP improvements (AIME +11.45, HumanEval +9.15, 22.5–48.2 % FLOPs) | **unverified / not claimed** | Those are arXiv:2610.02185 results on looped models, not HCSUDA results. Requires Tier B (real loop-state engine + held-out A/B). |
| All local inference backends expose one capability contract and fail closed | **verified for the registry and both consumers** | 6/6 registry tests; 7 adapters; unknown/missing backends fail closed. Python `--probe` and native REST `/api/v1/inference/adapters` now agree field-for-field in `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7`; Studio renders the same data with LoopCD disabled. |
| Adapter version, provider, model and cancellation are verified by the catalog | **not claimed / explicitly unverified** | Every row reports `version/provider/model: "unverified"` and `cancel: "declared_only"`; a read-only catalog does not execute `--version` or a model probe. Real backend evidence remains with `hcsinfer probe` / `hcsdoctor --json`. |
| Current `llama-cli`/`sd-cli`/`whisper-cli` support LoopCD | **unsupported** | probe reports `loop_states:false`; no hidden/logit access via external CLI. |
| RSI 2.0 consumes real harvested traces | **smoke-tested with synthetic fixtures only** | 4-record synthetic JSONL; real agent-trace harvesting not yet implemented end-to-end. |
| RSI promotion refuses collapsed adapters | **verified** | live smoke: gain +3.10 but entropy 0.0004 < 0.35 → `promote:false`. |
| First own distilled LLM exists and is useful | **experimental smoke only** | `hcs_distill_student.py` 2-step run: held-out loss 2.84→2.64; teacher measured 1.018× student params → labelled `same_size_or_smaller_specialized_teacher`, **not** a larger-teacher distillation. |
| RSI uses privileged self-distillation in the gradient step | **verified for the implemented objective** | SFT CE + α·KL on shared assistant suffix, frozen privileged teacher; live smoke KL [15.15, 13.83]; 4/4 alignment tests. |
| ELPSD / LoopCD-extrapolated-loop teacher is active | **unsupported** | requires Tier B loop-state access; only the math helper exists. |
| Image-generation student is a real generative model | **not claimed** | Existing `CondStudentImageGen` remains a labelled toy (2-step smoke PSNR 11.02→12.64 dB). |
| Training-free signal+diversity image recycling works and is wired | **verified** | 5/5 tests; live run selected 4 distinct teachers, rejected 2 synthetic bad images, no collapse. |
| EMPURPLE diffusion-latent recycling is implemented | **not implemented / capability-gated** | `sd-cli` exposes no intermediate latents; report explicitly states `not_claimed`. |
| v11 stable / signed / cross-vendor | **blocked** | A1 Authenticode, A2 clean VM, A3 Intel/NVIDIA unchanged. |
