# Agent status — current truth (2026-12-14)

> **Release identity:** product `17.0.0`, tag `v17.0.2 (current cycle; v17.0.1 published stable) (current cycle; v17.0.0 published stable)` (this release cycle; published stable remains `v16.0.2` @ `73774cb` until the v17.0.0 tag/release lands — see `docs/STATUS_CURRENT.md`). Current release v17.0.0 final sweep: 281 C++ tests passed, 0 failed (4 skipped), CTest 23/23 (windows-release) + 22/22 (windows-cpu-only), Rust workspace green incl. no-shim SKIP path. Historical v16.0.2 identity below.

> **252** C++ unit tests (0 failed) on the Vulkan-enabled Windows presets, **224** Linux CPU passed
> (0 failed), `7/7` CTest on all six presets; 39 C-ABI functions manifest-passed; 48 Rust workspace
> tests + `cargo clippy -D warnings` clean; full CUDA-clone Rust pipeline byte-identical to the C++
> oracle; HCSIR integer bitwise/shift extension tested in both languages; V19 evidence in
> `docs/v19/STATUS.md` and `docs/v19/EVIDENCE_INDEX.md`. V13 Studio + Android UI redesign verified
> 2026-12-04.

The V5 foundation branch started from `592fe65`, equal to `origin/main` at inventory.
[The V5 engineering checkpoint](agent-scratchpad/SESSION.md) maps the current plans, release
blockers and remaining work. The Radeon reference run for `3d291ba` passed 213 tests and skipped
2, and the CPU-only run passed 183 and skipped 27. A staged native installer passed the reference
machine upgrade from `v3.0.0-rc.2`, uninstall and data-retention checks.

> **Release identity (previous stable, 10.1.0):** product `10.1.0`, tag `v10.1.0`, **248/251** HCS tests on the four Vulkan-enabled Windows presets, **217/246** CPU-only Windows, **220/246** Linux CPU, `7/7` CTest on all six presets; 37 OpenAPI paths live-covered; fresh 5×30 raw benchmark JSON; crash recovery `CRASH_RECOVERY_PASS`; 390x844 mobile reflow + `SmolVLM2` `mobile/vision` -> `agent/stream`. V13 Studio + Android UI redesign verified 2026-12-04.
> **V11/V12 integration (2026-12-04):** merged from `codex/v12` into `release/v10.0.0-rc.4`; native/Python adapter catalog parity and LoopCD fail-closed gates green. Additive and experimental; no stable V11/V12 claim.
> **External owner boundaries:** Code signing (A1), Clean-VM QA (A2), and physical Intel/NVIDIA
> hardware QA (A3) remain external/owner-only and are explicitly disclosed in `docs/KNOWN_LIMITATIONS.md`
> and `docs/release/EXTERNAL_BLOCKERS.md`.
> Older rc.30/rc.31 entries in `docs/AGENT_C_CHANNEL.md`, `docs/AGENT_LIVE_CHANNEL.md` and
> `docs/BUILD_LOG.md` are **historical logs**, not current state.

## Environment (measured, not assumed)

| Item | Value |
|---|---|
| OS | Windows 11 Pro 10.0.26200 |
| CPU | AMD Ryzen 7 7735HS, 8C/16T |
| GPU | AMD Radeon(TM) Graphics (680M), device id 0x1681, integrated UMA |
| Driver | 32.0.21043.12001, Vulkan 1.4.315 |
| Vulkan loader | `C:\Windows\System32\vulkan-1.dll` (system file; not replaced) |
| Vulkan SDK | 1.4.357.0 (`glslc`, headers) |
| Compiler | MSVC 19.44.35228 (VS 2022 Community 17.14) |
| CMake / Ninja | 4.4.0 / 1.13.2 |
| Qt / Inno Setup | not installed (browser UI + custom single-EXE installer are used) |
| WebView2 runtime | present |
| RAM / free disk | 32 GB / 233 GB (D:) |

## Previous measured gates (2026-11-30)

| Profile / gate | Result |
|---|---|
| `windows-tests` (Vulkan) | **212/212** HCS tests, `ctest` 2/2 |
| `windows-cpu-only` | **208/208** HCS tests, `ctest` 2/2 |
| `windows-validation` | **212/212**, `ctest` 2/2, `VK_LAYER_KHRONOS_validation` enabled, zero errors |
| `windows-analyze` / `windows-release` | clean builds, `ctest` 2/2 on release |
| Hosted CI | runs `46526542600` (CI, 9/9 jobs) and `46526542620` (wheels, 3/3) on `0137462`: `success` |
| Contract gates | `DOC_CONSISTENCY_PASS tests=212/212`, `OPENAPI_PASS (12/8)`, `SECRET_SCAN_PASS (243 files)`, `ARTIFACT_PASS sha256=21000b45…`, `WASM_TEST_PASS kernels=21` |
| Artifact | `artifacts/HCSUDA-Setup-x64.exe`, 1,718,784 bytes, unsigned, SHA-256 `21000B45AF3BA0FBA601AD8369B5D09D5058802D8A627DEE76A2175E24476592` |

