"""Verify the documented image-studio CLI and its actual BMP outputs."""

import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def studio(*options):
    return subprocess.run(
        [sys.argv[1], "image-studio", *options],
        capture_output=True,
        check=False,
        text=True,
        timeout=30,
    )


with tempfile.TemporaryDirectory(prefix="hcsuda-image-studio-") as directory:
    before = Path(directory) / "studio-before.bmp"
    upscaled = Path(directory) / "studio-upscale-2x.bmp"
    run = studio("--fit", "333x211", "--proof-dir", directory)
    assert run.returncode == 0, run.stderr
    result = json.loads(run.stdout)
    assert result["src"] == [333, 211] and result["fit"] == [336, 208]
    for path, size in ((before, (256, 160)), (upscaled, (512, 320))):
        contents = path.read_bytes()
        assert contents[:2] == b"BM"
        assert struct.unpack_from("<ii", contents, 18) == size
        assert struct.unpack_from("<I", contents, 2)[0] == len(contents)

for invalid in ("0x211", "333x0", "333", "4294967296x1"):
    assert studio("--fit", invalid).returncode == 2, invalid

print("IMAGE_STUDIO_CLI_PASS")
