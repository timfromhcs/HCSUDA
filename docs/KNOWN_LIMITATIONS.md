# Known limitations (`v17.0.2 (current cycle; v17.0.1 published stable) (current cycle; v17.0.0 published stable)` release cycle; `v16.0.2` published stable)

> Release cycle: `17.0.0` (final sweep 2026-12-14, tag/release pending merge). Published stable: `16.0.2` (`v16.0.2`, commit `73774cb`). Earlier patches historical.

This list is part of the release contract. Nothing here is a footnote to hide behind; it is
the current truth of the code in this repository. It is kept consistent with
`docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/v9.5/MASTERPLAN.md`, `docs/v10/V10_MASTERPLAN.md`,
and `docs/v19/V19_MASTERPLAN.md`.

Current release identity: **published stable `16.0.2` (`v16.0.2`, commit `73774cb`)**. See `docs/v28/GATES.md` for the V28 measurement ledger and `docs/v11/PIN_AUDIT.md` for CVE-2026-133710 (project pin b13099 is above the fixed b12556). External gates A1 (code signing),
A2 (disposable clean VM) and A3 (physical Intel/NVIDIA hardware) remain owner-only and are
explicitly disclosed rather than claimed.

## Runtime and compute

* **Async dispatch requires a flow.** `hcsDispatch(kernel, desc, NULL)` still submits and
  waits synchronously. Passing an `hcsFlow` submits without waiting; the caller must call
  `hcsFlowSynchronize` (or wait on a recorded `hcsEvent`) before reading host-visible output.
* **HEvent is a flow-order marker**, not a public timeline object. Since V20-006 a flow on a
  timeline-capable device (Vulkan 1.2 `timelineSemaphore` queried and `HCS_CAP_TIMELINE_SEMAPHORE`
  reported) uses a monotone timeline semaphore as its internal master clock: synchronization is
  one `vkWaitSemaphores` on the highest signaled value instead of per-fence polling, and the
  legacy `vkQueueSubmit` value is transmitted via `VkTimelineSemaphoreSubmitInfo`. Devices
  without the capability keep the proven fence path unchanged. `HEvent` itself stays a marker
  that waits on the flow counter; the public API adds no timeline object or value handles.
  The fence fallback is code-uncovered on the reference 680M (device is capable); it ran in
  every pre-V20 release and its code path is untouched.
* **HCSGraph is a linear-chain subset.** Nodes must be added in topological order with
  dependencies pointing to earlier nodes; replay is sequential on one flow. No parallel DAG
  scheduling, no automatic dependency inference, no buffer lifetime tracking.
* **Buffer memory mode depends on the device.** UMA devices (the reference 680M) keep the
  direct host-visible, coherent mapping — no staging copy. Devices that expose a DEVICE_LOCAL
  memory type which is *not* host-visible (discrete-style) get device-local storage buffers
  with a 4-slot staging ring and synchronous one-shot copy submits (V20-008). `HOST_VISIBLE`
  in the buffer usage therefore means "read/write through the API", not "always mapped".
  `HCS_VK_FORCE_DEVICE_LOCAL=1` forces the staging path on UMA for testing. The staging path
  is verified on the 680M only via that switch; no physical discrete GPU has run it yet.
  The context budget accounts for live Vulkan allocations (staging slots are fixed-size and
  excluded from the cap — document-level caveat). Dispatch barriers make shader writes
  visible to later dispatches and host reads. The caller still waits on flow or event
  completion before accessing GPU results.
* **Buffer-count limits differ by backend on purpose.** The public descriptor carries up to
  `kMaxBuffers` (8) entries, but the Vulkan backend rejects a dispatch above
  `kStorageBindingCount` (4) with `HCS_E_INVALID_ARGUMENT` because it cannot bind more. The CPU
  backend follows the kernel's own arity and is not descriptor-limited. Built-in kernels use at
  most 3 buffers, so neither limit is reached in shipped code.
* **One descriptor set layout with 4 storage-buffer bindings**, sized to the Vulkan-guaranteed
  `maxPerStageDescriptorStorageBuffers` minimum so that conforming hardware is not rejected. The
  largest shipped kernel uses 3 bindings; a kernel needing more than 4 requires raising
  `kStorageBindingCount` and re-validating the device gate. No images, samplers, specialization
  constants or push-descriptor support yet.
* **No arbitrary shader compilation at runtime.** The built-in kernels are compiled from
  `shaders/hksl/` at build time. The experimental `hcsProgramCreateSpirv` API only accepts
  SPIR-V produced by the build-time HCSCC path, with no entry-point reflection.
