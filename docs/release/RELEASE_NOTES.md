# HCSUDA 10.0.0 — release notes

HCSUDA `v10.0.0` (HCS Unified Compute Runtime) is the first **stable** release of the 10.x line.
It builds on `v10.0.0-rc.4` and adds the V13 Studio and SHWTY Mobile UI/UX modernization. A small
number of verified capabilities is preferred over a long feature list that cannot be reproduced.

**Release identity:** tag `v10.0.0` (GitHub **latest**, not a prerelease), built from the tagged
commit on the `windows-release` (Vulkan) and `windows-cpu-only` (CPU) Release presets.

**Post-release note (2026-12-04):** the tagged commit's first hosted `CI` run flagged one stale
version literal in a *unit-test oracle* (`tests/unit/test_api.cpp`), not in any shipped binary.
The oracle was made drift-proof (it now compares against `HCS_VERSION_STRING`) in `4d1c398`, where
`main` is green on all **9/9** CI jobs. The published artifacts are unaffected by that change.

**Honest external boundaries:** the Windows installers are **unsigned** (no OV/EV Authenticode
certificate; integrity is SHA-256 only). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles; physical Intel/NVIDIA GPUs, a clean
disposable Windows VM and a physical Android device run remain externally blocked
(`docs/release/EXTERNAL_BLOCKERS.md`). LAN mode is explicit opt-in and has **no TLS**.

