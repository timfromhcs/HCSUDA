"""Supply-chain gate: SBOM parse, notice presence and no tracked model/binary payloads."""

import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ALLOWED_TRACKED_BINARY = "webgpu-demo/kernel.wasm"
NOTICE_FILES = (
    "LICENSE",
    "NOTICE",
    "THIRD_PARTY_NOTICES.md",
    "SECURITY.md",
    "CITATION.cff",
    "docs/release/sbom.json",
)
BINARY_SUFFIXES = (".gguf", ".bin", ".exe", ".zip", ".7z", ".wasm")


def main():
    failures = []

    sbom = json.loads((ROOT / "docs/release/sbom.json").read_text(encoding="utf-8-sig"))
    if sbom.get("bomFormat") != "CycloneDX" or sbom.get("specVersion") != "1.5":
        failures.append("SBOM must be CycloneDX 1.5")
    components = sbom.get("components", [])
    if len(components) < 5:
        failures.append("SBOM must declare at least five components")
    for component in components:
        if not component.get("name") or not component.get("version") or not component.get("scope"):
            failures.append(f"incomplete SBOM component: {component.get('name')}")

    for name in NOTICE_FILES:
        path = ROOT / name
        if not path.is_file() or path.stat().st_size < 100:
            failures.append(f"missing or empty notice file: {name}")

    tracked = subprocess.check_output(
        ["git", "ls-files"], cwd=ROOT, text=True, errors="ignore"
    ).splitlines()
    binaries = [item for item in tracked if item.lower().endswith(BINARY_SUFFIXES)]
    unexpected = [item for item in binaries if item != ALLOWED_TRACKED_BINARY]
    if unexpected:
        failures.append("tracked binary/model payloads: " + ", ".join(unexpected))

    secret = subprocess.run(
        ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass",
         "-File", str(ROOT / "scripts" / "check-secrets.ps1")],
        cwd=ROOT, capture_output=True, text=True, errors="ignore",
    )
    if secret.returncode != 0 or "SECRET_SCAN_PASS" not in (secret.stdout + secret.stderr):
        failures.append("secret scan did not pass")

    summary = {
        "sbom_components": len(components),
        "notice_files": len(NOTICE_FILES),
        "tracked_binaries": binaries,
        "secret_scan_rc": secret.returncode,
        "failures": failures,
    }
    print(json.dumps(summary, sort_keys=True))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
