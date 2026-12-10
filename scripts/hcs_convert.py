#!/usr/bin/env python3
"""HCSUDA v13 - conversion pipeline manifest (fixture mode, stdlib only).

Stages: hf -> lora_fuse -> onnx -> gguf -> target(mnn|ort_mobile|llama_cpp).
No conversion is executed; the manifest is validated and fail-closed.
"""

from __future__ import annotations

import argparse
import json
import sys
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Iterable, Optional

VERSION = "0.1.0"
STAGES = ("hf", "lora_fuse", "onnx", "gguf", "target")
TARGETS = ("mnn", "ort_mobile", "llama_cpp")
_STABLE = ("ALLOW", "BLOCKED", "INVALID_INPUT", "LORA_HOTSWAP", "UNKNOWN_TARGET", "MISSING_SHA256")


class ConvertError(ValueError):
    def __init__(self, code: str, message: str) -> None:
        if code not in _STABLE:
            code = "INVALID_INPUT"
        super().__init__(f"{code}: {message}")
        self.code = code
        self.message = message


@dataclass
class Stage:
    name: str
    toolchain: str = ""
    input_sha256: str = ""
    output_sha256: str = ""

    def to_dict(self) -> dict:
        return asdict(self)


@dataclass
class Manifest:
    source_repo: str
    source_revision: str
    source_sha256: str
    base_repo: str
    lora_repo: str = ""
    lora_rank: int = 0
    lora_alpha: int = 0
    target: str = "llama_cpp"
    quant: str = "Q4_K_M"
    mmap_policy: str = "mmap"
    dequant_dtype: str = "fp32"
    lora_mode: str = "exact"
    stages: list = field(default_factory=list)
    notes: list = field(default_factory=list)

    def validate(self) -> None:
        if not self.source_repo or "/" not in self.source_repo:
            raise ConvertError("INVALID_INPUT", "source_repo must be owner/name")
        if len(self.source_sha256) != 64:
            raise ConvertError("MISSING_SHA256", "source_sha256 must be 64 hex")
        if self.target not in TARGETS:
            raise ConvertError("UNKNOWN_TARGET", self.target)
        names = [s.name for s in self.stages]
        if names != list(STAGES[:len(names)]) or not names:
            raise ConvertError("INVALID_INPUT", "stages must be an ordered prefix of hf..target")
        if self.lora_repo and self.lora_rank <= 0:
            raise ConvertError("INVALID_INPUT", "lora_rank must be > 0 when lora_repo is set")
        if self.lora_repo and self.lora_mode == "hotswap":
            raise ConvertError("LORA_HOTSWAP", "mobile runtimes reject runtime LoRA - fuse first")
        if "lora_fuse" not in names and self.lora_repo:
            raise ConvertError("LORA_HOTSWAP", "lora_repo requires lora_fuse stage before onnx")

    def to_dict(self) -> dict:
        return {"schema": "hcsuda.convert.manifest/1", "version": VERSION,
                "decision": "ALLOW", **asdict(self)}


def fixture_manifest() -> Manifest:
    return Manifest(
        source_repo="org/model", source_revision="main", source_sha256="a" * 64,
        base_repo="org/base", lora_repo="org/lora", lora_rank=16, lora_alpha=16,
        target="ort_mobile", quant="Q4_K_M", mmap_policy="mmap",
        stages=[Stage("hf"), Stage("lora_fuse"), Stage("onnx"), Stage("gguf"), Stage("target")],
        notes=["fixture only; no file converted"],
    )


def selftest() -> int:
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, bool(ok)))

    m = fixture_manifest()
    out = m.to_dict()
    check("fixture schema", out["schema"] == "hcsuda.convert.manifest/1")
    check("ordered stages", [s.name for s in m.stages] == list(STAGES))
    check("decision allow", out["decision"] == "ALLOW")
    check("mobile fuse required", "lora_fuse" in [s.name for s in m.stages])
    try:
        bad = fixture_manifest()
        bad.lora_mode = "hotswap"
        bad.validate()
        check("hotswap rejected", False)
    except ConvertError as exc:
        check("hotswap rejected", exc.code == "LORA_HOTSWAP")
    try:
        bad = fixture_manifest()
        bad.target = "cuda13"
        bad.validate()
        check("unknown target rejected", False)
    except ConvertError as exc:
        check("unknown target rejected", exc.code == "UNKNOWN_TARGET")
    try:
        bad = fixture_manifest()
        bad.source_sha256 = "xyz"
        bad.validate()
        check("missing sha rejected", False)
    except ConvertError as exc:
        check("missing sha rejected", exc.code == "MISSING_SHA256")
    try:
        bad = fixture_manifest()
        bad.stages = [Stage("hf"), Stage("onnx")]
        bad.validate()
        check("out-of-order stages rejected", False)
    except ConvertError as exc:
        check("out-of-order stages rejected", exc.code == "INVALID_INPUT")
    check("gguf fields present", out["mmap_policy"] == "mmap" and out["dequant_dtype"] == "fp32")
    check("no binary written", not Path("model.onnx").exists())

    failed = [n for n, ok in checks if not ok]
    print(json.dumps({"selftest": f"hcs_convert/{VERSION}", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA conversion manifest")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--manifest", type=str, help="validate a JSON manifest file")
    args = parser.parse_args(list(argv) if argv is not None else None)
    if args.selftest:
        return selftest()
    if args.manifest:
        data = json.loads(Path(args.manifest).read_text(encoding="utf-8"))
        m = Manifest(**{k: v for k, v in data.items() if k not in ("schema", "decision", "version")})
        m.validate()
        print(json.dumps(m.to_dict(), indent=2))
        return 0
    print(json.dumps(fixture_manifest().to_dict(), indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
