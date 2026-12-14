#!/usr/bin/env python3
"""V32-003: dependency-free Safetensors header inventory.

The safetensors format is an 8-byte little-endian header length followed by a
JSON header. This reads only the header; it never expands weights to F32 and
never loads tensors into memory.
"""

from __future__ import annotations

import hashlib
import json
import pathlib
import struct
import sys

MAX_HEADER = 64 * 1024 * 1024


def main() -> int:
    if len(sys.argv) != 2:
        print(json.dumps({"ok": False, "error": "usage: hcs_v32_safetensors_header.py <file>"}))
        return 2
    path = pathlib.Path(sys.argv[1])
    if not path.is_file():
        print(json.dumps({"ok": False, "error": "FILE_NOT_FOUND"}))
        return 2
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        raw_len = handle.read(8)
        if len(raw_len) != 8:
            print(json.dumps({"ok": False, "error": "TRUNCATED_LENGTH"}))
            return 2
        length = struct.unpack("<Q", raw_len)[0]
        if length == 0 or length > MAX_HEADER:
            print(json.dumps({"ok": False, "error": "HEADER_SIZE_INVALID", "length": length}))
            return 2
        header_bytes = handle.read(length)
        digest.update(raw_len)
        digest.update(header_bytes)
        if len(header_bytes) != length:
            print(json.dumps({"ok": False, "error": "TRUNCATED_HEADER"}))
            return 2
        try:
            header = json.loads(header_bytes.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            print(json.dumps({"ok": False, "error": "HEADER_JSON_INVALID", "detail": str(exc)}))
            return 2
    tensors = {key: value for key, value in header.items() if key != "__metadata__"}
    dtypes: dict[str, int] = {}
    total_bytes = 0
    for value in tensors.values():
        dtype = str(value.get("dtype", "unknown"))
        dtypes[dtype] = dtypes.get(dtype, 0) + 1
        bounds = value.get("data_offsets")
        if isinstance(bounds, list) and len(bounds) == 2:
            total_bytes += int(bounds[1]) - int(bounds[0])
    result = {
        "ok": True,
        "result": "SAFETENSORS_HEADER_PASS",
        "file": str(path),
        "file_bytes": path.stat().st_size,
        "header_prefix_sha256": digest.hexdigest(),
        "header_bytes": length,
        "tensor_count": len(tensors),
        "dtype_counts": dtypes,
        "tensor_data_bytes": total_bytes,
        "metadata": header.get("__metadata__", {}),
        "sample_tensors": sorted(tensors)[:8],
    }
    print(json.dumps(result))
    return 0


if __name__ == "__main__":
    sys.exit(main())
