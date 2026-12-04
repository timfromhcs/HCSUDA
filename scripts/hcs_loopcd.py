"""LoopCD reference math and capability gate for HCSUDA V11 (Tier A).

Exact forms from arXiv:2609.24196 and arXiv:2610.02185:
  hidden:  h' = h_R + omega * (h_R - h_1)      (before coda / lm_head, zero extra output pass)
  logits:  z' = z_R + omega * (z_R - z_1)      (after coda / lm_head, one extra output pass)
  adaptive omega = omega_max * (1 - (p_(1) - p_(2)))
No performance claim is made here: the capability probe fails closed unless a backend
actually exposes intermediate recurrent states or logits.
"""

from __future__ import annotations

import argparse
import json
import math
from typing import Any, Callable, Iterable, Sequence

NEG_INF = -1.0e30


def _vector(name: str, values: Sequence[float] | Iterable[float], min_len: int = 1) -> list[float]:
    try:
        out = [float(v) for v in values]
    except (TypeError, ValueError) as exc:
        raise ValueError(f"{name} must contain finite numbers") from exc
    if len(out) < min_len:
        raise ValueError(f"{name} must contain at least {min_len} value(s)")
    if not all(math.isfinite(v) for v in out):
        raise ValueError(f"{name} must contain only finite numbers")
    return out


def _omega(value: float) -> float:
    w = float(value)
    if not math.isfinite(w) or w < 0.0:
        raise ValueError("omega must be finite and >= 0")
    return w


def softmax(logits: Sequence[float]) -> list[float]:
    z = _vector("logits", logits)
    peak = max(z)
    exps = [math.exp(v - peak) for v in z]
    total = math.fsum(exps)
    return [v / total for v in exps]


def contrast_hidden(h_final: Sequence[float], h_ref: Sequence[float], omega: float) -> list[float]:
    final = _vector("h_final", h_final)
    ref = _vector("h_ref", h_ref)
    if len(final) != len(ref):
        raise ValueError("h_final and h_ref must have equal length")
    w = _omega(omega)
    return [f + w * (f - r) for f, r in zip(final, ref)]


def contrast_logits(z_final: Sequence[float], z_ref: Sequence[float], omega: float) -> list[float]:
    final = _vector("z_final", z_final)
    ref = _vector("z_ref", z_ref)
    if len(final) != len(ref):
        raise ValueError("z_final and z_ref must have equal length")
    w = _omega(omega)
    return [f + w * (f - r) for f, r in zip(final, ref)]


def adaptive_omega(p_final: Sequence[float], omega_max: float) -> float:
    p = _vector("p_final", p_final)
    if any(v < 0.0 for v in p):
        raise ValueError("p_final must be non-negative")
    total = math.fsum(p)
    if total <= 0.0:
        raise ValueError("p_final must have a positive sum")
    top = sorted((v / total for v in p), reverse=True)[:2]
    margin = top[0] - (top[1] if len(top) == 2 else 0.0)
    if margin < 0.0 or margin > 1.0:
        raise ValueError("probability margin out of range")
    return _omega(omega_max) * (1.0 - margin)


def plausibility_mask(p_final: Sequence[float], epsilon: float = 0.0, top_k: int | None = None) -> list[bool]:
    p = _vector("p_final", p_final)
    if any(v < 0.0 for v in p):
        raise ValueError("p_final must be non-negative")
    eps = float(epsilon)
    if not math.isfinite(eps) or eps < 0.0 or eps > 1.0:
        raise ValueError("epsilon must be in [0, 1]")
    keep: list[bool]
    if top_k is None:
        peak = max(p)
        keep = [v >= eps * peak for v in p]
    else:
        k = int(top_k)
        if k < 1 or k > len(p):
            raise ValueError("top_k must be in [1, len(p_final)]")
        cutoff = sorted(p, reverse=True)[k - 1]
        keep = [v >= cutoff and v > 0.0 for v in p]
    if not any(keep):
        keep[p.index(max(p))] = True
    return keep