* **Only a narrow HCSIR subset executes on the GPU.** The verified vecadd-style module runs
  both in the CPU interpreter and as HCSCC-generated Vulkan SPIR-V (test IR-18). The program
  API is an explicitly experimental extension, loads only modules produced by the build-time
  HCSCC path, does not reflect entry points, and returns `HCS_E_UNSUPPORTED_FEATURE` on CPU.
* **Persistent cache covers Vulkan pipelines, not HCSIR modules.** A bounded, device-fingerprinted
  on-disk `VkPipelineCache` is used for compute pipelines (VK-06); corrupt/stale/oversized files
  are ignored. It is configured via the `shader_cache_dir` setting (REST service) or
  `hcsbench --cache-dir`; other tools default to no cache. HCSIR→GLSL lowering still happens at
  build time, and HCSIR binary serialization (IR-21..IR-23) is not used as a runtime cache.
* **HCSIR covers an elementwise subset only.** No integer/bitwise opcodes, no atomics, no
  subgroup or matrix operations, no structured loops. Binary serialization is implemented and
  tested; it does not make the IR a general-purpose compiler.
* **Global scan is a four-stage pipeline, not a single kernel.** `scan_f32` (local prefixes) →
  `reduce_sum_f32` (chunk totals) → `scan_f32` (offsets) → `scan_add_offsets_f32` (add offsets),
  all on the selected backend (KC-09/KC-10). No host-side pass over chunk totals is required, but
  there is still no one-call global scan primitive.
* **Histogram is a 256-bin single-workgroup kernel** (`histogram_u32`, KC-11/KC-12). Image
  transforms remain explicitly out of V1 scope, not hidden behind a menu item.
* **Reduce remains two-stage.** `reduce_sum_f32` writes one partial sum per workgroup and
  `reduce_final_f32` reduces those partials to `out[0]` in one workgroup (KC-07/KC-08). There is
  still no single-kernel full reduction over the original input; both stages are required.
* **Single device per context.** Multi-GPU and peer access are out of scope for V1.
* **No timestamp queries yet**, so `hcsbench` measures CPU wall-clock around submit+wait.
  Numbers therefore include dispatch overhead and are not pure kernel durations.

## Memory

* The default context cap is 75% of the driver-reported budget, additionally clamped to 6 GiB.
  This is deliberately conservative; it may be too small for large future AI models.
* `VK_EXT_memory_budget` heap usage can read 0 on some AMD drivers even while memory is in
  use. HCSUDA reports what the driver returns and does not invent a number.
* There is no allocator pooling yet; every buffer is a separate `vkAllocateMemory`.

## Translation

* `hcsport --scan` reports constructs; `hcsport --convert` translates thirteen documented elementwise
  and scalar-broadcast CUDA shapes with 1-D and row-major 2-D indexing and fails closed otherwise
  (PORT-01..03, TR-01..08). It is not a CUDA compiler; only the experimental scalar PTX subset is imported, generic PTX import, multi-kernel files, arbitrary
  device C++ and CUDA library APIs remain unsupported.
* `hcsport --inspect` performs bounded read-only classification of CUBIN, fatbin and textual PTX
  (BIN-01..02). It never extracts, decodes or executes a payload.
* CUBIN/SASS execution on AMD hardware is explicitly unsupported and will remain so.
* `docs/compatibility/cuda-api-matrix.md` marks exactly which constructs are tested and leaves
  everything else unsupported.

## Platform and validation

* **Only AMD Radeon 680M has been tested.** Intel Arc/Iris and NVIDIA Vulkan devices are
  unverified. Cross-vendor support is capability-driven but not yet evidenced.
* Vulkan validation layers run in the dedicated `windows-validation` preset with zero errors;
  hosted runners usually lack the SDK, so real GPU validation remains a self-hosted concern.
* No Intel/NVIDIA-specific ICD probing or software-adapter filtering policy beyond
  compute-queue presence and scoring.
* Windows 11 x64 is the only released target. A portable CPU-only build gate (`linux-cpu`) exists
  for non-MSVC regression testing of the core, CPU backend, REST/MCP handler, IR and translation;
  it does **not** provide a Linux Vulkan backend, native UI, installer or release artifact.
  macOS is not supported.

## Product surface

* The UI is a self-contained local browser page served by REST; there is no Qt/WebView2 shell
  and no automated screenshot evidence (ADR-0003).
* REST, MCP, model catalog and a single-file installer exist but cover only the V1 scope listed
  in `docs/release/v1-scope.md`; there is no **stable** inference adapter.
* A CycloneDX SBOM exists; the installer is unsigned because no certificate is configured.
* No telemetry, and none is planned by default.

## Experimental CLI (`hcsinfer`) limitations

* `hcsinfer` depends on externally provided `llama-cli`, `sd-cli`, `whisper-cli` or Python/ONNX
  tools; it fails closed with an actionable error when a backend binary is missing. Results are
  not part of the stable C ABI contract.
