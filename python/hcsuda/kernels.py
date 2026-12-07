"""HCSUDA V22-003: Pythonic surface for the built-in compute-kernel registry.

Two data paths, both read-only:
1. ``bridge`` -- fetch ``GET /api/v1/kernels`` from a running ``hcsbridge-rest``
   (loopback-authenticated; token required, exactly like Studio).
2. ``static`` -- a bundled snapshot of the registry (name, workgroup, semantics)
   that works with zero setup. The snapshot carries the source commit it was
   taken from so it can never be mistaken for a live probe.

Nothing here dispatches work on the GPU; it is introspection only.
"""

from __future__ import annotations

import json
import urllib.error
import urllib.request
from typing import Any, Dict, List, Optional

# Snapshot taken from the V21 wave (30 kernels). Regenerate with
# `scripts/hcs_hf_catalog.py`-style tooling or GET /api/v1/kernels.
STATIC_SNAPSHOT: Dict[str, Any] = {
    "source": "static snapshot (V21 wave, registry count 30)",
    "count": 30,
    "kernels": [
        {"name": "vecadd_f32", "local_size_x": 64,
         "semantics": "c[i] = a[i] + alpha * b[i]"},
        {"name": "vecsub_f32", "local_size_x": 64, "semantics": "c[i] = a[i] - b[i]"},
        {"name": "vecmul_f32", "local_size_x": 64, "semantics": "c[i] = a[i] * b[i]"},
        {"name": "vecdiv_f32", "local_size_x": 64,
         "semantics": "c[i] = a[i] / b[i] (caller keeps b non-zero)"},
        {"name": "fill_f32", "local_size_x": 64, "semantics": "out[i] = value; use value=0 for clear"},
        {"name": "copy_f32", "local_size_x": 64, "semantics": "out[i] = x[i]"},
        {"name": "scale_f32", "local_size_x": 64, "semantics": "y[i] = alpha * x[i]"},
        {"name": "dequant_q8_0_f32", "local_size_x": 64,
         "semantics": "y[i] = q8_0_scale(i/32) * int8_quant(i), ggml Q8_0 block layout (34 B / 32 elems)"},
        {"name": "dequant_f16_f32", "local_size_x": 64,
         "semantics": "y[i] = f16_to_f32(x_bits[i]), IEEE-754 binary16 elementwise"},
        {"name": "gemv_q8_0_f32", "local_size_x": 64,
         "semantics": "y[r] = sum_k q8_0(W[r,:])[k] * x[k], fused dequant GEMV, row-major Q8_0"},
        {"name": "gemv_f16_f32", "local_size_x": 64,
         "semantics": "y[r] = sum_k f16_to_f32(W[r,:][k]) * x[k], fused binary16 GEMV, row-major"},
        {"name": "reduce_sum_f32", "local_size_x": 256,
         "semantics": "out[group] = sum of a contiguous chunk of x"},
        {"name": "matmul_f32", "local_size_x": 16,
         "semantics": "c[m,n] = a[m,k] * b[k,n], row major, 16x16 tiles"},
        {"name": "scan_f32", "local_size_x": 256,
         "semantics": "exclusive prefix sum within contiguous chunks; caller adds chunk totals"},
        {"name": "transpose_f32", "local_size_x": 16,
         "semantics": "b[col,row] = a[row,col], row major, 16x16 tiles"},
        {"name": "reduce_final_f32", "local_size_x": 256,
         "semantics": "out[0] = sum of a per-group partial-sum buffer"},
        {"name": "scan_add_offsets_f32", "local_size_x": 256,
         "semantics": "result[i] = local_scan[i] + offsets[group], completing a global prefix sum"},
        {"name": "histogram_u32", "local_size_x": 256,
         "semantics": "out[value & 255]++ for each u32 input element"},
        {"name": "matadd_f32", "local_size_x": 16,
         "semantics": "c[row*n+col] = a[row*n+col] + b[row*n+col], row major"},
        {"name": "matsub_f32", "local_size_x": 16,
         "semantics": "c[row*n+col] = a[row*n+col] - b[row*n+col], row major"},
        {"name": "matscale_f32", "local_size_x": 16,
         "semantics": "c[row*n+col] = alpha * a[row*n+col], row major"},
        {"name": "matvec_f32", "local_size_x": 64,
         "semantics": "y[row] = sum_k a[row*cols+k] * x[k], row major"},
        {"name": "gemm_f32", "local_size_x": 16,
         "semantics": "c = alpha * a*b + beta * c, row major, m*n*k"},
        {"name": "dot_f32", "local_size_x": 256,
         "semantics": "out[g] = sum(a[i]*b[i]) over chunk g; final reduction uses reduce_final_f32"},
        {"name": "reduce_max_f32", "local_size_x": 256,
         "semantics": "out[g] = max(x[chunk g]); final reduction uses reduce_max_final_f32"},
        {"name": "reduce_max_final_f32", "local_size_x": 256,
         "semantics": "out[0] = max(partials[0..n-1])"},
        {"name": "reduce_min_f32", "local_size_x": 256,
         "semantics": "out[g] = min(x[chunk g]); final reduction uses reduce_min_final_f32"},
        {"name": "reduce_min_final_f32", "local_size_x": 256,
         "semantics": "out[0] = min(partials[0..n-1])"},
        {"name": "clamp_f32", "local_size_x": 64,
         "semantics": "out[i] = max(lo, min(hi, x[i])) with f32 bounds"},
        {"name": "plasma_rgba_u32", "local_size_x": 16,
         "semantics": "rgba[y*w+x] animated compute shader pixel output"},
    ],
}


def list_static() -> Dict[str, Any]:
    """Bundled registry snapshot (works offline, zero setup)."""
    return dict(STATIC_SNAPSHOT)


def list_bridge(port: int = 8710, token: str = "", timeout_s: float = 5.0) -> Dict[str, Any]:
    """Live registry from a running hcsbridge-rest (loopback, bearer token).

    Raises urllib.error.URLError on connection failure and urllib.error
    HTTPError (401/403) on auth problems -- fail closed, no retries."""
    url = f"http://127.0.0.1:{port}/api/v1/kernels"
    req = urllib.request.Request(url, headers={"Authorization": f"Bearer {token}"})
    with urllib.request.urlopen(req, timeout=timeout_s) as resp:
        if resp.status != 200:
            raise RuntimeError(f"bridge returned {resp.status}")
        return json.loads(resp.read().decode("utf-8"))


def find(name: str, registry: Optional[Dict[str, Any]] = None) -> Optional[Dict[str, Any]]:
    """Look one kernel up by exact name (in the live registry if given, else static)."""
    reg = registry or STATIC_SNAPSHOT
    for k in reg.get("kernels", []):
        if k.get("name") == name:
            return k
    return None