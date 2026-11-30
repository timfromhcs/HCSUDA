# V1 release checklist (evidence-based, 2026-11-28)

Every checked item links to real evidence in `docs/TEST_MATRIX.md`, `docs/BUILD_LOG.md` or
`docs/AGENT_STATUS.md`. Unchecked items are external/owner actions, never silently passed.

## Runtime and compute

- [x] Launches on Windows 11 x64 without developer tools — INS-01/02, installer EXE.
- [x] CPU fallback without Vulkan — `windows-cpu-only` profile, 93/93 tests.
- [x] Vulkan devices discovered and selected by capability — API-03, VK-01, `hcsdoctor`.
- [x] Device/driver/API/memory report is truthful — VK-01, no invented VRAM/utilization/temperature.
- [x] Memory cap and graceful OOM — VK-05.
- [x] Kernels correct on Vulkan and CPU reference — CPU-01..06, VK-02..04, KC-01..13.
- [x] Flow/event/graph deterministic tests — FL-01..05, GR-01..04, STR-01..02.
- [x] No false FP16/BF16/matrix/subgroup claims — capability bits + KNOWN_LIMITATIONS.
- [x] Pipeline cache survives restart and rejects corruption — VK-06, `hcsbench --cache-dir`.
- [x] Validation layers clean — VAL-01, 96/96, zero errors.

## Translation

- [x] Migration report distinguishes translated / manual / unsupported — PORT-01..03, TR-01..03.
- [x] Advertised source construct covered by conformance test — TR-01/02 (vecadd subset).
- [x] Unsupported constructs fail closed — TR-03, PORT-02.
- [x] PTX/CUBIN/SASS marked unsupported — `docs/compatibility/cuda-api-matrix.md`, v1-scope.
- [x] No global CUDA DLL or driver replacement — installer tests INS-01..04.

## Models and AI

- [x] User-selectable HDD model path, catalog, SHA-256, path safety — MV-01..04, SET-01..05.
- [x] HDD described as storage, not execution memory — UI note + KNOWN_LIMITATIONS.
- [x] Safe metadata exposed through REST and MCP — REST-07, MCP-07, no paths/file contents.
- [ ] GGUF inference adapter with tested quantisation — **out of V1 scope** by ADR/scope decision;
      every model reports `runnable: false`. Not a pending bug, an explicit scope reduction.

## UI / API / MCP

- [x] Every visible navigation section works — UI-01..05, SET-01..05 (Dashboard, Devices,
      Memory, Models, Settings, About, Compatibility).
- [x] Settings persist, validate and reset — SET-01..05.
- [x] Visualizer shows only queried data or "Not exposed" — UI-01, Dashboard screenshot.
- [x] REST local-only, authenticated, documented — REST-01..07, `docs/api/openapi.json`, API-08.
- [x] MCP stdio protocol-tested, seven read-only tools — MCP-01..07.
- [x] No shell/arbitrary file/network tool — MCP-03, REST-03, code review.

## Installer and release

- [x] Single `HCSUDA-Setup-x64.exe` produced — `installer/`, INS-01/02.
- [x] Clean-ish staged install, uninstall, in-place and cross-version upgrade — INS-01..04.
- [x] No driver/loader/registry modification — INS-01, uninstall tests.
- [x] Third-party notices, SBOM, license files — `THIRD_PARTY_NOTICES.md`, `NOTICE`, SBOM artifact.
- [x] EXE scanned, checksum published — SEC-01 (all tracked files), installer docs. Rebuilt for
      `1.0.0-rc.31`; SHA-256 `34A4EEFA1605AA801ABB89157C799F7B369D274E257798D0E8C0B2D20C400911`.
- [x] Hosted CI green - GitHub Actions run 46503186911 (`a77cdd0`), all nine jobs success incl. shader coverage, Linux portable CPU-only gate, validation layers and artifact/WASM gates (CI-01).
- [x] WebGPU/WASM browser demo deployed to Vercel production and public — WEB-01, `webgpu-demo/`.
- [x] README and compatibility matrix match the build — README compatibility matrix, this file.
- [ ] Code signing with a publisher certificate — **no certificate configured**; installer is
      honestly unsigned and published with SHA-256.
- [x] GitHub Release/tag `v1.0.0-rc.31` — published with the 1.0.0 EXE, checksum and SBOM:
      <https://github.com/timfromhcs/HCSUDA/releases/tag/v1.0.0-rc.31>. Earlier `v0.1.0-rc.1`–`rc.5`
      tags remain. Stable `v1.0.0` is not claimed while A1–A3 are open.

## Hardware QA

- [x] Radeon 680M reference run recorded — VK-01..06, benchmark baseline, TEST_MATRIX header.
- [ ] Additional Intel/NVIDIA Vulkan device — **not verified**, no such hardware on this machine.
      Cross-vendor support is described as capability-dependent, not universal.

## Stability gates (re-run after every code change)

- [x] `cmake --build --preset windows-tests --parallel` + `ctest --preset windows-tests` — green.
- [x] `ctest --preset windows-cpu-only` — 93/93; `ctest --preset windows-validation` — 96/96.
- [x] `cmake --build --preset windows-analyze` — zero warnings.
- [x] `scripts/check-secrets.ps1` — PASS (150 files); `scripts/check-openapi.ps1` — PASS.
- [x] Clean out-of-tree build from an empty directory — CV-01, 9 shaders compiled fresh, 96/96.
- [x] `scripts/check-artifact.ps1` — ART-01, checksum match (`B718A5434F2ADD504D55B3559AB1D20491769DD83591E3E936872017BD03A6E3` for `v3.0.0-rc.2`), no secret patterns or forbidden imports.
- [x] `scripts/soak.ps1 -Minutes 60` — PASS, 1418 iterations, 0 failed runs, 0 unverified rows
      (SOAK-02; 1-minute smoke also passed with 24 iterations).

No P0/P1 bug and no known critical/high security issue is open in the implemented scope.
Exact owner actions for the unchecked external items: `docs/release/EXTERNAL_BLOCKERS.md`.

Made with love by HCSMedia & timfromhcs.