* `hcsinfer agent-bench` runs **three hand-written prompts** and checks for a substring in the
  output. It is a local smoke check, **not SWE-bench**, not a coding-ability benchmark, and its
  JSON explicitly carries `kind:"3-prompt-local-smoke-not-swe-bench"`. The process exit code is 0
  when at least one of the three checks passes; for a strict result read `pass_rate` from the JSON.
* `hcsinfer image` requires `--model` plus a prompt; `--strength` is only accepted together with
  `--init-img` and must lie in `[0,1]`; `--lora-dir` must be an existing directory; `--vae-tiling`
  is on by default. Dimensions are snapped to a 16-pixel grid by `autoFitDimensions`.
* `train`, `train-scratch`, `autoresearch`, `quantize` and `stream-quant` are experimental and were
  measured only on the reference machine (Ryzen 7 7735HS + Radeon 680M). No cross-vendor or
  multi-user serving claim is made; see `docs/design/SOTA_LANDSCAPE_2026.md`.

## Security posture

* REST binds only to 127.0.0.1 with a random bearer token, bounded bodies and Origin checks;
  MCP stdio exposes seven read-only tools and no shell/file/download capability. The local UI
  embeds the token in its same-origin page so the browser can call the API; any process running as
  the same user could read that page, so the API is **not** a boundary against same-user processes.
  No remote binding or cross-origin token exposure exists.
* HCSIR and CUDA-source parsers are bounded and fuzz-tested. Only the experimental scalar PTX subset importer exists (PTX-01..03); generic PTX is unsupported.

## What would block a final V1 release today

Only external items remain: clean-VM install testing, code signing (no certificate) and
cross-vendor hardware verification. The current release candidate is `v9.0.0-rc.1`; a stable
`v9.0.0` is deliberately not claimed while those gates are open. Same-version and cross-version
upgrade are already verified on the reference machine (INS-03/INS-04). The exact path to stable
is `docs/v9/RELEASE_GATES.md`.

## Model store (updated Wave 8)

* The catalog indexes and hashes GGUF/ONNX/Safetensors/PyTorch files. In the **stable** catalog
  every model is `runnable:false` — the catalog itself never executes a file. `hcsinfer` is a
  **separate experimental** CLI that invokes pinned external `llama-cli` / `sd-cli` tools; it is
  not a stable inference adapter and always reports the real backend used.
* GGUF v2/v3 headers are checked and `hcsgguf --tensors` inspects a bounded tensor table, but there
  is no runtime memory estimate or layer plan in the stable API.
* No resume-capable downloader, no SSD cache tier, and no SSD/HDD performance policy beyond
  the documented warning that HDD is storage, not execution memory.

## API surface (updated Wave 9)

* MCP supports stdio only. There is no Streamable HTTP transport and no remote binding. The seven
  read-only tools include `hcsuda_list_models`, which returns catalog metadata only (id, name,
  format, size, hash flag, `runnable:false`) and no filesystem paths or file contents.
* The stdio server negotiates MCP protocol version **2025-11-25**. A newer published revision,
  `2026-07-28`, supersedes it and removes the `initialize`/`notifications/initialized` handshake
  in favour of per-request `_meta` versioning plus `server/discover`. Migrating would break V1
  clients, so it is intentionally a post-V1 decision; no `2026-07-28` compatibility is claimed.
* The REST API is local-only and token-authenticated. An OpenAPI 3.1 contract exists at
  `docs/api/openapi.json`; settings endpoints are implemented and UI-tested (SET-05). A
  process-wide fixed-window limit (120 requests / 10 s, HTTP 429) applies to all endpoints except
  health (REST-06). `GET /api/v1/models` exposes safe catalog metadata only (REST-07); benchmark
  and translation endpoints remain out of V1 scope.
* MCP tool arguments do not open model files or perform downloads; `hcsuda_list_models` reads only
  the already-indexed catalog and exposes no paths (MCP-07).

## UI (updated Wave 10)

* The V1 UI is a self-contained page served by the local REST service. There is no Qt or
  WebView2 native shell in this build (see ADR-0003).
* It currently has Dashboard, Devices, Memory budget, Models (safe catalog metadata via
  `GET /api/v1/models`), Settings, About and Compatibility sections. Translate, Benchmarks,
  Visualizer, API/MCP and Diagnostics pages are not present; they are not advertised as working
  features.
* A real console screenshot exists (`docs/screenshots/ui-dashboard.png`, UI-04) and an automated
  CTest capture/regression check exists (`hcs_ui_capture`, UI-05). On machines without Chrome or
  Edge that test reports SKIP rather than failing.

## Installer (updated Wave 11)

