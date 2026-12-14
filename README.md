<div align="center">

# HCSUDA

HCSUDA is a local-first Vulkan and CPU compute runtime with an HCSIR compiler, a Studio cockpit and an Android companion for on-device AI tools.

### HCS Unified Compute Runtime · `v17.0.2` (hardened stable, published) · `SHWTY Mobile`

**Portable Vulkan 1.4 & CPU AVX2/FMA compute runtime · HCSIR compiler · CUDA-source migration · local AI cockpit & Android companion**

*Made with love by HCSMedia & timfromhcs*

[![Release](https://img.shields.io/github/v/release/timfromhcs/HCSUDA?label=release&color=00d4ff)](https://github.com/timfromhcs/HCSUDA/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Windows%2011%20x64-Vulkan%201.4%20%7C%20CPU%20AVX2-blueviolet)](#architecture)
[![CTest](https://img.shields.io/badge/CTest-281%20C%2B%2B%20tests-brightgreen)](docs/TEST_MATRIX.md)
[![CI](https://img.shields.io/github/actions/workflow/status/timfromhcs/HCSUDA/ci.yml?branch=main&label=CI)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)

[Quick Start](#quick-start) · [Architecture](#architecture) · [Benchmarks](#measured-benchmarks) · [Current status](#current-status) · [Documentation](#documentation)

</div>

---

**HCSUDA** is an independent, **user-mode** Vulkan/CPU compute runtime with an HCSIR compiler, a
tested **CUDA-source migration** path, a local **AI & Agent IDE cockpit** (Studio), and an Android
companion app (**SHWTY Mobile**). It ships as dual Windows single-file installers, a pure-Python
wheel, and a headless-built APK.

### Visual proof (current, 2026-12-14)

![HCSUDA Studio Get Started panel after PC check](docs/screenshots/v30s/studio-getstarted-final.png)
*Studio "Get Started" flow after clicking "Check my PC" — browser viewport from the local loopback server; the check actually runs (result text in-page).*

![HCSUDA Studio MCP live tools table](docs/screenshots/v30s/studio-mcp-live.png)
*Studio MCP tab with the live `tools/list` table (12 tools) — loaded from the running server, not a static mock.*

![SHWTY Mobile in Android emulator](docs/screenshots/v30s/shwty-avd-main.png)
*SHWTY Mobile on the `hcsuda_v26` Android emulator — adaptive-icon header build, ONNX engine loaded.*

![SHWTY Mobile model download dialog in emulator](docs/screenshots/v30s/shwty-avd-models.png)
*In-app model dialog (Android emulator): consent text, pinned dQwen entry, Hugging Face search.*

Shot list with SHA-256 prefixes and capture protocol: [`docs/v30s/SCREENSHOTS.md`](docs/v30s/SCREENSHOTS.md).
Older studio captures remain under `docs/screenshots/v27/` and are labelled historical there.

> [!IMPORTANT]
> **Truthful Compatibility & Non-Affiliation Notice**
> HCSUDA is an independent **user-mode** compute runtime built on top of standard Vulkan ICDs and a
> CPU fallback. It does **not** install or replace kernel-mode GPU drivers (`vulkan-1.dll`,
> `nvcuda.dll`, or vendor drivers), and it is **not** a universal CUDA binary (`CUBIN`/`SASS`)
> emulator. CUDA is a trademark of NVIDIA Corporation; HCSUDA is not affiliated with or endorsed by
> NVIDIA, AMD, or Khronos. See [Known Limitations](docs/KNOWN_LIMITATIONS.md) and the
> [CUDA Compatibility Matrix](docs/compatibility/cuda-api-matrix.md) for exact support tiers.

---

## Table of Contents

- [V28/V29 Self-Healing Loop](#v28v29-self-healing-loop)
- [Current status](#current-status)
- [Historical highlights](#historical-highlights)
- [V26/V27 Self-Healing Loop (historical)](#v26v27-self-healing-loop-historical)
- [Core Capabilities](#core-capabilities)
- [Architecture](#architecture)
- [Measured Benchmarks](#measured-benchmarks)
- [Quick Start](#quick-start)
- [CLI Tools & Developer Interfaces](#cli-tools--developer-interfaces)
- [Verification & Release Artifacts](#verification--release-artifacts)
- [Documentation](#documentation)
- [External Boundaries & License](#external-boundaries--license)

---

## V28/V29 Self-Healing Loop

The current engineering record is [`docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md`](docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md) with the patch controller [`docs/v29/STATUS.md`](docs/v29/STATUS.md).
V28 added a synthetic CPU diffusion training runtime test, local SWE-bench-shaped and Agent-Bench v2 harnesses, and a repeat-build proof; V29 fixed two hosted-CI failures. The published result is **v17.0.0 hardened stable** at commit `73774cb`. One bounded package runs at a time; three evidence-backed repairs per failure, then a precise blocker. `SKIP` is never `PASS`.

| V28/V29 package | What is real | Proof |
|---|---|---|
| Diffusion training runtime | Tiny seeded CPU masked-diffusion model, real optimizer step, loss 3.392 → 2.144 (stdlib backend) or 3.537 → 0.442 (torch backend), checkpoint SHA + reload delta 0 | [`docs/v28/TRAINING_PROOF.md`](docs/v28/TRAINING_PROOF.md) |
| SWE-local | `predictions.jsonl`, fresh `run_id`, F2P/P2P grading, gold oracle, partial credit, persisted trajectories — 3 fixtures, gold 3/3 resolved, no-op 0/3 | [`docs/v28/BENCH_PROOF.md`](docs/v28/BENCH_PROOF.md) |
| Agent-Bench v2 | weighted sub-checks, partial credit, protected case 3× replay, two-plane digest, `promoted:false` | [`docs/v28/BENCH_PROOF.md`](docs/v28/BENCH_PROOF.md) |
| Hosted CI patches | Windows: torch-free stdlib fallback; Linux: preinstalled cmake/ninja/g++ instead of failing apt install | CI run `48651425614` **success** · [`docs/v29/EVIDENCE_INDEX.md`](docs/v29/EVIDENCE_INDEX.md) |
| Hardened release | Repeat installer hash `796ebd9e…`, 5 verified assets + SHA256SUMS, tag `v16.0.2` pointing to `73774cb` on `main`, cloud alias from that release commit | [`docs/v29/RELEASE.md`](docs/v29/RELEASE.md) |

This documentation-only update was committed **after** the release; it changes no code and the tag still points to `73774cb`.

These local benchmarks are explicitly **not comparable** to hosted SWE-bench, Terminal-Bench or τ-bench. No pretrained model was trained or downloaded; B-007 remains halted.

### V29 platform work (development ledger — not a published release)

The published stable release remains **v17.0.0** at `73774cb`; the repository version gates still assert 17.0.0. The V29 platform contract (`AGENTS_HCSUDA_V29.md`, §15 amendment) is tracked in `docs/v30/*`. Development artifacts built from it carry a `17.0.0` identity — for example `artifacts/SHWTY-Mobile-v17.0.0.apk` (debug-signed, versionCode 170000, SHA-256 `fdee52a5fb407191…`), installed and selftested in the Android VM — but this is **not** a published release, tag or cloud deployment. Verified: pinned HuggingFace revision/SHA handling with the token moved off the command line, a bounded app-private shell in the Android VM (explicitly **not** Termux and not root), a foreground service with start/stop controls, chunked SSE with threads and tool cards, a `GET /api/v1/skills` registry (OpenAPI 47/47), raw process-restart mobile benchmarks with thermal state, and owner-selectable SVG brand marks. Evidence: [`docs/v30/STATUS.md`](docs/v30/STATUS.md), [`docs/v30/GATES.md`](docs/v30/GATES.md), [`docs/v30/EVIDENCE_INDEX.md`](docs/v30/EVIDENCE_INDEX.md), [`docs/v30/MOBILE_BENCHMARKS.md`](docs/v30/MOBILE_BENCHMARKS.md). Screenshots: [`shwty-selftest.png`](docs/screenshots/v30/shwty-selftest.png), [`shwty-service.png`](docs/screenshots/v30/shwty-service.png), [`studio-agent-stream.png`](docs/screenshots/v30/studio-agent-stream.png). Official Termux embedding still needs an owner licence/ADR, and any tag/release/cloud publication needs explicit owner confirmation; B-007 remains halted.

### V31 platform plan (development ledger)

`AGENTS_HCSUDA_V31.md` (306 lines) extends the platform work with Android/Qwen training lanes, a Codex-class Studio, offline-first app UX, CUDA→Rust parity and research ledgers. Ledger: [`docs/v31/STATUS.md`](docs/v31/STATUS.md). Evidence: [`docs/v31/FINAL_GATES.md`](docs/v31/FINAL_GATES.md), [`docs/v31/EVIDENCE_INDEX.md`](docs/v31/EVIDENCE_INDEX.md). Research status is recorded with explicit caveats in [`docs/v31/research/ELLIPTIC_CURVE.md`](docs/v31/research/ELLIPTIC_CURVE.md), [`SHA256_STATUS.md`](docs/v31/research/SHA256_STATUS.md) and [`AI_MATH_LEAN.md`](docs/v31/research/AI_MATH_LEAN.md): **no SHA-256/ECDLP break and no settled AI-math proof is claimed.** Owner blockers are listed in [`docs/v31/RELEASE.md`](docs/v31/RELEASE.md).

### V32 consented diffusion loop (development ledger)

`AGENTS_HCSUDA_V32.md` (357 lines) defines a typed state-bound self-healing loop. Ledger: [`docs/v32/STATUS.md`](docs/v32/STATUS.md); evidence: [`docs/v32/EVIDENCE_INDEX.md`](docs/v32/EVIDENCE_INDEX.md); receipts: [`docs/v32/RECEIPTS.md`](docs/v32/RECEIPTS.md). With owner consent, the dQwen3.5-0.8B-Base student was downloaded and SHA-verified, a bounded real-weight diffusion micro-step was trained, steps **64→32→16→8** were swept with a pre-registered 5% tolerance (selected: **64**, because only 64 stayed within tolerance; all four step counts scored 1.0 for schema/tool/EN/DE on toy fixtures), and a toy-fixture benchmark plus an allowlisted JSON-schema tool-call contract were measured. A bilingual model card with the exact metrics was published to https://huggingface.co/timfromhcs/hcsuda-dqwen3.5-0.8B-dlm together with `metrics.json`, `benchmark.json` and `reproduction.json` — **this is a documented bounded toy-fixture experiment, not a good or complete diffusion LLM**. The binary checkpoint was not uploaded (HF CLI unauthenticated / MCP base64 rejected); see [`docs/v32/RELEASE.md`](docs/v32/RELEASE.md). A viewable screenshot gallery is at [`docs/v32/SCREENSHOTS.html`](docs/v32/SCREENSHOTS.html). No Git push/tag/release and no stable or quality claim.

### V26/V27 Self-Healing Loop (historical)

V27 was the previous contract; its ledger is historical evidence after v16.0.2. It reconciled stale SHAs, added `sm_61` PTX parity, six visual proofs, SEO metadata, Rust/MSVC/MinGW gates and the v15.0.0 release.

### What V27 changes in the code

| Area | Real change | Proof |
|---|---|---|
| Version identity | 17.0.0 in CMake, header, Python, Rust, SBOM and CITATION; patch for Linux CI toolchain | `VERSION_MANIFEST_PASS base=17.0.0` |
| Rust/CUDA port | `sm_61` added to the Rust and C++ PTX target allowlists; integer PTX opcodes now fail closed instead of being emitted as `f32` IR; real version getter and program/kernel forwarders in the C ABI shim | `cargo test --workspace`, `cargo fmt -- --check`, `cargo clippy --workspace --all-targets`, MinGW CTest |
| Visual truth | Six current screenshots, three accessibility snapshots, committed deterministic capture contract and shot list; light theme, tablet viewport and reduced motion now have proof | [`docs/v27/VISUAL_QA.md`](docs/v27/VISUAL_QA.md) |
| CTest truth | UI tests print `SKIP:` and CTest now reports them as Skipped rather than Passed | `SKIP_REGULAR_EXPRESSION "SKIP:"` on all five UI tests |
| Benchmarks | Fresh 30-repetition/5-warm-up raw JSON for Quadro P400 Vulkan and Xeon CPU | [`docs/v27/BENCHMARK_PROOF.md`](docs/v27/BENCHMARK_PROOF.md) |
| SEO | GitHub description (111 chars), homepage alias and 20 topics set and verified live; favicon + OG meta in Studio and the WebGPU demo; 1280×640 social preview image | [`docs/v27/SEO.md`](docs/v27/SEO.md) |

### Rust/CUDA port details

The Rust workspace has five crates and no external dependencies. V27 keeps that property: no
`cudarc`, `cuda-oxide` or `cutile-rs` dependency was imported, because supply-chain rules require
an exact pin, licence review and SBOM entry, and the web research only establishes these as
reference architectures. The port extension is therefore additive and offline:

- `crates/hcsuda-ptx/src/lib.rs` and `src/translation/ptx_experimental/ptx_import.cpp` accept
  `.target sm_61` while still rejecting `sm_60` and unknown targets.
- Three integer opcodes (`add.s32`, `mul.lo.s32`, `mad.lo.s32`) were previously lowered to `f32`
  IR with `f32` parameters. That was a parity misrepresentation; they now return
  `unsupported PTX opcode` in both languages, with positive and negative tests.
- `src/core/shim/exports.c` forwards `hcsShimGetVersionString` and `hcsShimGetApiVersion`;
  `hcsuda-rt::api_version_string()` returns the real C ABI version instead of a placeholder.
  Program/kernel creation forwarders were added to the shim as well.
- `cudaLaunchKernel` and the always-success CUDA runtime stubs remain explicitly **BLOCKED**
  in [`docs/v27/FAILURES.md`](docs/v27/FAILURES.md) R-03: a dispatch mapping plus negative tests
  are required, and B-007 forbids machine-risking GPU runs.

### Reproduce the core gates

```powershell
git rev-parse HEAD origin/main
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-version-manifest.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-doc-consistency.ps1
$env:PATH = "C:\Users\t666m\.cargo\bin;C:\msys64\mingw64\bin;D:\HCSUDA\build\mingw-cpu;" + $env:PATH
$env:RUSTUP_TOOLCHAIN = "stable-x86_64-pc-windows-gnu"
$env:HCSUDA_SHIM_PATH = "D:\HCSUDA\build\mingw-cpu\libhcsuda_shim.dll"
$env:RUSTFLAGS = "-L native=D:\HCSUDA\build\mingw-cpu"
cargo test --workspace
cargo fmt -- --check
cargo clippy --workspace --all-targets -- -D warnings
cmake --build D:\HCSUDA\build\mingw-cpu --parallel 4
ctest --test-dir D:\HCSUDA\build\mingw-cpu --output-on-failure
```

The GNU Rust target is used locally because the MSVC-hosted test binary needs a Visual C++
runtime that is not installed on this machine; this is an environment fact, not a CUDA claim.
The C++ runtime tests are unchanged in scope and the Windows CI definitions remain in
[`.github/workflows/ci.yml`](.github/workflows/ci.yml).

### Hard-gate order

`G-REC` → `G-RUST` → `G-VISUAL` → `G-BENCH` → `G-LOCAL` → `G-README` → `G-VERSION` →
`G-RELEASE` → `G-MAIN` → `G-CLOUD` → `G-HONESTY`. A tag is created only after the local build
and README gates; a cloud claim needs the alias deployment to match the release commit and an
HTTP 200 fetch. The live ledger is [`docs/v27/GATES.md`](docs/v27/GATES.md).

### Honest boundaries of V27

No trained or promoted DLM, no 9B conversion, no Vision DLM, no Vulkan full-model run (B-007),
no CUDA kernel binary/CUBIN/SASS, no model download, no training run, no Authenticode signature,
no clean-VM run, no physical-phone QA, and no claim that a browser viewport screenshot is an
Android screenshot. The Android VM screenshots in `docs/screenshots/v26/` show AOSP system UI
only because no SHWTY APK was rebuilt in these work items.

---

## V33–V37 unified work (2026-12-14)

Ledgers: [`docs/v30s/`](docs/v30s/STATUS.md) · [`docs/v34/`](docs/v34/STATUS.md) · [`docs/v35/`](docs/v35/GGUF_PIPELINE.md) · [`docs/v36/`](docs/v36/TRAINING_RESULT.md) · [`docs/v37/`](docs/v37/TRAINING_RESULT.md). Plans: `AGENTS_HCSUDA_V30.md` … `AGENTS_HCSUDA_V37.md` (V37 consolidates all).

- **Beginner UX:** Studio **Get Started** (check PC → pick model → confirmed SHA-verified download), HCSUDA logo + favicon, dense "compact" IDE density; Android adaptive icon + `strings.xml`, in-app model dialog with Hugging Face search and pinned dQwen entry. Installer shows a disclosure dialog (footprint/destination) unless `/q` silent mode is used, and ships the brand icon for shortcuts.
- **Own training (measured):** bounded real-weight diffusion slice training — held-out NLL 3.462565 → **1.128787** (V36, best). Full-model LoRA loop proven on the custom `DiffuQwen35` backbone (loss 9.0437 → 9.0116 over 3 steps, fixture batch). Masked post-training of AR weights: held-out 8.867 → 7.910, reload delta 0. Generation-2 self-distillation was measured *worse* (1.373048) and is **not** published — numbers stay honest ([V37 result](docs/v37/TRAINING_RESULT.md)).
- **Published custom model:** [`timfromhcs/hcsuda-dqwen3.5-0.8B-dlm`](https://huggingface.co/timfromhcs/hcsuda-dqwen3.5-0.8B-dlm) — slice adapter + metrics under `v36/` (read-back verified). Toy-fixture bounds are written in the model card; this is a bounded experiment, not a general diffusion LLM. Base weights stay at their pinned upstream repo (consent manifest in `docs/v32/CONSENT.md`); no weights are bundled in Git, the installer, or the APK.
- **GGUF pipeline:** dQwen base weights converted with pinned llama.cpp (recorded 2-line local alias patch) to F16 (1.52 GB) and Q8_0 (812 MB), both verified with `hcsgguf` — see [`docs/v35/GGUF_PIPELINE.md`](docs/v35/GGUF_PIPELINE.md). Note honestly: GGUF/llama.cpp carries the weights as a text architecture; diffusion sampling is not part of that runtime.
- **CUDA lane:** Tesla P4 (cc 6.1) probed user-mode only — matmul FP32 diff vs CPU ≤ 3.81e-05, `sm_61` PTX allowlisted in C++ and Rust ([probe](docs/v34/CUDA_RE_PROBE.md), [coverage](docs/v35/PTX_COVERAGE.md)). CUDA 13 dropped offline compilation below `sm_75`; our PTX→HCSIR→Vulkan path is the durable tactic. Docker runs CPU containers here; GPU passthrough currently fails in NVML detection (documented blocker, `Dockerfile.lkm` ships the lane).

## V44 formats + from-scratch training (2026-12-14)

- **GGUF ↔ ONNX roundtrip (measured):** GGUF→ONNX weight container (284 tensors, ONNX checker PASS) and back to GGUF with 0.0 sample diffs — honest container conversion, not an executable graph ([ledger](docs/v44/STATUS.md), scripts `scripts/hcs_v44_gguf_to_onnx.py` / `scripts/hcs_v44_onnx_to_gguf.py`). Safetensors→GGUF remains the V35 pinned path.
- **Train-from-scratch (suite):** dense 5.7437→2.9139 and MoE 5.7016→2.7802 loss over 300 steps on a teacher corpus built from this repo's docs (`docs/v44/teacher_corpus.txt`) — pipeline proof at toy scale, not a 1B claim (extrapolation in `docs/v37/MOE_1B_HOCHRECHNUNG.md`).
- **GUI progress verified live:** Studio Train tab RSI canvas fed by real `/api/v1/rsi/status` values (browser-verified), fresh viewport matrix in `docs/screenshots/v40/`.
- **One-command local bench battery:** `python -B scripts/hcs_v44_bench_all.py` → SWE-real-bugs + V32-DLM + RSI + WASM all PASS (`docs/v44/BENCHMARKS.md`).

## V42/V43 modernization + training-to-good (2026-12-14)

- **Studio GUI:** fluid typography (`clamp()`), visible `:focus-visible` rings, sticky blur appbar, reduced-motion-safe hover/scroll — verified by a fresh headless viewport matrix (`scripts/capture_headless.py`, 6 shots in `docs/screenshots/v40/`) and green UI tests.
- **Teacher skill:** new agent skill `hcsuda-trainer-teacher` (`skills/hcsuda-trainer-teacher/SKILL.md`) — generate fixtures as teacher, train bounded slice/LoRA/post-training students, publish only measured improvements. Registry: 3 skills, gate green.
- **Trained until good (measured):** LoRA long run with plateau stop — held-out pattern loss **11.036 → 6.158** (best 6.100 @ step 125), adapter published at [`timfromhcs/hcsuda-dqwen3.5-0.8B-dlm` → `v43/lora_long/`](https://huggingface.co/timfromhcs/hcsuda-dqwen3.5-0.8B-dlm/tree/main/v43/lora_long). Slice LR sweep confirms lr 0.4 / NLL 1.128787 remains the slice best (0.05→2.80, 0.2→1.55, gen4 0.1→1.19 — all measured, none published).
- **SWE-bench (local-shaped, not hosted-comparable):** extended with 3 real-repo-bug fixtures (remote-resource check, resume offset, version drift) — gold resolves 3/3, no-op 0/3 (`scripts/hcs_v43_swe_realbugs.py`). RSI harnesses pass with `promotion:false`.
- Ledgers: [`docs/v42/`](docs/v42/STATUS.md) · [`docs/v43/STATUS.md`](docs/v43/STATUS.md).

## V45 long training + backend wiring (2026-12-14)

- **Slice long run (cosine LR):** 2000 iterations, held-out NLL 3.462565 → **0.981602** — new published best ([HF `v45/adapter.pt`](https://huggingface.co/timfromhcs/hcsuda-dqwen3.5-0.8B-dlm/tree/main/v45), read-back verified). LoRA resume at half LR plateaued worse (6.158 → 6.197) and was not published — the V43 LoRA remains best.
- **Backend on par:** `/api/v1/rsi/status` now surfaces the latest measured trainingsmetriken (`training.slice_heldout_nll`, `training.lora_heldout_loss`) read live from `artifacts/` (fail-closed: fields omitted when absent, promotion remains `false`); the Studio Train tab displays them (browser-verified).
- **Mobile GUI:** 48dp touch targets + content descriptions on chips/Modelle/Send (Material A11y baseline), AVD-verified in this cycle.
- **Release 17.0.2** follows this section's merge (bump → tag → signed installer → verified sums).

## Current status

**Published stable release: `v17.0.1`** (2026-12-14, signed installer `18814d56…` self-signed/untrusted chain, wheel `fa6691b6…`, all download-verified; see `docs/STATUS_CURRENT.md`). **v17.0.2** (this tree) adds the long-training + backend-wiring work; its tag follows this PR's merge.
Hosted CI: latest `main` failure run `48660157365` (Rust-Ubuntu link) is **fixed and green** on PR #7 (run `49284021452`, all 11 jobs pass, incl. Rust windows-2022 + ubuntu).
Cloud: Vercel alias `hcsuda-webgpu-demo.vercel.app` HTTP 200 (standalone WebGPU/WASM demo, not the native runtime).
Native build: MSVC `windows-release` CTest **23/23 targets**, `hcs_tests` 281 passed / 4 skipped / 0 failed (2026-12-14).
Authoritative state: [`docs/STATUS_CURRENT.md`](docs/STATUS_CURRENT.md) · [`docs/v30s/STATUS.md`](docs/v30s/STATUS.md) · [`docs/v37/STATUS.md`](docs/v37/STATUS.md) · [`docs/release/RELEASE_HISTORY.md`](docs/release/RELEASE_HISTORY.md).

Still open and **not** claimed as done: unsigned installers (A1), no clean-VM run (A2), no physical Intel/phone QA (A3), B-007/B-006, R-03 `cudaLaunchKernel`, Q-NEW-01, Termux licence decision, Docker GPU passthrough (NVML detection on Tesla P4). See [`docs/v30s/FAILURES.md`](docs/v30s/FAILURES.md) and [`docs/KNOWN_LIMITATIONS.md`](docs/KNOWN_LIMITATIONS.md).

## Historical highlights (v14.0.0)

| Area | What is actually in v14.0.0 |
|---|---|
| **Agentic foundation** | HF client (10/10 selftests) with token from `HF_TOKEN`/stdin only; GGUF/ONNX conversion manifest (10/10); dQwen/diffusion LoRA train skeleton (5/5 fixture); shared Desktop/Mobile agent core (10/10) with goal/resume, budget, Allow/Ask/Deny and Two-Plane gate. |
| **Runtime proof** | MSVC `windows-cpu-only` 14/14 and `windows-release` 15/15; real 8-kernel benchmarks on CPU and Quadro P400 Vulkan with `gpu_timestamp`; Tesla P4 FP32 parity with torch cu126. |
| **Serving/UI** | `hcsdllm` OpenAI-compatible facade with scoped bearer roles, `plan/dryRun` admission, job cancel, thermal guard and same-origin denoise canvas; `hcsbridge-rest` shares the same roles. |
| **Design** | `docs/v13/DESIGN.md` defines Studio EXE and SHWTY Mobile tokens, embedded icon set, deep-link/tray/auto-update targets and approval UX. |
| **Honest boundaries** | No real training/conversion executed, no abliterated models, no mobile APK rebuild, no production signing in this release — see `docs/v13/FAILURES.md`. |

### Historical highlights (older releases, kept for provenance)

| Area | What changed (V10 highlights · V13 UI/UX · **V19 Rust port**) |
|---|---|
| **Rust compiler-frontend port (V19, new)** | Four new Rust crates mirror the verified CUDA-clone pipeline 1:1: `hcsuda-ir`, `hcsuda-trans`, `hcsuda-ptx`, `hcsuda-rt`. Rust GLSL lowering is **byte-identical** to the C++ oracle. 48 Rust tests + 252 C++ unit tests green. |
| **Studio UI redesign (V13, on `main`)** | Sticky app bar with live light/dark toggle, icon navigation rail, shared token palette. a11y `19 checks`, routes `9/9`, keyboard `40 focusables`, E2E `12 workflows`. |
| **SHWTY Mobile chat redesign (V13, on `main`)** | Modern on-device chat UI; emulator `SELFTEST_PASS`. |
| **UI/UX rounds V14–V16 (`10.1.0`)** | KPI tiles, skeleton/error states, accessible charts, density, transcript persistence, prefill/decode timing. |
| **SHWTY Mobile local chat (`rc.4`+)** | Pinned Apache-2.0 `SmolLM2-135M` ONNX model, fully local chat, RSI loop, tool commands. |
| **Desktop one-click use (`10.0.0`)** | Four user-scoped desktop shortcuts: Studio, Phone Connect, Doctor, Coder. |
| **Direct phone connection (`10.0.0`)** | LAN opt-in with 6-digit pairing code; loopback default. |
| **One-click self-test (`10.0.0`)** | Eight real REST endpoints → `SELFTEST_PASS`. |
| **Real-ESRGAN 4x ONNX (`hcsinfer`)** | Bounded ONNX super-resolution with fail-closed dimensions. |
| **SHWTY Mobile Vision→VLM→SSE & Voice** | Bounded frame intake, optional local VLM, Push-to-Talk STT. |
| **Silicon-Valley Studio UI/UX** | EN/DE/FR, theme toggle, responsive reflow 390–1440 px. |
| **Live animated Vulkan + CPU shaders** | `plasma_rgba_u32` with dispatch-time telemetry. |
| **Built-in Agent IDE** | Workspace tree, bounded tool runner, SSE agent stream. |
| **Train & RSI tab** | Visual pipeline + Self-Healing RSI Loop + merge selection. |
| **Dual installers + wheel + APK** | Vulkan/CPU installers, pure-Python wheel, debug-signed APK, each with SHA-256 + SBOM. |
| **Fresh raw benchmark evidence (`rc.3`)** | 5 warm-ups + 30 reps, chronological `samples_ms`, regenerated table. |
| **Honest evidence** | No claim without artifact; A1–A3 disclosed. |

---

## V26 Self-Healing Loop — historical contract

The contract was [`docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md`](docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md):
reconcile the ledgers, then one bounded Build → Test → Fix package at a time, with hard gates and no `SKIP → PASS`.
Its result: MinGW `hcs_unit` SIGSEGV fixed, full build exit 0, CTest 15/15 at that time, all doc/secret/version/bench/supply gates green. Superseded by V28/V29.

| Proof | Evidence |
|---|---|
| Android VM | [`docs/v26/VISUAL_QA.md`](docs/v26/VISUAL_QA.md) — real Android 35 AVD screenshots via `adb screencap`, plus Studio browser-viewport screenshots labelled truthfully (not Android VM) |
| Benchmarks | [`docs/v26/BENCHMARK_PROOF.md`](docs/v26/BENCHMARK_PROOF.md) — fresh 30-rep/5-warmup raw JSON for Quadro P400 Vulkan (24/24 verified) and Xeon CPU (18/24 verified, gaps recorded) |
| Gates / ledger | [`docs/v26/GATES.md`](docs/v26/GATES.md) · [`docs/v26/STATUS.md`](docs/v26/STATUS.md) |

The V25.3 loop below remains historical evidence; superseded counts and stale SHAs were reconciled in V26.

### Historical V25.3 Self-Healing Loop

The historical engineering contract is [`docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md`](docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md) — a bounded, evidence-gated
Observe → Choose → Hypothesize → Minimal diff → Verify → Record → Reflect loop. Its two-plane admission design keeps the evaluator, holdouts, safety checks,
budgets and audit log outside the loop's write surface; a candidate is rejected when it regresses a protected case even if it fixes its trigger.

Two new local-first components shipped with this plan:

| Component | Status | What it does |
|---|---|---|
| [`scripts/hcs_mem_budget.py`](scripts/hcs_mem_budget.py) | GREEN (12/12 selftests) | Fail-closed Memory Budget Ledger shared by CUDA/Vulkan/CPU. mmap is never resident RAM; `UNKNOWN` → `REJECT`; reduction order `gpu_layers → n_batch → ctx → stop`. |
| [`tools/hcsdllm`](tools/hcsdllm/) | GREEN (20/20 server selftests + 9/9 contract tests) | Local OpenAI-compatible dLLM facade on `127.0.0.1`, bearer token on **every** endpoint, `canvas_frame` SSE, job cancel, preflight + thermal guard, and a self-contained vanilla [denoise canvas](tools/hcsdllm/canvas_player.html) with scrub/replay. |

The fixture backend is explicitly `synthetic:true`, `supported:false`, `promoted:false` — it is a contract fixture, **not** a model. See
[`docs/v25/HCSDLLM_API.md`](docs/v25/HCSDLLM_API.md),
[`docs/v25/OPEN_QUESTIONS.md`](docs/v25/OPEN_QUESTIONS.md) and
[`docs/v25/STATUS.md`](docs/v25/STATUS.md) for live state, gates, blockers and next actions.

**Machine-scoped note:** a real CUDA lane is authorised only on the owner's Tesla P4 PC (CC 6.1, TCC, driver 582.78). The global "No fake CUDA" rule stays in force everywhere else. The current local build is MinGW CPU+Vulkan (CTest 19/19 with 3 explicit skips); MSVC builds are historical evidence on this machine and are not re-claimed here.

---

## Core Capabilities

- **Portable compute runtime (`HCS-Core`):** stable C ABI (`include/hcsuda/hcsuda.h`) and C++20 API with `hcsDevice`, `hcsContext`, `hcsBuffer`, `hcsFlow`, `hcsEvent`, `hcsKernel`, `hcsGraph`, and HCSIR → GLSL → SPIR-V lowering (`hcscc`).
- **UMA-aware memory:** queries `VK_EXT_memory_budget`, enforces a cap, never overcommits integrated GPU/system memory.
- **CUDA-source migration (`hcsport`):** translates a tested CUDA C++ subset and fails closed on unsupported constructs.
- **Local AI stack:** adapters around pinned external tools plus LoRA training/merge utilities.
- **Developer bridges:** loopback-authenticated REST API (OpenAPI 3.1) and a local MCP server (stdio JSON-RPC).

---

## Architecture

```mermaid
flowchart TB
    UI["Studio Cockpit & CLI · SHWTY Mobile · hcsdllm"]
    BRIDGE["Local Service & Bridges<br/>HCSBridge REST · HCSBridge MCP · hcsdllm canvas SSE"]
    CORE["HCS-Core Runtime (C++20 / stable C ABI)"]
    TRN["Training & Migration<br/>QLoRA · LoRA merge · HCSCC · HCSPORT"]
    INF["Local Inference Adapters<br/>llama.cpp · SD-Turbo · whisper.cpp · ONNX TTS"]
    VK["Vulkan 1.4 Compute Backend"]
    CPU["CPU Fallback Backend"]
    UI --> BRIDGE
    UI --> CORE
    BRIDGE --> CORE
    TRN --> CORE
    INF --> CORE
    CORE --> VK
    CORE --> CPU
```

---

## Measured Benchmarks

Measured 2026-12-14 on Windows 11 x64, Intel Xeon E5-1620 + NVIDIA Quadro P400 (this project's reference PC), `hcsbench --json --reps 30 --warmup 5`, wall-clock submit+wait, median:

| Kernel | Shape | Quadro P400 (Vulkan) | Xeon E5-1620 (CPU) | Speedup (CPU / Vulkan) |
|---|---|---|---|---|
| `vecadd_f32` | `n=1048576` | **0.6630 ms** (18.98 GB/s) | 1.4444 ms (8.71 GB/s) | **2.18x** |
| `scale_f32` | `n=1048576` | **0.6553 ms** (12.80 GB/s) | 1.1697 ms (7.17 GB/s) | **1.79x** |
| `reduce_sum_f32` | `n=1048576, g=256` | **0.5120 ms** (8.19 GB/s) | 1.2495 ms (3.36 GB/s) | **2.44x** |
| `dot_f32` | `n=1048576, g=256` | **0.6575 ms** (12.76 GB/s) | 1.2319 ms (6.81 GB/s) | **1.87x** |
| `matmul_f32` | `256x256x256` | **0.6909 ms** (48.57 GFLOP/s) | 4.6836 ms (7.16 GFLOP/s) | **6.78x** |
| `gemm_f32` | `256x256x256` | **1.4696 ms** (22.83 GFLOP/s) | 4.6644 ms (7.19 GFLOP/s) | **3.17x** |
| `scan_f32` | `n=1048576, g=256` | **1.0639 ms** (7.89 GB/s) | 1.1839 ms (7.09 GB/s) | **1.11x** |
| `transpose_f32` | `256x256` | **0.3618 ms** (1.45 GB/s) | 1.0688 ms (0.49 GB/s) | **2.95x** |

Raw JSON (24 kernels each, `verified:true`): [`vulkan-p400-20261214.json`](docs/v30s/bench/vulkan-p400-20261214.json), [`device1-20261214.json`](docs/v30s/bench/device1-20261214.json); full table in [`docs/v30s/BENCHMARKS.md`](docs/v30s/BENCHMARKS.md). Historical Radeon/Ryzen numbers remain in `benchmarks/baselines/`.

---

## Quick Start

```bat
install.bat
```

Build from source (Windows 11 x64, MSVC + CMake):

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure
```

Python wheel: `pip install hcsuda-16.0.2-py3-none-any.whl` (published release asset, SHA-256 `764dbeb5cc12f0994c6edaaf6b2ddf0327cb64a851311f4e2502bb84df58f732`).

Local dLLM facade: `python tools\hcsdllm\server.py --selftest` then `python tests\scripts\test_hcsdllm.py`.

**First run (Studio):** start `hcsbridge-rest.exe --port 18765`, open `http://127.0.0.1:18765/ui/`, then follow **Get Started**: ① Check my PC ② pick a model (small first) ③ confirm the download — every file is SHA-256-verified before use.

**Android (SHWTY Mobile):** install the APK from the release assets, tap **⬇ Modelle** to load models in-app (consent dialog first; downloads land in app-private storage). The bundled ONNX engine works offline; web access is opt-in only.

**Train / convert guides:** [`docs/v37/TRAINING_RECIPE.md`](docs/v37/TRAINING_RECIPE.md) (pre-registered recipes) · [`docs/v36/TRAINING_RESULT.md`](docs/v36/TRAINING_RESULT.md) · [`docs/v35/GGUF_PIPELINE.md`](docs/v35/GGUF_PIPELINE.md) (safetensors → GGUF F16/Q8_0) · [`MODEL_TO_DIFFUSION.md`](MODEL_TO_DIFFUSION.md) (DLM program). Runnable entry points: `scripts/hcs_v36_train.py`, `scripts/hcs_v36_lora.py`, `scripts/hcs_dlm_posttrain.py posttrain`, `scripts/hcs_v37_moe_scratch.py`.

---

## CLI Tools & Developer Interfaces

| Tool | Purpose |
|---|---|
| `hcsuda` / `hcsinfer` | Compute, inference, quantization and training helpers. |
| `hcscoder` | Local coding-agent CLI. |
| `hcsdoctor` | Hardware, Vulkan capability, UMA budget diagnostics. |
| `hcsbench` | Reproducible Vulkan & CPU benchmarks. |
| `hcsport` / `hcscc` | CUDA-source migration analyzer and HCSIR compiler. |
| `hcsbridge-rest` / `hcsbridge-mcp` | Loopback REST API and local MCP server. |
| `hcsdllm` | Local OpenAI-compatible dLLM facade with denoise canvas. |

---

## Verification & Release Artifacts

- **Published stable: `v16.0.2`** (historical), commit `73774cb`, 5 assets incl. installer SHA-256 `796ebd9e…` and `SHA256SUMS-v16.0.2.txt`; hashes were download-verified at publication ([release proof](docs/v29/RELEASE.md)).
- **v17.0.0 final sweep (2026-12-14, this tree):** `hcs_tests` **281/281 HCS-Tests passed**, 0 failed (4 skipped, reported separately); CTest `windows-release` 23/23 targets and `windows-cpu-only` 22/22 (3 UI tests Skipped each — SKIP is never PASS). Rust workspace `cargo test/fmt/clippy -D warnings` green, including the no-shim hosted-CI path (`HCSUDA_NO_SHIM_LINK=1` → honest SKIP stub; with shim: real `ffi_smoke PASS backend=vulkan`).
- Fresh measured benchmarks (2026-12-14, 30 reps / 5 warmup, raw JSON): [`docs/v30s/BENCHMARKS.md`](docs/v30s/BENCHMARKS.md) — Vulkan Quadro P400 + Xeon CPU, 24 kernels each `verified:true`.
- Own training (measured, bounded slice): held-out NLL 3.462565 → 1.128787 ([V36 result](docs/v36/TRAINING_RESULT.md)); adapter published to Hugging Face (`timfromhcs/hcsuda-dqwen3.5-0.8B-dlm`, path `v36/`, read-back verified). GGUF conversion of the dQwen base weights verified with `hcsgguf` ([pipeline](docs/v35/GGUF_PIPELINE.md)).
- Local SWE-bench-shaped and Agent-Bench v2 selftests green with run_id, F2P/P2P, partial credit, gold oracle and protected replay — [bench proof](docs/v28/BENCH_PROOF.md); not comparable to hosted leaderboards.
- Memory ledger 12/12, hcsdllm 20/20, canvas regression 9/9, RSI selftest green, Python package test green.
- Historical CUDA probe: torch 2.7.1+cu126 on Tesla P4 (cc 6.1), FP32 CPU↔GPU diff `4.57763671875e-05` — `docs/v11.3/evidence/cuda-probe.json`.
- External blockers A1 (unsigned), A2 (no clean VM), A3 (no physical Intel/phone QA), B-006, B-007, R-03 and Q-NEW-01 remain open — [v30s failures](docs/v30s/FAILURES.md).

---

## V27–V29 proof index

| Claim | Ledger |
|---|---|
| Current published release and CI | [`docs/v29/RELEASE.md`](docs/v29/RELEASE.md) · [`docs/v29/STATUS.md`](docs/v29/STATUS.md) · CI run `48651425614` |
| Diffusion training runtime | [`docs/v28/TRAINING_PROOF.md`](docs/v28/TRAINING_PROOF.md) |
| Local SWE/Agent Bench | [`docs/v28/BENCH_PROOF.md`](docs/v28/BENCH_PROOF.md) |
| V28 masterplan and hard gates | [`docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md`](docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md) · [`docs/v28/GATES.md`](docs/v28/GATES.md) |
| Plan written after web and project search | [`docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md`](docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md) |
| Version and SHA reconciliation | [`docs/v27/STATUS.md`](docs/v27/STATUS.md) · [`docs/v27/DECISIONS.md`](docs/v27/DECISIONS.md) |
| Rust/CUDA port extension and blockers | [`docs/v27/EVIDENCE_INDEX.md`](docs/v27/EVIDENCE_INDEX.md) · [`docs/v27/FAILURES.md`](docs/v27/FAILURES.md) |
| Visual proof and capture contract | [`docs/v27/VISUAL_QA.md`](docs/v27/VISUAL_QA.md) · [`docs/v27/VISUAL_SHOTLIST.json`](docs/v27/VISUAL_SHOTLIST.json) · [`docs/scripts/capture-screenshots.mjs`](docs/scripts/capture-screenshots.mjs) |
| Benchmarks | [`docs/v27/BENCHMARK_PROOF.md`](docs/v27/BENCHMARK_PROOF.md) |
| SEO metadata | [`docs/v27/SEO.md`](docs/v27/SEO.md) · [`docs/assets/social-preview.png`](docs/assets/social-preview.png) |
| Hard gates | [`docs/v27/GATES.md`](docs/v27/GATES.md) |

Every command in those ledgers has an exit code and a UTC timestamp. A missing asset, a skipped
test or an owner-only action stays labelled as such. The V26 and V25 ledgers remain readable as
historical evidence; nothing in them was silently relabelled to pass a V27 gate.

---

## Documentation

[Current status](docs/STATUS_CURRENT.md) · [Proof index](docs/PROOFS.md) · [Release notes](docs/release/RELEASE_NOTES.md) · [Release history](docs/release/RELEASE_HISTORY.md) · [V29 patch ledger](docs/v29/STATUS.md) · [V28 masterplan](docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md) · [V28 training proof](docs/v28/TRAINING_PROOF.md) · [V28 bench proof](docs/v28/BENCH_PROOF.md) · [v13 plan](docs/v13/MASTERPLAN_V13.md) · [v13 design](docs/v13/DESIGN.md) · [v13 blockers](docs/v13/FAILURES.md) · [v12 plan](docs/v12/MASTERPLAN_V12_STABLE.md) · [V25.3 Masterplan](docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md) · [dLLM API](docs/v25/HCSDLLM_API.md) · [Test Matrix](docs/TEST_MATRIX.md) · [Known Limitations](docs/KNOWN_LIMITATIONS.md) · [Security](SECURITY.md) · [Contributing](CONTRIBUTING.md).

---

## External Boundaries & License

- **A1:** no Authenticode certificate; installers unsigned, SHA-256 only.
- **A2:** no clean disposable Windows 11 VM run.
- **A3:** no physical Intel Arc / GeForce QA outside the locally measured Tesla P4 and Quadro P400.
- **License:** MIT. See [LICENSE](LICENSE), [NOTICE](NOTICE), [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

---

*Made with love by HCSMedia & timfromhcs.*
