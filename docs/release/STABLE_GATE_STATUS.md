# Stable gate status - honest, evidence-linked (`v17.0.2 (current cycle; v17.0.1 published stable) (current cycle; v17.0.0 published stable)` release cycle; `v16.0.2` published stable)

Current cycle: **v17.0.0** (2026-12-14 final sweep — see `docs/v30s/GATES.md`, `docs/v37/STATUS.md`); published stable remains v16.0.2 until the v17.0.0 tag/release completes.

Published identity: product version `16.0.2`, tag `v16.0.2`, commit `73774cb`, hosted CI run `48651425614` success, release assets + SHA256SUMS downloaded and verified, cloud alias HTTP 200 from the release commit. Measured gates: `docs/v29/GATES.md`; earlier versions historical.
This document maps every mandatory gate in `AGENTSv9.md` §14 to real
evidence or an open external owner boundary (A1–A3 in `docs/release/EXTERNAL_BLOCKERS.md`).
Masterplans: `docs/v19/V19_MASTERPLAN.md` (active), `docs/v10/V10_MASTERPLAN.md` and `docs/v9.5/MASTERPLAN.md` (historical).

Measured 2026-12-01 (`9.0.0-rc.1`, `V9-065`): `windows-tests` passed **7/7** (**238/241**, 3 skips), `windows-cpu-only` passed **7/7** (**207/236**), `windows-release` passed **7/7**, `windows-validation` passed **7/7**, `windows-analyze` passed **7/7**, and `linux-cpu` passed **2/2** (**210/236**). Native tool tests (`test_rest_framing.py`, `test_stdio.py`,
`test_sdk.py` with 12 MCP tools, `test_hcsuda_py.py`) and contract gates (`SECRET_SCAN_PASS`,
`OPENAPI_PASS`, `SHADER_COVERAGE_PASS` 25/25, `WASM_TEST_PASS` 21 kernels, `ARTIFACT_PASS`,
`INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`) all passed. V8 Before-vs-After eval gate (`eval_v8_models.py`)
passed for Dense LLM, MoE LLM, and Flux-distilled Image Generator.