* The single EXE is **unsigned** (no publisher certificate configured). The published SHA-256 is
  the verification mechanism.
* No clean-VM install or code-signing test has been performed. Same-version in-place upgrade
  and cross-version upgrade with two real EXEs passed on the reference machine (INS-03/INS-04).
* The UI, REST and MCP tools are installed as binaries but are not started automatically; there
  is no Windows service and no "start with Windows" default.

* GGUF support in V1 was header inspection only (`hcsgguf`, GGUF-01/02). In `v4.0.0-rc.2`,
  `hcsgguf --tensors` and `src/inference/gguf_editor` add bounded tensor-table inspection, F32
  weight editing, and J-Space SAE activation projection; `hcsinfer` provides experimental LLM,
  train-from-scratch (`train-scratch`), and `stream-quant` support.

## Mobile / LAN mode (`V9.5-011`)

* Loopback (`127.0.0.1`) remains the default. `--lan` is required to leave loopback; it enables
  phone pairing and, unless `--bind` is given, binds all interfaces.
* Pairing is a single 6-digit code (`POST /api/v1/mobile/pair`) that is exchanged once for the
  same per-process bearer token every other endpoint requires. The code has ~20 bits of entropy
  and brute force is bounded only by the 120-requests-per-10-seconds limit; it is not a substitute
  for a certificate.
* **No TLS is provided.** LAN mode assumes a trusted local network. There is no certificate
  management, no key exchange, and traffic is plaintext HTTP on the LAN.
* `POST /api/v1/mobile/screen` returns a live RGBA compute frame and is the same handler as
  `/api/v1/visuals/frame`; it is not a screen capture of the desktop.
* `POST /api/v1/mobile/vision` accepts a bounded (<=64 KiB body / <=65,536 decoded bytes) PNG/JPEG frame,
  records it in process memory (`MobileSession`), supports optional local VLM analysis (`"analyze":true` ->
  `SmolVLM2-500M` via `llama-mtmd-cli` using an RAII-cleaned temporary image, returning structured
  `vlm_status`), and injects the pinned frame + summary into `POST /api/v1/agent/stream` when
  `"include_mobile_frame":true` (or Studio `#pinMobile` checked). The raw image is never stored persistently.
  The APK sends its own app-window frame (downscaled/compressed to fit strictly `<= 65536` UTF-8 JSON bytes),
  not a system screenshot.
* `POST /api/v1/mobile/voice` accepts bounded 16-bit mono PCM RIFF/WAVE audio (`364..49152` decoded
  bytes within the 64 KiB body cap) and transcribes via local `whisper-cli` (returning `409 stt_unavailable`
  when the binary or model is absent). The APK captures up to `44000` PCM bytes (~1.375 s at 16 kHz)
  with runtime `RECORD_AUDIO` permission and sends the transcript to SSE chat.
* UDP LAN discovery is implemented host-side: with `--lan`, `hcsbridge-rest` answers
  `HCSUDA-DISCOVER` on `--discovery-port` (default 8711) with `{"service":"hcsuda","proto":1,"http_port":N}`.
  The APK has a "Discover host (LAN)" button. Broadcast can be blocked on some networks, so manual
  entry remains available. The reply is unauthenticated by design and reveals only the HTTP port.
* `SHWTY-Mobile-v10.0.0.apk` is built headlessly (`aapt2`/`javac`/`d8`/`zipalign`/`apksigner`, no
  Gradle) and is **debug-signed**, not release-signed. It implements pairing, status, SSE chat,
  app-window frame upload, LAN discovery, and Push-to-Talk voice; no physical Android device has been tested yet.

## Local AI adapters (`v10.1.0`)

* Verified locally: Piper TTS → `whisper.cpp` STT round trip (EN), SD-Turbo
  (`steps=4, cfg=1.0`) text-to-image on the Radeon 680M (Vulkan), producing a real 512×512 PNG,
  and **Real-ESRGAN 4x ONNX upscaling** (`hcsinfer upscale` and `hcsinfer image --upscale *.onnx`)
  via `scripts/hcs_upscale_onnx.py` + `.venv` `onnxruntime` (`512×512 → 2048×2048` verified).
  The pinned `sd-cli.exe` still logs `conv2d direct … probe output check failed` and falls back from the
  direct-conv path (an observed performance limiter, not a correctness failure), and cannot load `.onnx`
  upscalers directly (`hcsinfer` routes `.onnx` upscalers to ONNX Runtime and still fails closed if output
  dimensions do not strictly exceed input dimensions).
* Other external adapters (`llama.cpp`, `stable-diffusion.cpp`, `whisper.cpp`, ONNX TTS/upscale) remain
  **external processes**, not native HCSUDA inference engines.