def guided_logits(
    z_final: Sequence[float],
    z_ref: Sequence[float],
    omega: float,
    epsilon: float = 0.0,
    top_k: int | None = None,
    adaptive: bool = False,
    omega_max: float = 0.5,
) -> dict[str, Any]:
    final = _vector("z_final", z_final)
    ref = _vector("z_ref", z_ref)
    if len(final) != len(ref):
        raise ValueError("z_final and z_ref must have equal length")
    p_final = softmax(final)
    w = adaptive_omega(p_final, omega_max) if adaptive else _omega(omega)
    guided = contrast_logits(final, ref, w)
    mask = plausibility_mask(p_final, epsilon=epsilon, top_k=top_k)
    masked = [v if keep else NEG_INF for v, keep in zip(guided, mask)]
    kept_probs = iter(softmax([v for v, keep in zip(guided, mask) if keep]))
    probs = [next(kept_probs) if keep else 0.0 for keep in mask]
    return {
        "mode": "logits",
        "omega": round(w, 8),
        "adaptive": bool(adaptive),
        "guided_logits": [round(v, 8) for v in masked],
        "probs": [round(v, 8) for v in probs],
        "token_id": probs.index(max(probs)),
        "kept": mask,
        "top2_margin": round(max(p_final) - sorted(p_final, reverse=True)[1] if len(p_final) > 1 else 1.0, 8),
    }


def guided_hidden(
    h_final: Sequence[float],
    h_ref: Sequence[float],
    omega: float,
    coda: Callable[[list[float]], list[float]] | None = None,
    lm_head: Callable[[list[float]], list[float]] | None = None,
) -> dict[str, Any]:
    hidden = contrast_hidden(h_final, h_ref, omega)
    out: dict[str, Any] = {
        "mode": "hidden",
        "omega": round(_omega(omega), 8),
        "hidden": [round(v, 8) for v in hidden],
    }
    if coda is not None or lm_head is not None:
        if coda is None or lm_head is None:
            raise ValueError("coda and lm_head must be supplied together")
        z = lm_head(coda(hidden))
        p = softmax(z)
        out["logits"] = [round(v, 8) for v in z]
        out["probs"] = [round(v, 8) for v in p]
        out["token_id"] = p.index(max(p))
    return out


def capability_probe(reported: dict[str, Any]) -> dict[str, Any]:
    if not isinstance(reported, dict):
        raise ValueError("reported capabilities must be an object")
    required = ("loop_states", "hidden_access", "logits_access")
    missing = [k for k in required if k not in reported]
    if missing:
        raise ValueError(f"missing capability fields: {', '.join(missing)}")
    for k in required:
        if not isinstance(reported[k], bool):
            raise ValueError(f"{k} must be boolean")
    unsupported: list[str] = []
    if not reported["loop_states"]:
        unsupported.append("model has no exposed recurrent loop states")
    modes: list[str] = []
    if reported["logits_access"]:
        modes.append("logits")
    if reported["hidden_access"]:
        modes.append("hidden")
    if not modes:
        unsupported.append("backend exposes neither logits nor hidden states")
    for key in ("loop_ref", "loop_final"):
        if key in reported and (not isinstance(reported[key], int) or isinstance(reported[key], bool) or reported[key] < 1):
            raise ValueError(f"{key} must be a positive integer")
    if "loop_ref" in reported and "loop_final" in reported and reported["loop_ref"] >= reported["loop_final"]:
        raise ValueError("loop_ref must be smaller than loop_final")
    if modes and not unsupported:
        unsupported.append("none")
    return {
        "supported": bool(modes) and not any(u != "none" for u in unsupported),
        "modes": modes,
        "unsupported": unsupported,
        "loop_ref": reported.get("loop_ref"),
        "loop_final": reported.get("loop_final"),
    }


def self_test() -> dict[str, Any]:
    z_final = [0.1, 2.0, 0.4, 1.0]
    z_ref = [0.2, 0.5, 0.3, 0.9]
    probe = capability_probe(
        {"loop_states": True, "hidden_access": True, "logits_access": True, "loop_ref": 1, "loop_final": 8}
    )
    return {
        "ok": True,
        "identity": contrast_logits(z_final, z_ref, 0.0) == z_final,
        "extrapolates": contrast_logits(z_final, z_ref, 0.5)[1] > z_final[1],
        "adaptive": guided_logits(z_final, z_ref, 0.0, adaptive=True, omega_max=0.5),
        "hidden": guided_hidden([1.0, 2.0], [0.5, 1.0], 0.4),
        "probe": probe,
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="LoopCD reference math for HCSUDA V11")
    ap.add_argument("--self-test", action="store_true", help="run deterministic checks and print evidence JSON")
    args = ap.parse_args()
    if not args.self_test:
        ap.error("pass --self-test (this module has no side effects by design)")
    report = self_test()
    print(json.dumps(report, sort_keys=True))
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
