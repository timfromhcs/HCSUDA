# V27 Decisions

| ID | Decision | Evidence |
|---|---|---|
| D-000 | Git SHAs are SSOT | `git rev-parse` vs four stale Doku-SHAs |
| D-001 | Big-version 15.0.0 | owner request; V15 plan was only proposed |
| D-002 | no external Rust crates without toolchain/license pin | cargo absent; zero-dependency workspace |
| D-003 | sm_61 in both C++ and Rust allowlists | one-sided fix would create parity gap |
| D-004 | typed integer PTX or explicit UNSUPPORTED | current i32 emitted as f32 |
| D-005 | real launch/sync error propagation | `mapResult` exists; stubs always succeed |
| D-006 | ≥6 shots + ARIA + scope labels | browser ≠ Android VM ≠ phone QA |
| D-007 | SKIP remains SKIP | CTest miscounts |
| D-008 | release only after local build/README | no artifact, no claim |
| D-009 | cloud only after release/tag | alias == commit must be checkable |
| D-010 | social preview upload required for PASS | otherwise SEO_OWNER_ACTION |
