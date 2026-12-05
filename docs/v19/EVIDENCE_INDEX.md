# HCSUDA V19 — Evidence Index

Verknüpft Artefakte mit Paketen und SHAs. Deterministische Namen:
`artifacts/v19/<sha>/<art>`.

| Paket | Artefakt | SHA | Notiz |
|---|---|---|---|
| Plan | `docs/v19/V19_MASTERPLAN.md` | 616ce05 (Basis) | Plan erstellt, SOTA §3 aus IWOCL-2026-Keynote, Khronos-Blog 2026-11-10, NVIDIA/cuda-rust-Ökosystem, rust-gpu #614. |
| V19-000 | `artifacts/v19/616ce05/baseline.log` (lokal, `artifacts/` ist `.gitignore`d) | 616ce05 | `ctest --test-dir build/v12-windows-tests -C RelWithDebInfo` → **7/7 PASS** (100%), 33.76 s, 2026-12-05. Plan-Commit: `1d0838d` auf `feat/v19-rust-cuda-clone`. |
