# V30 Mobile benchmarks — raw evidence (2026-12-11)

> Not comparable to hosted mobile benchmarks, physical phones or arm64 devices. The run below is an API-35 **x86_64 emulator** (`hcsuda_v26`, `emulator-5554`, SwiftShader, WHPX) with the bundled SmolLM2-135M-int8 ONNX model via ONNX Runtime 1.18.0. No 9B model, no Vulkan full-model run (B-007), no cloud inference.

```json
{
  "schema": "hcsuda.v30.mobile-benchmark.v1",
  "utc": "2026-12-11T13:40Z",
  "device": "emulator-5554",
  "avd": "hcsuda_v26",
  "abi": "x86_64",
  "host_accel": "WHPX 10.0.26200",
  "app": "com.hcsuda.shwty",
  "app_version": "17.0.0 (debug-signed, development artifact)",
  "apk_sha256": "fdee52a5fb40719194992ae6f6abab2519a318038f7973db29d5b58770197334",
  "model": "SmolLM2-135M-int8 / onnx/model_int8.onnx",
  "backend": "onnxruntime-android 1.18.0, CPU",
  "vocab_size": 49152,
  "thermal": {
    "battery_temperature_decicelsius": 250,
    "battery_level_percent": 100,
    "battery_status": 2,
    "throttling_observed": false
  },
  "method": "one generated answer per app process start; timing read from files/last_timing.txt written by LocalEngine.lastTiming()",
  "limitation": "both samples are process-restart (cold/warm page cache); true same-process hot path was not measured; emulator x86_64 is not arm64 physical hardware",
  "samples": [
    {
      "label": "first process start",
      "prefill_ms": 1298,
      "decode_ms": 1967,
      "tokens_per_second_decode": 4.6,
      "answer": "Hello! How can I help you today?"
    },
    {
      "label": "second process start, warm page cache",
      "prefill_ms": 1149,
      "decode_ms": 1556,
      "tokens_per_second_decode": 4.5,
      "answer": null
    }
  ]
}
```

Evidence commands: `adb shell am force-stop com.hcsuda.shwty`; `adb shell am start -n com.hcsuda.shwty/.MainActivity --es prompt hello`; `adb exec-out run-as com.hcsuda.shwty cat files/last_timing.txt`; `adb shell dumpsys battery`; `Get-FileHash` on the APK. All exit 0. Raw proof files stay in the AVD app-private `files/` directory; no weights or `.part` files enter Git.
