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
    "scripts/build_android_apk.ps1",
]
for f in files:
    p = pathlib.Path(f)
    t = p.read_text(encoding="utf-8")
    n = t.count("17.0.0")
    p.write_text(t.replace("17.0.0", "17.0.1"), encoding="utf-8")
    print(f, n)

p = pathlib.Path("README.md")
t = p.read_text(encoding="utf-8")
t = t.replace(
    "HCS Unified Compute Runtime · `v17.0.0`",
    "HCS Unified Compute Runtime · `v17.0.1`",
    1,
)
t = t.replace("--version-code 170000", "--version-code 170001")
p.write_text(t, encoding="utf-8")
print("readme/apkscript done")
