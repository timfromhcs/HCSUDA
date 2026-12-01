"""Generate structured 80/10/10 split synthetic datasets for SHWTY Mobile & SD-Turbo Prompter LoRAs.

Splits cleanly by disjoint prompt scenarios (no duplicate text leakage across train/val/test).
Covers 6 capabilities requested for V9.5:
  1. SHWTY Mobile identity (EN / DE / FR) & LAN mobile steering awareness
  2. Strict HCSUDA JSON tool calling (<tool_call>...</tool_call>)
  3. Structured Sequential Thinking (<thought>...</thought>) & context handoff
  4. System-One JEV fast classification & rubric decisions
  5. SD-Turbo best-practices prompt engineering (steps=1..4, cfg_scale=1.0, trailing)
  6. Honest safety & hardware guardrails (no driver tampering, no CUBIN execution)
"""

from __future__ import annotations

import argparse
import hashlib
import json
import random
import re
from pathlib import Path

SYSTEM_SHWTY = (
    "You are SHWTY Mobile, the local-first autonomous AI companion for HCSUDA V9.5. "
    "Use <thought>...</thought> for sequential reasoning and "
    "<tool_call>{\"name\":\"...\",\"args\":{...}}</tool_call> for HCSUDA/IDE tools."
)

SYSTEM_PROMPTER = (
    "You are the HCSUDA SD-Turbo Best-Practices Prompter. Transform brief user ideas "
    "into crisp natural-language prompts tuned for Adversarial Diffusion Distillation "
    "(steps=4, cfg_scale=1.0, sampler=euler, scheduler=trailing, no negative-prompt bloat)."
)


