# Research Round 2 — LLM→dLLM server and bounded RSI loops (V25.2, 2026-12-10)

Retrieved 2026-12-10. External numbers are `upstream-reported`, never `HCSUDA-measured`.

| Source | Finding | HCSUDA decision |
|---|---|---|
| SGLang dLLM docs + Context7 `/sgl-project/sglang` | `--dllm-algorithm`, OpenAI-compatible `/v1/chat/completions`, `--host 127.0.0.1`, separated api/admin keys | adopt **API shape**, not dependency |
| vLLM diffusion / DiffusionGemma | masked block diffusion behind `--diffusion`; first native dLLM | backend candidate behind interface; no 26B on 8 GB |
| dInfer arXiv:2510.08666v3 | pipeline decomposes into model, scheduler, sampler, solver | mirror the **separation** with CPU fixtures |
| trillion-labs/trida-stack (SHA `fcd9eec1…`) | AR→block-diffusion SFT, complementary masking, hybrid Qwen3.5 needs state snapshot/restore for gated-delta rollback; kernels PolyForm-NC | architecture reference only; kernels out of repo |
| Efficient-DLM / OPDLM / Fast-dLLM v2 (repo-pinned) | block attention + position-dependent mask; complementary masking | numerical oracle for fixtures; 4.7×/2.8× stays upstream-reported |
| Bounded RSI papers (arXiv 2611.38501, 2611.40944, 2609.27612, 2611.23476, 2611.02839) | written rules carried across projects; held-out split, equal-compute retest, frozen model, promotion/deployment gates separate | formalise `FAILURES.md`/`DECISIONS.md` as rule carrier; add holdout + equal-compute; `promoted:true` never from loss alone |
| HCSUDA existing `scripts/hcs_rsi2.py:239-271` | `margin=0.005`, `entropy_floor=0.35`, `distinct_floor=0.20`, `safety_ok` bool; V11-003 refused promotion because entropy 0.0004 | reuse as baseline, add tool evidence, honest label "RSI harness loop" |

**V25-R2 decision:** thin local-first HCSUDA-owned HTTP/MCP façade with pluggable backend; RSI redefined as evidence-gated harness-revision loop (frozen model, three attempts, written rules, holdout, human promotion). No SGLang/vLLM dependency, no PolyForm-NC code, no `promoted:true` without independent gates.

*Made with love by HCSMedia & timfromhcs.*