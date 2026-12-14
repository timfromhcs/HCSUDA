# V32 Research sources — pinned, retrieved 2026-12-11

Levels: `DOCUMENTATION`, `UNREVIEWED_PREPRINT`, `PEER_REVIEWED`, `MEASURED_LOCAL`, `SOURCE_BLOCKED`. Every crypto/math row keeps the V31 caveat; no claim of break or settled proof.

| ID | Source | URL | Level | Claim used | Caveat |
|---|---|---|---|---|---|
| S-01 | dQwen3.5-0.8B-Base model card | https://huggingface.co/UT-IFML/dQwen3.5-0.8B-Base/raw/main/README.md | DOCUMENTATION | Hybrid masked diffusion LM from Qwen3.5-0.8B, 0.75B, Apache-2.0, no instruction tuning, needs CUDA GPU + transformers>=5.13 | Local V32 lane is CPU-only and does not claim paper quality |
| S-02 | dQwen3.5 paper | https://arxiv.org/abs/2609.20751 | UNREVIEWED_PREPRINT | Hybrid adaptation reaches a training loss in ~half the tokens vs full-attention control; released 0.8B/2B/4B/9B | Preprint; not V32 quality target |
| S-03 | HF API model metadata | https://huggingface.co/api/models/UT-IFML/dQwen3.5-0.8B-Base?blobs=true | MEASURED_LOCAL | revision `a3005b4546bfa4840e9120b24c3f64171a8f3db4`; model.safetensors 1,504,822,808 B LFS SHA `ef14cffbe345b48833abf43a83cc0cda9af4d3e17c4f868da8f67ce5a42450dc`; tokenizer.json 19,989,325 B LFS SHA `06b9509352d2af50381ab2247e083b80d32d5c0aba91c272ca9ff729b6a0e523`; chat_template has `<tool_call><function=...><parameter=...>` format | Exact values used in CONSENT.md |
| S-04 | Loop reliability | https://arxiv.org/abs/2607.24604 | UNREVIEWED_PREPRINT | State-bound evidence E=(h_code,h_suite,execution_id,payload); stale traces harm 34/135 correct starts vs 4/135 with current traces; typed Keep/Patch/Escalate | Preprint; adopted as engineering discipline, not as proof |
| S-05 | Loop Engineering | https://arxiv.org/abs/2611.18571 | UNREVIEWED_PREPRINT | Six-part loop L=⟨T,K,A,V,S,W⟩: trigger, context, authority, verifier, stop, write-back | Preprint; V32 §5 contract |
| S-06 | Harness self-improvement | https://arxiv.org/abs/2611.22299 | UNREVIEWED_PREPRINT | Warns against prompt bloat, benchmark gaming, evaluator tampering; modular gated evolution beats full rewrites | Preprint; V32 typed revision cap |
| S-07 | ACL agentic dLLM reality check | https://aclanthology.org/2026.acl-long.2036/ | PEER_REVIEWED | dLLMs fail strict JSON schemas under diffusion noise; guardrails recover 21% parse / 14% semantic on BFCL | Justifies schema-constrained tool calls |
| S-08 | ICLR 2026 schema scaffolding | https://proceedings.iclr.cc/paper_files/paper/2026/file/6d716f78d14affd43a5ad5911599ef8e-Paper-Conference.pdf | PEER_REVIEWED | Near-perfect structural adherence at 8 steps with scaffolding; more steps can degrade content | Justifies 64→32→16→8 sweep |
| S-09 | Windows Installer UI + accessibility | https://learn.microsoft.com/en-us/windows/win32/Msi/using-the-user-interface and /msi/accessibility | DOCUMENTATION | Full/reduced/basic/none UI levels; Control_Next tab order; Help-field names; High Contrast testing | Installer dialog must preserve silent path |
| S-10 | Playwright visual comparisons | https://playwright.dev/docs/test-snapshots | DOCUMENTATION | Baselines, pixelmatch threshold, two stable frames, same environment for baselines | Screenshot gallery uses stable names and hashes |
| S-11 | HF tool use | https://huggingface.co/docs/transformers/main/chat_extras | DOCUMENTATION | Tools as JSON Schema via apply_chat_template | V32 canonical envelope |
| S-12 | Local tool calling | https://llmconfigurator.com/en/guides/coding-agents/tool-calling-local-models | DOCUMENTATION | Prefer native chat-template tool calls or grammar-constrained decoding; prompted JSON is least reliable | dQwen card has native tool format (S-03) |
| S-13 | MASSIVE-Agents | https://aclanthology.org/2025.findings-emnlp.1099.pdf | PEER_REVIEWED | Multilingual function calling; EN/DE comparatively high; canonical args reduce mismatch | V32 EN/DE contract |
| S-14 | BFCL | https://proceedings.mlr.press/v267/patil25a.html | PEER_REVIEWED | AST-based function-call evaluation | Tool-call exact metric |

Correction to plan §2.1: the revision cited there (`6dbda9fa…`) came from a secondary aggregator; the authoritative HF API revision is `a3005b4546bfa4840e9120b24c3f64171a8f3db4`. CONSENT.md uses the API value.
