"""VLM + Signal-Based Image Quality Sorter for Pre-Training Curation.

Filters candidate training images BEFORE entering SD-Turbo student distillation / LoRA loops:
  1. Deterministic vision checks: decode integrity, min resolution, Laplacian sharpness variance,
     luminance entropy, flat/blank-frame ratio, overexposure clipping.
  2. Optional real local VLM check via llama-mtmd-cli + SmolVLM2-500M-Video-Instruct-Q8_0.gguf.
Moves or copies images into <out_dir>/accepted/ and <out_dir>/rejected/ and writes sort_report.json.
"""

from __future__ import annotations

import argparse
import json
import math
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

from PIL import Image, ImageFilter, ImageStat


DEFAULT_MTMD = Path("D:/HCSScratch/bin-llama-vk/llama-mtmd-cli.exe")
DEFAULT_VLM = Path("D:/HCSModels/vision/SmolVLM2-500M-Video-Instruct-Q8_0.gguf")
DEFAULT_MMPROJ = Path("D:/HCSModels/vision/mmproj-SmolVLM2-500M-Video-Instruct-Q8_0.gguf")


def resolve_mtmd_cli(explicit: Path | str | None = None) -> tuple[Path, bool]:
    """Resolve llama-mtmd-cli.exe: explicit -> HCS_MTMD_CLI env -> repo default -> PATH."""
    if explicit is not None and str(explicit).strip():
        cand = Path(str(explicit).strip())
        return cand, cand.is_file()
    env_val = os.environ.get("HCS_MTMD_CLI", "").strip()
    if env_val:
        cand = Path(env_val)
        return cand, cand.is_file()
    if DEFAULT_MTMD.is_file():
        return DEFAULT_MTMD, True
    on_path = shutil.which("llama-mtmd-cli") or shutil.which("llama-mtmd-cli.exe")
    if on_path:
        cand = Path(on_path)
        return cand, cand.is_file()
    return DEFAULT_MTMD, False


def compute_image_metrics(path: Path) -> dict:
    with Image.open(path) as im:
        im.load()
        w, h = im.size
        gray = im.convert("L")
        # 3x3 discrete Laplacian energy on 128x128 normalized thumbnail
        thumb = gray.resize((128, 128), Image.Resampling.BILINEAR)
        lap = thumb.filter(ImageFilter.Kernel((3, 3), [0, 1, 0, 1, -4, 1, 0, 1, 0], scale=1, offset=128))
        lap_vals = [abs(v - 128) for v in lap.getdata()]
        sharpness = min(1.0, (sum(lap_vals) / max(1, len(lap_vals))) / 18.0)

        hist = thumb.histogram()
        total = float(sum(hist)) or 1.0
        entropy = 0.0
        for count in hist:
            if count > 0:
                p = count / total
                entropy -= p * math.log2(p)
        entropy_norm = min(1.0, entropy / 7.5)

        stat = ImageStat.Stat(thumb)
        stddev = float(stat.stddev[0])
        blank_penalty = 1.0 if stddev < 8.0 else 0.0
        clipped_ratio = (hist[0] + hist[-1]) / total
        clip_penalty = 1.0 if clipped_ratio > 0.65 else 0.0

        score = max(0.0, min(1.0, 0.50 * sharpness + 0.50 * entropy_norm - 0.50 * blank_penalty - 0.35 * clip_penalty))
        return {
            "width": w,
            "height": h,
            "sharpness": round(sharpness, 4),
            "entropy_norm": round(entropy_norm, 4),
            "luma_std": round(stddev, 2),
            "clipped_ratio": round(clipped_ratio, 4),
            "signal_score": round(score, 4),
        }


def check_vlm_assets(
    mtmd_exe: Path | None,
    model: Path,
    mmproj: Path,
) -> tuple[bool, Path, str]:
    resolved_mtmd, mtmd_found = resolve_mtmd_cli(mtmd_exe)
    if not mtmd_found:
        return False, resolved_mtmd, f"vlm_unavailable:missing_binary:{resolved_mtmd}"
    if not model.is_file():
        return False, resolved_mtmd, f"vlm_unavailable:missing_model:{model}"
    if not mmproj.is_file():
        return False, resolved_mtmd, f"vlm_unavailable:missing_mmproj:{mmproj}"
    return True, resolved_mtmd, "ok"


