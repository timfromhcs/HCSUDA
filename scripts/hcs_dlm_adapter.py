import argparse
import hashlib
import json
import sys
import threading

sys.path.insert(0, __import__("os").path.dirname(__import__("os").path.abspath(__file__)))
from hcs_dlm_reference import denoise_step, masked_ce


class MemoryBudgetError(Exception):
    pass


class Sampler:
    def __init__(self, max_steps=8, max_tokens=64, max_elements=1_000_000):
        self.max_steps = max_steps
        self.max_tokens = max_tokens
        self.max_elements = max_elements

    def run(self, logits_sequence, threshold=0.0, cancel=None):
        tokens = len(logits_sequence)
        vocab = max((len(row) for row in logits_sequence), default=0)
        if tokens == 0 or vocab == 0:
            raise ValueError("EMPTY_INPUT")
        if tokens * vocab > self.max_elements:
            raise MemoryBudgetError("MEMORY_BUDGET")
        state = [(-1, 1, 0.0) for _ in range(tokens)]
        steps = 0
        cancelled = False
        for logits in logits_sequence:
            if cancel is not None and cancel.is_set():
                cancelled = True
                break
            if steps >= self.max_steps:
                break
            for i in range(tokens):
                token, confidence, committed = denoise_step(
                    [float(v) for v in logits[i]], state[i][1] == 1, threshold
                )
                if committed:
                    state[i] = (token, 0, confidence)
                else:
                    state[i] = (state[i][0], 1, confidence)
            steps += 1
        output = [item[0] for item in state]
        payload = json.dumps({"tokens": tokens, "vocab": vocab, "output": output}, sort_keys=True)
        return {
            "ok": not cancelled,
            "cancelled": cancelled,
            "steps": steps,
            "tokens": tokens,
            "vocab": vocab,
            "output": output,
            "output_sha256": hashlib.sha256(payload.encode("utf-8")).hexdigest(),
            "backend": "cpu_reference",
        }


def fixture(tokens=4, vocab=3):
    return [[[float((i + j + step) % vocab) for j in range(vocab)] for i in range(tokens)]
            for step in range(3)]


def selftest():
    sampler = Sampler(max_steps=4, max_tokens=8, max_elements=100)
    normal = sampler.run(fixture())
    event = threading.Event()
    event.set()
    cancelled = sampler.run(fixture(), cancel=event)
    budget_error = None
    try:
        Sampler(max_elements=1).run(fixture())
    except MemoryBudgetError as exc:
        budget_error = str(exc)
    ce = masked_ce([2.0, 1.0, 0.0], 0, 1)
    result = {
        "ok": bool(normal["ok"] and normal["steps"] == 3 and cancelled["cancelled"]
                   and budget_error == "MEMORY_BUDGET" and ce["loss"] > 0),
        "normal": normal,
        "cancelled_steps": cancelled["steps"],
        "budget_error": budget_error,
    }
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["selftest"])
    args = parser.parse_args()
    return selftest() if args.command == "selftest" else 2


if __name__ == "__main__":
    sys.exit(main())
