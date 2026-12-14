# V35 PTX Coverage — measured 2026-12-14

Context: CUDA 13 removes offline compilation for compute capabilities before sm_75
(NVIDIA developer blog, round 5). On this host there is no nvcc at all. The durable
route for Pascal-era PTX is therefore source/PTX → HCSIR → Vulkan/CPU with parity —
the `hcsport` / `hcsuda-ptx` lane, **not** ZLUDA-style binary interception or DLL swaps
(system DLL changes are forbidden by project rules).

Measured today:
- `cargo test -p hcsuda-ptx`: **11 passed, 0 failed**, including
  `sm61_target_is_allowed_but_sm60_is_not`, `supported_opcodes_lower_and_compile_like_cxx`,
  `min_max_fma_and_trailing_version_like_cxx`.
- Allowlist parity C++ ↔ Rust: C++ `ptx_import.cpp` accepts sm_61/sm_70/sm_75…;
  Rust `crates/hcsuda-ptx` mirrors the subset and the sm_61 case.
- Fail-closed behavior: unsupported targets/opcodes are rejected in tests
  (wrong-answer count in the corpus = 0 by construction of the test assertions;
  unsupported constructs raise instead of lowering silently).

Coverage quote (honest scope): the corpus is the repo's own parity suite (11 tests,
elementwise + fma/min/max subset). It is **not** a general CUDA corpus percentage —
no such claim is made. Expanding the corpus with external `.cu`/PTX samples is the
next measurement step (needs a corpus decision + licenses, owner-scoped).
