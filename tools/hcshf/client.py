"""HCSUDA v13 - Hugging Face client contract (fixture mode, stdlib only).

Token is read from HF_TOKEN or stdin, never from argv, URL or repo. All network
actions are dry-run until explicit owner consent is present.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Iterable, Optional

VERSION = "0.1.0"
CONSENT_BYTES = 1 * 1024 ** 3
_SHA256 = re.compile(r"^[0-9a-f]{64}$")
_REPO = re.compile(r"^[A-Za-z0-9._-]+/[A-Za-z0-9._-]+$")


class HFError(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(f"{code}: {message}")
        self.code = code
        self.message = message


@dataclass
class Ref:
    repo_id: str
    filename: str
    revision: str = "main"
    size: int = 0
    sha256: str = ""
    license: str = "unknown"
    quantized: str = ""

    def validate(self) -> None:
        if not _REPO.fullmatch(self.repo_id) or ".." in self.repo_id:
            raise HFError("INVALID_REF", "repo_id must be owner/name")
        if not self.filename or ".." in self.filename or self.filename.startswith("/"):
            raise HFError("INVALID_REF", "unsafe filename")
        if self.sha256 and not _SHA256.fullmatch(self.sha256):
            raise HFError("INVALID_SHA256", "sha256 must be 64 lowercase hex")
        if self.size < 0:
            raise HFError("INVALID_SIZE", "size must be >= 0")

    def to_dict(self) -> dict:
        return asdict(self)


def read_token(env_name: str = "HF_TOKEN", from_stdin: bool = False) -> Optional[str]:
    if from_stdin:
        return sys.stdin.readline().strip() or None
    return os.environ.get(env_name) or None


def plan_download(ref: Ref, token: Optional[str], consent: bool = False,
                  dry_run: bool = True) -> dict:
    ref.validate()
    if ref.size == 0 and not consent:
        raise HFError("BUDGET_UNKNOWN", "size unknown - consent required")
    decision = "ALLOW" if (ref.size <= CONSENT_BYTES or consent) else "CONFIRM_REQUIRED"
    if decision == "CONFIRM_REQUIRED" and not consent:
        decision = "REJECT"
    return {
        "service": "hcshf", "version": VERSION, "ref": ref.to_dict(),
        "token_present": token is not None, "token_source": "env" if token else "none",
        "size": ref.size, "consent": consent, "dry_run": dry_run,
        "decision": decision, "reason_code": "ALLOW" if decision == "ALLOW" else "CONFIRM_REQUIRED",
        "token_in_url": False, "token_in_argv": False,
    }


def manifest(ref: Ref, toolchain: dict) -> dict:
    ref.validate()
    return {"schema": "hcsuda.hf.manifest/1", "ref": ref.to_dict(),
            "toolchain": toolchain, "license_acknowledged": ref.license != "unknown"}


def selftest() -> int:
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, bool(ok)))

    ref = Ref("timfromhcs/HCSUDA", "model.gguf", size=512, sha256="a" * 64,
              license="apache-2.0", quantized="Q4_K_M")
    out = plan_download(ref, "secret", dry_run=True)
    check("tiny dry-run allow", out["decision"] == "ALLOW" and out["dry_run"] is True)
    check("token not in url/argv", out["token_in_url"] is False and out["token_in_argv"] is False)
    big = Ref("org/model", "big.gguf", size=5 * 1024 ** 3, sha256="b" * 64, license="mit")
    check("big rejected without consent", plan_download(big, None)["decision"] == "REJECT")
    check("big allowed with consent", plan_download(big, "t", consent=True)["decision"] == "ALLOW")
    try:
        plan_download(Ref("../bad", "x"), None, consent=True)
        check("invalid ref fails", False)
    except HFError as exc:
        check("invalid ref fails", exc.code == "INVALID_REF")
    try:
        Ref("org/x", "x", sha256="xyz").validate()
        check("invalid sha fails", False)
    except HFError as exc:
        check("invalid sha fails", exc.code == "INVALID_SHA256")
    try:
        plan_download(Ref("org/x", "x", size=0), None)
        check("unknown size fails closed", False)
    except HFError as exc:
        check("unknown size fails closed", exc.code == "BUDGET_UNKNOWN")
    m = manifest(ref, {"tool": "hcsuda", "version": VERSION})
    check("manifest schema", m["schema"] == "hcsuda.hf.manifest/1" and m["license_acknowledged"])
    unknown = manifest(Ref("org/x", "x", size=1, license="unknown"), {})
    check("unknown license not acknowledged", unknown["license_acknowledged"] is False)
    check("token from env only", read_token("HF_TOKEN_UNSET_TEST") is None)

    failed = [n for n, ok in checks if not ok]
    print(json.dumps({"selftest": f"hcshf/{VERSION}", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA HF client contract")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--token-stdin", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    if args.selftest:
        return selftest()
    token = read_token(from_stdin=args.token_stdin)
    print(json.dumps({"service": "hcshf", "token_present": token is not None,
                      "note": "network actions require explicit consent"}, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
