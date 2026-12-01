"""Use a small local fixture to check the POSIX adapter's real argv and output."""

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


if os.name != "posix":
    print("SKIP inference argv fixture requires POSIX executable scripts")
    sys.exit(0)

with tempfile.TemporaryDirectory(prefix="hcsuda-inference-") as directory:
    root = Path(directory)
    backend = root / "adapter fixture"
    model = root / "model fixture.gguf"
    backend.write_text(
        "#!/usr/bin/env python3\n"
        "import json, os, sys, time\n"
        "if os.environ.get('HCSUDA_TEST_SLEEP'):\n"
        "    time.sleep(5)\n"
        "elif os.environ.get('HCSUDA_TEST_OUTPUT'):\n"
        "    sys.stdout.write('x' * ((2 << 20) + 1))\n"
        "else:\n"
        "    print(json.dumps(sys.argv[1:]))\n",
        encoding="utf-8",
    )
    backend.chmod(0o700)
    contents = b"small local process test fixture"
    model.write_bytes(contents)
    prompt = 'Literal $HCSUDA_TEST_LABEL with "quotes" and trailing backslash \\'
    command = [sys.argv[1], "llm", "--model", str(model), "--prompt", prompt, "--cpu"]
    environment = dict(os.environ, HCS_LLAMA_CLI=str(backend), HCSUDA_TEST_LABEL="local")

    def run(*options, env=environment):
        return subprocess.run(
            command + list(options), env=env, capture_output=True, timeout=15, text=True
        )

    result = run("--expect-sha256", hashlib.sha256(contents).hexdigest())
    assert result.returncode == 0, result.stderr
    arguments = json.loads(result.stdout)
    assert arguments[arguments.index("-p") + 1] == prompt, arguments
    assert arguments[arguments.index("-m") + 1] == str(model)
    assert arguments[arguments.index("-ngl") + 1] == "0"

    mismatch = run("--expect-sha256", "0" * 64)
    assert mismatch.returncode == 1 and "SHA-256 does not match" in mismatch.stderr
    assert not mismatch.stdout.strip()

    oversized = run(env=dict(environment, HCSUDA_TEST_OUTPUT="1"))
    assert oversized.returncode == 1 and "output exceeded 2 MiB" in oversized.stderr
    assert len(oversized.stdout.encode("utf-8")) <= (2 << 20) + 1

    timeout = run("--timeout-seconds", "1", env=dict(environment, HCSUDA_TEST_SLEEP="1"))
    assert timeout.returncode == 1 and "backend process timed out" in timeout.stderr, timeout
    invalid_timeout = run("--timeout-seconds", "0")
    assert invalid_timeout.returncode == 2 and "--timeout-seconds" in invalid_timeout.stderr

print("INFERENCE_PROCESS_ADAPTER_PASS")