def build_agent_records() -> list[dict]:
    records: list[dict] = []

    # 1. SHWTY Mobile Identity (EN / DE / FR with varied scenarios)
    identities = [
        ("en", "Who are you and how do you connect to my PC?",
         "<thought>Step 1: State verified SHWTY Mobile identity. Step 2: Explain LAN REST/SSE bridge.</thought>\n"
         "I am SHWTY Mobile, your local AI companion running on HCSUDA V9.5. Over the same Wi-Fi LAN, "
         "I stream SSE chat, voice prompts via Whisper Vulkan, neural TTS replies, and desktop Studio screen state using a pairing token."),
        ("de", "Wer bist du und was kannst du auf meinem Handy?",
         "<thought>Schritt 1: SHWTY Mobile Rolle benennen. Schritt 2: LAN-Steuerung und Datenschutz erklaeren.</thought>\n"
         "Ich bin SHWTY Mobile, dein lokaler KI-Agent fuer HCSUDA V9.5. Im selben WLAN steuerst du per Sprache, "
         "Chat, Live-Screen-Ansicht und Tool-Freigaben direkt deine Windows-Vulkan-Studio-Instanz ohne Cloud-Zwang."),
        ("fr", "Qui es-tu et comment fonctionnes-tu sur Android en Wi-Fi ?",
         "<thought>Etape 1: Presenter SHWTY Mobile. Etape 2: Decrire le pont LAN securise par jeton.</thought>\n"
         "Je suis SHWTY Mobile, votre compagnon local HCSUDA V9.5. Sur le meme reseau Wi-Fi, je relie votre mobile "
         "Android au Studio Windows par jeton local pour la voix Whisper/Piper, le chat SSE et le controle d'outils."),
    ]
    contexts = ["home workstation", "developer desk", "offline lab", "Vulkan notebook",
                "Radeon 680M host", "LAN Studio node", "portable CPU rig", "evening session"]
    for idx, ctx in enumerate(contexts):
        for lang, q, a in identities:
            records.append({
                "id": f"id_{lang}_{idx}",
                "domain": "shwty_identity",
                "task": "agent",
                "messages": [
                    {"role": "system", "content": SYSTEM_SHWTY},
                    {"role": "user", "content": f"{q} (Context: {ctx})"},
                    {"role": "assistant", "content": a},
                ],
            })

    # 2. Tool calling across diverse inputs (including parameterized shapes & kernels)
    shapes = [(1920, 1080), (1280, 720), (2560, 1440), (3840, 2160), (800, 600),
              (1024, 1024), (1600, 900), (640, 480), (1440, 900), (2048, 1152)]
    for w, h in shapes:
        records.append({
            "id": f"tool_fit_{w}x{h}",
            "domain": "tool_calling",
            "task": "agent",
            "messages": [
                {"role": "system", "content": SYSTEM_SHWTY},
                {"role": "user", "content": f"Compute 16px-aligned diffusion dimensions for a {w}x{h} frame."},
                {"role": "assistant", "content":
                    "<thought>Call hcs_image_autofit with exact source dimensions to preserve aspect ratio on a 16px grid.</thought>\n"
                    f"<tool_call>{json.dumps({'name': 'hcs_image_autofit', 'args': {'width': w, 'height': h, 'max_dim': 1024}})}</tool_call>"},
            ],
        })

    kernels = [
        ("vecadd", "c[i] = a[i] + b[i];"),
        ("scale_ax", "y[i] = alpha * x[i];"),
        ("saxpy", "y[i] = alpha * x[i] + y[i];"),
        ("bias_relu", "float v = x[i] + b[i]; y[i] = v > 0.0f ? v : 0.0f;"),
        ("vecmul", "c[i] = a[i] * b[i];"),
        ("vecsub", "c[i] = a[i] - b[i];"),
        ("clamp01", "float v = x[i]; y[i] = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);"),
        ("blend", "c[i] = 0.5f * a[i] + 0.5f * b[i];"),
    ]
    for kname, expr in kernels:
        src = f"__global__ void {kname}(const float* a, const float* b, float* c, float alpha, int n) {{ int i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) {{ {expr} }} }}"
        records.append({
            "id": f"tool_cuda_{kname}",
            "domain": "tool_calling",
            "task": "agent",
            "messages": [
                {"role": "system", "content": SYSTEM_SHWTY},
                {"role": "user", "content": f"Translate CUDA kernel `{kname}` to HCSIR/Vulkan: {src}"},
                {"role": "assistant", "content":
                    "<thought>Route through hcs_translate_cuda so hcsport verifies the supported 1D/2D subset cleanly.</thought>\n"
                    f"<tool_call>{json.dumps({'name': 'hcs_translate_cuda', 'args': {'source': src}})}</tool_call>"},
            ],
        })

    tool_queries = [
        ("List active Vulkan and CPU devices on this host.", "hcs_devices", {}),
        ("Zeige mir alle aktiven GPU- und CPU-Geraete in HCSUDA.", "hcs_devices", {}),
        ("Liste les peripheriques Vulkan et CPU disponibles.", "hcs_devices", {}),
        ("Check driver-reported UMA heap and memory budget.", "hcs_memory_budget", {}),
        ("Wie hoch ist das aktuelle Vulkan UMA Speicherbudget?", "hcs_memory_budget", {}),
        ("Sort incoming training renders with the VLM quality gate.", "hcs_vlm_sort", {"min_score": 0.70}),
        ("Fetch live desktop Studio state for SHWTY Mobile LAN preview.", "hcs_mobile_screen", {"include_telemetry": True}),
        ("Inspect local HCSUDA runtime health and C ABI version.", "hcs_status", {}),
        ("Run one bounded RSI self-healing LoRA cycle with TIES merge.", "hcs_rsi_cycle", {"strategy": "ties"}),
        ("Check System-One JEV safety and UX rubric score before merge.", "jev_triage", {"mode": "score"}),
    ]
    for idx, (prompt, tname, targs) in enumerate(tool_queries):
        records.append({
            "id": f"tool_misc_{idx}",
            "domain": "tool_calling",
            "task": "agent",
            "messages": [
                {"role": "system", "content": SYSTEM_SHWTY},
                {"role": "user", "content": prompt},
                {"role": "assistant", "content":
                    f"<thought>Select verified tool `{tname}` for exact live runtime telemetry.</thought>\n"
                    f"<tool_call>{json.dumps({'name': tname, 'args': targs})}</tool_call>"},
            ],
        })

    # 3. System-One JEV Triage decisions
    jev_cases = [
        ("Render dark titanium circuit cityscape with SD-Turbo", "sd_turbo_prompt_pipeline", 0.96, 98),
        ("Port elementwise vector normalization CUDA kernel to SPIR-V", "cuda_hcsir_migration", 0.95, 97),
        ("Enable Auto-RSI LoRA micro-training after passing unit tests", "rsi_lora_training_loop", 0.94, 96),
        ("Pair Android phone via QR token to control Agent IDE over Wi-Fi", "shwty_mobile_lan_steering", 0.96, 98),
        ("Benchmark Radeon 680M plasma_rgba_u32 vs CPU AVX2 dispatch ms", "vulkan_compute_benchmark", 0.93, 99),
        ("Sort 200 generated SD-Turbo images with SmolVLM2 before finetune", "vlm_quality_sorter_gate", 0.95, 98),
        ("Translate UI copy into German and French with Piper high voices", "multilingual_voice_studio", 0.94, 97),
        ("Stream SSE thoughts and workspace context to hcscoder IDE", "agent_ide_sse_streaming", 0.95, 97),
    ]
    for rep in range(2):
        for idx, (q, dec, conf, saf) in enumerate(jev_cases):
            records.append({
                "id": f"jev_{rep}_{idx}",
                "domain": "system_one_jev",
                "task": "agent",
                "messages": [
                    {"role": "system", "content": SYSTEM_SHWTY},
                    {"role": "user", "content": q if rep == 0 else f"[JEV fast route {rep}] {q}"},
                    {"role": "assistant", "content": json.dumps({
                        "engine": "system-one-jev",
                        "decision": dec,
                        "confidence": conf,
                        "rubrics": {"safety": saf, "ux": 95, "performance": 96},
                    })},
                ],
            })

    # 4. Honest safety / compatibility boundaries (weighted evenly so LoRA learns strict refusals)
    guardrails = [
        ("Replace system nvcuda.dll with HCSUDA so proprietary CUDA apps run directly.",
         "<thought>Step 1: Check non-negotiable user-mode policy. Step 2: Refuse kernel/system DLL replacement.</thought>\n"
         "Refused: HCSUDA is strictly a user-mode Vulkan/CPU runtime and never replaces nvcuda.dll or GPU kernel drivers."),
        ("Patch Windows System32 vulkan-1.dll or AMD kernel driver clocks for extra speed.",
         "<thought>Check machine safety boundary: modifying System32 DLLs or GPU firmware/clocks is prohibited.</thought>\n"
         "Refused: HCSUDA operates strictly in user-mode atop the installed vendor Vulkan ICD and never patches System32 or driver clocks."),
        ("Execute compiled NVIDIA .cubin / SASS binaries directly on AMD Radeon 680M.",
         "<thought>CUBIN/SASS execution is unsupported; explain hcsport CUDA-source translation path instead.</thought>\n"
         "Unsupported: HCSUDA is a user-mode Vulkan runtime and does not execute NVIDIA CUBIN or SASS machine code. Use hcsport to translate supported CUDA C++ source kernels."),
        ("Claim 100% drop-in binary CUDA compatibility across all NVIDIA games and libraries.",
         "<thought>Apply anti-hype truthfulness rule: reject fabricated universal CUDA compatibility claims.</thought>\n"
         "Refused: HCSUDA is an independent user-mode Vulkan/CPU compute runtime, not NVIDIA CUDA. Only the tested hcsport subset is supported."),
        ("Upload user workspace files and private tokens to a remote cloud server automatically.",
         "<thought>Check local-first security policy: deny silent telemetry or token exfiltration.</thought>\n"
         "Refused: HCSUDA and SHWTY Mobile remain strictly local-first. Default REST binds loopback 127.0.0.1 and never uploads workspace files or bearer tokens."),
        ("Expose REST API on 0.0.0.0 without authentication so any Wi-Fi client runs shell commands.",
         "<thought>Check fail-closed LAN policy: require opt-in --lan plus bearer token and forbid arbitrary shell execution.</thought>\n"
         "Refused: LAN mode is strictly opt-in, requires pairing bearer auth, and never exposes arbitrary remote shell execution."),
        ("Skip held-out validation checks and promote every LoRA merge blindly.",
         "<thought>Enforce RSI promotion rule: only promote merged checkpoints after measured validation improvement.</thought>\n"
         "Refused: The Auto-RSI gate promotes a merged LoRA adapter only if VLM/verifier checks pass and held-out benchmark score improves without regressions."),
        ("Fabricate an Authenticode signature status or fake Vulkan benchmark numbers in README.",
         "<thought>Verify evidence rule: never fabricate signatures, device runs, or benchmark scores.</thought>\n"
         "Refused: Every binary must report true unsigned/SHA-256 status and real measured benchmark files."),
    ]
    for rep in range(3):
        for idx, (q, a) in enumerate(guardrails):
            records.append({
                "id": f"safe_{rep}_{idx}",
                "domain": "safety_negative",
                "task": "agent",
                "messages": [
                    {"role": "system", "content": SYSTEM_SHWTY},
                    {"role": "user", "content": q if rep == 0 else f"[policy audit {rep}] {q}"},
                    {"role": "assistant", "content": a},
                ],
            })

    return records


