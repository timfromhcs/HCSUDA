# V28.1 Release checklist — v16.0.2 published state (2026-12-10T22:10Z)

| Check | State | Evidence |
|---|---|---|
| Version surfaces | GREEN | 16.0.2 in CMake, header, pyproject, `__init__.py`, Cargo.toml/lock, SBOM, CITATION, README; `VERSION_MANIFEST_PASS base=16.0.2` |
| Doc consistency | GREEN | `DOC_CONSISTENCY_PASS version=16.0.2 tag=v16.0.2`; README/SSOT/PROOFS reconciled 21:45Z |
| Local build | GREEN | MinGW full build EXIT 0; CTest 19/19 (16 passed, 3 explicit Skips) |
| Rust | GREEN | `cargo test --workspace`, fmt, clippy EXIT 0; ffi_smoke version assertion now reads the header |
| Release | GREEN | `gh release view v16.0.2`: stable, 5 assets; downloaded hashes equal `SHA256SUMS-v16.0.2.txt` |
| Assets | installer `HCSUDA-v16.0.2-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `796ebd9e56aca8255c8646b3563f61e9a3ef3d0393a94613a1b77b5f973770e4`; wheel `hcsuda-16.0.2-py3-none-any.whl` SHA-256 `764dbeb5cc12f0994c6edaaf6b2ddf0327cb64a851311f4e2502bb84df58f732` |
| Tag / main | GREEN at publication | tag `v16.0.2` → `73774cb`; docs-only follow-up `08fe43d` is on `main`; published tag never moved |
| Hosted CI | GREEN | run `48651425614` success for windows-tests, windows-cpu-only, linux-cpu, Rust, wheels, installer, WebGPU, contract gates |
| Cloud | GREEN | alias `hcsuda-webgpu-demo.vercel.app` → `dpl_Jm1wmaxT6Y3HVkAnGKEPT27nymYM`, built from `73774cb`, HTTP 200 |
| Repeat build | GREEN | `SOURCE_DATE_EPOCH=1796938000`, installer hash `796ebd9e…` twice |
| Rollback | documented | previous stable v16.0.1 assets remain published (`cddd6d3b…`, `f9ffe984…`); no published tag/asset overwritten; cloud rollback = previous deployment ID |
| Owner-only | OPEN | A1 signing, A2 clean VM, A3 physical Intel/phone QA, B-007 memory plan, social-preview upload |
| Research-only | OPEN | R-03 `cudaLaunchKernel`, B-006 WSL path, Q-NEW-01 llama.cpp diffusion path |
| AI-agent tool allowlist | documented | loopback REST default, token on every endpoint, no auto-OAuth, no remote MCP URL; `hcsmcp` tools = local-only allowlist |
| MCP/SEO drift | recorded | MCP spec 2026-11-25 vs 2026-07-28 intentional; MCP tool count 7 vs 12 inconsistency documented; social preview upload `SEO_OWNER_ACTION` |

Final truth: `docs/STATUS_CURRENT.md`. No new release is created by V28.1 documentation work; publishing a newer tag requires a separate owner instruction.

`last_reviewed: 2026-12-10T22:10Z` · `commit: 08fe43d` · `next_single_action: owner decision on A1/A2/A3 and social-preview upload`
