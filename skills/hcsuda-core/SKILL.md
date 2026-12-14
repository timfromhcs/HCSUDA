---
name: hcsuda-core
description: Run local Vulkan/CPU compute, HCSIR compilation, CUDA-source migration, model-vault checks and hardware probes through HCSUDA CLI, loopback REST or stdio MCP. Local-first; never upload prompts, weights or data.
---

# HCSUDA Core

Use this skill when a task needs the HCSUDA runtime rather than a generic GPU stack.

## Discovery (metadata only, ~100 tokens)

- Runtime: user-mode Vulkan 1.4 plus CPU AVX2/FMA fallback; no kernel-driver replacement.
- Interfaces: `hcsbridge-rest` on loopback (`127.0.0.1:8712`), `hcsbridge-mcp` over stdio, CLI tools (`hcsinfer`, `hcsport`, `hcsgguf`, `hcsdoctor`, `hcsbench`, `hcsdlm`).

## Body

1. Probe first: `hcsinfer probe --json` and `GET /api/v1/health`.
2. Read-only MCP tools (actual server names): `hcsuda_status`, `hcsuda_list_devices`, `hcsuda_get_memory_budget`, `hcsuda_list_models`, `hcsuda_inspect_model`, `hcsuda_probe_backends`, `hcsuda_get_diagnostics`, `hcsuda_get_compatibility_report`, `hcsuda_image_autofit`, `hcsuda_translate_cuda`, `hcsuda_vlm_capabilities`, `hcsuda_qlora_status`. Training/distillation workflows: see the `hcsuda-trainer-teacher` skill.
3. CUDA-source migration is source translation to HCSIR, never CUBIN/SASS emulation. Unsupported opcodes fail closed.
4. Model vault accesses metadata only; mmap bytes are not resident RAM. Verify SHA-256 before any model is used.
5. Fail closed on unsupported architecture, tokenizer mismatch, malformed checkpoint or memory-budget overflow.
6. Never change system DLLs, drivers, pagefile, global environment or BIOS settings.

## Resources on demand

- `docs/STATUS_CURRENT.md` — published truth.
- `docs/KNOWN_LIMITATIONS.md`, `docs/compatibility/cuda-api-matrix.md` — exact support tiers.
- `docs/AGENT_COORDINATION.md` — agent workflow and gate discipline.
