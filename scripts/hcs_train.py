#!/usr/bin/env python3
"""HCSUDA v13 - dQwen/diffusion LoRA train skeleton (fixture, no training).

Fail-closed: resolution multiples of 32, trigger word in every caption,
rank/alpha consistency, GPU budget from manifest, no dataset above hard cap.
"""

from __future__ import annotations

import argparse
import json
import sys
from dataclasses import asdict, dataclass
from typing import Iterable, Optional

VERSION = "0.1.0"
_STABLE = ("ALLOW", "BLOCKED", "INVALID_DATASET", "GPU_BUDGET", "RESOLUTION", "TRIGGER_MISSING", "RANKBUDGET")


class TrainError(ValueError):
    def __init__(self, code: str, message: str) -> None:
        if code not in _STABLE:
            code = "INVALID_DATASET"
        super().__init__(f"{code}: {message}")
        self.code = code
        self.message = message


@dataclass
class Dataset:
    images: list
    captions: list
    trigger: str
    resolution: int = 768
    rank: int = 16
    alpha: int = 16
    vram_gib: float = 8.0

    def validate(self) -> dict:
        if not 10 <= len(self.images) <= 50 or len(self.images) != len(self.captions):
            raise TrainError("INVALID_DATASET", "10-50 images with one caption each")
        if self.resolution % 32 != 0:
            raise TrainError("RESOLUTION", "resolution must be a multiple of 32")
        if any(self.trigger not in c for c in self.captions):
            raise TrainError("TRIGGER_MISSING", "trigger word must appear in every caption")
        if self.rank <= 0 or self.alpha <= 0 or self.alpha > 4 * self.rank:
            raise TrainError("RANKBUDGET", "rank/alpha out of supported range")
        if self.vram_gib < 18.0:
            raise TrainError("GPU_BUDGET", "diffusion LoRA training needs >=18 GiB; P4 8 GiB is insufficient")
        return {"decision": "ALLOW", "images": len(self.images), "steps": 500,
                "rank": self.rank, "alpha": self.alpha, "resolution": self.resolution,
                "trigger": self.trigger, "training_executed": False}


def fixture() -> Dataset:
    return Dataset(
        images=[f"img{i}.png" for i in range(10)],
        captions=[f"a sks neon style image {i}" for i in range(10)],
        trigger="sks neon style", resolution=768, vram_gib=24.0,
    )


def selftest() -> int:
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, bool(ok)))

    d = fixture()
    out = d.validate()
    check("fixture allowed", out["decision"] == "ALLOW" and out["training_executed"] is False)
    for name, mutate, code in (
        ("resolution rejected", lambda x: setattr(x, "resolution", 700), "RESOLUTION"),
        ("trigger rejected", lambda x: setattr(x, "captions", ["no trigger"] * 10), "TRIGGER_MISSING"),
        ("vram rejected", lambda x: setattr(x, "vram_gib", 8.0), "GPU_BUDGET"),
        ("rank rejected", lambda x: setattr(x, "rank", 0), "RANKBUDGET"),
    ):
        bad = fixture()
        mutate(bad)
        try:
            bad.validate()
            check(name, False)
        except TrainError as exc:
            check(name, exc.code == code)
    failed = [n for n, ok in checks if not ok]
    print(json.dumps({"selftest": f"hcs_train/{VERSION}", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA train skeleton")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    if args.selftest:
        return selftest()
    print(json.dumps(fixture().validate(), indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
