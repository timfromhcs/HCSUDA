# Research Round 1 — Pascal/CUDA reality on this machine (V25.2, 2026-12-10)

> Measured/verified where marked `MEASURED`; external claims carry URL + retrieval date. The inherited "No fake CUDA" rule is superseded **only for this machine** by explicit owner instruction.

## 1. MEASURED machine inventory

| Probe | Command | Result |
|---|---|---|
| GPU/driver | `nvidia-smi` | `Tesla P4`, `TCC`, `7680 MiB`, 0% util, 9 MiB used; `Quadro P400`, `WDDM`, `2048 MiB`, 1042 MiB used |
| Compute capability | `nvidia-smi --query-gpu=name,compute_cap,memory.total,driver_version --format=csv` | `Tesla P4, 6.1, 7680 MiB, 582.78`; `Quadro P400, 6.1, 2048 MiB, 582.78` |
| Reported CUDA | `nvidia-smi` header | `CUDA Version: 13.0` (driver capability, **not** installed toolkit) |
| Toolkit | `nvcc --version` | not on PATH; no CUDA directory → **no toolkit installed** |
| Build tools | `cmake`, `rustc`, `cargo`, `cl.exe` | none found initially |
| Python | `python --version` | 3.14.7 (system); pip 26.2.1 |
| Vulkan loader | `vulkaninfo --summary` | 1.4.309, 19 instance extensions |
| Package manager | `winget --version` / `winget show Nvidia.CUDA --versions` | 1.30.320; CUDA 12.9 offered |
| Disk | `Get-PSDrive C` | 132.2 GB free |
| HF cache | `~/.cache/huggingface` | 354 MB, only `models--Kijai--WanVideo_comfy` |

**R1-F1:** The machine has a capable Pascal datacenter GPU but **no CUDA build toolchain**. Every CUDA package starts with a pinned bootstrap and fail-closed capability probe.

## 2. The Pascal compatibility cliff

| Component | Safe pin | Do NOT use | Source |
|---|---|---|---|
| CUDA Toolkit | 12.4–12.9 (**12.9**) | 13.x | CUDA 13 release notes: Pascal offline compile removed |
| cuDNN | 9.10.x or 8.x | 9.11+ | Pascal Survival Guide |
| PyTorch | 2.7.1 + cu126 | 2.8+ cu128/129 | PyTorch RFC #190385 |
| Python for PyTorch | 3.11/3.12 | 3.14 | torch 2.7.1 cu126 matrix |
| TensorRT | 9.x or avoid | 10.x | TRT 10 needs SM 7.5+ |
| llama.cpp | b13099 `-DGGML_CUDA=ON -DCMAKE_CUDA_ARCHITECTURES=61` | generic native | Pascal DP4A path |

**R1-F3:** upstream Pascal-specific behaviour: `mmq-config-pascal-dp4a.cuh` I=64→128 `upstream-reported +12% pp512` (issue #30235); `GGML_CUDA_DISABLE_FUSION=1` avoids `upstream-reported 20–36%` decode regression (#32229). Do not blindly apply; measure local baseline first.

**R1-F4:** Tesla P4 is TCC (correct compute target); Quadro P400 is WDDM display GPU — never offload compute there, never change driver modes.

## 3. Framework survey

SGLang/vLLM dLLM need modern torch → blocked by Pascal wheel cliff; trida-stack is an architecture reference (PolyForm-NC kernels not redistributable); llama.cpp is the primary AR teacher; HCSUDA stays orchestrator/vault/memory/API/UI.

## 4. OOM evidence

B-007: Vulkan 9B full offload crashed the old PC via OOM protection with no exit code. Rule: preflight `free_vram`, `required_vram`, `host_headroom`, `budget = min(free−reserve, policy_cap)`, explicit confirm, `MEMORY_BUDGET` on breach, no retry with relaxed flags.

## 5. Decisions

R1-D1 pinned toolchain bootstrap; R1-D2 CUDA additive to CPU/Vulkan; R1-D3 Pascal tuning evidence-gated; R1-D4 dLLM server thin local façade.

## 6. Non-claims

No CUDA kernel compiled, no model downloaded, no benchmark, no training on this PC at writing time.

*Made with love by HCSMedia & timfromhcs.*