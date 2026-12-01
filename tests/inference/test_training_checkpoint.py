"""Verify structured training results, checkpoint publication and backend parity."""

import json
import math
from pathlib import Path
import subprocess
import sys
import tempfile


def train(path, *backend):
    child = subprocess.run(
        [sys.argv[1], "train-scratch", "--steps", "30", "--seed", "1337",
         "--checkpoint", str(path), *backend],
        capture_output=True,
        check=False,
        text=True,
        timeout=30,
    )
    return child.returncode, json.loads(child.stdout)


with tempfile.TemporaryDirectory(prefix="hcsuda training ") as directory:
    root = Path(directory)
    checkpoint = root / "training checkpoint.hcslora"
    existing_directory = root / "cannot replace"
    existing_directory.mkdir()
    sentinel = existing_directory / "keep.txt"
    sentinel.write_text("unchanged", encoding="utf-8")

    failed, failure = train(existing_directory, "--cpu")
    assert failed != 0 and not failure["ok"] and failure["error"]["code"] == "HCS_E_IO"
    assert sentinel.read_text(encoding="utf-8") == "unchanged"

    cpu_status, cpu = train(checkpoint, "--cpu")
    assert cpu_status == 0 and cpu["ok"] and cpu["backend"] == "CPU", cpu
    assert Path(cpu["checkpoint"]) == checkpoint
    assert checkpoint.read_bytes().startswith(b"HCSLORA1")
    assert cpu["steps"] == 30 and cpu["final_loss"] < cpu["initial_loss"]

    gpu_status, gpu = train(checkpoint)
    assert gpu_status == 0 and gpu["ok"] and Path(gpu["checkpoint"]) == checkpoint, gpu
    assert checkpoint.read_bytes().startswith(b"HCSLORA1")
    assert list(root.glob("*.hcsuda-*")) == []
    assert gpu["steps"] == 30 and gpu["final_loss"] < gpu["initial_loss"]
    if gpu["backend"] == "Vulkan":
        for key in ("initial_loss", "final_loss"):
            assert math.isclose(cpu[key], gpu[key], rel_tol=1e-3, abs_tol=1e-5), (cpu, gpu)
        print("TRAINING_CPU_VULKAN_PARITY_PASS")
    else:
        print("SKIP training Vulkan parity: no Vulkan backend available")

print("TRAINING_CHECKPOINT_PASS")
