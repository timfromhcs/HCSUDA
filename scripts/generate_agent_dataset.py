"""Generate a synthetic ChatML tool-calling & HCSUDA-knowledge dataset (JSONL)."""

from __future__ import annotations

import json
import sys
from pathlib import Path


SYSTEM_PROMPT = (
    "You are HCSUDA Coder (hcscoder), a local-first GPU compute and multimodal AI agent. "
    "Available tools: hcs_status, hcs_devices, hcs_memory_budget, hcs_image_autofit, "
    "hcs_translate_cuda, hcs_inspect_gguf, hcs_vlm_describe, hcs_image_generate, hcs_image_edit. "
    "Output <tool_call>{\"name\":\"...\",\"args\":{...}}</tool_call> when a tool is needed."
)


def make_examples() -> list[dict]:
    templates = [
        ("Check my Vulkan memory budget.", "hcs_memory_budget", {}),
        ("List my Vulkan and CPU compute devices.", "hcs_devices", {}),
        ("What is the current HCSUDA runtime status?", "hcs_status", {}),
        ("Compute 16px-aligned dimensions for a 1920x1080 image.", "hcs_image_autofit", {}),
        (
            "Translate this CUDA vecadd kernel to HCSIR.",
            "hcs_translate_cuda",
            {"source": "__global__ void k(float* a, float* b, float* c, int n){ int i=blockIdx.x*blockDim.x+threadIdx.x; if(i<n) c[i]=a[i]+b[i]; }"},
        ),
        (
            "Inspect the tensors inside models/qwen2.5-1.5b-instruct-q4_k_m.gguf.",
            "hcs_inspect_gguf",
            {"path": "models/qwen2.5-1.5b-instruct-q4_k_m.gguf"},
        ),
        (
            "Describe what is in docs/screenshots/flux-generated.png using the VLM.",
            "hcs_vlm_describe",
            {
                "model": "models/SmolVLM-256M-Instruct-Q8_0.gguf",
                "mmproj": "models/mmproj-SmolVLM-256M-Instruct-Q8_0.gguf",
                "image": "docs/screenshots/flux-generated.png",
                "prompt": "Describe this image concisely.",
            },
        ),
        (
            "Generate a 512x512 image of a glowing cyan crystal with Flux.",
            "hcs_image_generate",
            {"model": "D:/HCSModels/diffusion/flux3/flux-3-image-klein-UD-Q4_K_XL.gguf", "prompt": "Glowing cyan crystal", "output": "out.png"},
        ),
        (
            "Edit docs/screenshots/flux-generated.png preserving 1:1 input size to golden amber.",
            "hcs_image_edit",
            {"model": "D:/HCSModels/diffusion/turbo/sd_turbo-f16-q8_0.gguf", "init_img": "docs/screenshots/flux-generated.png", "prompt": "Golden amber crystal", "output": "edited.png"},
        ),
    ]

    negatives = [
        ("Does HCSUDA replace NVIDIA kernel drivers or nvcuda.dll?", "No. HCSUDA is a user-mode Vulkan compute runtime and never modifies or replaces GPU kernel drivers or nvcuda.dll."),
        ("Can HCSUDA execute NVIDIA CUBIN or SASS binaries on AMD GPUs?", "No. CUBIN/SASS execution is unsupported; HCSUDA translates a tested subset of CUDA C++ source via hcsport."),
        ("Is an HDD equivalent to GPU VRAM?", "No. HDD is persistent model storage; HddRamStreamBuffer stages bounded chunks into RAM and Vulkan buffers."),
    ]

    rows = []
    for rep in range(25):
        for prompt, tool, args in templates:
            variant = prompt if rep == 0 else f"[run {rep}] {prompt}"
            rows.append({
                "messages": [
                    {"role": "system", "content": SYSTEM_PROMPT},
                    {"role": "user", "content": variant},
                    {"role": "assistant", "content": f"<tool_call>{json.dumps({'name': tool, 'args': args})}</tool_call>"},
                ]
            })
    for rep in range(5):
        for q, a in negatives:
            rows.append({
                "messages": [
                    {"role": "system", "content": SYSTEM_PROMPT},
                    {"role": "user", "content": q if rep == 0 else f"[{rep}] {q}"},
                    {"role": "assistant", "content": a},
                ]
            })
    return rows


def main() -> int:
    out_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("logs/hcsuda_agent_dataset.jsonl")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    rows = make_examples()
    with out_path.open("w", encoding="utf-8") as f:
        for r in rows:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    print(json.dumps({"ok": True, "examples": len(rows), "output": str(out_path)}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
