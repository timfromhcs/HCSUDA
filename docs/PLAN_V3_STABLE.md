# HCSUDA V3 Stable — Master Architecture & Execution Plan

> **Target:** HCSUDA `v3.0.0` Stable Release  
> **Philosophy:** Local-first, memory-safe, truthful compatibility, zero kernel-mode driver replacement, and SOTA developer & AI interpretability UX.  
> **Predecessor:** `v2.0.0` (Vulkan 1.4 + CPU AVX2/FMA runtime, `HddRamStreamBuffer` live Q4_0/Q8_0/F16 quantize/dequantize, `hcsinfer` multi-modal CLI, opt-in CUDA Runtime compat header, Vercel WebGPU/WASM + Browser AI Studio).

---

## 1. Visual & Platform Experience: "HCSUDA Control Center" (NVIDIA App / GeForce-Style Unified GUI)

Inspired by modern 2025–2026 GPU control centers (NVIDIA App unified workspace, Mica/Acrylic OLED-dark UI `#0B0F17` + `#20D7C8` / `#38BDF8` accents, low-RAM native shell, zero forced login):

1. **GUI Installer (`HCSUDA-Setup-GUI-x64.exe`)**:
   - Native Windows GUI wizard (Inno Setup / WinUI3 or Qt 6 Quick) with Express vs. Custom install, HDD Model Vault path picker, UMA Memory Cap slider, optional WebView2/Qt runtime bundling, and SHA-256 + Authenticode code signing.
   - **Hard Rule:** Installs strictly user-mode files (`hcsuda_core`, tools, local service, Control Center). Never modifies `vulkan-1.dll`, Windows Driver Store, or kernel drivers.
2. **HCSUDA Control Center Desktop App (Qt 6 Quick / WebView2 Native Shell)**:
   - **Home & Telemetry HUD:** Live GPU clocks, UMA heap budget (`VK_EXT_memory_budget`), `HddRamStreamBuffer` throughput, temperature/utilization (via vendor-sanctioned APIs or explicit "unavailable"), and active workload cards.
   - **Compute & Driver Center:** Vulkan ICD probe, `hcsdoctor` capability matrix, `VkPipelineCache` manager, and per-app compute profiles.
   - **AI Workbench:** One-click local launch & monitoring for LLM (`llama.cpp` Vulkan), Image/Video (`stable-diffusion.cpp` Vulkan), STT (`whisper.cpp`), TTS (`Kokoro`/`Piper` ONNX), and Agent loops.
   - **CUDA Migration Studio (`hcsport` + `hcscc`):** Drag-and-drop `.cu` / `.ptx` inspector, live HCSIR/GLSL/SPIR-V lowering diff, and opt-in `hcsuda_cudart_compat` launcher.

---

## 2. Local-First Full AI & Training Stack (Small → Large → From-Scratch)

All AI capabilities are built and verified **locally first** on reference hardware (Ryzen 7 7735HS + Radeon 680M UMA + HDD model vault) before any cloud/demo parity:

1. **Multi-Modal Inference (`hcsinfer` + REST/MCP)**:
   - **LLM / VLM:** `llama.cpp` Vulkan backend with `HddRamStreamBuffer` chunked prefetch & live `Q4_0`/`Q8_0`/`F16` staging.
   - **Image & Video Diffusion:** `stable-diffusion.cpp` Vulkan backend with automatic `--vae` / `--llm` / `--offload-to-cpu` orchestration and UMA safety caps.
   - **Audio:** `whisper.cpp` Vulkan STT + ONNX Runtime Kokoro/Piper TTS.
   - **Autonomous Agent Loop:** Local tool-calling loop over `HCSBridge MCP` (Streamable HTTP + stdio) with bounded context & memory guardrails.
2. **Train From Scratch (Zero Base Model: Random Init + Synthetic Data)**:
   - **Random Weight Initializer:** Xavier/Kaiming/Normal PRNG initialization directly in `HCSUDA` Vulkan/CPU tensors (creating fresh `.gguf` / `.hcst` checkpoints from scratch without any pretrained weights).
   - **Synthetic Data Generator:** Local teacher-student / rule-based / procedural curriculum generator (TinyStories-style, math/code/logic pairs) streamed via `HddRamStreamBuffer`.
   - **Pretraining & LoRA/QLoRA Finetuning Engine:** Native HCSUDA Vulkan compute kernels (`gemm_f32`, `matmul_f32`, `transpose_f32`, AdamW + cosine LR schedule + gradient checkpointing) scaling from micro-transformers (1M–15M params) to 135M+ models, plus `llama-finetune` integration.
   - **Karpathy-Style `autoresearch` Synthetic Ratchet Loop (`hcsinfer autoresearch`):** Autonomous propose → train (bounded budget) → evaluate → keep/discard ratchet loop starting from Xavier random weights on synthetic curriculum data, mutating `hidden_dim`, `learning_rate`, and `seed` to monotonically drive down loss without human intervention.

