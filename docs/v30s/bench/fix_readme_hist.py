import pathlib

p = pathlib.Path("README.md")
t = p.read_text(encoding="utf-8")
fixes = [
    ("tag `v17.0.0` pointing to `73774cb`", "tag `v16.0.2` pointing to `73774cb`"),
    ("historical evidence after v17.0.0", "historical evidence after v16.0.2"),
    ("**Published stable release: `v17.0.0` hardened** (Linux CI patch), commit `73774cbe66a3cb5188e4638e5c9b670db1f57720`",
     "**Published stable release: `v16.0.2` hardened** (Linux CI patch), commit `73774cbe66a3cb5188e4638e5c9b670db1f57720`"),
    ("pip install hcsuda-17.0.0-py3-none-any.whl` (published release asset",
     "pip install hcsuda-16.0.2-py3-none-any.whl` (published release asset"),
    ("- **Published stable: `v17.0.0`**, commit `73774cb`",
     "- **Published stable: `v16.0.2`**, commit `73774cb`"),
]
for a, b in fixes:
    n = t.count(a)
    t = t.replace(a, b)
    print(n, a[:60])
p.write_text(t, encoding="utf-8")
