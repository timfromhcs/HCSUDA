"""Training-free, model-agnostic image candidate recycling for HCSUDA V11 (V11-4-1).

Selects the highest-signal teacher candidates from a pool while rejecting
near-duplicates. This is a *selection* step inspired by latent-recycling ideas
(arXiv:2607.04276); it does not claim to implement that paper's diffusion-latent
method and needs no access to model internals.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any, Iterable

from PIL import Image

SCRIPTS = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("hcs_vlm_sorter", SCRIPTS / "hcs_vlm_sorter.py")
sorter = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(sorter)

IMAGE_SUFFIXES = {".png", ".jpg", ".jpeg", ".bmp", ".webp"}


def dhash(path: Path, size: int = 32) -> int:
    with Image.open(path) as im:
        gray = im.convert("L").resize((size + 1, size), Image.Resampling.BILINEAR)
        px = list(gray.getdata())
    bits = 0
    for y in range(size):
        for x in range(size):
            bits = (bits << 1) | (1 if px[y * (size + 1) + x] > px[y * (size + 1) + x + 1] else 0)
    return bits


def hamming(a: int, b: int) -> int:
    return (a ^ b).bit_count()


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def score(path: Path) -> dict[str, Any]:
    metrics = sorter.compute_image_metrics(path)
    return {**metrics, "dhash": dhash(path), "sha256": sha256_file(path)}


def select_recycled(
    paths: Iterable[Path], min_score: float = 0.45, min_diversity: int = 4
) -> dict[str, Any]:
    candidates = [Path(p) for p in paths]
    if not candidates:
        raise ValueError("no candidates supplied")
    if not 0.0 <= min_score <= 1.0:
        raise ValueError("min_score must be in [0, 1]")
    if min_diversity < 0:
        raise ValueError("min_diversity must be >= 0")
    scored = []
    for p in candidates:
        if not p.is_file() or p.suffix.lower() not in IMAGE_SUFFIXES:
            continue
        try:
            scored.append({"path": p, **score(p)})
        except (OSError, ValueError):
            continue
    if not scored:
        raise ValueError("no decodable image candidates")
    scored.sort(key=lambda r: r["signal_score"], reverse=True)
    selected: list[dict[str, Any]] = []
    rejected: list[dict[str, Any]] = []
    for row in scored:
        reason = ""
        if row["signal_score"] < min_score:
            reason = "signal_score_below_min"
        else:
            for chosen in selected:
                if hamming(row["dhash"], chosen["dhash"]) < min_diversity:
                    reason = "near_duplicate"
                    break
        if reason:
            rejected.append({"file": row["path"].name, "reason": reason, "signal_score": row["signal_score"]})
        else:
            selected.append(row)

    def public(r: dict[str, Any]) -> dict[str, Any]:
        return {k: v for k, v in r.items() if k != "path"} | {"file": r["path"].name}

    selected_pairs = [
        hamming(a["dhash"], b["dhash"])
        for i, a in enumerate(selected)
        for b in selected[i + 1:]
    ]
    return {
        "ok": True,
        "method": "training_free_signal_and_diversity_recycling",
        "not_claimed": "EMPURPLE diffusion-latent recycling (no latent access via sd-cli)",
        "min_score": min_score,
        "min_diversity": min_diversity,
        "candidates": len(scored),
        "selected": [public(r) for r in selected] if selected else [],
        "rejected": rejected,
        "pairwise_dhash_distances": selected_pairs,
        "collapse_detected": len(selected) < 2,
        "chosen_path": str(selected[0]["path"]) if selected else "",
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="Select recycled image candidates (training-free)")
    ap.add_argument("--input-dir", type=Path, help="directory of candidate images")
    ap.add_argument("--candidates", nargs="*", type=Path, default=[])
    ap.add_argument("--report", type=Path, help="write JSON report to this path")
    ap.add_argument("--min-score", type=float, default=0.45)
    ap.add_argument("--min-diversity", type=int, default=4)
    args = ap.parse_args()
    paths = list(args.candidates)
    if args.input_dir:
        paths.extend(sorted(p for p in args.input_dir.iterdir() if p.is_file()))
    report = select_recycled(paths, args.min_score, args.min_diversity)
    text = json.dumps(report, indent=2) + "\n"
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(text, encoding="utf-8")
    print(json.dumps(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
