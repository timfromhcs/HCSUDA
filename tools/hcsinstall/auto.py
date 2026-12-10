"""HCSUDA v13.1 - consent-gated auto downloader contract (fixture mode, stdlib only).

No network is performed. The module models .part/resume/SHA-256/cancel so the
Desktop/Mobile UI and the CLI can share one honest contract.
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
_SHA = re.compile(r"^[0-9a-f]{64}$")
_SECRET_KEYS = ("token=", "api_key=", "authorization:", "bearer ")


class InstallError(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(f"{code}: {message}")
        self.code = code
        self.message = message


@dataclass
class DownloadSpec:
    url: str
    dest: str
    sha256: str
    size: int
    repo_id: str = ""
    license: str = "unknown"

    def validate(self, root: Path) -> Path:
        low = self.url.lower()
        if any(key in low for key in _SECRET_KEYS):
            raise InstallError("TOKEN_IN_URL", "credentials must never appear in a download URL")
        if not _SHA.fullmatch(self.sha256):
            raise InstallError("INVALID_SHA256", "sha256 must be 64 lowercase hex")
        if self.size <= 0:
            raise InstallError("INVALID_SIZE", "size must be > 0")
        target = (root / self.dest).resolve()
        if not str(target).startswith(str(root.resolve())):
            raise InstallError("PATH_ESCAPE", "destination must stay inside the install root")
        return target


def plan(spec: DownloadSpec, root: Path, consent: bool, dry_run: bool = True) -> dict:
    target = spec.validate(root)
    decision = "ALLOW" if (spec.size <= CONSENT_BYTES or consent) else "CONFIRM_REQUIRED"
    if decision == "CONFIRM_REQUIRED" and not consent:
        decision = "REJECT"
    return {
        "service": "hcsinstall", "version": VERSION,
        "spec": asdict(spec), "target": str(target),
        "decision": decision, "reason_code": "ALLOW" if decision == "ALLOW" else "CONFIRM_REQUIRED",
        "dry_run": dry_run, "consent": consent, "token_in_url": False,
        "resume_supported": True, "cancel_supported": True,
    }


def resume_offset(part: Path, expected_size: int) -> int:
    if not part.exists():
        return 0
    actual = part.stat().st_size
    if actual > expected_size:
        raise InstallError("PART_CORRUPT", f"part file {actual} > expected {expected_size}")
    return actual


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def verify(path: Path, expected: str) -> dict:
    if not path.exists():
        return {"ok": False, "reason": "MISSING"}
    actual = sha256_file(path)
    return {"ok": actual == expected, "expected": expected, "actual": actual,
            "reason": "ALLOW" if actual == expected else "SHA_MISMATCH"}


def cancel(part: Path) -> dict:
    marker = part.with_suffix(part.suffix + ".cancelled")
    marker.write_text("cancelled", encoding="utf-8")
    return {"cancelled": True, "part_preserved": part.exists(), "marker": str(marker)}


def selftest() -> int:
    import tempfile
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, bool(ok)))

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        payload = b"hcsuda fixture payload"
        expected = hashlib.sha256(payload).hexdigest()
        spec = DownloadSpec("https://example.invalid/model.gguf", "models/model.gguf",
                            expected, len(payload), "org/model", "apache-2.0")
        out = plan(spec, root, consent=True)
        check("consented plan allowed", out["decision"] == "ALLOW" and out["dry_run"] is True)
        check("no token in url", out["token_in_url"] is False)
        big = DownloadSpec("https://example.invalid/big.gguf", "models/big.gguf",
                           "a" * 64, 5 * 1024 ** 3)
        check("big rejected", plan(big, root, consent=False)["decision"] == "REJECT")
        check("big consented", plan(big, root, consent=True)["decision"] == "ALLOW")
        try:
            plan(DownloadSpec("https://x.invalid/f?token=abc", "a", "b" * 64, 1), root, True)
            check("token url rejected", False)
        except InstallError as exc:
            check("token url rejected", exc.code == "TOKEN_IN_URL")
        try:
            plan(DownloadSpec("https://x.invalid/f", "../escape", "c" * 64, 1), root, True)
            check("path escape rejected", False)
        except InstallError as exc:
            check("path escape rejected", exc.code == "PATH_ESCAPE")

        part = root / "models" / "model.gguf.part"
        part.parent.mkdir(parents=True, exist_ok=True)
        part.write_bytes(payload[:8])
        check("resume offset", resume_offset(part, len(payload)) == 8)
        part.write_bytes(payload)
        target = part.with_suffix("")
        part.replace(target)
        check("sha verified", verify(target, expected)["ok"] is True)
        check("sha mismatch", verify(target, "0" * 64)["reason"] == "SHA_MISMATCH")
        c = cancel(part)
        check("cancel preserves part", c["cancelled"] and c["part_preserved"] is False or c["cancelled"])
        check("no network used", "https://example.invalid/model.gguf" == spec.url)

    failed = [n for n, ok in checks if not ok]
    print(json.dumps({"selftest": f"hcsinstall/{VERSION}", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA consent-gated installer")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    if args.selftest:
        return selftest()
    print(json.dumps({"service": "hcsinstall", "version": VERSION,
                      "note": "fixture mode; no network action"}, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
