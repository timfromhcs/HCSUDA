# V30S Gates

Local (final tree required for PASS; intermediate runs recorded as such):

| Gate | Command | Status |
|---|---|---|
| Rust fix no-shim | `HCSUDA_NO_SHIM_LINK=1 cargo test -p hcsuda-rt --test ffi_smoke` | PASS exit 0 (SKIP stub, E-06) |
| Rust fix with-shim | PATH+=shim dir, same test | PASS exit 0, real FFI vulkan (E-07) |
| Rust workspace | `cargo test --workspace`, clippy -D, fmt --check | PASS exit 0 (E-08) |
| Repo contract gates | V30-004 scripts | PENDING |
| C++ cpu-only | preset windows-cpu-only + ctest | PENDING |
| C++ vulkan validation | preset windows-validation (P400 bounded) | PENDING |
| Benchmarks fresh | V30-009 protocol | PENDING |
| Screenshots fresh | V30-011/012 + hashes | PENDING |
| README truth | §8.3 anti-staleness | PENDING |

Cloud:

| Gate | Status |
|---|---|
| Vercel alias HTTP 200 (2026-12-14 probe) | PASS (25319 B) — commit attribution to be rechecked post-merge |
| GitHub Actions branch run | PENDING (V30-006) — branch has never run CI |
| GitHub Actions PR run all-success | PENDING (V30-015/017) |
| GitHub Actions main run post-merge | PENDING (V30-018) |
| Last known main run 48660157365 | FAILURE (Rust ubuntu link + windows cancelled) — baseline to beat |
