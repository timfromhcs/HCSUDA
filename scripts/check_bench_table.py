"""Fail-closed check that README benchmark rows equal the generated table."""

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    generated = subprocess.run(
        [sys.executable, str(ROOT / "scripts" / "generate_v9_bench_table.py")],
        cwd=ROOT, capture_output=True, text=True, errors="ignore",
    )
    if generated.returncode != 0:
        print(generated.stderr.strip() or "benchmark generator failed")
        return 1
    expected = generated.stdout.rstrip("\n").splitlines()
    readme = (ROOT / "README.md").read_text(encoding="utf-8").splitlines()
    try:
        start = readme.index(expected[0])
    except ValueError:
        print("README.md does not contain the generated benchmark header")
        return 1
    actual = readme[start:start + len(expected)]
    if actual != expected:
        for line in expected:
            if line not in actual:
                print(f"stale README benchmark row: {line}")
        return 1
    print(f"BENCH_TABLE_PASS rows={len(expected) - 2}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
