# V32 Release — prepared, not published

Published truth remains v16.0.2 @ `73774cb`; development identity v19.0.0-dev. No Git push/tag/release/cloud deployment in the autonomous goal.

## Consented and executed

- Weights downloaded with exact revision/SHA-256 (`docs/v32/CONSENT.md`, E-02).
- Hugging Face repo created: https://huggingface.co/timfromhcs/hcsuda-dqwen3.5-0.8B-dlm with bilingual card, `metrics.json` and `benchmark.json`; read-back verified.
- No model-quality claim: the published card states that the checkpoint is a bounded toy-fixture micro-step, not a good diffusion LLM.

## Owner-only / blocked

1. HF binary checkpoint upload — CLI not logged in (`hf auth login` required by owner) and MCP base64 rejected three attempts; repo currently documents this.
2. EN/DE and tool-call quality beyond toy fixtures — after the E-05 repair the selected 64-step checkpoint scores 1.0 on the toy fixtures (`artifacts/v32/benchmark.json`); any real quality training needs owner-approved scope/budget. No quality claim is made from toy fixtures.
3. Studio live tool schema and server authorization (V31-008/009 inherited) require REST transport refactor.
4. UI/UX bug closure and installer dialog screenshot proof.
5. Git push/tag/GitHub release/cloud deploy and release signing keystore.
6. Physical QA; B-007 remains halted (no 9B/Vulkan full-model run).
