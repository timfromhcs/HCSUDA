# SHA-256 status ledger (V31-017 — research, not implementation)

**No practical break / not settled; project makes no claim.** SHA-256 (FIPS 180-4) remains collision-resistant. The generic collision bound is about 2^128 work. The well-known chosen-prefix collision from 2025 is for **SHA-1**, not SHA-2, and must never be presented as a SHA-256 result.

Retrieved 2026-12-11. HCSUDA's `src/model_store/sha256.{h,cpp}` is an implementation used for content digests; it is not cryptanalysis.

| Topic | Status | Source | Caveat |
|---|---|---|---|
| FIPS 180-4 construction, 256-bit digest | Standard | NIST FIPS 180-4 (via `docs/api/model-vault.md`) | **No practical break / not settled; project makes no claim.** |
| Generic collision complexity ~2^128 | Textbook bound | NIST status summary (retrieved 2026-12-11) | Same |
| SHA-1 chosen-prefix collision (2025) | Real for SHA-1 only | NIST SHA-1 status | **Not SHA-256**; never conflate |
| SHA-256 preimage practical attack | None published | NIST status | Same caveat |
| HCSUDA usage | `src/model_store/sha256.cpp` digests for model vault; test vectors only | Repository implementation | Integrity digests, not cryptography research |

## HCSUDA scope

V31-017 adds only this ledger plus SHA-256 test-vector verification already present in the project. No collision search, no preimage search, no GPU/SHA cracking, no claim of weakening SHA-256. Any future research package must keep the caveat string and pin a source before changing status.

## Required caveat string

"No practical break / not settled; project makes no claim."