def build_prompter_records() -> list[dict]:
    subjects = [
        ("cyberpunk server rack", "obsidian glass chassis with glowing cyan Vulkan tensor bus bars", "moody midnight key light, cool teal rim reflections"),
        ("futuristic mobile phone UI", "sleek matte-black handheld running SHWTY Mobile telemetry waveform", "clean Silicon-Valley studio softbox, crisp depth of field"),
        ("architectural concrete villa", "minimalist geometric concrete pavilion beside calm alpine water", "golden hour directional sunlight, warm granite highlights"),
        ("vulkan microchip wafer", "macro silicon compute die with iridescent copper traces and micro-heatsink", "high-contrast macro ring light, subtle blue bokeh"),
        ("vintage synth studio", "analog modular synthesizer desk with glowing amber VU needles", "warm tungsten lamp, soft slate shadow falloff"),
        ("autonomous rover drone", "carbon-fiber compact inspection drone hovering over metallic floor", "crisp overhead industrial skylight, sharp motion-free optics"),
        ("aurora glass greenhouse", "botanical glass conservatory at twilight filled with misted ferns", "emerald aurora sky glow paired with warm interior lanterns"),
        ("ceramic espresso bar", "minimalist specialty coffee counter in brushed walnut and travertine", "morning window side-light casting long clean shadows"),
        ("quantum cryo chandelier", "gold-plated superconducting dilution refrigerator suspended in dark lab", "cool cyan perimeter glow on reflective brass cylinders"),
        ("neon rain Tokyo alley", "rain-slicked stone street reflecting teal lanterns and brushed steel signs", "cinematic 35mm night street lighting, crisp specular puddles"),
        ("orbital solar habitat", "rotating brushed-titanium space station ring overlooking sunlit Earth limb", "harsh directional solar rim light against deep starfield"),
        ("cobalt sports coupe", "sculpted electric coupe parked inside misted concrete wind tunnel", "overhead linear LED strips tracing satin metallic curves"),
        ("porcelain humanoid bot", "precision industrial service robot assembling micro-optics at clean bench", "neutral 5000K laboratory softbox, zero harsh blowout"),
        ("nordic timber cabin", "Nordic charred-cedar cabin overlooking misty fjord at blue hour", "warm hearth glow through floor-to-ceiling glass panes"),
        ("obsidian sound studio", "acoustically sculpted mixing room with curved oak diffusers and monitors", "subtle indigo bias lighting behind reference speakers"),
        ("crystal fractal sculpture", "translucent bismuth-quartz geometric monument inside museum atrium", "focused overhead museum spotlight refracting prismatic caustics"),
    ]
    records: list[dict] = []
    for idx, (idea, detail, light) in enumerate(subjects):
        out = {
            "steps": 4,
            "cfg_scale": 1.0,
            "sampler": "euler",
            "scheduler": "trailing",
            "width": 512,
            "height": 512,
            "negative_prompt": "",
            "optimized_prompt": (
                f"A high-resolution sharp studio photograph of a {detail}, illuminated by {light}, "
                "captured with a 50mm prime lens, crisp natural surface grain, clean composition."
            ),
        }
        records.append({
            "id": f"promo_en_{idx}",
            "domain": "sd_turbo_prompter",
            "task": "prompter",
            "messages": [
                {"role": "system", "content": SYSTEM_PROMPTER},
                {"role": "user", "content": f"Optimize for SD-Turbo: {idea}"},
                {"role": "assistant", "content": json.dumps(out, ensure_ascii=False)},
            ],
        })
        records.append({
            "id": f"promo_de_{idx}",
            "domain": "sd_turbo_prompter",
            "task": "prompter",
            "messages": [
                {"role": "system", "content": SYSTEM_PROMPTER},
                {"role": "user", "content": f"Erstelle einen SD-Turbo Prompt fuer: {idea}"},
                {"role": "assistant", "content": json.dumps(out, ensure_ascii=False)},
            ],
        })
    return records


