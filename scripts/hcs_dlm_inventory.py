import argparse
import hashlib
import json
import os
import sys


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def gguf_inventory(path):
    from gguf import GGUFReader

    reader = GGUFReader(path)
    meta = {}
    for key, field in reader.fields.items():
        try:
            value = field.parts[field.data[0]]
            if isinstance(value, bytes):
                value = value.decode("utf-8", errors="replace")
            meta[key] = value if isinstance(value, (str, int, float, bool)) else str(value)
        except Exception:
            meta[key] = "<unreadable>"
    tensors = []
    vision = []
    mtp = []
    for t in reader.tensors:
        name = str(t.name)
        item = {"name": name, "shape": [int(x) for x in t.shape], "type": int(t.tensor_type)}
        tensors.append(item)
        low = name.lower()
        if any(tag in low for tag in ("vision", "mmproj", "image", "vlm")):
            vision.append(item)
        if "mtp" in low:
            mtp.append(item)
    return {
        "ok": True,
        "format": "gguf",
        "path": path,
        "bytes": os.path.getsize(path),
        "sha256": sha256_file(path),
        "version": meta.get("GGUF.version"),
        "tensor_count": len(tensors),
        "metadata": meta,
        "vision_tensor_count": len(vision),
        "mtp_tensor_count": len(mtp),
        "tensors": tensors,
    }


def safetensors_inventory(path):
    from safetensors import safe_open

    with safe_open(path, framework="pt", device="cpu") as f:
        tensors = []
        linear = 0
        full = 0
        for key in f.keys():
            tensor = f.get_tensor(key)
            low = key.lower()
            if "linear_attn" in low:
                linear += 1
            if ".self_attn." in low or "full_attn" in low:
                full += 1
            tensors.append({
                "name": key,
                "shape": list(tensor.shape),
                "dtype": str(tensor.dtype).replace("torch.", ""),
                "elements": tensor.numel(),
            })
    config_path = os.path.join(os.path.dirname(path), "config.json")
    config = None
    if os.path.isfile(config_path):
        with open(config_path, "r", encoding="utf-8") as handle:
            config = json.load(handle)
    return {
        "ok": True,
        "format": "safetensors",
        "path": path,
        "bytes": os.path.getsize(path),
        "sha256": sha256_file(path),
        "tensor_count": len(tensors),
        "linear_attention_tensor_count": linear,
        "full_attention_tensor_count": full,
        "config": config,
        "tensors": tensors,
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("kind", choices=["gguf", "safetensors"])
    parser.add_argument("path")
    parser.add_argument("--out")
    parser.add_argument("--summary", action="store_true")
    args = parser.parse_args()
    if not os.path.isfile(args.path):
        print(json.dumps({"ok": False, "error": "FILE_NOT_FOUND", "path": args.path}))
        return 2
    try:
        result = gguf_inventory(args.path) if args.kind == "gguf" else safetensors_inventory(args.path)
    except Exception as exc:
        print(json.dumps({"ok": False, "error": "INVENTORY_FAILED", "detail": str(exc)}))
        return 1
    if args.summary:
        result.pop("tensors", None)
        result.pop("metadata", None)
        result.pop("config", None)
    text = json.dumps(result, indent=2)
    if args.out:
        with open(args.out, "w", encoding="utf-8") as handle:
            handle.write(text + "\n")
        print(json.dumps({"ok": True, "out": args.out, "tensor_count": result["tensor_count"]}))
    else:
        print(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
