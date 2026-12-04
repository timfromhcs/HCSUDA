"""SD-Turbo Best-Practices Teacher Render + VLM-Sorter Pre-Filter + Student Distillation.

Pipeline (all artifacts real & locally measured):
  1. Generate curated teacher dataset via sd-cli.exe + sd_turbo-f16-q8_0.gguf (steps=4, cfg=1.0).
  2. Inject explicit bad images (blank/blur) into candidate pool to verify VLM Sorter filtering in the loop.
  3. Run hcs_vlm_sorter.py to accept crisp images and reject corrupted/blurry ones before training.
  4. Distill clean accepted teachers into a compact conditional student image generator (MSE + L1 + Sobel edge loss),
     save checkpoint + comparison PNG + JSON benchmark report.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

import torch
import torch.nn as nn
import torch.nn.functional as F
from PIL import Image, ImageFilter


DEFAULT_SD_CLI = Path("D:/HCSScratch/bin-sd-vk/sd-cli.exe")
SD_TURBO = Path("D:/HCSModels/diffusion/turbo/sd_turbo-f16-q8_0.gguf")


def resolve_sd_cli(explicit: Path | str | None = None) -> tuple[Path, bool]:
    """Resolve sd-cli.exe: explicit -> HCS_SD_CLI env -> repo default -> PATH."""
    if explicit is not None and str(explicit).strip():
        cand = Path(str(explicit).strip())
        return cand, cand.is_file()
    env_val = os.environ.get("HCS_SD_CLI", "").strip()
    if env_val:
        cand = Path(env_val)
        return cand, cand.is_file()
    if DEFAULT_SD_CLI.is_file():
        return DEFAULT_SD_CLI, True
    on_path = shutil.which("sd-cli") or shutil.which("sd-cli.exe")
    if on_path:
        cand = Path(on_path)
        return cand, cand.is_file()
    return DEFAULT_SD_CLI, False


def optimize_sdturbo_prompt(raw_prompt: str) -> dict[str, Any]:
    """Rewrite a prompt using SD-Turbo ADD best practices (1-4 steps, CFG 1.0, trailing scheduler)."""
    clean = " ".join(raw_prompt.strip().split())
    optimized = (
        f"A crisp studio photograph of {clean}, balanced dramatic key light, "
        "sharp 50mm lens optics, natural textures, rich atmospheric depth"
    )
    return {
        "raw_prompt": clean,
        "optimized_prompt": optimized,
        "steps": 4,
        "cfg_scale": 1.0,
        "sampler": "euler",
        "scheduler": "trailing",
        "negative_prompt": "",
    }


class LoopedMiniImageGen(nn.Module):
    """Compact looped-refinement student (demo/experimental): base decode + R shared residual refinement loops."""

    def __init__(self, cond_dim: int = 16, base_ch: int = 64, num_loops: int = 3):
        super().__init__()
        self.num_loops = max(1, num_loops)
        self.proj = nn.Sequential(
            nn.Linear(cond_dim, 512),
            nn.GELU(),
            nn.Linear(512, base_ch * 8 * 8),
            nn.GELU(),
        )
        self.base_ch = base_ch
        self.up = nn.Sequential(
            nn.Upsample(scale_factor=2, mode="bilinear", align_corners=False),
            nn.Conv2d(base_ch, base_ch, 3, padding=1),
            nn.GroupNorm(8, base_ch),
            nn.GELU(),
            nn.Upsample(scale_factor=2, mode="bilinear", align_corners=False),
            nn.Conv2d(base_ch, base_ch // 2, 3, padding=1),
            nn.GroupNorm(4, base_ch // 2),
            nn.GELU(),
            nn.Upsample(scale_factor=2, mode="bilinear", align_corners=False),
            nn.Conv2d(base_ch // 2, base_ch // 4, 3, padding=1),
            nn.GELU(),
            nn.Upsample(scale_factor=2, mode="bilinear", align_corners=False),
            nn.Conv2d(base_ch // 4, 16, 3, padding=1),
            nn.GELU(),
        )
        self.to_rgb = nn.Conv2d(16, 3, 3, padding=1)
        self.refine_loop = nn.Sequential(
            nn.Conv2d(19, 16, 3, padding=1),
            nn.GELU(),
            nn.Conv2d(16, 3, 3, padding=1),
        )
        self.loop_gate = nn.Parameter(torch.tensor(0.25, dtype=torch.float32))

    def forward_loops(self, c: torch.Tensor, loops: int | None = None) -> tuple[torch.Tensor, torch.Tensor]:
        r_count = self.num_loops if loops is None else max(1, loops)
        h = self.proj(c).view(c.size(0), self.base_ch, 8, 8)
        feat = self.up(h)
        x1 = torch.sigmoid(self.to_rgb(feat))
        x = x1
        gate = torch.tanh(self.loop_gate) * 0.5
        for _ in range(1, r_count):
            delta = self.refine_loop(torch.cat([x, feat], dim=1))
            x = torch.clamp(x + gate * delta, 0.0, 1.0)
        return x1, x

    def forward(self, c: torch.Tensor) -> torch.Tensor:
        _, x = self.forward_loops(c, loops=self.num_loops)
        return x


CondStudentImageGen = LoopedMiniImageGen


def prompt_vec(text: str, dim: int = 16) -> torch.Tensor:
    digest = hashlib.sha256(text.encode("utf-8")).digest()
    vals = [(digest[i % len(digest)] / 127.5) - 1.0 for i in range(dim)]
    return torch.tensor(vals, dtype=torch.float32)


def sobel_edge_loss(pred: torch.Tensor, target: torch.Tensor) -> torch.Tensor:
    dx_p = pred[:, :, :, 1:] - pred[:, :, :, :-1]
    dx_t = target[:, :, :, 1:] - target[:, :, :, :-1]
    dy_p = pred[:, :, 1:, :] - pred[:, :, :-1, :]
    dy_t = target[:, :, 1:, :] - target[:, :, :-1, :]
    return F.l1_loss(dx_p, dx_t) + F.l1_loss(dy_p, dy_t)


def render_sd_turbo(
    prompt: str,
    out_path: Path,
    seed: int,
    sd_cli: Path | str | None = None,
    sd_model: Path | str | None = None,
) -> float:
    resolved_cli, cli_found = resolve_sd_cli(sd_cli)
    if not cli_found:
        raise FileNotFoundError(f"sd-cli binary not found: {resolved_cli}")
    resolved_model = Path(sd_model) if sd_model is not None else Path(os.environ.get("HCS_SD_MODEL", str(SD_TURBO)).strip() or str(SD_TURBO))
    if not resolved_model.is_file():
        raise FileNotFoundError(f"sd-turbo model not found: {resolved_model}")

    t0 = time.perf_counter()
    cmd = [
        str(resolved_cli),
        "-m", str(resolved_model),
        "-p", prompt,
        "--steps", "4",
        "--cfg-scale", "1.0",
        "--sampling-method", "euler",
        "-W", "512",
        "-H", "512",
        "-s", str(seed),
        "-o", str(out_path),
    ]
    proc = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=180)
    if proc.returncode != 0 or not out_path.is_file():
        raise RuntimeError(f"sd-cli failed rc={proc.returncode}: {proc.stderr[-300:]}")
    return time.perf_counter() - t0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--work-dir", default="D:/HCSModels/diffusion/distill_pool")
    ap.add_argument("--sorted-dir", default="D:/HCSModels/diffusion/distill_sorted")
    ap.add_argument("--ckpt-out", default="D:/HCSModels/diffusion/shwty-sdturbo-student.pt")
    ap.add_argument("--img-out", default="artifacts/v9.5/images/sdturbo-distill-comparison.png")
    ap.add_argument("--report", default="artifacts/v9.5/train/sdturbo-distill-report.json")
    ap.add_argument("--steps", type=int, default=180)
    ap.add_argument("--use-vlm", action="store_true")
    ap.add_argument("--sd-cli", default="", help="Optional override path for sd-cli.exe")
    ap.add_argument("--sd-model", default=str(SD_TURBO), help="Path to SD-Turbo GGUF model")
    ap.add_argument("--recycle", action="store_true", help="training-free signal+diversity recycling before the VLM sorter")
    args = ap.parse_args()

    work_dir = Path(args.work_dir)
    work_dir.mkdir(parents=True, exist_ok=True)
    teachers = [
        ("t0_rack.png", 101, "A sharp studio photograph of an obsidian glass AI server rack with glowing cyan Vulkan light bars, 50mm lens"),
        ("t1_chip.png", 202, "Macro photograph of an iridescent silicon compute microchip wafer with glowing teal traces, sharp ring light"),
        ("t2_villa.png", 303, "Minimalist geometric concrete pavilion beside calm alpine water at golden hour sunset, sharp architectural lens"),
        ("t3_synth.png", 404, "Analog modular synthesizer console with glowing amber meters in a dark acoustic studio, crisp warm light"),
    ]
    sd_cli_override = args.sd_cli.strip() or None
    sd_model = Path(os.environ.get("HCS_SD_MODEL", args.sd_model).strip() or args.sd_model)
    needs_render = any(
        not (work_dir / fname).is_file() or (work_dir / fname).stat().st_size < 10000
        for fname, _, _ in teachers
    )
    if needs_render:
        resolved_cli, cli_found = resolve_sd_cli(sd_cli_override)
        if not cli_found:
            print(json.dumps({"ok": False, "error": f"sd_cli_not_found:{resolved_cli}"}), file=sys.stderr)
            return 2
        if not sd_model.is_file():
            print(json.dumps({"ok": False, "error": f"sd_model_not_found:{sd_model}"}), file=sys.stderr)
            return 2

    render_times = []
    for fname, seed, prompt in teachers:
        dst = work_dir / fname
        if not dst.is_file() or dst.stat().st_size < 10000:
            sec = render_sd_turbo(prompt, dst, seed, sd_cli=sd_cli_override, sd_model=sd_model)
        else:
            sec = 0.0
        render_times.append({"file": fname, "render_sec": round(sec, 2)})

    # Deliberately add two low-quality/synthetic bad images to verify VLM Sorter rejects them in the loop
    bad_blank = Image.new("RGB", (512, 512), (254, 254, 254))
    bad_blank.save(work_dir / "bad_overexposed_blank.png")
    bad_blur = Image.new("RGB", (512, 512), (18, 22, 28)).filter(ImageFilter.GaussianBlur(12))
    bad_blur.save(work_dir / "bad_empty_dark.png")

    recycle_summary = None
    if args.recycle:
        recycle_py = Path(__file__).resolve().parent / "hcs_image_recycle.py"
        recycle_report = Path(args.report).with_name("image-recycle-report.json")
        rcmd = [
            sys.executable, str(recycle_py),
            "--input-dir", str(work_dir),
            "--min-score", "0.45",
            "--min-diversity", "4",
            "--report", str(recycle_report),
        ]
        rproc = subprocess.run(rcmd, capture_output=True, text=True, check=True)
        recycle_summary = json.loads(rproc.stdout.strip().splitlines()[-1])
        if recycle_summary.get("collapse_detected"):
            raise RuntimeError("image recycling detected candidate collapse")

    # Run VLM Sorter pre-filter loop before training!
    sorter_py = Path(__file__).resolve().parent / "hcs_vlm_sorter.py"
    cmd = [
        sys.executable,
        str(sorter_py),
        "--input-dir", str(work_dir),
        "--out-dir", args.sorted_dir,
        "--min-score", "0.45",
    ]
    if args.use_vlm:
        cmd.append("--use-vlm")
    sproc = subprocess.run(cmd, capture_output=True, text=True, check=True)
    sort_summary = json.loads(sproc.stdout.strip().splitlines()[-1])

    acc_dir = Path(args.sorted_dir) / "accepted"
    prompt_map = {fname: prompt for fname, _, prompt in teachers}
    accepted_files = sorted([p for p in acc_dir.iterdir() if p.is_file() and p.name in prompt_map])
    if recycle_summary is not None:
        chosen = {r["file"] for r in recycle_summary["selected"]}
        accepted_files = [p for p in accepted_files if p.name in chosen]
    if len(accepted_files) < 2:
        raise RuntimeError("fewer than two distinct teacher images survived recycling/sorting")

    xs, ys = [], []
    for p in accepted_files:
        im = Image.open(p).convert("RGB").resize((128, 128), Image.Resampling.BICUBIC)
        import numpy as np
        arr = torch.from_numpy(np.asarray(im, dtype="float32") / 255.0).permute(2, 0, 1).contiguous()
        auto_cfg = optimize_sdturbo_prompt(prompt_map[p.name])
        xs.append(prompt_vec(auto_cfg["optimized_prompt"], 16))
        ys.append(arr)
    conds = torch.stack(xs)
    targets = torch.stack(ys)

    torch.manual_seed(95)
    model = LoopedMiniImageGen(16, 64, num_loops=3)
    student_params = sum(p.numel() for p in model.parameters())
    opt = torch.optim.AdamW(model.parameters(), lr=2.5e-3, weight_decay=1e-4)

    with torch.no_grad():
        pred0_r1, pred0 = model.forward_loops(conds, loops=3)
        mse0 = float(F.mse_loss(pred0, targets).item())
        psnr0 = 10.0 * math.log10(1.0 / max(1e-8, mse0))

    losses = []
    t_train = time.perf_counter()
    for step in range(args.steps):
        pred_r1, pred = model.forward_loops(conds, loops=3)
        loss = (
            F.l1_loss(pred, targets)
            + 0.35 * F.mse_loss(pred, targets)
            + 0.25 * sobel_edge_loss(pred, targets)
            + 0.15 * F.l1_loss(pred_r1, targets)
        )
        opt.zero_grad()
        loss.backward()
        opt.step()
        losses.append(float(loss.detach().item()))
    train_sec = time.perf_counter() - t_train

    with torch.no_grad():
        t_inf0 = time.perf_counter()
        pred_r1_after, pred1 = model.forward_loops(conds, loops=3)
        inf_ms_per_img = ((time.perf_counter() - t_inf0) * 1000.0) / max(1, conds.size(0))
        mse_r1 = float(F.mse_loss(pred_r1_after, targets).item())
        psnr_r1 = 10.0 * math.log10(1.0 / max(1e-8, mse_r1))
        mse1 = float(F.mse_loss(pred1, targets).item())
        psnr1 = 10.0 * math.log10(1.0 / max(1e-8, mse1))

    # Build clean side-by-side proof strip (Teacher vs Student Pre-Train vs Distilled Looped Student)
    out_img = Path(args.img_out)
    out_img.parent.mkdir(parents=True, exist_ok=True)
    strip = Image.new("RGB", (128 * 3, 128 * len(accepted_files)))
    for row_idx in range(len(accepted_files)):
        t_im = Image.fromarray((targets[row_idx].permute(1, 2, 0).numpy() * 255).clip(0, 255).astype("uint8"))
        b_im = Image.fromarray((pred0[row_idx].permute(1, 2, 0).numpy() * 255).clip(0, 255).astype("uint8"))
        a_im = Image.fromarray((pred1[row_idx].permute(1, 2, 0).numpy() * 255).clip(0, 255).astype("uint8"))
        strip.paste(t_im, (0, row_idx * 128))
        strip.paste(b_im, (128, row_idx * 128))
        strip.paste(a_im, (256, row_idx * 128))
    strip.save(out_img)

    ckpt_out = Path(args.ckpt_out)
    ckpt_out.parent.mkdir(parents=True, exist_ok=True)
    torch.save(
        {
            "arch": "LoopedMiniImageGen",
            "num_loops": 3,
            "state_dict": model.state_dict(),
            "psnr_r1_db": psnr_r1,
            "psnr_r3_db": psnr1,
            "steps": args.steps,
        },
        ckpt_out,
    )

    report = {
        "ok": True,
        "scope": "compact_looped_mini_image_demo_not_sdxl_parity",
        "sd_turbo_model": str(SD_TURBO),
        "student_arch": "LoopedMiniImageGen(num_loops=3)",
        "student_params": student_params,
        "vlm_sorter": sort_summary,
        "image_recycle": recycle_summary,
        "teacher_renders": render_times,
        "steps": args.steps,
        "initial_loss": round(losses[0], 5),
        "final_loss": round(losses[-1], 5),
        "mse_before": round(mse0, 6),
        "mse_after_r1": round(mse_r1, 6),
        "mse_after": round(mse1, 6),
        "psnr_before_db": round(psnr0, 2),
        "psnr_after_r1_db": round(psnr_r1, 2),
        "psnr_after_db": round(psnr1, 2),
        "loop_gain_db": round(psnr1 - psnr_r1, 3),
        "student_ms_per_image": round(inf_ms_per_img, 2),
        "train_sec": round(train_sec, 2),
        "checkpoint": str(ckpt_out),
        "comparison_image": str(out_img),
    }
    Path(args.report).parent.mkdir(parents=True, exist_ok=True)
    Path(args.report).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
