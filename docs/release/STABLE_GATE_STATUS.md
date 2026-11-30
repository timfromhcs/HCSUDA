# V1 stable gate status (honest, evidence-linked)

Current identity: product version `1.0.0`, release candidate `v1.0.0-rc.31`.
This document maps every mandatory V1 item in `AGENTS.md` §18 to evidence or an open blocker.
A stable `v1.0.0` tag is **not** claimed while any external gate is open.

## Runtime and compute

| Criterion | Status | Evidence |
|---|---|---|
| Launches on clean Windows 11 x64 without developer tools | **Partial** | Native single EXE built and installed on the reference machine (INS-01..04); clean VM not tested (A2) |
| CPU fallback when Vulkan is unavailable | **Green** | CPU-only profile 100/100; explicit backend reporting |
| Vulkan devices discovered and selected by capability | **Green** | VK-01..06; `hcsdoctor --json` reports real Radeon 680M + CPU device |
| Device/driver/API/memory report accurate | **Green** | VK-01..06, memory budget from `VK_EXT_memory_budget`, no fabricated VRAM size |
| Memory cap and graceful OOM | **Green** | MEM tests, conservative cap, bounded allocations |
| Verified kernels on Vulkan and CPU reference | **Green** | KC-01..25, KREG-01, 198/198 native tests (Vulkan profile), 194/194 CPU-only |
| Streams/events deterministic | **Green** | FL-01.., repeated async submissions STR-02 |
| No false FP16/BF16/matrix/subgroup claims | **Green** | Capability tiers; no tensor-core claim; GEMM is plain dot products |
| Shader cache survives restart, recovers from corruption | **Green** | CACHE/IR tests, versioned key |
| Pipeline cache survives restart | **Green** | same evidence |

## Translation

| Criterion | Status | Evidence |
|---|---|---|
| Report distinguishes translated/manual/unsupported | **Green** | PORT-01..03, machine-readable JSON |
| Every advertised construct has conformance tests | **Green** | TR-01..08, 13 CUDA source shapes incl. 2-D indexing and scalar broadcasts |
| PTX version/opcode subset published and tested | **Experimental** | `hcs::ptx::importText` scalar subset (PTX-01..04); `hcsport --inspect` remains metadata-only for binaries |
| CUBIN/SASS and CUDA libraries marked unsupported | **Green** | `docs/compatibility/cuda-api-matrix.md`, `docs/KNOWN_LIMITATIONS.md`; no execution |
| No global CUDA DLL or driver replacement | **Green** | Installer/user-mode only; INS-01..04 |

## Models and AI

| Criterion | Status | Evidence |
|---|---|---|
| User-selectable HDD model path | **Green** | MV tests |
| Scan/import/checksum/path safety | **Green** | MV-01.., path allowlist, SHA-256 |
| Active memory staged under cap; HDD never called GPU memory | **Green** | memory docs and cap |
| One GGUF model runs through a verified adapter | **Scoped out** | No llama.cpp adapter integrated; every model `runnable:false` — explicitly not a V1 claim |
| Backend selection and actual offload visible | **Green** for compute; n/a for inference | CPU/Vulkan reported; no inference offload claimed |
| No weights bundled | **Green** | artifact scan, model content outside repo |

## UI, API, MCP

| Criterion | Status | Evidence |
|---|---|---|
| Every navigation item works | **Green** | UI capture test, `docs/api/` pages |
| Settings persist, validated, have defaults/reset | **Green** | UI/settings tests |
| Visualizer shows only measured/queried data | **Green** | measured benchmark values, explicit unavailable states |
| REST local-only, authenticated, documented | **Green** | API-01..08, OpenAPI 12 paths, token auth, Origin check |
| MCP stdio protocol-tested; HTTP secure or omitted | **Green** | MCP-01..09, stdio only; Streamable HTTP not exposed |
| No unrestricted execution/filesystem tool | **Green** | Safe tool registry; no shell/DLL-load tool |

## Installer and release

| Criterion | Status | Evidence |
|---|---|---|
| Single `HCSUDA-Setup-x64.exe` | **Green** | artifact `34a4eefa…`, one EXE rebuilt from current `main` |
| Clean VM install, launch, upgrade, uninstall | **Open (A2, owner)** | Reference machine INS-01..04 pass; clean VM not executed |
| No AMD/Vulkan/NVIDIA driver modification | **Green** | INS-01/02 checks |
| Third-party licenses and notices complete | **Green** | `THIRD_PARTY_NOTICES.md`, SBOM |
| EXE scanned; checksum and SBOM exist | **Green** | SEC-01, artifact scan, release assets |
| README and compatibility matrix match build | **Green** | audited for rc.31 |
| Real CI and test reports linked | **Green** | CI-01: run `46503186911` (`a77cdd0`, portable test fix + 198/198 tests) completed `success` with 9/9 jobs; earlier 46502634632 (Linux fixture failure, fixed), 46481376952, 46480821959 and 46469199505 also recorded |
| No P0/P1 or critical/high security issue | **Green** within tested scope | SEC-01, fuzz tests STR-03; clean VM/signing not yet in scope |

## Hardware QA

| Criterion | Status | Evidence |
|---|---|---|
| Radeon 680M reference run recorded | **Green** | VK-01..06, benchmark baselines, `hcsdoctor --json` |
| Additional Vulkan vendor/device validated | **Open (A3, owner)** | Only AMD available on reference machine; no cross-vendor claim |
| Generic Vulkan support described as capability-dependent | **Green** | Compatibility matrix and README wording |

## External blockers (owner actions)

* **A1 — Code signing:** no publisher certificate configured; EXE is honestly unsigned with published SHA-256.
* **A2 — Clean VM:** disposable Windows 11 x64 VM install/upgrade/uninstall not yet executed.
* **A3 — Cross-vendor GPU:** Intel Arc/Iris and NVIDIA devices not available; no cross-vendor claim.

Exact commands and refusal rules: `docs/release/EXTERNAL_BLOCKERS.md`.
While A1–A3 are open, release copy must say **release candidate**, never stable `v1.0.0`.
