import json
import pathlib

teacher = json.loads(pathlib.Path("docs/v37/teacher_fixtures.json").read_text(encoding="utf-8"))
v34 = [
    {"cat": "v34", "src": [1, 2, 3, 4, 5, 6, 7, 8], "tgt": [1, 2, 3, 4, 5, 6, 7, 8]},
    {"cat": "v34", "src": [8, 7, 6, 5, 4, 3, 2, 1], "tgt": [8, 7, 6, 5, 4, 3, 2, 1]},
    {"cat": "v34", "src": [1, 3, 5, 7, 2, 4, 6, 8], "tgt": [1, 3, 5, 7, 2, 4, 6, 8]},
    {"cat": "v34", "src": [20, 21, 20, 21, 20, 21, 20, 21], "tgt": [10, 11, 10, 11, 10, 11, 10, 11]},
    {"cat": "v34", "src": [22, 23, 22, 23, 22, 23, 22, 23], "tgt": [12, 13, 12, 13, 12, 13, 12, 13]},
    {"cat": "v34", "src": [24, 25, 24, 25, 24, 25, 24, 25], "tgt": [14, 15, 14, 15, 14, 15, 14, 15]},
]
out = {
    "provenance": "V39 combined: original V34 six fixtures + agent-generated teacher fixtures (docs/v37).",
    "items": v34 + teacher["items"],
}
pathlib.Path("docs/v39/combined_fixtures.json").write_text(json.dumps(out, indent=2), encoding="utf-8")
print("items", len(out["items"]))
