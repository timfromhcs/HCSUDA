# V31 Research sources — pinned, levelled, retrieved 2026-12-11

Verification levels: `COMMUNITY_CERTIFIED`, `MACHINE_CHECKED_LAB_CI`, `PARTIAL_LEAN`, `UNREVIEWED_PREPRINT`, `DOCUMENTATION`, `MEASURED_LOCAL`, `SOURCE_BLOCKED`.
Every crypto/math row carries: **No practical break / not settled; project makes no claim.**

| ID | Source | URL | Level | Claim used in V31 | Caveat | Local hash |
|---|---|---|---|---|---|---|
| R-01 | MobileFineTuner (Geng et al., arXiv 2512.08211) | https://arxiv.org/abs/2512.08211 | DOCUMENTATION | Native C++ on-device LoRA; Android synthetic Qwen smoke with loss/backward/update; full weights external | Framework report, not a trained HCSUDA model | none (not cached) |
| R-02 | MobileFineTuner repo (Edge-Intelligence-Lab) | https://github.com/Edge-Intelligence-Lab/MobileFineTuner | DOCUMENTATION | Apache-2.0; verified scope lists C++ core and Android synthetic smoke; ModelRegistry/AutoModelForCausalLM design | Full pretrained weights, adapters and QA media are external | via GitHub MCP, no file cached |
| R-03 | MeBP (Apple, arXiv 2510.03425) | https://arxiv.org/abs/2510.03425 | DOCUMENTATION | Qwen2.5-0.5B LoRA <1 GB on iPhone; table values 318.93/320.17 MB; `apple/ml-mebp` | iOS/Swift implementation, not Android; not reproduced here | none |
| R-04 | MeSP (arXiv 2602.13069) | https://arxiv.org/abs/2602.13069 | DOCUMENTATION | Peak memory 361→136 MB for Qwen2.5-0.5B, seq 256; 49% average reduction; MeZO cosine ≈0.001 | Apple Silicon/MLX; not reproduced here | none |
| R-05 | ePrint 2026/3020 (Zhejiang) | https://eprint.iacr.org/2026/3020 | UNREVIEWED_PREPRINT | Deterministic subexponential DLP claim conditional on OpenAI tensor contraction | **No practical break / not settled; project makes no claim.** Premise unreviewed | none |
| R-06 | ePrint 2026/3145 (Saroha) | https://eprint.iacr.org/2026/3145 | UNREVIEWED_PREPRINT | Parameter fix; deterministic variant slower than exhaustive search below astronomically large fields | **No practical break / not settled; project makes no claim.** | none |
| R-07 | ePrint 2026/3187 (Bacho et al.) | https://eprint.iacr.org/2026/3187 | UNREVIEWED_PREPRINT | BTN-based `2^{O(b/(log b)^{1/4})}` claim; crossover far beyond P-256/P-521/Ed25519 | **No practical break / not settled; project makes no claim.** | none |
| R-08 | Lean FRO / Mathlib RH statement | https://leanprover-community.github.io/blog/posts/riemann-hypothesis/ | COMMUNITY_CERTIFIED | Lean FRO and Mathlib certify statement and proof of RH as released by Alpöge | **No practical break / not settled** applies to crypto only; math claim is community-certified in Lean, not peer-reviewed in a journal | none |
| R-09 | Anthropic `formal-math/vp-vnp/README.md` | https://github.com/anthropics/formal-math/blob/main/vp-vnp/README.md | MACHINE_CHECKED_LAB_CI | VP≠VNP over every field; ~73k-line Lean; only standard axioms; CI uses Comparator + nanoda | README says no human mathematician checked the proof; does not settle P vs NP; Apache-2.0 | `20bb96a82948c9e04ebba09a7b3ee46929cbda8b` (GitHub MCP text) |
| R-10 | OpenAI `math/README.md` | https://github.com/openai/math/blob/main/README.md | PARTIAL_LEAN | 736 manuscripts in 376 families; ~42% top-line results formalized; "raw research data" | Some unformalized results could have issues; no expert review claimed | `4b7858421d783b3dcb43c37a180c09949526ffe9` (GitHub MCP text) |
| R-11 | Android adaptive icons | https://developer.android.com/develop/ui/views/launch/icon_design_adaptive | DOCUMENTATION | 108 dp layers, 66 dp safe zone, foreground/background/monochrome | Platform doc, retrieved 2026-12-11 | none |
| R-12 | OpenAI Apps SDK UX principles | https://learn.chatgpt.com/apps-sdk/concepts/ux-principles | DOCUMENTATION | Extract-don't-port; conversational entry; first-run onboarding | Not re-fetched in V31-001; mark `SOURCE_UNREACHABLE` if fetch fails | none |
| R-13 | GitHub HTML tree pages | `github.com/.../tree/...` | SOURCE_BLOCKED | robots.txt disallows autonomous fetch of `/tree/`; GitHub MCP used instead | Replaced by R-09/R-10 via MCP | none |

## Corrections to plan §2 (measured 2026-12-11)

- The plan text cited `arXiv 2412.07986` for MobileFineTuner. Fetch showed that ID is **"Provenance Analysis and Semiring Semantics for First-Order Logic"** → `SOURCE_MISMATCH`; correct ID is **2512.08211** (R-01).
- The plan text cited `arXiv 2505.22438` for "MLCOST++". Fetch showed that ID is **"Synonymous Variational Inference for Perceptual Image Compression"** → `SOURCE_MISMATCH`; no MLCOST++ source verified. Replaced with MeBP R-03 and MeSP R-04.
- OpenAI repo counts updated from the plan's 721/373 to the live README's 736/376 families.
- No crypto/math source in this table claims a practical break or a settled proof beyond the explicit community-certified RH row.
