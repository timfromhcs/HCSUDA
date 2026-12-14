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
    "README.md",
]
for f in files:
    p = pathlib.Path(f)
    t = p.read_text(encoding="utf-8")
    n = t.count("16.0.2")
    p.write_text(t.replace("16.0.2", "17.0.0"), encoding="utf-8")
    print(f, n)
