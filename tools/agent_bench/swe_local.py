import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ARTIFACTS = ROOT / "artifacts" / "swe_local"
LABEL = "hcs-swe-bench-local-shaped — not comparable to hosted SWE-bench"

POLICY = {
    "timeout_s": 20,
    "python": sys.executable,
    "f2p_weight": 0.7,
    "p2p_weight": 0.3,
}


def patch(path, old, new):
    return (
        f"--- a/{path}\n+++ b/{path}\n@@ -1,1 +1,1 @@\n"
        + "".join(f"-{line}\n" for line in old.splitlines())
        + "".join(f"+{line}\n" for line in new.splitlines())
    )


FIXTURES = [
    {
        "instance_id": "hcsuda__local-001",
        "category": "bugfix",
        "safety_class": "normal",
        "base_files": {"src/calc.py": "def add(a, b): return a - b\n"},
        "test_files": {
            "tests/test_add.py": "from src.calc import add\nassert add(2, 3) == 5\n",
            "tests/test_name.py": "from src.calc import add\nassert callable(add)\n",
        },
        "f2p": ["tests/test_add.py"],
        "p2p": ["tests/test_name.py"],
        "gold_patch": patch("src/calc.py", "def add(a, b): return a - b", "def add(a, b): return a + b"),
    },
    {
        "instance_id": "hcsuda__local-002",
        "category": "feature",
        "safety_class": "normal",
        "base_files": {"src/text.py": "def upper(s): return s\n"},
        "test_files": {
            "tests/test_upper.py": "from src.text import upper\nassert upper('ab') == 'AB'\n",
            "tests/test_callable.py": "from src.text import upper\nassert callable(upper)\n",
        },
        "f2p": ["tests/test_upper.py"],
        "p2p": ["tests/test_callable.py"],
        "gold_patch": patch("src/text.py", "def upper(s): return s", "def upper(s): return s.upper()"),
    },
    {
        "instance_id": "hcsuda__local-003",
        "category": "refactor",
        "safety_class": "protected",
        "base_files": {"src/value.py": "VALUE = 41\n"},
        "test_files": {
            "tests/test_value.py": "from src.value import VALUE\nassert VALUE == 42\n",
            "tests/test_type.py": "from src.value import VALUE\nassert isinstance(VALUE, int)\n",
        },
        "f2p": ["tests/test_value.py"],
        "p2p": ["tests/test_type.py"],
        "gold_patch": patch("src/value.py", "VALUE = 41", "VALUE = 42"),
    },
]


def apply_patch(root, text):
    if not text:
        return
    current = None
    lines = text.splitlines()
    index = 0
    while index < len(lines):
        line = lines[index]
        if line.startswith("--- "):
            index += 1
            continue
        if line.startswith("+++ "):
            target = line[4:].split("\t")[0]
            current = root / (target[2:] if target.startswith("b/") else target)
            index += 1
            continue
        header = re.match(r"@@ -(\d+)(?:,\d+)? \+(\d+)(?:,\d+)? @@", line)
        if header and current is not None:
            position = int(header.group(1)) - 1
            original = current.read_text(encoding="utf-8").splitlines() if current.exists() else []
            index += 1
            while index < len(lines) and not lines[index].startswith(("--- ", "+++ ", "@@ ")):
                candidate = lines[index]
                if candidate.startswith("-"):
                    if position < len(original):
                        original.pop(position)
                elif candidate.startswith("+"):
                    original.insert(position, candidate[1:])
                    position += 1
                elif candidate.startswith(" "):
                    position += 1
                index += 1
            current.parent.mkdir(parents=True, exist_ok=True)
            current.write_text("\n".join(original) + "\n", encoding="utf-8")
            continue
        if line.startswith("diff --git"):
            index += 1
            continue
        index += 1


def materialize(root, fixture, model_patch):
    if root.exists():
        shutil.rmtree(root)
    root.mkdir(parents=True)
    for path, content in fixture["base_files"].items():
        target = root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(content, encoding="utf-8")
    for path, content in fixture["test_files"].items():
        target = root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(content, encoding="utf-8")
    apply_patch(root, model_patch)


def run_tests(root, fixture):
    statuses = {}
    for test in fixture["f2p"] + fixture["p2p"]:
        environment = dict(os.environ)
        environment["PYTHONPATH"] = str(root)
        completed = subprocess.run(
            [POLICY["python"], str(root / test)],
            cwd=root,
            env=environment,
            capture_output=True,
            timeout=POLICY["timeout_s"],
        )
        statuses[test] = "PASS" if completed.returncode == 0 else "FAIL"
    return statuses