2026-12-01 follow-up: [CI run 46534137958](https://github.com/timfromhcs/HCSUDA/actions/runs/46534137958)
completed all nine jobs on `592fe65`. The hosted Windows Vulkan-named profile configured CPU-only.
The [local evidence](../agent-scratchpad/TEST_EVIDENCE.md) covers the Radeon hardware run and
isolated installer upgrade/uninstall. A1–A3 remain open.

## Runtime and compute

| Criterion | Status | Evidence |
|---|---|---|
| Launches on clean Windows 11 x64 without developer tools | **Partial** | Native single EXE installed on the reference machine (INS-01..04); clean VM not tested (A2) |
| CPU fallback when Vulkan is unavailable | **Green** | CPU-only 208/208; explicit backend reporting |
| Vulkan devices discovered and selected by capability | **Green** | VK-01..07; `hcsdoctor --json` reports the real Radeon 680M + CPU |
| Device/driver/API/memory report accurate | **Green** | driver-reported budget via `VK_EXT_memory_budget`; no invented VRAM size |
| Memory cap and graceful OOM | **Green** | MEM/VK-05 tests, conservative cap, bounded allocations |
| Verified kernels on Vulkan and CPU reference | **Green** | KC-01..25, KREG-01, `hcsbench --list-kernels total=25`, 212/212 Vulkan tests |
| Streams/events deterministic | **Green** | FL-01..05, repeated async submissions STR-02 |
| No false FP16/BF16/matrix/subgroup claims | **Green** | capability tiers; GEMM uses plain FP32 dot products |
| Shader/pipeline cache survives restart, recovers from corruption | **Green** | CACHE/IR/VK-06 tests, versioned device-fingerprinted key |

## Translation

| Criterion | Status | Evidence |
|---|---|---|
| Report distinguishes translated/manual/unsupported | **Green** | PORT-01..03, machine-readable JSON |
| Every advertised construct has conformance tests | **Green** | TR-01..09, 13 CUDA source shapes incl. 2-D indexing and scalar broadcasts |
| PTX version/opcode subset published and tested | **Experimental** | scalar subset PTX-01..04 with strict version/target validation; no generic PTX or binary execution |
| CUBIN/SASS and CUDA libraries marked unsupported | **Green** | `docs/compatibility/cuda-api-matrix.md`, `docs/KNOWN_LIMITATIONS.md` |
| No global CUDA DLL or driver replacement | **Green** | user-mode installer only; INS-01..04; artifact import scan |

## Models and AI

| Criterion | Status | Evidence |
|---|---|---|
| User-selectable HDD model path | **Green** | MV tests, path allowlist |
| Scan/import/checksum/path safety | **Green** | MV-01..04, SHA-256, canonical containment, mtime-aware rehash |
| Active memory staged under cap; HDD never called GPU memory | **Green** | `HddRamStreamBuffer`, F16/Q8_0/Q4_0, measured 1–2 MiB peak RAM |
| One GGUF model runs through a verified adapter | **Experimental, not a stable gate** | `hcsinfer llm` runs real GGUF via external `llama-cli` Vulkan; results in README; catalog itself keeps `runnable:false` |
| Backend selection and actual offload visible | **Green** | CPU/Vulkan reported by `hcsinfer probe`; no hidden CPU fallback |
| No weights bundled | **Green** | artifact scan; model files live outside the repo |
| `agent-bench` honesty | **Green** | labelled 3-prompt smoke test, JSON `kind` field, INF-02 |

## UI, API, MCP

| Criterion | Status | Evidence |
|---|---|---|
| Every navigation item present works | **Green** for the present pages | local browser console; UI capture UI-01..05; Translate/Benchmarks/Visualizer/Diagnostics are not advertised as working |
| Settings persist, validated, have defaults/reset | **Green** | SET-01..06, REST roundtrip |
| Visualizer shows only measured/queried data | **Green** | measured benchmark values, explicit unavailable state |
| REST local-only, authenticated, documented | **Green** | API-01..16, OpenAPI 21 paths, token auth, Origin/rate/body limits; stdio SDK 1.27.2 and header-conformant local HTTP client green, official SDK over HTTP explicitly SKIP |
| MCP stdio protocol-tested; HTTP secure or omitted | **Green** | MCP-01..10, stdio only; Streamable HTTP not exposed; protocol pinned `2025-11-25` |
| No unrestricted execution/filesystem tool | **Green** | read-only tool registry; no shell/DLL-load/download tool |

## Installer and release

| Criterion | Status | Evidence |
|---|---|---|
| Single `HCSUDA-Setup-x64.exe` | **Green** | `artifacts/HCSUDA-Setup-x64.exe`, 1,718,784 bytes, SHA-256 `21000B45…76592`, `ARTIFACT_PASS` |
| Clean VM install, launch, upgrade, uninstall | **Open (A2, owner)** | reference machine INS-01..04 pass; clean VM not executed |
| No AMD/Vulkan/NVIDIA driver modification | **Green** | INS-01/02 checks; user-mode only |
| Third-party licenses and notices complete | **Green** | `THIRD_PARTY_NOTICES.md`, `docs/release/sbom.json` |
| EXE scanned; checksum and SBOM exist | **Green** | SEC-01, artifact import scan, release assets |
| README and compatibility matrix match build | **Green** | audited 2026-11-30; SOTA table sourced in `docs/design/SOTA_LANDSCAPE_2026.md` |
| Real CI and test reports linked | **Green** | CI runs `46526542600` (9/9) and `46526542620` (wheels 3/3) on `0137462`; older rc.30/rc.31/rc.2 runs are historical |
| No P0/P1 or critical/high security issue | **Green within tested scope** | SEC-01, STR-03 fuzz; clean VM/signing not in scope |

## Hardware QA

| Criterion | Status | Evidence |
|---|---|---|
| Radeon 680M reference run recorded | **Green** | VK-01..07, benchmark baselines, `hcsdoctor --json` |
| Additional Vulkan vendor/device validated | **Open (A3, owner)** | only AMD available; no cross-vendor claim |
| Generic Vulkan support described as capability-dependent | **Green** | compatibility matrix and README wording |

## External blockers (owner actions)

* **A1 — Code signing:** no publisher certificate configured; EXE is honestly unsigned with published SHA-256.
* **A2 — Clean VM:** disposable Windows 11 x64 VM install/upgrade/uninstall not yet executed.
* **A3 — Cross-vendor GPU:** Intel Arc/Iris and NVIDIA devices not available; no cross-vendor claim.

Exact commands and refusal rules: `docs/release/EXTERNAL_BLOCKERS.md`.
While A1–A3 are open, release copy must say **release candidate**, never stable `v9.0.0`.
