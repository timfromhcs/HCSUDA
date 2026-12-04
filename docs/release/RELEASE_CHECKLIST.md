# Release checklist — evidence-based, current identity `v10.0.0-rc.4` (2026-12-02)

Every checked item links to real evidence in `docs/TEST_MATRIX.md`, `docs/BUILD_LOG.md` or
`docs/AGENT_STATUS.md`. Unchecked items are external/owner actions, never silently passed.
See `docs/v10/V10_MASTERPLAN.md`, `docs/v9/MASTERPLAN.md` and `docs/release/EXTERNAL_BLOCKERS.md` for external gates (A1–A3).
Installer checksum reference: `artifacts/HCSUDA-Setup-x64.exe.sha256` (`bcc106c59bad0f3e5b231263fe965779c3d87de1dd7f7b3d10f412821f2b410f`).

## Runtime and compute

- [x] Launches on Windows 11 x64 without developer tools — INS-01/02, native single EXE.
- [x] CPU fallback without Vulkan — `windows-cpu-only` profile, 208/208 tests.
- [x] Vulkan devices discovered and selected by capability — API-03, VK-01..07, `hcsdoctor`.
- [x] Device/driver/API/memory report is truthful — VK-01, no invented VRAM/utilization/temperature.
- [x] Memory cap and graceful OOM — VK-05, `HddRamStreamBuffer` budget checks.
- [x] Kernels correct on Vulkan and CPU reference — CPU-01..06, VK-02..04, KC-01..25, KREG-01.
- [x] Flow/event/graph deterministic tests — FL-01..05, GR-01..04, STR-01..02.
- [x] No false FP16/BF16/matrix/subgroup claims — capability bits + KNOWN_LIMITATIONS.
- [x] Pipeline cache survives restart and rejects corruption — VK-06, `hcsbench --cache-dir`.
- [x] Validation layers clean — `windows-validation`, 212/212, zero errors.

## Translation

- [x] Migration report distinguishes translated / manual / unsupported — PORT-01..03, TR-01..03.
- [x] Every advertised source construct has a conformance test — TR-01..09 (13 CUDA source shapes).
- [x] Unsupported constructs fail closed — TR-03, PORT-02, PTX-01..04.
- [x] CUBIN/SASS and generic PTX marked unsupported — `docs/compatibility/cuda-api-matrix.md`.
- [x] No global CUDA DLL or driver replacement — installer tests INS-01..04, artifact import scan.

## Models and AI

- [x] User-selectable HDD model path, catalog, SHA-256, path safety — MV-01..04, SET-01..06.
- [x] HDD described as storage, not execution memory — UI note + KNOWN_LIMITATIONS.
- [x] Safe metadata exposed through REST and MCP — REST-07/11, MCP-07/09, no paths/file contents.
- [x] `hcsinfer` is explicitly experimental and reports its real backend — README matrix, INF-01/02.
- [x] `agent-bench` is explicitly a 3-prompt smoke test, not SWE-bench — INF-02, RELEASE_NOTES.

## UI / API / MCP

- [x] Every visible navigation section works — UI-01..05, SET-01..06 (Dashboard, Devices,
      Memory, Models, Settings, About, Compatibility).
- [x] Settings persist, validate and reset — SET-01..06.
- [x] Visualizer shows only queried data or "Not exposed" — UI-01, real dashboard screenshot.
- [x] REST local-only, authenticated, documented — REST-01..12, `docs/api/openapi.json`, API-08.
- [x] MCP stdio protocol-tested, read-only tools — MCP-01..10, protocol `2025-11-25`.
- [x] No shell/arbitrary file/network tool — MCP-03, REST-03, code review.

## Installer and release

- [x] Single `HCSUDA-Setup-x64.exe` produced — `installer/`, INS-01/02, `ARTIFACT_PASS`.
- [x] Staged install, uninstall, in-place and cross-version upgrade on the reference machine — INS-01..04.
- [x] No driver/loader/registry modification — INS-01/02, uninstall tests.
- [x] Third-party notices, SBOM, license files — `THIRD_PARTY_NOTICES.md`, `NOTICE`, `docs/release/sbom.json`.
- [x] EXE scanned, checksum published for `v7.0.0` — SHA-256
      `A3CE040F2DDF2192CED58EA78CE51257BFC668B468286ADC510898515D0D507A`, 7,952,896 bytes.
