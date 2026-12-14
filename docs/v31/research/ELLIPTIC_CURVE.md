# Elliptic-curve discrete logarithm — status ledger (V31-017)

**No practical break / not settled; HCSUDA makes no claim.** Pollard's rho remains the best practical attack on P-256, secp256k1, Ed25519 and Curve25519 at deployed sizes. Nothing in this document reduces the security of deployed curves.

Retrieved 2026-12-11. Sources are pinned in `docs/v31/RESEARCH_SOURCES.md` (R-05, R-06, R-07).

| Claim | Source | Verification level | Status | Caveat |
|---|---|---|---|---|
| Deterministic subexponential DLP in `F_p*` and prime-order curves assuming an OpenAI tensor-contraction construction | ePrint 2026/3020 (Zhang/Ren, Zhejiang) | UNREVIEWED_PREPRINT | Claimed; conditional | **No practical break / not settled; project makes no claim.** Premise unreviewed |
| As specified, that deterministic algorithm is slower than exhaustive search for `2^20 ≤ p < 2^(2^(2^524279))`; parameter fix and extension to all curves | ePrint 2026/3145 | UNREVIEWED_PREPRINT | Claimed refutation of practical relevance | Same caveat; conditional on the same premise |
| Boolean tensor network algorithm `2^(O(b/(log b)^(1/4)))`, crossover far beyond P-256/P-521/Ed25519 | ePrint 2026/3187 (Bacho et al., Bochum/MPI) | UNREVIEWED_PREPRINT | Asymptotic claim | Same caveat; no deployed impact asserted |
| Community commentary: no practical break; post-quantum migration continues | postquantum.com, Mallory, onchainbeat (retrieved 2026-12-11) | DOCUMENTATION | Consensus summary | Not a formal proof |

## HCSUDA scope

This project does **not** implement or claim a DLP attack. V31-017 only records pinned status. The only local artefact permitted is a bounded toy finite-field DLP test with a deliberately tiny prime under `tests/`; it must print `TOY_ONLY_NO_CRYPTO_CLAIM`. No secp256k1/P-256/Curve25519 operation is implemented or attacked.

## Required caveat string (machine-checked by `scripts/check_research_ledger.py`)

"No practical break / not settled; project makes no claim."
