# V24 RELEASE GATES (status at 2026-12-09, uncommitted baseline)

Legend: `GREEN` (measured evidence on exact commit), `PARTIAL` (some evidence), `PENDING`,
`BLOCKED_EXTERNAL` (precise blocker recorded), `SKIP` (never a PASS).

| Gate | Status | Evidence / note |
|---|---|---|
| G0 repo/docs truth | PARTIAL | HEAD `b64deb0`, presets and tests inspected; baseline evidence archived; commits/PR pending |
| G1 dependency/licensing | PENDING | model Apache-2.0 verified; llama.cpp SHA not pinned; SBOM/notices pending |
| G2 downloader/vault | PENDING | artifact + digests recorded, consent pending, no transfer |
| G3 HDD mmap/lazy PLE | BLOCKED_EXTERNAL | no 35B PLE in amended 9B model; gate must be rewritten as mmap/lazy behaviour of `qwen35` build (V24-003) |
| G4 memory planner | PENDING | hardware profile redacted captured; tensor-aware estimator pending |
| G5 llama.cpp adapter | PENDING | no build, no process launched |
| G6 MTP | PENDING | upstream tag only; text baseline first |
| G7 vision | PENDING | mmproj artifact identified, not downloaded/loaded |
| G8 quant/kernels | PARTIAL | Q6_K CPU+Vulkan work exists at HEAD (registry 35, 278/0 from commit message; CTest 8/8 here); inventory of 9B GGUF pending |
| G9 Rust/CUDA-source | PARTIAL | cargo test/fmt/clippy green at HEAD; parity corpus not re-run per gate |
| G10 agent quality | PARTIAL | `hcs_agent_bench_selftest` passed; full harness pending |
| G11 training/adapter | PENDING | training backends not probed for 9B `qwen35` |
| G12 reliability/security | PENDING | no cancellation/corrupt-input runs yet |
| G13 UI/visual proof | PARTIAL | UI capture/a11y/keyboard/routes/e2e CTest all passed; screenshots for V24 not captured |
| G14 cloud CI/RC | PENDING | no CI run on V24 commit |
| G15 stable release | PENDING | owner-only decision |
| G16 immutable lineage | PENDING | ADR recorded; DAG implementation pending |
| G17 weight editing | PENDING | synthetic fixtures pending |
| G18 adapter merge/quant export | PENDING | methods pending |
| G19 AR→DLM training | PENDING | small-model reproduction pending |
| G20 DLM inference | PENDING | sampler pending |
| G21 image diffusion/LoRA | PENDING | SD-Turbo baseline re-audit pending |
| G22 diffusion distillation | PENDING | pilot pending |
| G23 teacher/student factory | PENDING | teacher traces pending |
| G24 agent orchestration/supply chain | PENDING | job state machine pending |
| G25 full V24 release | PENDING | final commit evidence pending |

Owner-only fields: A1 signing, A2 clean VM, A3 physical hardware/Intel/NVIDIA gates, stable tag.
Agents do not self-declare stable and do not waive these gates.