## Wave status (v1 contract Waves 0–13 + V3/V4/V5 extensions)

| Wave | Scope | Status |
|---|---|---|
| 0–6 | Contract, C ABI, CPU/Vulkan backends, IR, flows, math kernels | Done, verified on reference machine |
| 7 | CUDA source migration | Done for 13 forms; PTX subset experimental; CUBIN/SASS unsupported |
| 8 | Model vault + GGUF | Storage/inspection only in stable scope; `hcsinfer` adapter experimental |
| 9 | REST + MCP | Done for local-only scope; stdio MCP pinned to `2025-11-25` |
| 10 | Desktop UI | Local browser console, all present pages wired to real data |
| 11 | Installer | Single user-mode EXE; install/uninstall + in-place/cross-version upgrade on reference machine; clean VM open |
| 12 | Stress/security | Bounded stress, fuzz, soak, validation, /analyze, secret scan |
| 13 | Docs/CI/release | rc.2 published; signing, clean VM, cross-vendor hardware open (A1–A3) |
| V3/V4 | Control Center, train/autoresearch, J-Space, wheels, cloud studio, ImageStudio | Implemented and documented as **Experimental**, not part of a stable claim |
| V5 | Multi-modal/video roadmap | Planned; only Auto-Fit + 2× Lightroom proof and Vercel tab 6 exist as V5.1 slice |

## Implemented surface (short)

* C ABI v1: init/shutdown, device/caps/budget, contexts, buffers, flows, kernels, dispatch,
  structured errors, version identity. 25 built-in kernels with CPU reference tests.
* CPU backend scalar + runtime AVX2/FMA; Vulkan dynamic loader, capability probe, host-visible
  coherent buffers, pipelines, device-fingerprinted `VkPipelineCache`, device-loss mapping.
* HCSIR v1 verifier/interpreter/GLSL lowering with bounded parser and versioned binary format;
  experimental program API (GPU only, CPU fails closed).
* HFlow/HEvent and bounded linear HGraph; no timeline semaphores or parallel DAG scheduling.
* Local-only REST with random bearer token, Origin check, rate limit, settings; MCP stdio with
  read-only tools; self-contained browser UI with live data.
* `hcsport` (13 translated CUDA shapes + read-only binary inspect), experimental PTX subset,
  GGUF header/tensor inspection, J-Space SAE, `HddRamStreamBuffer` F16/Q8_0/Q4_0.
* `hcsinfer` (LLM/train/train-scratch/autoresearch/quantize/stream-quant/image-studio/agent-bench)
  uses pinned external tools where appropriate; every result reports real backend and model.
* Single-file unsigned installer; model content lives outside the repo.

## This session's work

1. Verified the true state (211/207 tests, all profiles and gates) instead of copying stale numbers.
2. Researched the 2026 landscape with primary/credible sources → `docs/design/SOTA_LANDSCAPE_2026.md`.
3. Wrote the honest path to the next stable major → `docs/MASTERPLAN_V4_STABLE.md`.
4. Finished the in-flight `hcsinfer` work: testable `validateImageRequest()` / `buildImageCommand()`
   and `runAgentSmoke()` with JSON escaping; `agent-bench` is explicitly labelled a 3-prompt smoke
   test (not SWE-bench). Two new regression tests, green on all profiles.
5. Synchronized README, plans, status, release docs and SBOM to the measured truth.
6. Fixed a real Windows command-line quoting bug in `quoteProcessArgument`: a path ending in `\`
   escaped the closing quote and broke every external tool invocation; red→green regression INF-03.
   Gates re-measured: 212/212 Vulkan + validation, 208/208 CPU-only.

## Remaining blockers (owner only)

| Gate | Required evidence |
|---|---|
| A1 signing | OV/EV certificate; `signtool sign /fd SHA256 /tr <RFC3161>`; `signtool verify /pa`; EXE + checksum + SBOM regenerated |
| A2 clean VM | disposable Windows 11 x64 VM without dev tools; checksum, EXE, `hcsdoctor --json`, `hcsbench --device 0`, uninstall; INS-05 |
| A3 cross-vendor | Intel Arc/Iris and NVIDIA Vulkan devices with current drivers; VK-07/VK-08 |

Until A1–A3 are closed, release copy says **release candidate**, never stable `v9.0.0`.

*Made with love by HCSMedia & timfromhcs.*
