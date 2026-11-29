# Multimodal / training research (2026-11-29)

Web-verified facts gathered for the user's request to research LLM, VLM, image, video, finetune and
train options. Every claim below is attributed; none is a HCSUDA capability claim.

## LLM/VLM inference via pinned external adapter (feasible future slice)

- llama.cpp exposes a C API: `llama_model_load_from_file(path, llama_model_params)` with
  `n_gpu_layers` to offload layers, and `llama_context_params` for context/batch. Source:
  <https://github.com/ggml-org/llama.cpp/blob/master/include/llama.h> and
  <https://github.com/ggml-org/llama.cpp/blob/master/examples/simple/simple.cpp>.
- Vulkan is a supported ggml backend (`ggml-vulkan`); it is built separately and loaded at runtime.
  Source: <https://wiki.archlinux.org/title/Llama.cpp> and the llama.cpp build docs.
- SmolVLM uses an additional `mmproj` GGUF vision projector; both files are in our local inventory.
  Source: <https://huggingface.co/ggml-org/SmolVLM-256M-Instruct-GGUF>.
- Conclusion: a future HCSUDA adapter can wrap this API behind feature detection, a memory cap,
  cancellation and honest backend reporting. It must be pinned and licensed, not bundled blindly.

## Finetuning / training (external only, CPU-focused)

- llama.cpp has an in-tree `llama-finetune` utility that can LoRA-finetune quantized GGUF files on
  CPU. Sources: <https://docs.gaianet.ai/tutorial/llamacpp/>,
  <https://manpages.debian.org/testing/llama.cpp-examples/llama-finetune.1.en.html>.
- Upstream PRs show LoRA training support is recent and incomplete: #10544/#28520 training base and
  #31258 LoRA on top, explicitly the "CPU part"; flash-attention is disabled because it has no
  backward pass. Sources: <https://api.github.com/repos/ggml-org/llama.cpp/pulls/31258>,
  <https://github.com/ggml-org/llama.cpp/issues/4724> (GPU finetune does not fully use the GPU).
- Conclusion: finetuning is a **roadmap** item through a pinned external CPU backend. HCSUDA V1 has
  no autograd, optimizer or training loop and must not claim training.

## Image / video generation (external runtime only)

- stable-diffusion.cpp is a C/C++ inference engine with full Vulkan support, accepts GGUF, and covers
  SD, Flux, Wan, Qwen-Image and Z-Image. Sources:
  <https://github.com/leejet/stable-diffusion.cpp>,
  <https://github.com/leejet/stable-diffusion.cpp/blob/master/docs/build.md>.
- Image GGUFs need a VAE companion file in many workflows; e.g. Qwen-Image-2.1 uses
  `--vae ...safetensors --llm ...`. Source:
  <https://github.com/leejet/stable-diffusion.cpp/issues/2083>.
- Video: Wan2.1-T2V-1.3B GGUF (≈655 MB, Apache-2.0) is in our inventory; LTX-Video 0.9.6 distilled
  is ≈899 MB but its HF license tag is `other`, so it was deliberately not downloaded.
- Conclusion: image/video generation is possible through an external pinned runtime with our stored
  weights, but is **not** an HCSUDA V1 feature and must be labeled as such.

## Division of work

The cloud agent was assigned `docs/design/ADAPTER_INTERFACE_PROPOSAL.md` (future llama.cpp Vulkan
adapter design) and the training/image/video licensing research. This file records my portion so
the two halves can be merged without conflicting edits.
