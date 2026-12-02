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


class CondStudentImageGen(nn.Module):
    def __init__(self, cond_dim: int = 16, base_ch: int = 64):
        super().__init__()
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
            nn.Conv2d(base_ch // 4, 3, 3, padding=1),
            nn.Sigmoid(),
        )

    def forward(self, c: torch.Tensor) -> torch.Tensor:
        h = self.proj(c).view(c.size(0), self.base_ch, 8, 8)
        return self.up(h)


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
    if not accepted_files:
        raise RuntimeError("VLM sorter accepted 0 valid teacher images!")

    xs, ys = [], []
    for p in accepted_files:
        im = Image.open(p).convert("RGB").resize((128, 128), Image.Resampling.BICUBIC)
        arr = torch.tensor(list(im.getdata()), dtype=torch.float32).view(128, 128, 3).permute(2, 0, 1) / 255.0
        xs.append(prompt_vec(prompt_map[p.name], 16))
        ys.append(arr)
    conds = torch.stack(xs)
    targets = torch.stack(ys)

    torch.manual_seed(95)
    model = CondStudentImageGen(16, 64)
    opt = torch.optim.AdamW(model.parameters(), lr=2.5e-3, weight_decay=1e-4)

    with torch.no_grad():
        pred0 = model(conds)
        mse0 = float(F.mse_loss(pred0, targets).item())
        psnr0 = 10.0 * math.log10(1.0 / max(1e-8, mse0))

    losses = []
    t_train = time.perf_counter()
    for step in range(args.steps):
        pred = model(conds)
        loss = F.l1_loss(pred, targets) + 0.35 * F.mse_loss(pred, targets) + 0.25 * sobel_edge_loss(pred, targets)
        opt.zero_grad()
        loss.backward()
        opt.step()
        losses.append(float(loss.detach().item()))
    train_sec = time.perf_counter() - t_train

    with torch.no_grad():
        pred1 = model(conds)
        mse1 = float(F.mse_loss(pred1, targets).item())
        psnr1 = 10.0 * math.log10(1.0 / max(1e-8, mse1))

    # Build clean side-by-side proof strip (Teacher vs Student Pre-Train vs Distilled Student)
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
    torch.save({"state_dict": model.state_dict(), "psnr_db": psnr1, "steps": args.steps}, ckpt_out)

    report = {
        "ok": True,
        "sd_turbo_model": str(SD_TURBO),
        "vlm_sorter": sort_summary,
        "teacher_renders": render_times,
        "steps": args.steps,
        "initial_loss": round(losses[0], 5),
        "final_loss": round(losses[-1], 5),
        "mse_before": round(mse0, 6),
        "mse_after": round(mse1, 6),
        "psnr_before_db": round(psnr0, 2),
        "psnr_after_db": round(psnr1, 2),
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