**Release artifacts (`v10.0.0`, Release build, built from the tagged commit):**
* `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (Vulkan payload, unsigned, four desktop shortcuts)
* `HCSUDA-v10.0.0-Setup-x64-CPU.exe` (CPU-only payload, unsigned, four desktop shortcuts)
* `hcsuda-10.0.0-py3-none-any.whl` (pure-Python fallback; `native_loaded=False`)
* `SHWTY-Mobile-v10.0.0.apk` (Android SDK 35 debug-signed APK)
* `SHA256SUMS-v10.0.0.txt`, per-artifact `.sha256` sidecars and CycloneDX SBOM
  (`docs/release/sbom.json`). Exact digests are recorded in the published checksum file, not
  inferred from documentation: Vulkan installer `d34db71a5960b9974e79b71410cba7e3cfb9d616b1a57e3a93453ed1dea29854` (also the `HCSUDA-Setup-x64.exe` alias), CPU installer `7e30b5d30ac9baf00910f34260d1f92ce9dcffd966353d2da3329a49b0786f16`, wheel `656e2c1ce71b2f05fd3f5fdcfa35ae5932a18b564ecea2a17fed26d447ea4c0e`, APK `250c166a420415525f69f5f2fb39572903a306907f6519cb51ef259b0133d499`.
* **Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo — **not** the native runtime).

## What is new in `v10.0.0` (V13 UI/UX)

* **Studio UI/UX redesign (V13):** shared HCS token palette, sticky app bar with a live **light/dark**
  theme toggle, icon navigation rail (scrollable chips on mobile), and card/pill/toggle/skeleton
  components. All four UI contract suites remain green — a11y `19 checks`, routes `9/9`, keyboard
  `40 focusables`, E2E `12 workflows` incl. 200 %-zoom (640 px) and `390×844`. Screenshots:
  `docs/screenshots/v13/`.
* **SHWTY Mobile chat redesign (V13):** app bar + avatar, tappable command chips, captioned message
  bubbles, rounded composer, `Material.NoActionBar` with edge-to-edge insets. Emulator (API 35):
  `SELFTEST_PASS` and answer `Hello! How can I help you today?`.
* **Focus-obscure regression fixed (`V13-F-002`):** restored the `scroll-margin` rule so keyboard
  focus is never hidden under the viewport edge; `ctest windows-tests` → **7/7**.
* **Verification on this release:** `DOC_CONSISTENCY_PASS`, `VERSION_MANIFEST_PASS` (`10.0.0`),
  `BENCH_TABLE_PASS rows=8`, `SECRET_SCAN_PASS`, `check_supply_chain.py` clean, `ARTIFACT_PASS`.

## What shipped in `v10.0.0-rc.4` (included)

* **Desktop one-click use:** the installer creates user-scoped Desktop and Start Menu shortcuts
  `HCSUDA Studio` (`--open-browser`, loopback), `HCSUDA Phone Connect` (`--lan --open-browser`),
  `HCSUDA Doctor` and `HCSUDA Coder`; `SETUP_EXE_PASS ... desktop_shortcuts=4` verifies targets,
  arguments and removal on uninstall for both installers. `HCSUDA_NO_BROWSER=1` keeps automated
  runs headless (`OPEN_BROWSER_PHONE_STATUS_PASS scenarios=2`).
* **Direct phone connection:** Studio → Settings → Phone Connect shows LAN state, port, bind
  address and the live 6-digit pairing code from authenticated `/api/v1/mobile/status`; no code
  is persisted. The phone still uses SHWTY Mobile discovery + pairing; no physical device run.
* **One-click self-test:** Studio → Settings → Run Quick Self-Test calls eight real REST endpoints
  and prints `SELFTEST_PASS` with per-check detail; browser E2E covers 12 workflows and captures
  `docs/screenshots/v10/studio-selftest-1280x800.png`.
* **V11/V12 additive inference contracts:** LoopCD reference math and capability probe, one
  inference-adapter registry used by the CLI and native REST, RSI 2.0 integrity helpers, corpus
  harvesting, bounded distillation and training-free image recycling with regression suites.
  Native and Python adapter catalogs agree field-for-field in two controlled environments;
  version/provider/model are explicitly `unverified`, cancellation `declared_only`, and a
  candidate checkpoint is never promoted to runtime support.
* **Fresh benchmark evidence:** `hcsbench --json` exports chronological raw `samples_ms`
  (5 warm-ups + 30 measured repetitions, every row `verified:true`) for both backends; the README
  table is regenerated from `radeon680m-2026-12-04-v10rc4.json` and
  `ryzen7735hs-cpu-2026-12-04-v10rc4.json` and gated by `scripts/check_bench_table.py`.
* **37 live OpenAPI paths** and REST/MCP/studio adapter and LoopCD capability
  endpoints; `OPENAPI_LIVE_ROUTES_PASS covered=37/37`.
* **Full 6-preset sweep (`10.0.0-rc.4`, 2026-12-04):** `windows-tests` **248/251** (`7/7`),
  `windows-validation` **248/251** (`7/7`, validation layers), `windows-release` **248/251**
  (`7/7`), `windows-analyze` **248/251** (`7/7`, Debug `/analyze`), `windows-cpu-only`
  **217/246** (`7/7`), `linux-cpu` **220/246** (`2/2`); 0 failures, explicit skips only.

## Previous `v10.0.0-rc.2` highlights (included)

## Previous `v9.0.0-rc.1` & `v9.5.0-rc.1` highlights (included)

* **V9 Durable Engineering Ledger (`docs/v9/`):** `CLAIMS_LEDGER.md`, `BENCHMARK_PROTOCOL.md`, `COMPATIBILITY_MATRIX.md`, `UI_TEST_MATRIX.md`, `RELEASE_GATES.md`, and `STATUS.md`.
* **Phase 0–3 Hardening:** True 80/10/10 record-level split in `hcs_train_suite.py` / `eval_v8_models.py`, explicit `HCSQ8V1` custom INT8 labeling (not GGUF `Q8_0`), `"timing_mode":"wall_clock_submit_and_wait"` in `hcsbench`, Studio UI V7/H7 -> `HCSUDA Studio` cleanup, C ABI null/struct-size & 4-thread isolation tests, and warp-intrinsic/cuBLAS fail-closed translation tests (`226/228` tests, `windows-validation` zero errors).

* **From-Scratch Dense & MoE Training + Flux-Distilled Image Generator:**
  * `hcsuda train-scratch --arch moe --experts 4 --top-k 2 --data logs/hcsuda_agent_dataset.jsonl` (`0.029115 -> 0.029114` on Radeon 680M Vulkan).
  * `scripts/hcs_train_suite.py`: Dense (`5.7144 -> 2.5889` loss, `29.41%` acc), MoE (`5.6972 -> 2.3282` loss, `32.55%` acc), Image-Gen (`0.114538 -> 0.004579` MSE, `9.41 -> 23.39` dB PSNR).
  * `scripts/eval_v8_models.py`: Before/After gate promoted `models/trained/hcsuda-dense-scratch-q8.bin` (496 KB) and `models/trained/hcsuda-moe-scratch-q8.bin` (430 KB).
* **Unified Diffusion Routing (`sd-cli`):** Fixed `-m` vs `--diffusion-model` selection so single-file checkpoints (`sd_turbo-f16-q8_0.gguf`) render cleanly on Radeon 680M Vulkan (`docs/screenshots/v8-sdturbo.png`).
* **Pure-English `README.md` & `v8.0.0` Baselines:** Rewritten from scratch with Mermaid architecture/pipeline graphs and fresh `radeon680m-2026-12-01-v8.json` / `ryzen7735hs-cpu-2026-12-01-v8.json` benchmarks.

## Previous `v7.0.0` highlights (included)

* **`hcscoder` CLI & Hardware Auto-Detect Installer:** `hcscoder.exe` (`-p` one-shot or interactive
  REPL with `/help`, `/status`, `/model`) auto-starts `hcsbridge-rest.exe`, discovers local GGUF
  models, and executes multi-turn tool calls. `install.ps1` auto-detects GPUs, Vulkan loader, and
  `hcsdoctor --json`, writes `%LOCALAPPDATA%\HCSUDA\hardware-profile.json`, installs all 10 binaries,
  and creates Start Menu shortcuts for **HCSUDA Studio**, **HCSUDA Coder**, and **HCSUDA Doctor**.
* **QLoRA 4-bit / PEFT LoRA Training & Synthetic Agentic Dataset:**
  * Native `hcsuda qlora-train` (`Q4_0` base + LoRA on Radeon 680M Vulkan: `86.82 ms`, `25` steps).
  * `scripts/generate_agent_dataset.py` (`240` ChatML tool-calling + negative examples) &
    `scripts/train_agent_qlora.py` (`initial_loss: 3.351954 -> final_loss: 2.89292` in 30 steps).
* **Built-in VLM & Local TTS/STT:**
  * `hcsuda vlm` (`SmolVLM-256M-Instruct-Q8_0.gguf` + `mmproj` on `flux-generated.png`: `11.83 s`).
  * `hcsuda tts` (`de_DE-thorsten-medium.onnx` via `piper` + `onnxruntime`: `2.91 s`, `111,660` bytes WAV).
* **ImageStudio 1:1 Size Preservation & Edit Tools:**
  * `readImageDimensions()` preserves exact input PNG/BMP width & height on `--init-img` edits.
  * Added `cropImage`, `resizeImage`, `rotateImage90`, `flipImage`, `applyGrayscale`, `applySharpen`.
* **V7 Studio UI, REST & MCP:**
  * `/api/v1/hardware/profile`, `/api/v1/studio/image-edit`, `/api/v1/qlora/train`, plus 12 MCP
    tools (`hcsuda_vlm_capabilities`, `hcsuda_qlora_status`).

## Evidence (measured 2026-12-01 on `7.0.0`)

* `windows-tests` (Radeon 680M Vulkan): **222/222** HCS tests passed (2 symlink skips), `ctest` 2/2.
* `windows-cpu-only`, `windows-validation`, `windows-release`, `windows-analyze`: verified.
* Python & MCP tests: `test_rest_framing.py`, `test_stdio.py`, `test_sdk.py` (`12` tools, `sdk=1.27.2`),
  `test_hcsuda_py.py` (`7.0.0`): PASS.
* Installer gates: `ARTIFACT_PASS`, `INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`,
  `CROSS_VERSION_UPGRADE_PASS` (`v6.0.0 -> v7.0.0`).

*Made with love by HCSMedia & timfromhcs.*
