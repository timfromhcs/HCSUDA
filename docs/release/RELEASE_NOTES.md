# HCSUDA 13.0.0 - release notes

**Stable release** published 2026-12-10 from `main` (`768214bbd827658d490af5fc24cfce685d81bc6d`).
`prerelease: false`. Current truth: [`docs/STATUS_CURRENT.md`](../STATUS_CURRENT.md) · proofs: [`docs/PROOFS.md`](../PROOFS.md) · history: [`RELEASE_HISTORY.md`](RELEASE_HISTORY.md).

## What is in this release

- **Agentic foundation (v13):** Hugging Face client with `HF_TOKEN`/stdin token policy (never in argv/URL), GGUF/ONNX conversion pipeline manifest, dQwen/diffusion LoRA training skeleton, and a shared Desktop/Mobile agent core with goal/resume, budget, `Allow/Ask/Deny` tool policy and a Two-Plane gate. Selftests: 10/10, 10/10, 5/5, 10/10.
- **Stable runtime base (v12):** MSVC builds, real benchmarks on CPU and Vulkan P400 with GPU timestamp, memory budget ledger, real CUDA FP32 proof on Tesla P4.
- **Serving/UI (v11–v12):** `hcsdllm` OpenAI-compatible facade with scoped `read`/`inference`/`admin` tokens, `plan/dryRun` admission, job cancel, thermal guard, self-contained same-origin denoise canvas; `hcsbridge-rest` uses the same role vocabulary.
- **Studio + Mobile:** embedded vanilla `GET /ui/` with dark/light tokens, a11y, i18n, model-hub download/cancel; SHWTY Mobile headless-built debug-signed APK remains in the repo. Full mobile overhaul design is in `docs/v13/DESIGN.md`, **not** shipped here.
- **Docs:** V25.3 self-healing masterplan, v11/v12 stable plans, v13 agentic masterplan, known limitations, proof index, release history.

## Artifacts

| File | SHA-256 |
|---|---|
| `HCSUDA-v13.0.0-Setup-x64-CPU.exe` | `2d8513eb15898cc733f981af0d6790f9bcd980608b6dc1b4faf97ea53c19a513` |
| `HCSUDA-v13.0.0-Setup-x64-Vulkan.exe` | `e94a9165445dfd50d1e9d45b9639633e030a214f72a29b340ce70bfcbb689528` |
| `hcsuda-13.0.0-py3-none-any.whl` | `e7109ccacfbbbd29dcf675ac860d948e900dc58a8b8621e0e6239220a5f46d68` |

Plus per-artifact `.sha256` sidecars and `SHA256SUMS-v13.0.0.txt`.

## Verified gates

- `windows-cpu-only` CTest **14/14**, `windows-release` CTest **15/15**, exit 0.
- `DOC_CONSISTENCY_PASS version=13.0.0`, `VERSION_MANIFEST_PASS`, `SECRET_SCAN_PASS (651 files)`, `git diff --check` exit 0.
- 8-kernel CPU/Vulkan benchmarks with 30 reps + 5 warmups in `docs/v12/evidence/`; CUDA FP32 parity on P4 in `docs/v11.3/evidence/cuda-probe.json`.
- Cloud: Vercel deployment `dpl_FPM8eZviHG5hupxfntjq3V7of2Jn` **READY**, alias `hcsuda-webgpu-demo.vercel.app`, built from the release commit. Demo only — not the native runtime.

## Honest limitations

- Installers are **unsigned** (A1): SHA-256 only, no Authenticode claim, no self-signed certificate. SignPath preparation is a plan, not a shipped signature.
- No clean-VM install (A2), no physical Intel/phone QA (A3). NVIDIA Tesla P4 and Quadro P400 were measured locally.
- B-007 (Vulkan full-model/9B) remains halted; B-006 WSL path infrastructure remains 81/1.
- No diffusion model was trained: the train skeleton is fixture-only and refuses the 8 GiB P4 with `GPU_BUDGET` (≥18 GiB required). No GGUF/ONNX conversion was executed; only the manifest was validated.
- Mobile connectors, Studio deep-link/tray/auto-update and production signing are documented blockers in `docs/v13/FAILURES.md` — not claimed as features.
- No abliterated models, no download without visible owner consent, no CUDA-13 on Pascal, no bf16/FP8 hardware claim.

*Made with love by HCSMedia & timfromhcs.*
