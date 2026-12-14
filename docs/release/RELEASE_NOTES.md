# HCSUDA 17.0.2 - release notes

## V45 patch release (2026-12-14)

- Long cosine-schedule slice training: held-out NLL **0.981602** (new best, HF `v45/adapter.pt`).
- Backend wiring: `/api/v1/rsi/status` now surfaces measured training metrics; Studio Train tab displays them.
- Mobile A11y: 48dp touch targets + content descriptions (AVD-verified).
- Installer asset is Authenticode-signed after the workflow build (self-signed `CN=HCSUDA Self-Built`, untrusted chain). Final hashes (download-verified 2026-12-14):
  `HCSUDA-Setup-x64.exe` `20788e1b0b075010fc287cdc03362a462a46cf443a2cb9bea913a00cca269539`;
  `hcsuda-17.0.2-py3-none-any.whl` `16e2199d1a926342f37164343a24e8f6c6cebd16bff8760757578ba94f6e060c`;
  `sbom.json` `ce6b435d60f7e41015bdaecc00c078971ee6d389522f073dda40e8eea4f7c7af`.

## V39 patch release (2026-12-14) — v17.0.1

- Agent terminal tools in SHWTY (df/date/uname allowlist, AVD-proven), signing script
  (`scripts/sign_release.ps1`, self-signed chain — see SIGNING_OPTIONS), new LoRA-30
  training uploaded to Hugging Face (`v39/lora30/`), Docker-GPU driver finding documented.
- The installer asset of this release is Authenticode-signed after the workflow build
  (self-signed CN=HCSUDA Self-Built; status/hash recorded in `docs/STATUS_CURRENT.md`).

## V37 unified release (2026-12-14) — v17.0.0

- Self-healing consolidation of V28–V37: Rust hosted-CI link fix (Ubuntu `ffi_smoke`),
  Studio beginner "Get Started" flow + live MCP tools, Android adaptive icon +
  in-app HuggingFace model downloader (pinned dQwen), own measured training
  (held-out NLL 3.462565 → 1.128787, HF slice adapter `v36/adapter.pt`),
  GGUF conversion of dQwen (F16 + Q8_0, verified with `hcsgguf`), PTX coverage ledger.
- Final asset hashes (download-verified 2026-12-14 against `SHA256SUMS.txt`):
  `HCSUDA-Setup-x64.exe` `fa0a5c4f96e020a6ca216530cb0f0924314228a2572eb9dc745315283fea8c31`;
  `hcsuda-17.0.0-py3-none-any.whl` `67fba77ed6a8395c7e3a8ef24bb9e47e606c9cb56eda0f2dbc5d9971d4c8cd43`;
  `sbom.json` `89aec303baf7fd9d73b80d35682d0c69801beda46eeb9cdce61dd8165b75aac3`.
  Unsigned installer (A1 remains open) — the checksum is the verification mechanism.

## Historical: v16.0.2

