# HCSUDA V5 — Multi-Modal Studio, Video/Image Pipeline & Cross-Vendor Plan

> **Target:** HCSUDA `v5.0.0`  
> **Foundation:** Built on `v4.0.0` (Vulkan 1.4 + CPU AVX2, `HddRamStreamBuffer`, `ImageStudio` Auto-Fit + 2× Upscaler, `hcsinfer` + `autoresearch` + `quantize`, `JSpaceProjector` + GGUF Tensor Editor, Cross-Platform Python Wheels, and Vercel WebGPU/WASM Studio).

## Status 2026-11-30 (measured)

The 2026-12-01 V5 engineering session records the charter waves and their mapping to
the V5.1–V5.5 milestones in [the session checkpoint](agent-scratchpad/SESSION.md).

`v5.0.0` is **not released or targeted** by the current masterplan
(`docs/MASTERPLAN_V4_STABLE.md` targets stable `v4.0.0`). Only V5.1 exists as a real slice:
`hcs::image::autoFitDimensions`, `generateStudioProofBmp`, a real 512×320 proof image and Vercel
tab 6. V5.2–V5.5 (tiled ONNX 4× upscaler, Wan 2.2 video pipeline, CLT/aLoRA, signed GUI installer,
cross-vendor QA) are **planned work with no shipped claim**. `hcsinfer image`/`video` require
user-supplied model/VAE/text-encoder files and an external `sd-cli`; they are experimental.

---

## 1. V5 Multi-Modal Image & Video Engine (`ImageStudio` + `sd-cli` Vulkan)

1. **Auto-Fit & Multi-Resolution Diffusion Pipeline:**
   - Any input image resolution (`333×211`, `1920×1080`, `4000×3000`) is automatically snapped to 16px-aligned diffusion grids (`hcs::image::autoFitDimensions`) with zero aspect distortion.
2. **Full FLUX.2-klein & Wan 2.2 Video Orchestration (HDD-Offloaded):**
   - Automatic discovery and bounded HDD → RAM → Vulkan staging (`HddRamStreamBuffer`) for diffusion transformer + VAE + text encoder (`--vae`, `--llm` / `--t5xxl`, `--diffusion-fa`, `--offload-to-cpu`).
   - Video frame-by-frame VAE decoding with dynamic UMA memory-budget throttling to prevent OOM spikes on 32 GB integrated systems (Radeon 680M).
3. **ONNX Super-Resolution Upscaler (2× / 4×):**
   - Tiled ONNX Runtime (DirectML/Vulkan/CPU) Real-ESRGAN / SwinIR upscaling with fallback to `hcs::image::upscale2xAndGrade` (Lightroom exposure/contrast/saturation grading).
4. **Multi-LoRA Stack & 4-Step Fast-Gen:**
   - Hot-swappable LoRA weights (including `flux2-klein-4step-lora` and `qwen25-coder-hcsuda-lora`) with per-LoRA strength sliders.

---

## 2. Photoshop / Lightroom-Style Desktop Studio & GUI Installer

1. **Native Desktop Studio (Qt 6 Quick / WebView2):**
   - Layer stack (Input → Auto-Fit → Diffusion/Inpaint → 2×/4× Upscale → Lightroom Tone Curve → Export PNG/BMP), side-by-side Before/After split slider, and live UMA telemetry HUD.
2. **GUI Installer (`HCSUDA-Setup-GUI-x64.exe`):**
   - Visual wizard with HDD Model Vault picker, UMA cap slider, Python wheel optional install, and Authenticode signing.

---

## 3. V5 Execution Milestones

| Wave | Deliverable | Gate |
|---|---|---|
| **V5.1** | `ImageStudio` Auto-Fit + 2× Lightroom Upscaler + Vercel Tab 6 | `test_image_studio.cpp` + real proof images |
| **V5.2** | Tiled ONNX ESRGAN 4× Upscaler + Multi-LoRA Stack (`hcsinfer image`) | Bounded UMA RAM under 4K upscale |
| **V5.3** | Wan 2.2 Video Frame-Chunked VAE + Flash-Attention Vulkan Pipeline | Real `.mp4`/`.webp` output on Radeon 680M |
| **V5.4** | J-Space CLT Attribution Graphs + Activated LoRA (`aLoRA`) | Multi-layer causal graph export + KV-preserving LoRA |
| **V5.5** | Signed GUI Installer + Cross-Vendor Intel/NVIDIA Vulkan + PyPI Wheels | Full CI + Clean-VM QA |
