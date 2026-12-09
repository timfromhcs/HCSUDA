import argparse
import hashlib
import json
import os
import sys
import tempfile


REQUIRED = [
    "schema",
    "source_model",
    "revision",
    "quant",
    "prompt_sha256",
    "step",
    "token_ids",
    "mask_positions",
    "created_utc",
    "license",
    "pii_screen",
    "mode",
]


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_PATH = os.path.join(ROOT, "models", "dlm_runs", "trajectory_cache_selftest.jsonl")


def record_id(record):
    core = {key: record[key] for key in REQUIRED if key in record}
    return hashlib.sha256(json.dumps(core, sort_keys=True).encode("utf-8")).hexdigest()


def file_digest(path):
    h = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


class TrajectoryCache:
    def __init__(self, path):
        self.path = path
        self.ids = set()
        directory = os.path.dirname(path)
        if directory:
            os.makedirs(directory, exist_ok=True)
        if os.path.isfile(path):
            with open(path, "r", encoding="utf-8") as handle:
                for line in handle:
                    line = line.strip()
                    if line:
                        item = json.loads(line)
                        self.ids.add(record_id(item))

    def append(self, records):
        added = 0
        lines = []
        for record in records:
            missing = [key for key in REQUIRED if key not in record]
            if missing:
                raise ValueError("missing fields: " + ",".join(missing))
            rid = record_id(record)
            if rid in self.ids:
                continue
            self.ids.add(rid)
            item = dict(record)
            item["record_id"] = rid
            lines.append(json.dumps(item, sort_keys=True))
            added += 1
        if lines:
            directory = os.path.dirname(self.path)
            fd, tmp = tempfile.mkstemp(prefix="traj_", suffix=".tmp", dir=directory)
            with os.fdopen(fd, "w", encoding="utf-8") as handle:
                existing_text = ""
                if os.path.isfile(self.path):
                    with open(self.path, "r", encoding="utf-8") as existing:
                        existing_text = existing.read()
                handle.write(existing_text)
                for line in lines:
                    handle.write(line + "\n")
            os.replace(tmp, self.path)
        return added


def make_record(step, seed):
    return {
        "schema": "hcsuda.dlm.trajectory.v1",
        "source_model": "Qwen/Qwen3.5-0.8B-Base",
        "revision": "dc7cdfe2ee4154fa7e30f5b51ca41bfa40174e68",
        "quant": "safetensors-bf16",
        "prompt_sha256": hashlib.sha256(f"prompt-{seed}".encode()).hexdigest(),
        "step": step,
        "token_ids": [int((seed * 7 + step * 3 + i) % 900) + 100 for i in range(16)],
        "mask_positions": [i for i in range(16) if (i + step) % 4 == 0],
        "created_utc": "2026-12-09T16:20Z",
        "license": "Apache-2.0",
        "pii_screen": "synthetic_fixture",
        "mode": "sequence_only_placeholder",
        "logits_sha256": None,
    }


def selftest(path):
    if os.path.isfile(path):
        os.remove(path)
    cache = TrajectoryCache(path)
    first = cache.append([make_record(step, 11) for step in range(5)])
    reopened = TrajectoryCache(path)
    second = reopened.append([make_record(4, 11), make_record(5, 11)])
    ids = set()
    with open(path, "r", encoding="utf-8") as handle:
        records = [json.loads(line) for line in handle if line.strip()]
    for item in records:
        ids.add(item["record_id"])
    ok = first == 5 and second == 1 and len(records) == 6 and len(ids) == 6
    result = {
        "ok": ok,
        "first_append": first,
        "second_append": second,
        "records": len(records),
        "unique_ids": len(ids),
        "file_sha256": file_digest(path),
        "teacher_logits_available": False,
        "label": "sequence_only_placeholder, not logit distillation",
    }
    print(json.dumps(result, indent=2))
    return 0 if ok else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["selftest"])
    parser.add_argument("--path", default=DEFAULT_PATH)
    args = parser.parse_args()
    if args.command == "selftest":
        return selftest(args.path)
    return 2


if __name__ == "__main__":
    sys.exit(main())