**Published stable release `v16.0.2` hardened Linux CI patch** — published 2026-12-10, commit `73774cbe66a3cb5188e4638e5c9b670db1f57720`, `prerelease:false`, [release](https://github.com/timfromhcs/HCSUDA/releases/tag/v16.0.2). Hosted CI run `48651425614` completed with `conclusion=success`. Previous stable: `v16.0.1` (`a415c53`).

## V29 Linux CI patch

- `.github/workflows/ci.yml`: Linux toolchain step now uses the preinstalled `cmake`, `ninja` and `g++` on GitHub runners and only falls back to `apt-get` when a tool is missing. This fixes `E: Unable to locate package cmake` on the hosted Ubuntu runner.
- Windows CI no longer needs torch for the synthetic diffusion runtime test (v16.0.1 patch).
- Hosted CI for the release commit succeeded for both `windows-tests` and `linux-cpu` (run `48651425614`).

Final asset hashes from this tree:

| Asset | SHA-256 |
|---|---|
| `HCSUDA-v16.0.2-Setup-x64-MinGW-VulkanCPU.exe` | `796ebd9e56aca8255c8646b3563f61e9a3ef3d0393a94613a1b77b5f973770e4` |
| `hcsuda-16.0.2-py3-none-any.whl` | `764dbeb5cc12f0994c6edaaf6b2ddf0327cb64a851311f4e2502bb84df58f732` |
| `SHA256SUMS-v16.0.2.txt` | generated from the two final binaries above |

## Historical: v16.0.1

- Fixed hosted CI failure of `hcs_dlm_runtime_train`: the runner has no `torch`, so the script now uses a stdlib-only synthetic masked-diffusion optimiser (`python-stdlib` backend), while retaining the torch-CPU path where available.
- `hcs_dlm_runtime_train_test.py` accepts both backends and still enforces finite/decreasing loss, checksum identity, `synthetic:true`, `promoted:false` and no remote fields.
- Verified locally with `HCS_DLM_RUNTIME_FORCE_STDLIB=1` and CTest 19/19; the fix was confirmed green in hosted CI for the subsequent v16.0.2 release.

Final assets from this tree:

| Asset | SHA-256 |
|---|---|
| `HCSUDA-v16.0.1-Setup-x64-MinGW-VulkanCPU.exe` | `cddd6d3bbf0953c3869cf69d5b883a3d0fd4f90edefea9364f5a33e810ae3085` |
| `hcsuda-16.0.1-py3-none-any.whl` | `f9ffe9846d064a96af2f031360faad1bc52da49e5fe221e87e834404dd06721b` |
| `SHA256SUMS-v16.0.1.txt` | generated from the two final binaries above |

## Historical: v16.0.0

## V28 additions (built and measured on the final tree)

- Synthetic CPU diffusion training runtime test with a real optimizer step and checkpoint identity, no model download and no Vulkan full-model run.
- Local SWE-bench-shaped and Agent-Bench v2 harnesses with `run_id`, F2P/P2P grading, partial credit, gold oracle, protected replay and persisted trajectories; explicitly not comparable to hosted benchmarks.
- Hardened release gates including a repeat-build hash comparison, SHA256SUMS, main/tag equality and cloud alias verification.

Historical v15.0.0 asset hashes are kept in `docs/v27/*` and below; new v16 assets are recorded here from the final build:

| Asset | SHA-256 |
|---|---|
| `HCSUDA-v16.0.0-Setup-x64-MinGW-VulkanCPU.exe` | `7b971527036ca309b9284c25debf2027fe85acc100ae2eb17066302226535ba9` |
| `hcsuda-16.0.0-py3-none-any.whl` | `cd765dbb621b16a79dc967357ffe056f6c5897875ce953a717154b0b3e9a0c38` |
| `SHA256SUMS-v16.0.0.txt` | generated from the two final binaries above |

## Historical: v15.0.0

Published assets (build from `build/mingw-cpu`, single installer containing CPU + Vulkan backends; no separate MSVC variants because `cl` is unavailable in this session):

| Asset | SHA-256 |
|---|---|
| `HCSUDA-v15.0.0-Setup-x64-MinGW-VulkanCPU.exe` | `916d00d53caacf5c4f1354347cbeeee3d6514cf515e4e8ed122b9276d8d78109` |
| `hcsuda-15.0.0-py3-none-any.whl` | `040461f3991846cea13b376418918f63058fd2af99338bba9816be89aa224830` |
| `SHA256SUMS-v15.0.0.txt` | generated from the two final binaries above |

## V27 additions (built and measured on the final tree)

- V27 masterplan, reconciliation of stale SHAs/version drift, Rust/CUDA port extension, perfect-visual capture and ARIA proofs, fresh benchmarks, SEO fields and README proof are recorded in `docs/v27/*`.
- No claim in this section is valid before `G-LOCAL`, `G-RELEASE`, `G-MAIN` and `G-CLOUD` pass with commands and exit codes.

## Historical: v14.0.0

## What is in this release

- **Agentic foundation (v13):** Hugging Face client with `HF_TOKEN`/stdin token policy (never in argv/URL), GGUF/ONNX conversion pipeline manifest, dQwen/diffusion LoRA training skeleton, and a shared Desktop/Mobile agent core with goal/resume, budget, `Allow/Ask/Deny` tool policy and a Two-Plane gate. Selftests: 10/10, 10/10, 5/5, 10/10.
- **Stable runtime base (v12):** MSVC builds, real benchmarks on CPU and Vulkan P400 with GPU timestamp, memory budget ledger, real CUDA FP32 proof on Tesla P4.
- **Serving/UI (v11–v12):** `hcsdllm` OpenAI-compatible facade with scoped `read`/`inference`/`admin` tokens, `plan/dryRun` admission, job cancel, thermal guard, self-contained same-origin denoise canvas; `hcsbridge-rest` uses the same role vocabulary.
- **Studio + Mobile:** embedded vanilla `GET /ui/` with dark/light tokens, a11y, i18n, model-hub download/cancel; SHWTY Mobile headless-built debug-signed APK remains in the repo. Full mobile overhaul design is in `docs/v13/DESIGN.md`, **not** shipped here.
- **Docs:** V25.3 self-healing masterplan, v11/v12 stable plans, v13 agentic masterplan, known limitations, proof index, release history.

## Artifacts

| File | SHA-256 |
|---|---|
| `HCSUDA-v14.0.0-Setup-x64-CPU.exe` | `3b9b8b77033d62060ada54f4a8eae97366a282a6cdd04e02470a55468f2411f7` |
| `HCSUDA-v14.0.0-Setup-x64-Vulkan.exe` | `7f5ec58199fc69654cbbb4b705a59f3af5cb11b42e8a2620fa1117b2fe406838` |
| `hcsuda-14.0.0-py3-none-any.whl` | `6831f75073c2c8b542ee2a266ed33ea0c4498602c123e9199f0a949ad57bea62` |

Plus per-artifact `.sha256` sidecars and `SHA256SUMS-v14.0.0.txt`.

## Verified gates

- `windows-cpu-only` CTest **14/14**, `windows-release` CTest **15/15**, exit 0.
- `DOC_CONSISTENCY_PASS version=14.0.0`, `VERSION_MANIFEST_PASS`, `SECRET_SCAN_PASS (651 files)`, `git diff --check` exit 0.
- 8-kernel CPU/Vulkan benchmarks with 30 reps + 5 warmups in `docs/v12/evidence/`; CUDA FP32 parity on P4 in `docs/v11.3/evidence/cuda-probe.json`.
- Cloud: Vercel deployment `pending-v14.0.0-cloud` **READY**, alias `hcsuda-webgpu-demo.vercel.app`, built from the release commit. Demo only — not the native runtime.

## Honest limitations

- Installers are **unsigned** (A1): SHA-256 only, no Authenticode claim, no self-signed certificate. SignPath preparation is a plan, not a shipped signature.
- No clean-VM install (A2), no physical Intel/phone QA (A3). NVIDIA Tesla P4 and Quadro P400 were measured locally.
- B-007 (Vulkan full-model/9B) remains halted; B-006 WSL path infrastructure remains 81/1.
- No diffusion model was trained: the train skeleton is fixture-only and refuses the 8 GiB P4 with `GPU_BUDGET` (≥18 GiB required). No GGUF/ONNX conversion was executed; only the manifest was validated.
- Mobile connectors, Studio deep-link/tray/auto-update and production signing are documented blockers in `docs/v13/FAILURES.md` — not claimed as features.
- No abliterated models, no download without visible owner consent, no CUDA-13 on Pascal, no bf16/FP8 hardware claim.

*Made with love by HCSMedia & timfromhcs.*
