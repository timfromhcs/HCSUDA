# V26 Failures — precise blockers

| ID | Class | State | Evidence / missing input |
|---|---|---|---|
| B-007 | VULKAN_FULL_MODEL_OOM | HALTED | Vulkan 9B `-ngl 99` OOM-protect crash, no exit code. No large-model Vulkan run without bounded memory plan and explicit owner approval. |
| B-006 | TEST_INFRASTRUCTURE | OPEN | DiffusionLLM `test_slurm_launcher_has_valid_bash_syntax`: WSL `bash -n` receives `D:\...` path, exit 127; 81 passed / 1 failed. Not relabelled. |
| A1 | OWNER / SIGNING | OPEN | No Authenticode certificate; installers unsigned, SHA-256 only. |
| A2 | OWNER / QA | OPEN | No clean disposable Windows VM run. |
| A3 | OWNER / QA | OPEN | No physical Intel/phone QA; P4/P400 measured only. |
| FIX-004 | SKIP_AS_PASS | OPEN | MinGW `hcs_ui_keyboard/routes/e2e` print `SKIP: websocket-client is not installed` but CTest reports Passed. Needs truthful SKIP reporting; no fake PASS. |
| Q-NEW-01 | UNVERIFIED_EXTERNAL_CLAIM | OPEN | No evidence that llama.cpp recognises any dQwen3.5 GGUF via `llama_model_is_diffusion`; no local artifact check without consent. |
| VIS-GAP | MODEL_ASSET_MISSING | BLOCKED | No SHWTY APK built this session: `artifacts/android-models/onnx/model_int8.onnx` and `artifacts/android-deps/onnxruntime-android-1.18.0.aar` absent. Android VM shows AOSP system UI only. |
| BENCH-GAP | VERIFICATION_GAP | PARTIAL | Six CPU quantisation/dequantisation kernels report `verified:false` in the fresh raw JSON; recorded, not counted as passing. |
| REL-GATES | OWNER_ACCESS_REQUIRED | PENDING | No commit/merge/release/cloud action authorised in this work item. |

Resolution policy: three materially different, evidence-backed repairs per failure, then a recorded blocker with exact command, exit code and missing input. `SKIP` is never `PASS`. No gate bypass, no self-promotion.

*Made with love by HCSMedia & timfromhcs.*
