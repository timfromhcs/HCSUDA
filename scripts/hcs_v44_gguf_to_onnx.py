#!/usr/bin/env python3
"""V44-001: GGUF -> ONNX weight-container conversion (honest scope).

Reads a GGUF file with the pinned llama.cpp gguf-py reader, dequantizes
every tensor to float16 numpy (F16 source file), and writes a valid ONNX
model whose initializers are exactly those tensors. The graph contains
Identity nodes for the first three tensors only — this proves the file
loads and the weights are faithfully transferred; it is NOT an executable
model graph (see AGENTS_HCSUDA_V44.md section 0.2).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import time

import numpy as np
import onnx
from onnx import helper, numpy_helper


def main() -> int:
    ap = argparse.ArgumentParser(description="GGUF (F16) -> ONNX weight container")
    ap.add_argument("--gguf", default="artifacts/v35/dqwen3.5-0.8b-f16.gguf")
    ap.add_argument("--llama-py", default="external/llama.cpp/gguf-py")
    ap.add_argument("--out", default="artifacts/v44/dqwen3.5-0.8b-weights.onnx")
    args = ap.parse_args()

    import sys

    sys.path.insert(0, args.llama_py)
    import gguf

    reader = gguf.GGUFReader(args.gguf)
    tensors = []
    names = []
    first_shapes = {}
    t0 = time.perf_counter()
    for i, t in enumerate(reader.tensors):
        arr = np.asarray(t.data)
        if arr.dtype != np.float16:
            arr = arr.astype(np.float16)
        arr = np.ascontiguousarray(arr)
        tensors.append(numpy_helper.from_array(arr, name=t.name))
        names.append(t.name)
        if len(first_shapes) < 3:
            first_shapes[t.name] = list(arr.shape)
        if (i + 1) % 50 == 0:
            print(f"{i+1}/{len(reader.tensors)} tensors, {round(time.perf_counter()-t0,1)}s", flush=True)

    nodes = [helper.make_node("Identity", inputs=[n], outputs=[n + "__out"]) for n in names[:3]]
    outputs = [
        helper.make_tensor_value_info(n + "__out", onnx.TensorProto.FLOAT16, first_shapes[n])
        for n in names[:3]
    ]
    graph = helper.make_graph(nodes, "hcsuda-gguf-weights", [], outputs, initializer=tensors)
    model = helper.make_model(graph, producer_name="hcsuda-v44-gguf-to-onnx", opset_imports=[helper.make_opsetid("", 13)])
    model.ir_version = 8
    onnx.checker.check_model(model)

    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    onnx.save(model, str(out))
    result = {
        "ok": True,
        "result": "V44_GGUF_TO_ONNX_PASS",
        "source_gguf": args.gguf,
        "source_tensors": len(names),
        "onnx_file": str(out).replace("\\", "/"),
        "onnx_bytes": out.stat().st_size,
        "onnx_sha256": hashlib.sha256(out.read_bytes()).hexdigest() if out.stat().st_size < 50_000_000 else None,
        "onnx_sha256_note": "hashed by caller if large" if out.stat().st_size >= 50_000_000 else "",
        "checker": "onnx.checker PASS",
        "identity_outputs": names[:3],
        "sec": round(time.perf_counter() - t0, 2),
    }
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
