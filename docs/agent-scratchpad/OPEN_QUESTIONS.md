# P0 open-question register

| ID | Evidence and working decision (2026-12-01) | Follow-up wave |
|---|---|---|
| P0-01 | Preserve the documented 13 CUDA source forms, opt-in Runtime/Driver API subset and experimental textual PTX. See `docs/api/hcsport.md` and the compatibility matrix. | 2: differential fixtures. |
| P0-02 | HCSIR already lowers through GLSL. Keep the existing path and require a measured result before an MLIR/IREE adoption ADR. | 2: compiler experiment. |
| P0-03 | Use the configured shader target and queried device limits as evidence. Verify minimum Vulkan and SPIR-V requirements per kernel. | 1: capability matrix. |
| P0-04 | Current Vulkan context cap is 75% of the reported budget up to 6 GiB by default. Allocation and memory-pressure behavior needs heap-aware tests. | 1: pressure evidence and reserve policy. |
| P0-05 | Fences and the linear HGraph are implemented. Keep fences as baseline and specify execution and memory semantics before DAG or timeline changes. | 1: synchronization design. |
| P0-06 | The runtime uses a fixed descriptor layout. Validate native limits and fail clearly on devices below the minimum until smaller layouts have coverage. | 1: device limit handling. |
| P0-07 | AMD locally available. A3 requires named Intel and NVIDIA Vulkan runs. | 0/8: owner hardware access or approved scope decision. |
| P0-08 | Keep deterministic CPU reference plus a narrow Vulkan training path gated on parity. Broader training uses explicit external adapters. | 6: parity and checkpoint tests. |
| P0-09 | Require exact model variant, license and hash in each manifest. | 3: model policy, owner decision where terms require it. |
| P0-10 | Evaluate FLUX.2 Klein 4B first, with independently verified pipeline and license. | 4: resource and quality run. |
| P0-11 | Qualify a bounded small video baseline before an on-device Wan 2.2 claim. | 5: time, memory and quality measurements. |
| P0-12 | Model data remains outside Git. Preserve configurable vault paths and define cleanup/quota behavior before new jobs persist data. | 3: persistence and failure cases. |
| P0-13 | Browser Studio remains primary. A native wrapper needs separate usability and installer evidence. | 4/8: workflow and packaging evidence. |
| P0-14 | Keep legacy MCP clients. Design compatibility with the final 2026-07-28 stateless lifecycle and conformance fixtures before changing behavior. | 2: ADR and test matrix. |
| P0-15 | Keep REST loopback by default. Remote execution needs explicit auth, TLS and data disclosure. | 2/7: schemas and threat model. |
| P0-16 | Cloud remains disabled by default. Provider, budget, residency and upload policy require an owner decision for production use. | 7: local-only work can proceed. |
| P0-17 | A1 requires an authorized publisher certificate. A2 requires a clean Windows VM. GitHub branch API reported `protected: false`; release requires owner/reviewer policy. | 0/8/9: external gates. |
| P0-18 | Retain stop-file compatibility and use bounded checkpoints. Shell status can be written locally. Chat notification requires an authorized integration. | Session runner: local heartbeat and resume. |
