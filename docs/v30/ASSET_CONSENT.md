# V30 Asset consent manifest — explicit Owner authorisation 2026-12-10T22:19Z

The Owner authorised all downloads needed for the V29 plan. AGENTS.md rule 11 still requires repo, file, size, licence, revision and digest to be visible before use. Empty or `TBD` fields mean "not measured", never a claim. Values under "measured" come from commands in `EVIDENCE_INDEX.md`.

| Asset | Repo / source | File / package | Size | Licence | Revision | Digest | State |
|---|---|---|---|---|---|---|---|
| Android NDK | Android SDK repository (`sdkmanager`) | `ndk;29.0.14206865` | on disk under `D:\Android\Sdk\ndk\29.0.14206865` | Android SDK License | 29.0.14206865 | `source.properties` claim `716f3518…2658` (owner ledger, not re-verified this session) | installed, verified present |
| Gradle | `services.gradle.org/distributions` | `gradle-8.14.3-bin.zip` | claimed 137,393,837 B | Apache-2.0 | 8.14.3 | claimed `bd711022…f3531` | **MISSING** — not found locally; re-download or use Android Studio bundled Gradle |
| ONNX model + tokenizer | `onnx-community/SmolLM2-135M-Instruct-ONNX` | `onnx/model_int8.onnx` 135,658,354 B; `vocab.json` 800,662 B; `merges.txt` 466,391 B; `config.json` 976 B; `generation_config.json` 132 B; `special_tokens_map.json` 655 B | 136,927,170 B core files | model card declares no licence; upstream SmolLM2 Apache-2.0 — verify before distribution | commit `b8a5c0f183b78c55955a5364f610c36668b5e681` (claimed) | ONNX LFS SHA `0fab8714…da37` (claimed) | downloaded; sizes measured and matching |
| ONNX Runtime AAR | Maven Central `ai.onnxruntime:onnxruntime-android` | `onnxruntime-android-1.18.0.aar` | 24,415,212 B measured | MIT | 1.18.0 | claimed `c6585558…45458` | downloaded; size measured and matching |
| Termux bootstrap | `termux/termux-packages` release `bootstrap-2026.12.06-r1+apt.android-7` | `bootstrap-x86_64.zip` | claimed 32,979,540 B; **measured 23,092,115 B** | GitHub API `NOASSERTION`; per-package licences unreviewed | claimed release tag | claimed `4a4cb1ac…6e21`; **measured `9285d3d79ea67d7187cc371332b5aea85d7a92ce3c1270a5196ce559edc7dec4`** | **QUARANTINED** — digest/size mismatch; not for use, not for Git |
| Small mobile GGUF | Hugging Face repo (to be pinned via Hub API) | one ≤600 MB Q4/Q6 file | TBD | model card | full commit SHA | LFS SHA-256 | pending |

No weights, `.part`, bootstrap archive or AAR is committed to Git. All assets stay under `artifacts/` (gitignored).
