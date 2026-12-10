import argparse
import hashlib
import json
import math
import os
import random
import re
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VENV_PYTHON = ROOT / ".venv-cuda-pascal" / "Scripts" / "python.exe"

FORCE_STDLIB = os.environ.get("HCS_DLM_RUNTIME_FORCE_STDLIB") == "1"

if VENV_PYTHON.exists() and not FORCE_STDLIB and Path(sys.executable).resolve() != VENV_PYTHON.resolve():
    try:
        import torch
    except ImportError:
        os.execv(str(VENV_PYTHON), [str(VENV_PYTHON), str(Path(__file__).resolve()), *sys.argv[1:]])

if FORCE_STDLIB:
    torch = None
    F = None
    HAS_TORCH = False
else:
    try:
        import torch
        import torch.nn.functional as F

        HAS_TORCH = True
    except ImportError:
        torch = None
        F = None
        HAS_TORCH = False

VOCAB = 32
SEQ = 32
DIM = 32
STEPS = 40
SEED = 9501
MASK_ID = VOCAB
ARTIFACTS = ROOT / "artifacts" / "dlm_runtime_train"


if HAS_TORCH:
    class Denoiser(torch.nn.Module):
        def __init__(self):
            super().__init__()
            self.embedding = torch.nn.Embedding(VOCAB + 1, DIM)
            self.position = torch.nn.Parameter(torch.randn(SEQ, DIM) * 0.02)
            self.encoder = torch.nn.TransformerEncoderLayer(
                d_model=DIM, nhead=2, dim_feedforward=DIM * 2, dropout=0.0, batch_first=True
            )
            self.head = torch.nn.Linear(DIM, VOCAB)

        def forward(self, tokens):
            hidden = self.embedding(tokens) + self.position.unsqueeze(0)
            return self.head(self.encoder(hidden))


def version():
    header = (ROOT / "include" / "hcsuda" / "hcsuda_version.h").read_text(encoding="utf-8")
    return re.search(r'HCS_VERSION_STRING\s+"([^"]+)"', header).group(1)


def digest_state(model, optimizer):
    blob = []
    for key, value in model.state_dict().items():
        blob.append(f"{key}:{value.detach().tolist()}")
    for group in optimizer.param_groups:
        for param in group["params"]:
            blob.append(f"opt:{param.detach().tolist()}")
    return hashlib.sha256("|".join(blob).encode("ascii")).hexdigest()


