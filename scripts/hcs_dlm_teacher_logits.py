import argparse
import hashlib
import json
import os
import sys
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hcs_dlm_trajectory_cache import TrajectoryCache

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_OUT = os.path.join(ROOT, "models", "dlm_runs", "teacher_logits.jsonl")
REVISION = "dac35c6385d79a6a9fe113d7a3b730348791d37f"
PROMPTS = [
    "The capital of France is",
    "2 + 2 =",
    "In Python, a list comprehension looks like",
    "The first prime number is",
]


def request_logprobs(host, port, prompt):
    payload = {
        "prompt": prompt,
        "n_predict": 1,
        "logprobs": 20,
        "temperature": 0,
        "seed": 42,
        "cache": False,
    }
    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(
        f"http://{host}:{port}/completion",
        data=data,
        headers={"Content-Type": "application/json"},
    )
    response = json.load(urllib.request.urlopen(req, timeout=300))
    probs = response.get("completion_probabilities") or []
    if not probs:
        raise ValueError("NO_LOGPROBS")
    top = probs[0].get("top_logprobs") or []
    if not top:
        raise ValueError("EMPTY_TOP_LOGPROBS")
    normalized = [
        {"id": int(item["id"]), "logprob": float(item["logprob"])} for item in top
    ]
    digest = hashlib.sha256(
        json.dumps(normalized, sort_keys=True).encode("utf-8")
    ).hexdigest()
    return {
        "text": response.get("content"),
        "token_id": int(probs[0]["id"]),
        "top": normalized[:20],
        "logits_sha256": digest,
        "tokens_evaluated": int(response.get("tokens_evaluated", 0)),
    }


def capture(host, port, out, count):
    cache = TrajectoryCache(out)
    records = []
    for index, prompt in enumerate(PROMPTS[:count]):
        result = request_logprobs(host, port, prompt)
        records.append({
            "schema": "hcsuda.dlm.trajectory.v1",
            "source_model": "lukey03/Qwen3.5-9B-abliterated-GGUF",
            "revision": REVISION,
            "quant": "Q4_K_M",
            "prompt_sha256": hashlib.sha256(prompt.encode("utf-8")).hexdigest(),
            "step": index,
            "token_ids": [result["token_id"]],
            "mask_positions": [],
            "created_utc": "2026-12-09T16:58Z",
            "license": "Apache-2.0",
            "pii_screen": "local_fixed_prompts",
            "mode": "cpu_logits_topk",
            "logits_sha256": result["logits_sha256"],
            "top_logprobs": result["top"],
            "prompt": prompt,
            "teacher_text": result["text"],
            "backend": "llama.cpp b13099 CPU",
            "tokens_evaluated": result["tokens_evaluated"],
        })
    added = cache.append(records)
    result = {
        "ok": added == len(records) and len(records) > 0,
        "added": added,
        "requested": len(records),
        "out": out,
        "top_tokens": [item["teacher_text"] for item in records],
        "digests": [item["logits_sha256"] for item in records],
    }
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["capture"])
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=18081)
    parser.add_argument("--out", default=DEFAULT_OUT)
    parser.add_argument("--count", type=int, default=4)
    args = parser.parse_args()
    if args.command == "capture":
        return capture(args.host, args.port, args.out, args.count)
    return 2


if __name__ == "__main__":
    sys.exit(main())
