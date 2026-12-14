# V30S Research Rounds (Browse via owner Chrome, 2026-12-14, DuckDuckGo HTML, all HTTP 200)

## R1 — self-healing / verification / Vulkan memory / dLLM sweeps
Queries: "self healing AI agent loop verification gates benchmark 2026";
"llama.cpp Vulkan inference memory budget 9B model OOM 2026";
"masked diffusion LLM Qwen3.5 dLLM step sweep evaluation safetensors".
Findings used as hypotheses only: grounded verification beats naive reflection
(taskade.com; arXiv:2607.25152; arXiv:2605.06737); LLM-as-judge unreliable vs
deterministic gates (agdex.ai); confidence-triggered verification (curvelabs.org);
llama.cpp VRAM budgeting incl. KV (localllm.in, spheron.network, insiderllm.com);
Step-dLLM adaptive steps (arXiv:2611.01320), confidence remasking re-evaluation
(OpenReview), dllm-hub Qwen3 diffusion checkpoints on HF.

## R2 — reproducible builds / provenance
Query: "GitHub Actions deterministic verification reproducible build SHA256 installer 2026 best practice".
Findings: GitHub artifact attestations (docs.github.com), Actions artifact digest
validation (2025-03), SOURCE_DATE_EPOCH + pinned action SHAs (Docker docs and guides).
Applied in plan §4.2/§15: SHA256SUMS + run-ID provenance, repeat-build check.

## R3 — Android FGS / Playwright visual QA / Termux
Queries: "Android foreground service exact alarm permissions 2026 Termux API embedding license";
"Playwright visual regression screenshots deterministic CI accessibility WCAG 2026".
Findings: FGS type declaration + USE_EXACT_ALARM policy (developer.android.com);
Playwright toHaveScreenshot with masking/baselines (playwright.dev);
Termux API permission model (termux-api). Applied in plan §12/§14; Termux embedding
remains owner-license-gated (V29-003).
