import pathlib

files = [
    "CMakeLists.txt",
    "include/hcsuda/hcsuda_version.h",
    "python/pyproject.toml",
    "python/hcsuda/__init__.py",
    "CITATION.cff",
    "docs/release/sbom.json",
    "Cargo.toml",
    "Cargo.lock",
]
for f in files:
    p = pathlib.Path(f)
    t = p.read_text(encoding="utf-8")
    n = t.count("17.0.1")
    p.write_text(t.replace("17.0.1", "17.0.2"), encoding="utf-8")
    print(f, n)

p = pathlib.Path("scripts/build_android_apk.ps1")
t = p.read_text(encoding="utf-8")
t = t.replace("SHWTY-Mobile-v17.0.1.apk", "SHWTY-Mobile-v17.0.2.apk")
t = t.replace("--version-code 170001 --version-name 17.0.1", "--version-code 170002 --version-name 17.0.2")
p.write_text(t, encoding="utf-8")

p = pathlib.Path("README.md")
t = p.read_text(encoding="utf-8")
t = t.replace("HCS Unified Compute Runtime · `v17.0.1`", "HCS Unified Compute Runtime · `v17.0.2`", 1)
t = t.replace(
    "**Published stable release: `v17.0.1`** (2026-12-14, signed installer `18814d56…` self-signed/untrusted chain, wheel `fa6691b6…`, all download-verified; see `docs/STATUS_CURRENT.md`). Previous stable: `v17.0.0` (`2e22fae`), then `v16.0.2` (`73774cb`).",
    "**Published stable release: `v17.0.1`** (2026-12-14, signed installer `18814d56…` self-signed/untrusted chain, wheel `fa6691b6…`, all download-verified; see `docs/STATUS_CURRENT.md`). **v17.0.2** (this tree) adds the long-training + backend-wiring work; its tag follows this PR's merge.",
)
p.write_text(t, encoding="utf-8")

for f in ["docs/AGENT_STATUS.md", "docs/release/STABLE_GATE_STATUS.md", "docs/KNOWN_LIMITATIONS.md"]:
    p = pathlib.Path(f)
    t = p.read_text(encoding="utf-8")
    if "v17.0.2" not in t:
        t = t.replace("v17.0.1", "v17.0.2 (current cycle; v17.0.1 published stable)", 1)
        p.write_text(t, encoding="utf-8")
        print("patched", f)
print("done")
