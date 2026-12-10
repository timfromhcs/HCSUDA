# V28 Decisions

| ID | Decision | Evidence |
|---|---|---|
| D-001 | no real model training without artefact/consent | `models/` empty, AGENTS rules 11/12 |
| D-002 | synthetic CPU diffusion runtime test | real optimizer/checkpoint proof without download |
| D-003 | no PyTorch upgrade/community wheel | Pascal cu126 pin |
| D-004 | SWE-local not comparable to hosted | Docker resource requirement |
| D-005 | v2 persists trajectories | v1 deletes run_root |
| D-006 | two-plane digest inside harness | design only in docs before |
| D-007 | repeat build before release | conflicting v15 installer hashes |
| D-008 | version 16.0.0 hardened stable | owner request |
| D-009 | cloud after release/tag | alias == commit check |
| D-010 | no self-declared stable before G-HONESTY | AGENTS rule 31 |