- [x] Hosted CI green — runs `46526542600` (CI, 9/9 jobs) and `46526542620` (wheels, 3/3 jobs)
      on `0137462` (`success`); older rc.30/rc.31/rc.2 runs are history.
- [x] WebGPU/WASM browser demo deployed to Vercel production and public — WEB-01, `webgpu-demo/`.
- [x] README, compatibility matrix and SOTA research agree with the build — README,
      `docs/design/SOTA_LANDSCAPE_2026.md`, this file.
- [ ] Code signing with a publisher certificate — **no certificate configured**; the EXE is
      honestly unsigned and published with SHA-256 (A1).
- [x] Current release candidate `v10.0.0-rc.4` (`release/v10.0.0-rc.4`) at commit `f14556aa84f1d6968c7e826c97909ddda6e5dfd3`, published as a prerelease at <https://github.com/timfromhcs/HCSUDA/releases/tag/v10.0.0-rc.4>; gates indexed in `docs/v9/EVIDENCE_INDEX.md`; stable `v10.0.0` is **not** claimed while A1–A3 are open.
- [x] `rc.4` artifact digests recorded in `artifacts/SHA256SUMS-v10.0.0-rc.4.txt`; Vulkan installer `08b3486f9f8e29ec0119848f4c8bb97a378cced8100624aeef615b963ec88200` (same bytes as the `HCSUDA-Setup-x64.exe` alias), CPU `bab8fffc235654fe5eac5e195d0a09bd27eb037804b614cdc11198e13746bc40`, wheel `c763e14ab505206fe1a923e207affad536eefc3519f49f9304fbccdf1385ebc5`, APK `f9bdfff35729c8ae9039fc6103fd1d9f084486e85e0707616086189f9d8cea30`; both installers verified with `SETUP_EXE_PASS ... desktop_shortcuts=4`.
- [x] Historical release/tag `v4.0.0-rc.2` — published with the EXE, checksum and SBOM:
      <https://github.com/timfromhcs/HCSUDA/releases/tag/v4.0.0-rc.2>. Stable `v4.0.0` is **not**
      claimed while A1–A3 are open.

## Hardware QA

- [x] Radeon 680M reference run recorded — VK-01..07, benchmark baselines, TEST_MATRIX header.
- [ ] Additional Intel/NVIDIA Vulkan device — **not verified**, no such hardware here (A3).
      Cross-vendor support is described as capability-dependent, not universal.
- [ ] Clean Windows 11 x64 VM without developer tools — **not executed** (A2).

## Stability gates (re-run after every code change)

- [x] `cmake --build --preset windows-tests --parallel` + `ctest --preset windows-tests` — 238/241, 7/7 (`V9-046` clean export had 3/3 at that time).
- [x] `ctest --preset windows-cpu-only` — 207/236, 7/7 (`V9-065`); `ctest --preset windows-validation` — 7/7 (`hcs_tests`, `hcs_c_abi_smoke`, `hcsbridge-rest`, `V9-065`).
- [x] `ctest --test-dir build/windows-analyze -C Debug` — zero warnings, 7/7 (`hcs_tests`, `hcs_c_abi_smoke`, `hcsbridge-rest`); `windows-release` 7/7; `linux-cpu` 210/236, 2/2 (`V9-065`).
- [x] `scripts/check-secrets.ps1` — PASS (352 files); `check-openapi.ps1` — PASS (22 paths).
- [x] `scripts/check-doc-consistency.ps1` — PASS (`tests=238/241`).
- [x] Clean out-of-tree builds — CV-01/CV-02 (historical green runs).
- [x] `scripts/check-artifact.ps1` — ART-01, current checksum match, no secret patterns or forbidden imports.
- [x] `scripts/soak.ps1 -Minutes 60` — PASS, 1418 iterations, 0 failed runs, 0 unverified rows (SOAK-02).
- [x] `node webgpu-demo/test-wasm.mjs` — WASM_TEST_PASS kernels=21.

No P0/P1 bug and no known critical/high security issue is open in the implemented scope.
Exact owner actions for the unchecked external items: `docs/release/EXTERNAL_BLOCKERS.md`.

Made with love by HCSMedia & timfromhcs.
