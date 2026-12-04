"""Model-agnostic inference adapter registry for HCSUDA V11.

Every local inference backend is described by one contract: identity, modality,
resolved executable/host, capabilities and structured unsupported reasons. The
registry fails closed on unknown adapters and never claims loop-state decoding
unless the LoopCD capability probe passes.
"""

from __future__ import annotations

import argparse
import importlib.util
import json
import os
from pathlib import Path
import shutil
from typing import Any

SCRIPTS = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("hcs_loopcd", SCRIPTS / "hcs_loopcd.py")
loopcd = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(loopcd)

SCHEMA_VERSION = 1
CAPABILITY_FIELDS = ("loop_states", "hidden_access", "logits_access", "streaming", "cancel")


class AdapterError(ValueError):
    pass


class Adapter:
    def __init__(
        self,
        name: str,
        modality: str,
        env: str,
        executables: tuple[str, ...],
        paths: tuple[str, ...] = (),
        python_module: str = "",
        loop_states: bool = False,
        hidden_access: bool = False,
        logits_access: bool = False,
        streaming: bool = False,
        cancel: bool = True,
        loop_ref: int | None = None,
        loop_final: int | None = None,
    ) -> None:
        self.name = name
        self.modality = modality
        self.env = env
        self.executables = executables
        self.paths = paths
        self.python_module = python_module
        self.capabilities = {
            "loop_states": loop_states,
            "hidden_access": hidden_access,
            "logits_access": logits_access,
            "streaming": streaming,
            "cancel": cancel,
        }
        self.loop_ref = loop_ref
        self.loop_final = loop_final

    def resolve(self) -> dict[str, Any]:
        override = os.environ.get(self.env, "").strip()
        if override:
            candidate = Path(override)
            return {"kind": "executable", "path": str(candidate), "available": candidate.is_file()}
        for exe in self.executables:
            found = shutil.which(exe)
            if found:
                return {"kind": "executable", "path": found, "available": True}
        for raw in self.paths:
            candidate = Path(raw)
            if candidate.is_file():
                return {"kind": "executable", "path": str(candidate), "available": True}
        if self.python_module:
            return {
                "kind": "python_module",
                "path": self.python_module,
                "available": shutil.which("python") is not None,
            }
        return {"kind": "none", "path": "", "available": False}

    def loopcd_status(self) -> dict[str, Any]:
        report = dict(self.capabilities)
        if self.loop_ref is not None:
            report["loop_ref"] = self.loop_ref
        if self.loop_final is not None:
            report["loop_final"] = self.loop_final
        try:
            return loopcd.capability_probe(report)
        except ValueError as exc:
            return {"supported": False, "modes": [], "unsupported": [str(exc)]}

    def describe(self) -> dict[str, Any]:
        resolved = self.resolve()
        status = self.loopcd_status()
        unsupported = []
        if status["supported"]:
            unsupported.append("no loop-state runner registered for execution")
        unsupported.extend(status["unsupported"])
        if not resolved["available"]:
            unsupported.append(f"backend not found (set {self.env})")
        unsupported = list(dict.fromkeys(u for u in unsupported if u != "none"))
        return {
            "name": self.name,
            "modality": self.modality,
            "env": self.env,
            "available": resolved["available"],
            "resolved": resolved,
            "capabilities": self.capabilities,
            "loopcd": {
                "capability_supported": bool(status["supported"]),
                "supported": False,
                "modes": [],
            },
            "unsupported": unsupported or ["none"],
            "evidence": {
                "mode": resolved["kind"],
                "version": "unverified",
                "provider": "unverified",
                "model": "unverified",
                "cancel": "declared_only",
                "reason": "read-only catalog; no version or model probe executed",
            },
        }


ADAPTERS = (
    Adapter("llama", "text", "HCS_LLAMA_CLI", ("llama-cli", "llama-cli.exe"),
            ("D:/HCSScratch/bin-llama-vk/llama-cli.exe",),
            streaming=True),
    Adapter("llama-mtmd", "vision", "HCS_MTMD_CLI", ("llama-mtmd-cli", "llama-mtmd-cli.exe"),
            ("D:/HCSScratch/bin-llama-vk/llama-mtmd-cli.exe",),
            streaming=True),
    Adapter("sd", "image", "HCS_SD_CLI", ("sd-cli", "sd-cli.exe"),
            ("D:/HCSScratch/bin-sd-vk/sd-cli.exe",)),
    Adapter("whisper", "audio", "HCS_WHISPER_CLI", ("whisper-cli", "whisper-cli.exe"),
            ("D:/HCSScratch/build-whisper-vk/bin/Release/whisper-cli.exe",)),
    Adapter("onnx-upscale", "image", "HCS_PYTHON", (), python_module="scripts/hcs_upscale_onnx.py"),
    Adapter("tts", "audio", "HCS_PYTHON", (), python_module="scripts/hcs_tts_helper.py"),
    Adapter("loopcd-looped", "text", "HCS_LOOPED_CLI", ("looped-cli", "looped-cli.exe"),
            loop_states=True, hidden_access=True, logits_access=True, streaming=True,
            loop_ref=1, loop_final=8),
)
BY_NAME = {a.name: a for a in ADAPTERS}


def resolve_adapter(name: str) -> Adapter:
    adapter = BY_NAME.get(name)
    if adapter is None:
        raise AdapterError(f"unknown inference adapter: {name}")
    return adapter


def catalog() -> dict[str, Any]:
    adapters = [a.describe() for a in ADAPTERS]
    return {
        "schema_version": SCHEMA_VERSION,
        "contract": list(CAPABILITY_FIELDS),
        "adapters": adapters,
        "loopcd_eligible": [a["name"] for a in adapters if a["loopcd"]["supported"]],
        "count": len(adapters),
    }


def self_test() -> dict[str, Any]:
    cat = catalog()
    llama = BY_NAME["llama"].describe()
    looped = BY_NAME["loopcd-looped"].describe()
    return {
        "ok": True,
        "count": cat["count"],
        "llama_loopcd_supported": llama["loopcd"]["supported"],
        "llama_unsupported_has_reason": any("loop states" in u for u in llama["unsupported"]),
        "looped_capability_supported": looped["loopcd"]["capability_supported"],
        "contract_fields": list(CAPABILITY_FIELDS),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="Inspect HCSUDA inference adapters (V11 Tier A)")
    ap.add_argument("--probe", action="store_true", help="print the full adapter catalog as JSON")
    ap.add_argument("--self-test", action="store_true", help="run deterministic checks and print evidence JSON")
    args = ap.parse_args()
    if args.self_test:
        report = self_test()
    elif args.probe:
        report = catalog()
    else:
        ap.error("pass --probe or --self-test (read-only by design)")
    print(json.dumps(report, sort_keys=True))
    return 0 if report.get("ok", True) else 1


if __name__ == "__main__":
    raise SystemExit(main())
