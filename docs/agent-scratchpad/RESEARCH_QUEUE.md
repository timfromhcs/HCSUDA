# Research queue

## Checked 2026-12-01

- Khronos SPIR-V physical layout defines five header words and instruction lengths in the high 16 bits. Apply a bounded intake check in Wave 1. Full Vulkan validation remains an integration item. [SPIR-V specification](https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html#_physical_layout_of_a_spir_v_module_and_instruction) · [VkShaderModuleCreateInfo](https://docs.vulkan.org/refpages/latest/refpages/source/VkShaderModuleCreateInfo.html)
- Vulkan dispatch limits are per axis, and memory budget/usage values may vary with system load. Check the real device properties before command recording and review current admission policy against heap budgets. [vkCmdDispatch](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdDispatch.html) · [Vulkan memory allocation](https://docs.vulkan.org/spec/latest/chapters/memory.html)
- MCP 2026-07-28 was finalized with a stateless lifecycle. Wave 2 must preserve the tested 2025-11-25 stdio client path and independently qualify the newer revision. [Official specification](https://modelcontextprotocol.io/specification/2026-07-28)
- Upstream llama.cpp still documents a Vulkan build. Wave 3 must pin a source revision, verify licensing and record real generation evidence before promotion. [Upstream build documentation](https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md)

## Pending by wave

- Wave 2: Clang/LLVM, MLIR/SPIR-V, IREE, HIPIFY, SYCLomatic, chipStar and ZLUDA coverage and licensing.
- Wave 3: GGUF, quantization quality and KV memory measurements on the reference profile.
- Waves 4–7: FLUX, Wan, encoder and ASR/TTS licensing; fine-tuning reference tools; adapter quality and bounded resource usage.
- Waves 8–9: clean-VM method, SBOM, provenance and release signing.
