from pathlib import Path

import urllib.request

from huggingface_hub import hf_hub_download

repo = Path(__file__).resolve().parents[1]
model_dir = repo / "artifacts" / "android-models"
dep_dir = repo / "artifacts" / "android-deps"
model_dir.mkdir(parents=True, exist_ok=True)
dep_dir.mkdir(parents=True, exist_ok=True)

revision = "b8a5c0f183b78c55955a5364f610c36668b5e681"
for name in [
    "onnx/model_int8.onnx",
    "vocab.json",
    "merges.txt",
    "config.json",
    "generation_config.json",
    "special_tokens_map.json",
]:
    path = hf_hub_download(
        repo_id="onnx-community/SmolLM2-135M-Instruct-ONNX",
        revision=revision,
        filename=name,
        local_dir=str(model_dir),
    )
    print("MODEL_FILE", name, path)

aar = dep_dir / "onnxruntime-android-1.18.0.aar"
if not aar.exists():
    url = "https://repo1.maven.org/maven2/com/microsoft/onnxruntime/onnxruntime-android/1.18.0/onnxruntime-android-1.18.0.aar"
    urllib.request.urlretrieve(url, str(aar))
print("RUNTIME_FILE", aar)