### 2.1 Noob-Friendly Visual Playground & Agent Skills / MCP Easy-Use

- **1-Click Visual Playground (Local + WebGPU Cloud):** Guided presets for CUDA-clone kernels (`vecadd`, `matmul`, `reduce`, `Q4_0`/`Q8_0` dequantize), interactive Chat Benchmark with J-Space token inspection, drag-and-drop ONNX/GGUF tensor inspector, and live Autoresearch loss curve.
- **Agent Skills & MCP Easy-Use (`docs/skills/hcsuda-agent-skill.md`):** Ready-to-copy MCP stdio (`hcsbridge-mcp`), local REST (`hcsbridge-rest`), and CLI (`hcsinfer`, `hcsport`, `hcsgguf`, `hcsdoctor`) recipes so autonomous agents can discover GPUs, stream HDD models, run `autoresearch`, and inspect J-Space/GGUF tensors in one call.

---

## 3. SOTA Mechanistic Interpretability: "J-Space" Live Feature & Weight / GGUF Editor

Inspired by Anthropic's *Towards Monosemanticity*, Sparse Autoencoders (SAEs), Circuit Tracing, and Neuronpedia:

1. **J-Space Live Token, Circuit Tracing & Attribution Graph Visualizer**:
   - During text generation (or prompt prefill), hooks capture residual-stream / MLP activations per token and project them through a Sparse Autoencoder (SAE) / **Cross-Layer Transcoder (CLT)** dictionary.
   - **Attribution Graphs & Thought Patterns:** Traces directional causal effects across layers (revealing forward planning, entity routing, and hallucination-suppression circuits during live inference) with optional Automated Graph Description (ADAG) / Natural Language Autoencoder (NLA) summaries.
   - **Live UI while writing:** Every generated token is color-coded by top-active monosemantic features; hovering or clicking a token reveals which latent features ("J-space" coordinates), attention heads, and MLP neurons fired in real time.
   - **Live Feature Steering & Activated LoRA (aLoRA):** Interactive sliders amplify or suppress specific SAE/CLT feature vectors ($\phi_l = \phi_l + v$) in-flight without invalidating the KV cache, alongside KV-cache-friendly **aLoRA** hot-swapping for instant runtime weight adaptation.
2. **Visual GGUF & Weight Editor (`hcsgguf-studio`)**:
   - **Header & Metadata Editor:** Safely inspect, edit, and re-pack GGUF KV metadata, tokenizer entries, and chat templates with automatic SHA-256 verification.
   - **Tensor & Weight Surgeon:** Browse every layer/tensor (`blk.N.attn_q.weight`, `ffn_gate`, etc.), inspect weight histograms/norms, apply live `F32 ↔ F16 ↔ Q8_0 ↔ Q4_0` re-quantization per-tensor via `HddRamStreamBuffer`, ablate/clamp outlier weights, or bake SAE steering vectors directly into bias/projection tensors and export a valid `.gguf`.

---

## 4. Phased Milestones to V3 Stable

| Phase | Deliverable | Gate Criteria |
|---|---|---|
| **V3.1 — Native Control Center & GUI Installer** | Qt6/WebView2 shell + GUI Inno Setup installer + live telemetry HUD | Silent & GUI install/uninstall/upgrade + clean-VM QA pass |
| **V3.2 — Full Local Multi-Modal + Train-from-Scratch** | Image/Video/STT/TTS pipeline + Random-Init + Synthetic Data pretrainer | End-to-end loss convergence from random weights + bounded UMA memory |
| **V3.3 — J-Space Interpretability & GGUF/Weight Editor** | Live token-by-token SAE feature visualizer, steering sliders, GGUF tensor editor | Round-trip GGUF edit → valid `llama-cli` load + steering delta verified |
| **V3.4 — Cross-Vendor & Signing Release Gate** | Authenticode signing, Intel Arc + NVIDIA Vulkan QA, Cloud WebGPU parity | 100% CI + validation layers + signed `HCSUDA-Setup-v3.0.0-x64.exe` |

---

## 5. Non-Negotiable Guardrails (`AGENTS.md` Contract)

- Never claim "100% CUDA" or CUBIN/SASS execution on non-NVIDIA hardware; keep explicit compatibility tiers.
- Never replace system GPU drivers or `vulkan-1.dll`.
- Never fabricate benchmarks, screenshots, or hardware capabilities; all telemetry and interpretability metrics must come from real runs.
