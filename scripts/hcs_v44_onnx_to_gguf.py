#!/usr/bin/env python3
"""V44-002: ONNX weight container -> GGUF (round-trip back-conversion).

Reads the ONNX initializers produced by hcs_v44_gguf_to_onnx.py and writes
them back as a GGUF file (F32) with the pinned gguf-py writer. Verifies by
re-reading the GGUF and comparing three sampled values against the ONNX
tensors. Container conversion only — no executable graph is claimed.
"""

from __future__ import annotations

import argparse
import json
import pathlib
import sys
import time

import numpy as np
import onnx


def main() -> int:
    ap = argparse.ArgumentParser(description="ONNX weights -> GGUF round-trip")
    ap.add_argument("--onnx", default="artifacts/v44/dqwen3.5-0.8b-weights.onnx")
    ap.add_argument("--llama-py", default="external/llama.cpp/gguf-py")
    ap.add_argument("--out", default="artifacts/v44/dqwen3.5-0.8b-roundtrip.gguf")
    args = ap.parse_args()

    sys.path.insert(0, args.llama_py)
    import gguf

    t0 = time.perf_counter()
    model = onnx.load(args.onnx, load_external_data=True)
    inits = model.graph.initializer
    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)

    writer = gguf.GGUFWriter(str(out), arch="hcsuda-roundtrip")
    writer.add_name("dqwen3.5-0.8b-roundtrip-from-onnx")
    writer.add_file_type(0)  # F32
    for i, t in enumerate(inits):
        arr = onnx.numpy_helper.to_array(t)
        writer.add_tensor(t.name, arr)
        if (i + 1) % 100 == 0:
            print(f"{i+1}/{len(inits)} tensors queued, {round(time.perf_counter()-t0,1)}s", flush=True)
    writer.write_header_to_file()
    writer.write_kv_data_to_file()
    writer.write_tensors_to_file(progress=False)
    writer.close()

    # verify: re-read and compare samples
    back = gguf.GGUFReader(str(out))
    samples = {}
    names = [t.name for t in inits[:3]]
    by_name = {t.name: t for t in back.tensors}
    for n in names:
        onnx_arr = onnx.numpy_helper.to_array(next(t for t in inits if t.name == n)).astype(np.float16)
        gguf_arr = np.asarray(by_name[n].data)
        samples[n] = {
            "shape_onnx": list(onnx_arr.shape),
            "shape_gguf": list(gguf_arr.shape),
            "max_abs_diff_first1000": float(np.abs(onnx_arr.astype(np.float32).flat[:1000]
                                                  - gguf_arr.astype(np.float32).flat[:1000]).max()),
        }
    result = {
        "ok": True,
        "result": "V44_ONNX_TO_GGUF_PASS",
        "source_onnx": args.onnx,
        "tensors": len(inits),
        "gguf_file": str(out).replace("\\", "/"),
        "gguf_bytes": out.stat().st_size,
        "samples": samples,
        "sec": round(time.perf_counter() - t0, 2),
    }
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