def query_local_vlm(
    image_path: Path,
    mtmd_exe: Path | None,
    model: Path,
    mmproj: Path,
    timeout_s: int = 25,
) -> tuple[bool, str]:
    ready, resolved_mtmd, reason = check_vlm_assets(mtmd_exe, model, mmproj)
    if not ready:
        return False, reason
    prompt = "Look at this image. Is it a crisp, clear, usable photograph or artwork (YES or NO)?"
    cmd = [
        str(resolved_mtmd),
        "-m", str(model),
        "--mmproj", str(mmproj),
        "--image", str(image_path),
        "-p", prompt,
        "-n", "24",
        "--temp", "0.0",
    ]
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=timeout_s)
        out = (proc.stdout or "").strip()
        if proc.returncode != 0:
            err_detail = (proc.stderr or out or f"rc_{proc.returncode}").strip()[:120]
            return False, f"vlm_unavailable:rc_{proc.returncode}:{err_detail}"
        upper = out.upper()
        if "NO" in upper and "YES" not in upper:
            return False, out[:160]
        if "YES" in upper:
            return True, out[:160]
        return False, f"vlm_unavailable:ambiguous_output:{out[:120]}"
    except Exception as exc:
        return False, f"vlm_unavailable:{type(exc).__name__}"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--input-dir", required=True)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--min-score", type=float, default=0.45)
    ap.add_argument("--use-vlm", action="store_true")
    ap.add_argument(
        "--allow-vlm-skip",
        action="store_true",
        help="Opt-in: fall back to signal-only scoring if --use-vlm is set but VLM assets are missing.",
    )
    ap.add_argument("--mtmd-cli", default="", help="Optional override path for llama-mtmd-cli.exe")
    ap.add_argument("--vlm-model", default=str(DEFAULT_VLM))
    ap.add_argument("--mmproj", default=str(DEFAULT_MMPROJ))
    args = ap.parse_args()

    t0 = time.perf_counter()
    in_dir = Path(args.input_dir)
    out_dir = Path(args.out_dir)
    if not in_dir.is_dir():
        print(json.dumps({"ok": False, "error": f"input_dir_not_found:{in_dir}"}), file=sys.stderr)
        return 2

    vlm_model = Path(os.environ.get("HCS_VLM_MODEL", args.vlm_model).strip() or args.vlm_model)
    vlm_mmproj = Path(os.environ.get("HCS_VLM_MMPROJ", args.mmproj).strip() or args.mmproj)
    mtmd_override = Path(args.mtmd_cli) if args.mtmd_cli.strip() else None
    vlm_ready, resolved_mtmd, vlm_status = check_vlm_assets(mtmd_override, vlm_model, vlm_mmproj)

    vlm_active = False
    if args.use_vlm:
        if vlm_ready:
            vlm_active = True
        elif not args.allow_vlm_skip:
            err_payload = {
                "ok": False,
                "error": vlm_status,
                "use_vlm": True,
                "mtmd_cli": str(resolved_mtmd),
            }
            print(json.dumps(err_payload), file=sys.stderr)
            return 2

    acc_dir = out_dir / "accepted"
    rej_dir = out_dir / "rejected"
    acc_dir.mkdir(parents=True, exist_ok=True)
    rej_dir.mkdir(parents=True, exist_ok=True)

    exts = {".png", ".jpg", ".jpeg", ".bmp", ".webp"}
    candidates = sorted([p for p in in_dir.iterdir() if p.is_file() and p.suffix.lower() in exts])

    results = []
    accepted = 0
    rejected = 0
    for img in candidates:
        reasons = []
        try:
            metrics = compute_image_metrics(img)
        except Exception as exc:
            metrics = {"signal_score": 0.0}
            reasons.append(f"corrupt_image:{type(exc).__name__}")

        keep = metrics.get("signal_score", 0.0) >= args.min_score and not reasons
        if metrics.get("signal_score", 0.0) < args.min_score:
            reasons.append(f"low_signal_score({metrics.get('signal_score', 0.0):.3f}<{args.min_score})")
        vlm_note = "skipped_signal_only"
        if args.use_vlm and not vlm_active:
            vlm_note = f"skipped_unverified:{vlm_status}"
        elif keep and vlm_active:
            vlm_ok, vlm_note = query_local_vlm(img, resolved_mtmd, vlm_model, vlm_mmproj)
            if not vlm_ok:
                keep = False
                reasons.append(f"vlm_rejected:{vlm_note}")

        dst = (acc_dir if keep else rej_dir) / img.name
        shutil.copy2(img, dst)
        if keep:
            accepted += 1
        else:
            rejected += 1
        results.append({
            "file": img.name,
            "verdict": "accept" if keep else "reject",
            "metrics": metrics,
            "vlm_note": vlm_note,
            "reasons": reasons,
        })

    report = {
        "ok": True,
        "total": len(candidates),
        "accepted": accepted,
        "rejected": rejected,
        "min_score": args.min_score,
        "use_vlm": bool(args.use_vlm),
        "vlm_verified": vlm_active,
        "mtmd_cli": str(resolved_mtmd),
        "mtmd_found": bool(vlm_ready or resolved_mtmd.is_file()),
        "elapsed_sec": round(time.perf_counter() - t0, 2),
        "items": results,
    }
    report_path = out_dir / "sort_report.json"
    report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "items"}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
