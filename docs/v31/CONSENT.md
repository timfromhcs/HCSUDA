# V31 Consent manifest — no asset approved yet

No download is permitted in V31 until a row below is marked OWNER_APPROVED. Rules: repo, file, size, licence, revision, digest, purpose, memory cap; weights/adapters/checkpoints/datasets/.part never enter Git.

| Asset | Repo | File | Size | Licence | Revision | Digest | Memory cap | State |
|---|---|---|---|---|---|---|---|---|
| Qwen3.5-0.8B-Base | `Qwen/Qwen3.5-0.8B-Base` | `model.safetensors` | 1,746,942,600 B (documented) | Apache-2.0 | `dc7cdfe2ee4154fa7e30f5b51ca41bfa40174e68` | `c2b1e5a1…bab6c` (documented, not re-verified) | 4 GiB host only | NOT_REQUESTED |
| Qwen3.5-9B GGUF teacher | `lukey03/Qwen3.5-9B-abliterated-GGUF` | `Qwen3.5-9B-abliterated-Q4_K_M.gguf` | 5,627,044,704 B | Apache-2.0 | `dac35c6385d79a6a9fe113d7a3b730348791d37f` | `dba64d0e…c4695` | B-007 halt | NOT_REQUESTED |
| Research PDFs/JSON | various (§2 of plan) | cached under `artifacts/research/` | bounded | per source | retrieval 2026-12-11 | SHA-256 per file | 64 MiB | PENDING ledger validation |

`git check-ignore` proof will be recorded before any asset lands on disk.
