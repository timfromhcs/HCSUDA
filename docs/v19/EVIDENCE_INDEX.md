# HCSUDA V19 — Evidence Index

Verknüpft Artefakte mit Paketen und SHAs. Deterministische Namen:
`artifacts/v19/<sha>/<art>`.

| Paket | Artefakt | SHA | Notiz |
|---|---|---|---|
| Plan | `docs/v19/V19_MASTERPLAN.md` | 616ce05 (Basis) | Plan erstellt, SOTA §3 aus IWOCL-2026-Keynote, Khronos-Blog 2026-11-10, NVIDIA/cuda-rust-Ökosystem, rust-gpu #614. |
| V19-000 | `artifacts/v19/616ce05/baseline.log` (lokal, `artifacts/` ist `.gitignore`d) | 616ce05 | `ctest --test-dir build/v12-windows-tests -C RelWithDebInfo` → **7/7 PASS** (100%), 33.76 s, 2026-12-05. Plan-Commit: `1d0838d` auf `feat/v19-rust-cuda-clone`. |
| V19-001 | `cargo test -p hcsuda-ir` (in-Repo, reproduzierbar) | 2cae085 | 13/13 Tests grün (4 parser + 9 oracle); `cargo clippy -p hcsuda-ir --all-targets -- -D warnings` exit 0; `cargo fmt --check` exit 0. Semantik-Verifikation gegen C++-Interpreter: `ir_vecadd_matches_reference`-Ergebnis (n=1000, alpha=1.5) bitgleich nachgebaut. |
| V19-002 | `cargo test -p hcsuda-trans` + `cargo test --workspace` (reproduzierbar) | ee54c4e | 10/10 Paritätstests grün; Workspace 23 Tests grün gesamt (4+9+10). Verifikation gegen C++-Oracle (`test_translate.cpp`): identische IR-Fragmente, identische Report-Felder, identische Ablehnungsnachrichten (11 negative Fälle), Scanner-Zählung des vecadd-Fixtures (12 manual, 1 unsupported). |
| V19-003 | `cargo test -p hcsuda-ptx` + `cargo test --workspace` (reproduzierbar) | 1b0bcc7 | 14/14 Tests grün (9 Oracle-Parität + 5 Integer-Erweiterung); Workspace 37 Tests gesamt. Parität gegen `test_ptx_import.cpp`: alle positiven/negativen Fälle identisch; neue Opcodes `add.s32`/`mul.lo.s32`/`mad.lo.s32` mit strikter Validierung und fail-closed-Fehlern. `cuda-api-matrix.md` Update folgt in V19-009. |
| V19-004 | `cargo test -p hcsuda-rt` (mit Shim) + `ctest` 7/7 + Workspace | b955a8f | FFI-Smoke **echter Lauf**: `ffi_init_enumerate_dispatch_parity` PASS (0.13 s) — Rust init/enumerate/context/buffer/upload/dispatch(vecadd_f32)/sync/download, alle 64 Ergebnisse korrekt auf Gerät 1 (Vulkan). `hcsuda_shim.dll` 518 KB, C-Forwarder ohne Eigenlogik. Workspace 38 Tests, clippy -D warnings 0, fmt 0, CTest 7/7 (100%). |
| V19-005 | `cargo test --workspace` (reproduzierbar) | 7a31d71 | `lower_glsl.rs` (Rust-Port von lower_glsl.cpp) — **byte-identisch zum C++-Orakel** (Vektoradd-Kernel als Byte-Vergleich im Test verankert). End-to-End-Tests: `.cu` → Rust-Translator → Rust-Compile → Rust-GLSL, 5 Tests grün (inkl. Barrier-Ablehnung, FMA-Shape, Rust-Interpreter-Parität bei vorhandenem Shim). Workspace **43 Tests** gesamt, clippy/fmt sauber. |
