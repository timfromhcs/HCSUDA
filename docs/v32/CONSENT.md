# V32 Consent manifest — OWNER_APPROVED 2026-12-11T15:29Z

Owner message: "Consent für gewichte traine und benchmakre ... dann das model auf huggingface selber pushen mit beschreibung". Source: owner instruction, this manifest records the exact scoped approval.

| Asset | Repo | File | Size | Licence | Revision | Digest | Purpose | Memory cap | State |
|---|---|---|---|---|---|---|---|---|---|
| dQwen student weights | `UT-IFML/dQwen3.5-0.8B-Base` | `model.safetensors` | 1,504,822,808 B | Apache-2.0 | `a3005b4546bfa4840e9120b24c3f64171a8f3db4` | LFS SHA-256 `ef14cffbe345b48833abf43a83cc0cda9af4d3e17c4f868da8f67ce5a42450dc` | bounded local diffusion training + step sweep | 4 GiB host | OWNER_APPROVED |
| dQwen tokenizer | `UT-IFML/dQwen3.5-0.8B-Base` | `tokenizer.json` | 19,989,325 B | Apache-2.0 | same revision | LFS SHA-256 `06b9509352d2af50381ab2247e083b80d32d5c0aba91c272ca9ff729b6a0e523` | tokenizer inventory and tool-call template | 64 MiB | OWNER_APPROVED |
| Config files | `UT-IFML/dQwen3.5-0.8B-Base` | `config.json`, `generation_config.json`, `tokenizer_config.json`, `chat_template.jinja`, `modeling_dqwen3_5.py`, `argparse.json` | <100 KiB total | Apache-2.0 | same revision | per-file blob ids in `docs/v32/RESEARCH_SOURCES.md` S-03 | local load + reproduction | 16 MiB | OWNER_APPROVED |
| HF publish target | `timfromhcs/hcsuda-dqwen3.5-0.8B-dlm` | checkpoint + tokenizer/config + bilingual `README.md` | checkpoint digest recorded before upload | Apache-2.0 | local checkpoint SHA-256 | must equal local digest on read-back | publish measured DLM checkpoint with description | n/a | OWNER_APPROVED |
| 9B teacher | `UT-IFML/dQwen3.5-9B-Base` / Qwen 9B GGUF | any | 5.63 GB class | Apache-2.0 | — | — | not requested | B-007 | NOT_REQUESTED |

Rules: no other repo/file may be downloaded or uploaded in V32; weights and `.part` stay under gitignored `models/`; `git check-ignore` proof recorded in evidence; token never printed or written to Git.
