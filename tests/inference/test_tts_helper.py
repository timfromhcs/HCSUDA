"""Deterministic unit checks for the HCSUDA neural TTS helper (IPA phonemization & chunking)."""

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))

import hcs_tts_onnx as tts  # noqa: E402


def main():
    assert tts.kokoro_lang_for_voice("af_bella", "") == "en-us"
    assert tts.kokoro_lang_for_voice("bf_isabella", "") == "en-gb"
    assert tts.kokoro_lang_for_voice("bm_george", "") == "en-gb"
    assert tts.kokoro_lang_for_voice("af_heart", "fr-fr") == "fr-fr"

    vocab = {ch: idx + 1 for idx, ch in enumerate("abcdefghijklmnopqrstuvwxyz ˈˌ.!?")}
    tok_path = Path(r"D:\HCSModels\tts\kokoro\tokenizer.json")
    if tok_path.exists():
        vocab = json.loads(tok_path.read_text(encoding="utf-8"))["model"]["vocab"]

    long_text = " ".join(
        ["Realistic neural speech synthesis runs locally in HCSUDA Studio."] * 12
    )
    chunks, mode = tts.encode_kokoro_chunks(long_text, vocab, "en-us")
    assert len(chunks) >= 2, f"expected multi-chunk split, got {len(chunks)}"
    for chunk in chunks:
        assert chunk[0] == 0 and chunk[-1] == 0
        assert len(chunk) <= tts.KOKORO_MAX_TOKENS + 2

    print(f"TTS_HELPER_PASS chunks={len(chunks)} mode={mode}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
