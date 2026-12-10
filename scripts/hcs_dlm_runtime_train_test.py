import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RESULT = ROOT / "artifacts" / "dlm_runtime_train" / "latest.json"
EXPECTED_VERSION = re.search(
    r'HCS_VERSION_STRING\s+"([^"]+)"',
    (ROOT / "include" / "hcsuda" / "hcsuda_version.h").read_text(encoding="utf-8"),
).group(1)

result = json.loads(RESULT.read_text(encoding="utf-8"))
required = {
    "backend": result.get("backend"),
    "version": EXPECTED_VERSION,
    "synthetic": True,
    "promoted": False,
    "seed": 9501,
    "vocab": 32,
    "seq": 32,
    "steps": 40,
    "mask_id": 32,
    "survival": "alpha_t = 1 - t",
}
for key, expected in required.items():
    if key == "backend":
        continue
    if result.get(key) != expected:
        raise SystemExit(f"wrong {key}: {result.get(key)!r} != {expected!r}")
if result.get("backend") not in ("torch-cpu", "python-stdlib"):
    raise SystemExit(f"unsupported backend: {result.get('backend')!r}")
if not (result["loss_last5"] < result["loss_first5"]):
    raise SystemExit("loss did not decrease")
if not (0 < result["loss_min"] <= result["loss_max"] < 100):
    raise SystemExit("loss values out of range")
if len(result["checkpoint_sha256"]) != 64 or len(result["state_sha256"]) != 64:
    raise SystemExit("checksum format invalid")
if result["reload_max_logits_delta"] != 0.0:
    raise SystemExit("reload identity failed")
if any("http" in key.lower() or "url" in key.lower() for key in result):
    raise SystemExit("remote field present in synthetic result")
print("DLM_RUNTIME_TRAIN_TEST_PASS")
