"""HCSUDA ONNX Runtime TTS helper (Piper + Kokoro-82M)."""
import argparse
import json
import os
import sys
import wave

import numpy as np
import onnxruntime as ort


def run_piper(model_path: str, config_path: str, text: str, output_wav: str) -> int:
    from piper import PiperVoice

    if not config_path:
        candidate = model_path + ".json"
        if os.path.exists(candidate):
            config_path = candidate
    voice = PiperVoice.load(model_path, config_path=config_path or None)
    with wave.open(output_wav, "wb") as wf:
        voice.synthesize_wav(text, wf)
    print(f"PIPER_OK: {output_wav} ({os.path.getsize(output_wav)} bytes)")
    return 0


def simple_ascii_phoneme_ids(text: str, vocab: dict) -> list[int]:
    # Lightweight deterministic fallback mapper when full espeak phonemizer is absent;
    # maps punctuation, spaces, and lowercase characters into Kokoro's vocab table.
    ids = [0]
    for ch in text.lower():
        if ch in vocab:
            ids.append(int(vocab[ch]))
        elif ch == " " and " " in vocab:
            ids.append(int(vocab[" "]))
    ids.append(0)
    return ids


def run_kokoro(model_path: str, extra_dir: str, text: str, voice_name: str, output_wav: str) -> int:
    import soundfile as sf

    base_dir = extra_dir if extra_dir else os.path.dirname(os.path.dirname(model_path))
    tok_path = os.path.join(base_dir, "tokenizer.json")
    voice_path = os.path.join(base_dir, "voices", f"{voice_name}.bin")
    if not os.path.exists(tok_path):
        raise FileNotFoundError(f"Kokoro tokenizer.json not found at {tok_path}")
    if not os.path.exists(voice_path):
        raise FileNotFoundError(f"Kokoro voice file not found at {voice_path}")

    with open(tok_path, "r", encoding="utf-8") as f:
        tok_data = json.load(f)
    vocab = tok_data.get("model", {}).get("vocab", {})

    tokens = simple_ascii_phoneme_ids(text, vocab)
    voices = np.fromfile(voice_path, dtype=np.float32).reshape(-1, 1, 256)
    style_idx = min(len(tokens), voices.shape[0] - 1)
    style = voices[style_idx]

    sess = ort.InferenceSession(model_path, providers=["CPUExecutionProvider"])
    inputs = {
        "input_ids": np.array([tokens], dtype=np.int64),
        "style": style.astype(np.float32),
        "speed": np.array([1.0], dtype=np.float32),
    }
    audio = sess.run(None, inputs)[0]
    audio = np.squeeze(audio).astype(np.float32)
    sf.write(output_wav, audio, 24000)
    print(f"KOKORO_OK: {output_wav} ({os.path.getsize(output_wav)} bytes, samples={len(audio)})")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--engine", default="auto", choices=["auto", "piper", "kokoro"])
    ap.add_argument("--model", required=True)
    ap.add_argument("--extra", default="")
    ap.add_argument("--text", required=True)
    ap.add_argument("--voice", default="af_heart")
    ap.add_argument("--output", required=True)
    args = ap.parse_args()

    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    engine = args.engine
    if engine == "auto":
        engine = "kokoro" if "kokoro" in args.model.lower() or "model_" in os.path.basename(args.model).lower() else "piper"

    if engine == "piper":
        return run_piper(args.model, args.extra, args.text, args.output)
    return run_kokoro(args.model, args.extra, args.text, args.voice, args.output)


if __name__ == "__main__":
    sys.exit(main())
