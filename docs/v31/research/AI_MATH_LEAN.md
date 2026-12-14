# AI-math Lean proof tracker (V31-018) — status only

**No practical break / not settled; project makes no claim.** For mathematical rows, "settled" means expert/community-reviewed; none of the AI-generated proofs here is presented by HCSUDA as settling an open problem. Verification levels come from `docs/v31/RESEARCH_SOURCES.md`.

Retrieved 2026-12-11.

| Result | Repository / source | Verification level | What is actually checked | Caveat |
|---|---|---|---|---|
| Riemann Hypothesis + GRH (Alpöge, Nov 2026) | Lean FRO / Mathlib joint statement (R-08) | COMMUNITY_CERTIFIED | Statement in Mathlib, 175,187 modules / ~17.4 M lines, 3 standard axioms, independent kernels nanoda/lean4lean; compact 76k-line version also passed | Certified in Lean by community; not a HCSUDA result; no journal review claimed here |
| VP ≠ VNP over every field (Anthropic Claude) | `anthropics/formal-math/vp-vnp` (R-09) | MACHINE_CHECKED_LAB_CI | ~73k-line Lean 4 proof, CI with Comparator + second kernel nanoda, only propext/Classical.choice/Quot.sound | README explicitly: no human mathematician checked the proof; does not settle P vs NP; Apache-2.0 |
| VP ≠ VNP and other families (OpenAI math) | `openai/math` README (R-10) | PARTIAL_LEAN | 736 manuscripts / 376 families, ~42% top-line formalized; Lean library and formalization catalogue | README calls them raw research data; some unformalized results could have issues; no expert review claimed |
| ω = 9/4 matrix multiplication | `openai/math` (R-10) | PARTIAL_LEAN | Partial Lean linking to prior work, conflicting preprint | **No practical break / not settled; project makes no claim.** |
| LP, Hirsch, sunflower, 3SUM/APSP, zeta23 | `openai/math` / `anthropics/formal-math` | PARTIAL_LEAN to MACHINE_CHECKED_LAB_CI | Varies by family; see per-row source | Same caveat; no settled-problem claim |
| cuda-oxide Lean 4 `#[verify]` | `docs/research/SOTA_CUDA_CLONE_LANDSCAPE.md:54,62,67-68` | DOCUMENTATION | External observation only; no local Lean file | Not a HCSUDA proof; no `*.lean` in this repo |

## HCSUDA scope

This tracker records status, not proofs. There is no `*.lean` file in this repository and this package does not add one. Any later proof work must pin a source, a Lean version, a verification level and the caveat string before changing a row.
