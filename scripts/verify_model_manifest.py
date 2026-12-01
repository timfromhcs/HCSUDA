"""Verify the local files declared in a v1 model manifest."""

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import sys


MAX_MANIFEST_BYTES = 64 << 10
MAX_MODEL_BYTES = 64 << 30


def object_without_duplicates(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate manifest key: {key}")
        result[key] = value
    return result


def verify(manifest_path, model_root):
    root = model_root.resolve(strict=True)
    if not root.is_dir():
        raise ValueError("model root must be a directory")
    with manifest_path.open("rb") as stream:
        raw = stream.read(MAX_MANIFEST_BYTES + 1)
    if len(raw) > MAX_MANIFEST_BYTES:
        raise ValueError("manifest exceeds 64 KiB")
    manifest = json.loads(raw, object_pairs_hook=object_without_duplicates)
    if not isinstance(manifest, dict) or type(manifest.get("schema_version")) is not int:
        raise ValueError("manifest requires an integer schema_version")
    if manifest["schema_version"] != 1:
        raise ValueError("unsupported schema_version")
    model_id = manifest.get("id")
    entries = manifest.get("files")
    if not isinstance(model_id, str) or not 1 <= len(model_id) <= 128:
        raise ValueError("manifest requires a bounded model ID")
    if not isinstance(entries, list) or not 1 <= len(entries) <= 32:
        raise ValueError("manifest must declare between 1 and 32 files")

    seen = set()
    for entry in entries:
        if not isinstance(entry, dict):
            raise ValueError("manifest file record must be an object")
        name, size, digest = (entry.get(field) for field in ("path", "bytes", "sha256"))
        if (
            not isinstance(name, str)
            or not 1 <= len(name) <= 4096
            or any(character in name for character in "\\:\x00")
            or any(part in ("", ".", "..") for part in name.split("/"))
        ):
            raise ValueError("manifest file path must stay relative to the model root")
        if type(size) is not int or not 1 <= size <= MAX_MODEL_BYTES:
            raise ValueError("manifest file size is outside the supported bounds")
        if not isinstance(digest, str) or not re.fullmatch(r"[a-f0-9]{64}", digest):
            raise ValueError("manifest SHA-256 must contain 64 lowercase hex characters")

        model = root.joinpath(*PurePosixPath(name).parts).resolve(strict=True)
        if not model.is_relative_to(root) or not model.is_file() or model in seen:
            raise ValueError("manifest files must be unique regular files inside the model root")
        seen.add(model)
        if model.stat().st_size != size:
            raise ValueError(f"file size mismatch: {name}")
        checksum = hashlib.sha256()
        remaining = size
        with model.open("rb") as stream:
            while remaining:
                data = stream.read(min(remaining, 1 << 20))
                if not data:
                    raise ValueError(f"file became shorter while verifying: {name}")
                checksum.update(data)
                remaining -= len(data)
            if stream.read(1):
                raise ValueError(f"file became longer while verifying: {name}")
        if checksum.hexdigest() != digest:
            raise ValueError(f"SHA-256 mismatch: {name}")
    return {"model_id": model_id, "verified_files": len(seen)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--model-root", type=Path, required=True)
    args = parser.parse_args()
    try:
        print(json.dumps(verify(args.manifest, args.model_root)))
    except (OSError, ValueError, RecursionError) as error:
        print(f"model manifest verification failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