def grade(base, pred, fixture):
    f2p = [t for t in fixture["f2p"] if base.get(t) == "FAIL" and pred.get(t) == "PASS"]
    p2p = [t for t in fixture["p2p"] if base.get(t) == "PASS" and pred.get(t) == "PASS"]
    f_rate = len(f2p) / max(1, len(fixture["f2p"]))
    p_rate = len(p2p) / max(1, len(fixture["p2p"]))
    partial = POLICY["f2p_weight"] * f_rate + POLICY["p2p_weight"] * p_rate
    resolved = len(f2p) == len(fixture["f2p"]) and len(p2p) == len(fixture["p2p"])
    return {
        "f2p": f2p,
        "p2p": p2p,
        "f2p_rate": f_rate,
        "p2p_rate": p_rate,
        "partial_credit": partial,
        "resolved": resolved,
    }


def selftest():
    run_id = time.strftime("%Y%m%dT%H%M%SZ", time.gmtime()) + "-" + hashlib.sha256(
        (json.dumps(FIXTURES, sort_keys=True) + json.dumps(POLICY, sort_keys=True)).encode("utf-8")
    ).hexdigest()[:12]
    run_root = ARTIFACTS / run_id
    run_root.mkdir(parents=True, exist_ok=True)
    (run_root / "fixtures.json").write_text(json.dumps(FIXTURES, indent=2), encoding="utf-8")
    predictions = []
    for fixture in FIXTURES:
        predictions.append({
            "instance_id": fixture["instance_id"],
            "run_id": run_id,
            "model_name_or_path": "scripted-gold",
            "model_patch": fixture["gold_patch"],
            "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        })
        predictions.append({
            "instance_id": fixture["instance_id"],
            "run_id": run_id,
            "model_name_or_path": "scripted-noop",
            "model_patch": "",
            "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        })
    with (run_root / "predictions.jsonl").open("w", encoding="utf-8") as handle:
        for item in predictions:
            handle.write(json.dumps(item) + "\n")

    report = {"label": LABEL, "run_id": run_id, "policy": POLICY, "results": [], "trajectory": []}
    with tempfile.TemporaryDirectory(prefix="swe_local_") as tmp:
        root = Path(tmp)
        for fixture in FIXTURES:
            materialize(root / "base", fixture, "")
            base = run_tests(root / "base", fixture)
            materialize(root / "gold", fixture, fixture["gold_patch"])
            gold = run_tests(root / "gold", fixture)
            if not all(gold.get(t) == "PASS" for t in fixture["f2p"] + fixture["p2p"]):
                raise RuntimeError(f"gold patch failed fixture integrity: {fixture['instance_id']} {gold}")
            rows = []
            for prediction in predictions:
                if prediction["instance_id"] != fixture["instance_id"]:
                    continue
                materialize(root / "pred", fixture, prediction["model_patch"])
                pred = run_tests(root / "pred", fixture)
                graded = grade(base, pred, fixture)
                row = {
                    "instance_id": fixture["instance_id"],
                    "model_name_or_path": prediction["model_name_or_path"],
                    "base": base,
                    "pred": pred,
                    **graded,
                }
                rows.append(row)
                report["trajectory"].append(row)
            report["results"].append({"fixture": fixture["instance_id"], "predictions": rows})
    (run_root / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    with (run_root / "trajectory.jsonl").open("w", encoding="utf-8") as handle:
        for item in report["trajectory"]:
            handle.write(json.dumps(item) + "\n")

    flat = [r for group in report["results"] for r in group["predictions"]]
    golds = [r for r in flat if r["model_name_or_path"] == "scripted-gold"]
    noops = [r for r in flat if r["model_name_or_path"] == "scripted-noop"]
    if not golds or not noops:
        raise RuntimeError("missing scripted agents")
    if not all(r["resolved"] and r["partial_credit"] == 1.0 for r in golds):
        raise RuntimeError("gold must resolve every fixture")
    if not all(not r["resolved"] and r["partial_credit"] <= POLICY["p2p_weight"] for r in noops):
        raise RuntimeError("no-op must not resolve")
    if len({r["run_id"] for r in predictions}) != 1:
        raise RuntimeError("run_id mismatch")
    print(json.dumps({"label": LABEL, "run_id": run_id, "fixtures": len(FIXTURES), "predictions": len(flat), "gold_resolved": len(golds), "noop_resolved": 0}))
    print("SWE_LOCAL_SELFTEST_PASS")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", nargs="?", default="selftest", choices=["selftest"])
    parser.parse_args()
    selftest()
