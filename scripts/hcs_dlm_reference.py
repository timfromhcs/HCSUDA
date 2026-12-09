import argparse
import json
import math
import sys


def corruption_mask(n, t, seed=0):
    out = []
    for i in range(n):
        u = ((i * 7 + 3 + seed) % 11) / 11.0
        out.append(1 if u < t else 0)
    return out


def masked_ce(logits, target, masked_count):
    vocab = len(logits)
    mx = max(logits)
    exps = [math.exp(v - mx) for v in logits]
    total = sum(exps)
    probs = [e / total for e in exps]
    ce = -math.log(max(probs[target], 1e-30))
    grad = [p / masked_count for p in probs]
    grad[target] -= 1.0 / masked_count
    return {"loss": ce / masked_count, "grad": grad, "probs": probs}


def denoise_step(logits, is_masked, threshold):
    best_id = max(range(len(logits)), key=lambda j: logits[j])
    confidence = logits[best_id]
    commit = bool(is_masked and confidence >= threshold)
    return {"token": best_id, "confidence": confidence, "committed": commit}


def infill_decode(logits_rows, known):
    output = []
    for i, row in enumerate(logits_rows):
        if i in known:
            output.append(known[i])
        else:
            output.append(max(range(len(row)), key=lambda j: row[j]))
    return output


def block_attention_mask(n, block_size):
    matrix = []
    for q in range(n):
        qb = q // block_size
        row = []
        for k in range(n):
            kb = k // block_size
            row.append(1 if kb <= qb else 0)
        matrix.append(row)
    return matrix


def close(a, b, tol=1e-6):
    return abs(a - b) <= tol


def selftest():
    checks = []
    masks = corruption_mask(4, 0.5)
    checks.append({
        "name": "corruption_mask_hand_fixture",
        "expected": [1, 0, 0, 1],
        "actual": masks,
        "ok": masks == [1, 0, 0, 1],
    })
    ce = masked_ce([2.0, 1.0, 0.0], 0, 1)
    checks.append({
        "name": "masked_ce_hand_fixture",
        "expected_loss": 0.4076059644,
        "actual_loss": ce["loss"],
        "expected_grad": [-0.3347590442, 0.2447284711, 0.0900305732],
        "actual_grad": ce["grad"],
        "ok": close(ce["loss"], 0.4076059644) and all(
            close(a, b, 1e-6) for a, b in zip(ce["grad"], [-0.3347590442, 0.2447284711, 0.0900305732])
        ),
    })
    step_commit = denoise_step([0.1, 2.0, -1.0], True, 1.5)
    checks.append({
        "name": "denoise_commit_hand_fixture",
        "expected": {"token": 1, "confidence": 2.0, "committed": True},
        "actual": step_commit,
        "ok": step_commit == {"token": 1, "confidence": 2.0, "committed": True},
    })
    step_hold = denoise_step([0.1, 2.0, -1.0], True, 2.5)
    checks.append({
        "name": "denoise_hold_hand_fixture",
        "expected": {"token": 1, "confidence": 2.0, "committed": False},
        "actual": step_hold,
        "ok": step_hold == {"token": 1, "confidence": 2.0, "committed": False},
    })
    expected_matrix = [
        [1, 1, 1, 0, 0, 0],
        [1, 1, 1, 0, 0, 0],
        [1, 1, 1, 0, 0, 0],
        [1, 1, 1, 1, 1, 1],
        [1, 1, 1, 1, 1, 1],
        [1, 1, 1, 1, 1, 1],
    ]
    actual_matrix = block_attention_mask(6, 3)
    checks.append({
        "name": "block_attention_no_future_leak",
        "expected": expected_matrix,
        "actual": actual_matrix,
        "ok": actual_matrix == expected_matrix,
    })
    infill = infill_decode(
        [[0.1, 2.0, -1.0], [3.0, 0.2, 0.1], [0.0, 0.1, 4.0]],
        {1: 9},
    )
    checks.append({
        "name": "infill_no_prompt_reorder",
        "expected": [1, 9, 2],
        "actual": infill,
        "ok": infill == [1, 9, 2],
    })
    result = {"ok": all(c["ok"] for c in checks), "checks": checks}
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["selftest"])
    args = parser.parse_args()
    if args.command == "selftest":
        return selftest()
    return 2


if __name__ == "__main__":
    sys.exit(main())