def run_stdlib():
    random.seed(SEED)
    artifact_dir = ARTIFACTS
    artifact_dir.mkdir(parents=True, exist_ok=True)
    clean = [(i * 3 + 5) % VOCAB for i in range(SEQ)]
    mask_schedule = [((i * 7 + 3 + SEED) % 11) / 11 for i in range(SEQ)]
    weights = [[0.0] * VOCAB for _ in range(SEQ)]
    rng = random.Random(SEED)
    losses = []
    learning_rate = 0.5

    for _ in range(STEPS):
        t = 0.5 + 0.4 * rng.random()
        alpha = 1.0 - t
        masked_positions = [i for i, u in enumerate(mask_schedule) if u < alpha]
        if not masked_positions:
            raise RuntimeError("empty mask batch")
        total = 0.0
        gradients = [[0.0] * VOCAB for _ in range(SEQ)]
        for position in masked_positions:
            logits = weights[position]
            maximum = max(logits)
            exponentials = [math.exp(value - maximum) for value in logits]
            denominator = sum(exponentials)
            probabilities = [value / denominator for value in exponentials]
            target = clean[position]
            total -= math.log(max(probabilities[target], 1e-12))
            for column in range(VOCAB):
                gradients[position][column] = (probabilities[column] - (1.0 if column == target else 0.0)) / len(masked_positions)
        mean_loss = total / len(masked_positions)
        if not math.isfinite(mean_loss):
            raise RuntimeError("non-finite training loss")
        losses.append(mean_loss)
        for position in range(SEQ):
            for column in range(VOCAB):
                weights[position][column] -= learning_rate * gradients[position][column]

    first = sum(losses[:5]) / 5
    last = sum(losses[-5:]) / 5
    if not last < first:
        raise RuntimeError(f"loss did not decrease: first={first} last={last}")

    checkpoint_path = artifact_dir / "latest_checkpoint.json"
    checkpoint = {
        "weights": weights,
        "step": STEPS,
        "seed": SEED,
        "python_rng": list(rng.getstate()[1][:8]),
    }
    checkpoint_bytes = json.dumps(checkpoint, sort_keys=True, separators=(",", ":")).encode("utf-8")
    checkpoint_path.write_bytes(checkpoint_bytes)
    restored = json.loads(checkpoint_bytes.decode("utf-8"))
    max_delta = max(
        abs(a - b)
        for row_a, row_b in zip(weights, restored["weights"])
        for a, b in zip(row_a, row_b)
    )
    if max_delta != 0.0:
        raise RuntimeError(f"reload identity failed: {max_delta}")

    result = {
        "backend": "python-stdlib",
        "version": version(),
        "synthetic": True,
        "promoted": False,
        "seed": SEED,
        "vocab": VOCAB,
        "seq": SEQ,
        "dim": VOCAB,
        "steps": STEPS,
        "mask_id": MASK_ID,
        "survival": "alpha_t = 1 - t",
        "mask_schedule": mask_schedule,
        "loss_first5": first,
        "loss_last5": last,
        "loss_min": min(losses),
        "loss_max": max(losses),
        "checkpoint": str(checkpoint_path.relative_to(ROOT)).replace("\\", "/"),
        "checkpoint_sha256": hashlib.sha256(checkpoint_bytes).hexdigest(),
        "state_sha256": hashlib.sha256(checkpoint_bytes).hexdigest(),
        "reload_max_logits_delta": max_delta,
        "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
    }
    (artifact_dir / "latest.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result))
    print("DLM_RUNTIME_TRAIN_SELFTEST_PASS")


def run():
    if not HAS_TORCH:
        return run_stdlib()
    random.seed(SEED)
    torch.manual_seed(SEED)
    artifact_dir = ARTIFACTS
    artifact_dir.mkdir(parents=True, exist_ok=True)
    clean = torch.tensor([[(i * 3 + 5) % VOCAB for i in range(SEQ)]], dtype=torch.long)
    mask_schedule = [((i * 7 + 3 + SEED) % 11) / 11 for i in range(SEQ)]
    model = Denoiser()
    optimizer = torch.optim.AdamW(model.parameters(), lr=5e-3, weight_decay=0.0)
    losses = []
    rng = random.Random(SEED)

    for step in range(STEPS):
        t = 0.5 + 0.4 * rng.random()
        alpha = 1.0 - t
        mask = torch.tensor([[u < alpha for u in mask_schedule]])
        masked = torch.where(mask, torch.full_like(clean, MASK_ID), clean)
        logits = model(masked)
        loss = F.cross_entropy(logits[0][mask[0]], clean[0][mask[0]])
        optimizer.zero_grad(set_to_none=True)
        loss.backward()
        torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
        optimizer.step()
        losses.append(float(loss.detach()))

    if not all(torch.isfinite(torch.tensor(v)) for v in losses):
        raise RuntimeError("non-finite training loss")
    first = sum(losses[:5]) / 5
    last = sum(losses[-5:]) / 5
    if not last < first:
        raise RuntimeError(f"loss did not decrease: first={first} last={last}")

    checkpoint_path = artifact_dir / "latest.pt"
    torch.save(
        {
            "model": model.state_dict(),
            "optimizer": optimizer.state_dict(),
            "torch_rng": torch.get_rng_state(),
            "python_rng": rng.getstate(),
            "step": STEPS,
            "seed": SEED,
        },
        checkpoint_path,
    )
    digest = digest_state(model, optimizer)

    restored = Denoiser()
    restored.load_state_dict(torch.load(checkpoint_path, weights_only=False)["model"])
    with torch.no_grad():
        probe = torch.where(
            torch.tensor([[u < 0.3 for u in mask_schedule]]),
            torch.full_like(clean, MASK_ID),
            clean,
        )
        max_delta = float((model(probe) - restored(probe)).abs().max())

    result = {
        "backend": "torch-cpu",
        "version": version(),
        "synthetic": True,
        "promoted": False,
        "seed": SEED,
        "vocab": VOCAB,
        "seq": SEQ,
        "dim": DIM,
        "steps": STEPS,
        "mask_id": MASK_ID,
        "survival": "alpha_t = 1 - t",
        "mask_schedule": mask_schedule,
        "loss_first5": first,
        "loss_last5": last,
        "loss_min": min(losses),
        "loss_max": max(losses),
        "checkpoint": str(checkpoint_path.relative_to(ROOT)).replace("\\", "/"),
        "checkpoint_sha256": hashlib.sha256(checkpoint_path.read_bytes()).hexdigest(),
        "state_sha256": digest,
        "reload_max_logits_delta": max_delta,
        "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
    }
    if max_delta != 0.0:
        raise RuntimeError(f"reload identity failed: {max_delta}")
    (artifact_dir / "latest.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result))
    print("DLM_RUNTIME_TRAIN_SELFTEST_PASS")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", nargs="?", default="run", choices=["run", "selftest"])
    parser.parse_args()
    run()
