"""Verify that public C ABI headers, checked-in manifest, runtime definitions and C11 smoke consumer match."""

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def extract_c_abi_decls(path: Path):
    text = path.read_text(encoding="utf-8")
    # Strip C comments
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    pattern = re.compile(
        r"(?:HCS_API\s+)?(?:const\s+char\*|uint32_t|uint64_t|void|hcsResult)\s+(hcs[A-Za-z0-9_]+)\s*\("
    )
    return pattern.findall(text)


def main():
    manifest = json.loads((ROOT / "docs/api/c-abi-manifest.json").read_text(encoding="utf-8"))
    ver_text = (ROOT / "include/hcsuda/hcsuda_version.h").read_text(encoding="utf-8")
    m = re.search(r"#define\s+HCS_API_VERSION\s+(\d+)u?", ver_text)
    if not m or int(m.group(1)) != manifest["api_version"]:
        raise SystemExit("HCS_API_VERSION mismatch against c-abi-manifest.json")

    header_funcs = []
    for rel in ["include/hcsuda/hcsuda_errors.h", "include/hcsuda/hcsuda.h"]:
        header_funcs.extend(extract_c_abi_decls(ROOT / rel))

    expected = manifest["functions"]
    if sorted(header_funcs) != sorted(expected) or len(header_funcs) != len(expected):
        missing = sorted(set(header_funcs) - set(expected))
        extra = sorted(set(expected) - set(header_funcs))
        raise SystemExit(f"Header vs manifest mismatch: missing={missing} extra={extra}")

    runtime_text = (ROOT / "src/core/runtime.cpp").read_text(encoding="utf-8")
    smoke_text = (ROOT / "tests/unit/c_abi_smoke.c").read_text(encoding="utf-8")
    missing_runtime = [fn for fn in expected if f"{fn}(" not in runtime_text]
    missing_smoke = [fn for fn in expected if f"{fn}(" not in smoke_text]
    if missing_runtime or missing_smoke:
        raise SystemExit(
            f"Coverage mismatch: missing_runtime={missing_runtime} missing_smoke={missing_smoke}"
        )

    print(f"C_ABI_MANIFEST_PASS api_version={manifest['api_version']} functions={len(expected)}")


if __name__ == "__main__":
    main()