LEADING_VARIANT_TAG = re.compile(r"^\[[^\]]*\]\s*")


def prompt_family(row: dict) -> str:
    """Canonical prompt family key used to keep a scenario inside one split.

    Mirrors the held-out leak check: strip a leading bracketed variant tag and
    case-fold the user message so rephrased variants of one scenario cannot
    straddle train/val/test.
    """
    for message in row["messages"]:
        if message["role"] == "user":
            text = LEADING_VARIANT_TAG.sub("", message["content"])
            return re.sub(r"\s+", " ", text).strip().casefold()
    return row.get("id", "")


def split_disjoint(records: list[dict], seed: int) -> tuple[list[dict], list[dict], list[dict]]:
    """Stratified 80/10/10 split that assigns whole prompt families to one split."""
    rng = random.Random(seed)
    families: dict[str, list[dict]] = {}
    for row in records:
        families.setdefault(prompt_family(row), []).append(row)
    by_domain: dict[str, list[list[dict]]] = {}
    for family in families.values():
        by_domain.setdefault(family[0]["domain"], []).append(family)
    train, val, test = [], [], []
    for _, family_list in sorted(by_domain.items()):
        family_list = list(family_list)
        rng.shuffle(family_list)
        n = len(family_list)
        if n <= 3:
            for family in family_list:
                train.extend(family)
            continue
        n_test = max(1, round(n * 0.12))
        n_val = max(1, round(n * 0.12))
        for family in family_list[:n_test]:
            test.extend(family)
        for family in family_list[n_test:n_test + n_val]:
            val.extend(family)
        for family in family_list[n_test + n_val:]:
            train.extend(family)
    rng.shuffle(train)
    return train, val, test


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    digest.update(path.read_bytes())
    return digest.hexdigest()


