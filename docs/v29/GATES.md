# V29 Gates — final published state

| Gate | Status | Evidence |
|---|---|---|
| G-VERSION | GREEN | `VERSION_MANIFEST_PASS base=16.0.2`, `DOC_CONSISTENCY_PASS version=16.0.2 tag=v16.0.2` |
| G-LOCAL | GREEN | MinGW full build EXIT 0; CTest 19/19 (16 passed, 3 explicit Skips) with forced stdlib fallback |
| G-REPEAT | GREEN | `SOURCE_DATE_EPOCH=1796938000`; installer SHA-256 `796ebd9e56aca8255c8646b3563f61e9a3ef3d0393a94613a1b77b5f973770e4` in both builds |
| G-RELEASE | GREEN | `gh release view v16.0.2`: stable, 5 assets, downloads hash-verified against `SHA256SUMS-v16.0.2.txt` |
| G-MAIN | GREEN at release | at publication `main == origin/main == HEAD == 73774cb == v16.0.2`; the later documentation-only commit is newer than the tag |
| G-CLOUD | GREEN | alias `hcsuda-webgpu-demo.vercel.app` → `dpl_Jm1wmaxT6Y3HVkAnGKEPT27nymYM`, built from `73774cb`, HTTP 200 |
| G-CI | GREEN | hosted run `48651425614` `conclusion=success` (Windows tests, Windows CPU-only, Linux CPU-only, Rust, wheels, installer, WebGPU, contract gates) |
| G-HONESTY | GREEN | A1/A2/A3, B-006/B-007, R-03, Q-NEW-01, SEO_OWNER_ACTION and 3 UI skips visible in README/STATUS_CURRENT/PROOFS |
