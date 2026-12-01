"""Verify manifest files and rejection cases through the CLI."""

import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


script = Path(__file__).resolve().parents[2] / "scripts" / "verify_model_manifest.py"
with tempfile.TemporaryDirectory(prefix="hcsuda-manifest-") as directory:
    sandbox = Path(directory)
    root = sandbox / "models"
    root.mkdir()
    model = root / "example.gguf"
    data = b"manifest integrity fixture"
    model.write_bytes(data)
    (sandbox / "outside.gguf").write_bytes(data)
    manifest_path = sandbox / "fixture.json"
    record = {
        "path": "example.gguf",
        "bytes": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
    }

    def run(files):
        manifest_path.write_text(
            json.dumps({"schema_version": 1, "id": "test/model", "files": files}),
            encoding="utf-8",
        )
        return subprocess.run(
            [sys.executable, str(script), str(manifest_path), "--model-root", str(root)],
            text=True,
            capture_output=True,
            timeout=10,
        )

    verified = run([record])
    assert verified.returncode == 0 and json.loads(verified.stdout)["verified_files"] == 1
    for entries, error in (
        ([dict(record, path="../outside.gguf")], "relative to the model root"),
        ([dict(record, bytes=len(data) + 1)], "file size mismatch"),
        ([dict(record, sha256="0" * 64)], "SHA-256 mismatch"),
        ([record, record], "unique regular files"),
    ):
        rejected = run(entries)
        assert rejected.returncode == 1 and error in rejected.stderr, rejected

print("MODEL_MANIFEST_FILE_GATE_PASS")