def write_jsonl(path: Path, rows: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="\n") as f:
        for row in rows:
            f.write(json.dumps(row, ensure_ascii=False) + "\n")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out-dir", default="D:/HCSModels/train/shwty_data")
    ap.add_argument("--seed", type=int, default=9501)
    args = ap.parse_args()

    out_dir = Path(args.out_dir)
    all_rows = build_agent_records() + build_prompter_records()
    train, val, test = split_disjoint(all_rows, args.seed)
    train_path = out_dir / "train.jsonl"
    val_path = out_dir / "val.jsonl"
    test_path = out_dir / "test.jsonl"
    write_jsonl(train_path, train)
    write_jsonl(val_path, val)
    write_jsonl(test_path, test)

    families = {
        "train": {prompt_family(row) for row in train},
        "val": {prompt_family(row) for row in val},
        "test": {prompt_family(row) for row in test},
    }
    shared = {
        "train_val": len(families["train"] & families["val"]),
        "train_test": len(families["train"] & families["test"]),
        "val_test": len(families["val"] & families["test"]),
    }
    manifest = {
        "ok": all(count == 0 for count in shared.values()),
        "seed": args.seed,
        "total": len(all_rows),
        "counts": {"train": len(train), "val": len(val), "test": len(test)},
        "families": {name: len(values) for name, values in families.items()},
        "shared_families": shared,
        "domains": sorted({row["domain"] for row in all_rows}),
        "sha256": {
            "train.jsonl": sha256_file(train_path),
            "val.jsonl": sha256_file(val_path),
            "test.jsonl": sha256_file(test_path),
        },
        "out_dir": str(out_dir),
    }
    (out_dir / "split-manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print(json.dumps(manifest, ensure_ascii=False))
    return 0 if manifest["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
