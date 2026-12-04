# SHWTY Mobile — lokale Modell- und Runtime-Provenance

> Stand 2026-12-04. Alle hier gelisteten Binärdateien liegen unter `artifacts/` (nicht in Git)
> und werden vom Build-Skript in die APK kopiert. Keine Modellgewichte oder Laufzeit-Binaries
> werden eingecheckt.

## Sprachmodell

| Feld | Wert |
|---|---|
| Repo | `onnx-community/SmolLM2-135M-Instruct-ONNX` |
| Revision (gepinnt) | `b8a5c0f183b78c55955a5364f610c36668b5e681` |
| Basismodell | `HuggingFaceTB/SmolLM2-135M-Instruct` |
| Lizenz | `apache-2.0` (HuggingFace-API-Metadaten, 2026-12-04; Lizenzdatei des Basis-Repos) |
| Zweck | lokal im APK gebündelter Chat/RSI-Inferenzpfad, CPU Execution Provider |
| Datei | SHA-256 |
|---|---|
| `onnx/model_int8.onnx` | `0fab87142e3eb1fcacb881f8282e7473e62ad66920c347b81f088da6fda2da37` |
| `tokenizer.json` | `7d27c493c729a66ecefc837280b05d948b1ed50d130eebdbf911b1b36cf38ed7` |
| `vocab.json` | `82b84012e3add4d01d12ba14442026e49b8cbbaead1f79ecf3d919784f82dc79` |
| `merges.txt` | `0b54e8aa4e53d5383e2e4bc635a56b43f9647f7b13832d5d9ecd8f82dac4f510` |
| `config.json` | `88f5d2bbac13e61d28787184fa1aa13b7f81f7bda7c3869ece8a8930c27cc5ed` |
| `generation_config.json` | `3a6555a034b32bf2fc6d35cc16207dc95c8af520b2d45febe48a1ad6cb46ff63` |
| `special_tokens_map.json` | `2b7379f3ae813529281a5c602bc5a11c1d4e0a99107aaa597fe936c1e813ca52` |

**Warum int8 und nicht q4/fp16:** int8 ist der einzige hier geprüfte Export, der sowohl den
vollständigen Java-ORT-API-Pfad als auch den x86_64-Emulator stabil/inferenzfähig ausführt. Die
Modellqualität ist die eines 135M-Parameter-Demomodells — keine Gemini-/Großmodell-Qualität.

**Bildgenerierung:** Es wurde bewusst **kein** Stability-Turbo-Modell eingebunden, weil
`stabilityai/sd-turbo` unter der Stability AI Community License steht und nicht Apache/MIT ist.
Die App nutzt einen deterministischen prozeduralen Canvas-Generator, der als Demo gekennzeichnet
ist (`tool demo, not a diffusion model`). Kein verstecktes Remote-Bildmodell.

## Laufzeit

| Feld | Wert |
|---|---|
| Paket | `com.microsoft.onnxruntime:onnxruntime-android:1.18.0` (full AAR, kein reduced/mobile-build) |
| Quelle | Maven Central |
| Lizenz | MIT (POM: `<name>MIT License</name>`, 2026-12-04 geprüft) |
| Datei | `artifacts/android-deps/onnxruntime-android-1.18.0.aar` |
| SHA-256 | `c65855589c61b24d8a8cc821ac2f511f63ea2767150a56d94fb7ba2aad145458` |
| Grund für full statt mobile | `onnxruntime-mobile` unterstützt nur ORT-Format/reduzierte Opsets; das Modell wurde mit `ORT_INVALID_ARGUMENT - ONNX format model is not supported in this build` abgelehnt. Die gehostete Evidenz ist unter `docs/v12/ANDROID_EMULATOR_EVIDENCE.md`. |

## Download-Kommando (explizit, nicht automatisch beim App-Start)

```powershell
python scripts/download_android_assets.py
```

Der Nutzer bestätigt den einmaligen Download bewusst; danach läuft die App ohne Netz.
Es gibt keinen Model-Upload, keine Telemetrie und keinen Auto-Download beim Start.
