import json
import pathlib
import re

cpp = pathlib.Path("src/api/rest/rest_server.cpp").read_text(encoding="utf-8", errors="ignore")
# route literals like "/api/v1/..." or path == "/mcp"
routes = sorted(set(re.findall(r'"/(?:api/v1|mcp)[^"]*"', cpp)))
routes = sorted({r.strip('"') for r in routes})
spec = json.loads(pathlib.Path("docs/api/openapi.json").read_text(encoding="utf-8"))
paths = sorted(spec.get("paths", {}).keys())

def norm(p):
    return re.sub(r"\{[^}]+\}", "{id}", p)

cpp_set = {norm(r) for r in routes}
spec_set = {norm(p) for p in paths}
print("cpp route literals:", len(cpp_set))
print("openapi paths:", len(spec_set))
print("in cpp not in openapi:")
for r in sorted(cpp_set - spec_set):
    print("  ", r)
print("in openapi not in cpp literals:")
for r in sorted(spec_set - cpp_set):
    print("  ", r)
