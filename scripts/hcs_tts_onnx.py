"""HCSUDA ONNX Runtime TTS helper (Piper + Kokoro-82M with IPA phonemization)."""
import argparse
import json
import os
import re
import sys
import wave

import numpy as np
import onnxruntime as ort

KOKORO_MAX_TOKENS = 480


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
    ids = [0]
    for ch in text.lower():
        if ch in vocab:
            ids.append(int(vocab[ch]))
        elif ch == " " and " " in vocab:
            ids.append(int(vocab[" "]))
    ids.append(0)
    return ids


def kokoro_lang_for_voice(voice_name: str, explicit_lang: str) -> str:
    if explicit_lang:
        return explicit_lang
    prefix = (voice_name[:1] or "a").lower()
    return {
        "a": "en-us",
        "b": "en-gb",
        "e": "es",
        "f": "fr-fr",
        "i": "it",
        "p": "pt-br",
    }.get(prefix, "en-us")


def phonemize_kokoro(text: str, lang: str) -> str:
    import espeakng_loader
    from phonemizer.backend import EspeakBackend
    from phonemizer.backend.espeak.wrapper import EspeakWrapper

    EspeakWrapper.set_library(espeakng_loader.get_library_path())
    EspeakWrapper.set_data_path(espeakng_loader.get_data_path())
    backend = EspeakBackend(lang, preserve_punctuation=True, with_stress=True)
    return backend.phonemize([text])[0].strip()


def encode_kokoro_chunks(text: str, vocab: dict, lang: str) -> tuple[list[list[int]], str]:
    sentences = [s.strip() for s in re.split(r"(?<=[.!?])\s+", text.strip()) if s.strip()]
    if not sentences:
        sentences = [text.strip() or "Hello."]

    mode = "ipa_espeak"
    chunks: list[list[int]] = []
    for sent in sentences:
        try:
            phonemes = phonemize_kokoro(sent, lang)
            ids = [int(vocab[ch]) for ch in phonemes if ch in vocab]
        except Exception as exc:
            mode = f"ascii_fallback ({exc})"
            ids = simple_ascii_phoneme_ids(sent, vocab)[1:-1]

        if not ids:
            continue
        for start in range(0, len(ids), KOKORO_MAX_TOKENS):
            piece = ids[start : start + KOKORO_MAX_TOKENS]
            chunks.append([0, *piece, 0])

    if not chunks:
        chunks.append([0, 0])
    return chunks, mode


def run_kokoro(model_path: str, extra_dir: str, text: str, voice_name: str,
               output_wav: str, speed: float = 1.0, lang: str = "") -> int:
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

    eff_lang = kokoro_lang_for_voice(voice_name, lang)
    chunks, phonemizer_mode = encode_kokoro_chunks(text, vocab, eff_lang)
    voices = np.fromfile(voice_path, dtype=np.float32).reshape(-1, 1, 256)

    sess = ort.InferenceSession(model_path, providers=["CPUExecutionProvider"])
    pause = np.zeros(int(24000 * 0.08), dtype=np.float32)
    segments = []
    for idx, tokens in enumerate(chunks):
        style_idx = min(max(len(tokens) - 2, 0), voices.shape[0] - 1)
        style = voices[style_idx]
        inputs = {
            "input_ids": np.array([tokens], dtype=np.int64),
            "style": style.astype(np.float32),
            "speed": np.array([speed], dtype=np.float32),
        }
        audio = np.squeeze(sess.run(None, inputs)[0]).astype(np.float32)
        segments.append(audio)
        if idx + 1 < len(chunks):
            segments.append(pause)

    combined = np.concatenate(segments) if len(segments) > 1 else segments[0]
    peak = float(np.max(np.abs(combined))) if len(combined) else 0.0
    if peak > 0.95:
        combined = combined * (0.95 / peak)

    sf.write(output_wav, combined, 24000)
    print(
        f"KOKORO_OK: {output_wav} ({os.path.getsize(output_wav)} bytes, "
        f"samples={len(combined)}, voice={voice_name}, lang={eff_lang}, phonemizer={phonemizer_mode})"
    )
    return 0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--engine", default="auto", choices=["auto", "piper", "kokoro"])
    ap.add_argument("--model", required=True)
    ap.add_argument("--extra", default="")
    ap.add_argument("--text", required=True)
    ap.add_argument("--voice", default="af_heart")
    ap.add_argument("--speed", type=float, default=1.0)
    ap.add_argument("--lang", default="")
    ap.add_argument("--output", required=True)
    args = ap.parse_args()

    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    engine = args.engine
    if engine == "auto":
        engine = "kokoro" if "kokoro" in args.model.lower() or "model_" in os.path.basename(args.model).lower() else "piper"

    if engine == "piper":
        return run_piper(args.model, args.extra, args.text, args.output)
    return run_kokoro(args.model, args.extra, args.text, args.voice, args.output, args.speed, args.lang)


if __name__ == "__main__":
    sys.exit(main())
