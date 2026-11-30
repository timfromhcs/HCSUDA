# SOTA-Landschaft 2026 — researched, nicht behauptet

> Zweck: Die comparison-Tabelle in `README.md` auf **prüfbare Quellen** stellen und HCSUDA ehrlich
> positionieren. Stand der Recherche: 2026-11-30. Alle Aussagen über andere Projekte stammen aus
> deren offizieller Dokumentation oder veröffentlichten Artikeln — **kein** kontrollierter
> Head-to-Head-Benchmark durch HCSUDA. Wo HCSUDA eigene Zahlen nennt, stehen sie in
> `benchmarks/baselines/` mit Hardware, Warmup, Repetition und Verifikationsstatus.

## 1. Lokale LLM-Runtimes (was es wirklich gibt)

| Projekt | Rolle | Backends | Lizenz | Quelle |
|---|---|---|---|---|
| `llama.cpp` | Engine, GGUF-Erfinder | CUDA, HIP/ROCm, Vulkan, Metal, SYCL, CPU | MIT | [ctaio 2026-10-20](https://ctaio.dev/en/local-ai/ollama-vs-lm-studio-llama-cpp-vllm), [Mozilla.ai 2026-09-17](https://blog.mozilla.ai/benchmarking-local-llm-servers-llama-cpp-llamafile-lm-studio-and-ollama) |
| Ollama | CLI + Server, Developers | `llama.cpp` darunter; CUDA/ROCm/Metal/CPU | MIT | [ctaio](https://ctaio.dev/en/local-ai/ollama-vs-lm-studio-llama-cpp-vllm), [SitePoint 2026-11-17](https://www.sitepoint.com/serving-a-local-llm-to-several-users-ollama-lm-studio-llama-cpp-and-vllm-benchmarked/) |
| LM Studio | Desktop-GUI + Headless `llmster` | `llama.cpp`, MLX; Vulkan auf iGPUs | App proprietär (frei), CLI/SDKs MIT | [ctaio](https://ctaio.dev/en/local-ai/ollama-vs-lm-studio-llama-cpp-vllm), [d-central 2026-06-21](https://d-central.tech/local-ai-runtime-comparison) |
| vLLM | Server für viele gleichzeitige Requests | CUDA zuerst, ROCm, Intel; PagedAttention | Apache-2.0 | [aidtoolstack 2026-04-10](https://aidtoolstack.com/blog/running-local-llms-development), [SitePoint](https://www.sitepoint.com/serving-a-local-llm-to-several-users-ollama-lm-studio-llama-cpp-and-vllm-benchmarked/) |
| Jan | Offline-Desktop-Chat | `llama.cpp`, Vulkan/Metal/CUDA, MCP | Apache-2.0 | [cognativ 2026-10-31](https://www.cognativ.com/blog/best-local-llm-tools/) |
| GPT4All | Privater Desktop-Chat | `llama.cpp`, Vulkan/CPU/Metal | MIT | [d-central](https://d-central.tech/local-ai-runtime-comparison) |

**Wichtigste Erkenntnis der Quellen:** Ollama, LM Studio, llamafile und viele andere starten
unter der Haube `llama-server`. In kontrollierten Tests lagen die Engine-Zahlen bei einem Request
innerhalb weniger Prozent; **Build-Flags und Konfiguration** (CUDA Graphs, Vulkan-Shaderc-Version,
Slots, Parallelität) machten bis zu +63 % Unterschied — nicht das „Branding" der Runtime
([Mozilla.ai](https://blog.mozilla.ai/benchmarking-local-llm-servers-llama-cpp-llamafile-lm-studio-and-ollama),
[SitePoint](https://www.sitepoint.com/serving-a-local-llm-to-several-users-ollama-lm-studio-llama-cpp-and-vllm-benchmarked/)).
Daraus folgt für HCSUDA: (**a**) keine Speedup-Behauptung gegenüber diesen Runtimes ohne eigenen
kontrollierten Cross-Benchmark; (**b**) Differenzierung über Fähigkeiten, nicht über angebliche
Engine-Überlegenheit.

## 2. CUDA → Cross-Vendor (was real ist, was nicht)

| Ansatz | Was er leistet | Grenze | Quelle |
|---|---|---|---|
| ROCm / HIP + HIPIFY | Quellport `.cu` → HIP; `hipify-clang` (AST) und `hipify-perl` (Text) | Keine CUDA-Bibliotheken ohne HIP-Äquivalent; Inline-PTX manuell; Windows nur teilweise | [AMD HIP Porting Guide](https://rocm.docs.amd.com/projects/HIP/en/latest/how-to/hip_porting_guide.html), [HIPIFY](https://rocm.docs.amd.com/projects/HIPIFY/en/latest) |
| chipStar (CHIP-SPV) | Unmodifizierte CUDA/HIP-Programme → SPIR-V via OpenCL/Level Zero; u. a. RISC-V, Mali, Apple M4 | Abhängig von OpenCL-SPIR-V-Treiberunterstützung; geomean 0,75 vs. HIP; kein universeller Ersatz | [Khronos 2026-11-10](http://www.khronos.org/blog/chipstar-brings-cuda-and-hip-applications-to-more-hardware-with-opencl-and-spir-v), [Paper 2026](https://journals.sagepub.com/doi/10.1177/10943420261423001) |
| ZLUDA | Binär-/API-Übersetzung (PTX → LLVM), AMD-fokussiert | Capability- und Workload-spezifisch; validierte Referenz z. B. RX 9060 XT; **keine** vollständige CUDA-Implementierung | [CUDA-for-AMD-Windows](https://github.com/Speedstu/CUDA-for-AMD-Windows), [Good GitHub Report](https://goodgithub.com/reports/gpu-compute-runtimes-and-portability-layers.html) |
| SCALE, oneAPI/SYCLomatic | Weitere Portabilitätsschichten; ~60 % CUDA-API laut Paper, aber unzureichend für große Frameworks wie PyTorch | Nicht allgemein einsetzbar | [ondiversity 2026-07-14](https://ondiversity.cloud/blog/cuda-workloads-non-nvidia-gpus-european-cloud/) |

**Konsequenz für HCSUDA-Vokabular:** CUBIN/SASS-Ausführung bleibt `Unsupported`. `hcsport`
ist ein **Quell-Migrationswerkzeug für einen dokumentierten Teilausschnitt**, kein HIPIFY-Ersatz
und kein Binärübersetzer. Der optionale `hcsuda_cuda_compat.h` ist eine **opt-in**-Quell-API für
ausgewählte Aufrufe — kein globales `nvcuda.dll`. Das bleibt in README, Matrix und Installer-Text
konsistent.

## 3. Browser / WebGPU (wonach die Cloud-Demo wirklich aussieht)

| Projekt | Rolle | Status 2026 | Quelle |
|---|---|---|---|
| WebLLM (`@mlc-ai/web-llm`) | Chat, OpenAI-ähnliche API, MLC-kompilierte Gewichte | ~163 Modelle; WebGPU-only; 0.2.87 (Okt 2026) | [Pinggy 2026-09-20](https://pinggy.io/blog/run_llm_in_browser_webgpu/), [AIDToolStack 2026-11-07](https://aidtoolstack.com/blog/running-llms-in-the-browser-with-webgpu) |
| Transformers.js | ONNX-Modelle, viele Aufgaben (Embeddings, ASR, Vision) | v4 mit C++/ONNX-Runtime-WebGPU; ~85 % Browser-Support | [HF Docs](https://huggingface.co/docs/transformers.js/index), [HF WebGPU Guide](https://huggingface.co/docs/transformers.js/en/guides/webgpu) |
| ONNX Runtime Web | WebGPU/WebNN/WASM Execution Providers | WebGPU nicht in Safari/Firefox überall verfügbar | [ORT Web Docs](https://onnxruntime.ai/docs/get-started/with-javascript/web.html) |
| `@huggingface/kernels` | 200+ optimierte WebGPU-Kernels | 2,57× geomean vs. ORT WebGPU (Apple M4, kontrolliert) | [HF Blog 2026-09-01](https://huggingface.co/blog/webgpu-kernels) |

Die Vercel-Demo von HCSUDA ist ein **eigenständiger Standalone-Playground** (WGSL + WASM,
Transformers.js, J-Space, FLUX/Lightroom-Studio), **nicht** die native Runtime und **nicht** die
Engine hinter `hcsinfer`. Das muss in README und Status so stehen.

## 4. Ehrliche Positionierung von HCSUDA

**Was HCSUDA kann (mit Evidenz):** Vulkan-1.4/CPU-Compute-Runtime mit C-ABI, 25 geprüften
Kernels, `VK_EXT_memory_budget`, HFlow/HEvent/linearer HGraph, HDD→RAM-Quant-Puffer,
`hcsport` für 13 CUDA-Quellformen, experimenteller PTX-Subset-Importer, lokaler REST/MCP,
single-file Installer und eine echte WebGPU/WASM-Demo. Siehe `docs/release/STABLE_GATE_STATUS.md`.

**Was HCSUDA nicht ist:** ein LM-Studio-/Ollama-Konkurrent bei Modellbibliothek oder Chat-UX,
eine vLLM-Alternative für Multi-User-Serving, ein HIPIFY/ZLUDA-Ersatz, ein generischer CUDA-Binary-Übersetzer
oder ein „SOTA"-Runtime-Claim. `hcsinfer` nutzt für GGUF einen externen `llama-cli`; die
eigenen Trainings-/Autoresearch-/ImageStudio-Pfade sind **experimentell**.

**Alleinstellungsmerkmal (nicht Überlegenheit):** die Kombination aus capability-getriebener
Vulkan-Runtime + Quellmigration + HDD-bewusstem Speicher + lokaler Steuerung auf einer
Radeon-680M-Referenzmaschine. Diese Kombination wird von den oben genannten Projekten so nicht
geboten — aber einzelne davon sind in ihren jeweiligen Kernaufgaben (Chat-UX, Server-Durchsatz,
Binärkompatibilität) deutlich weiter. Beides darf in denselben Atemzug.

---

*Made with love by HCSMedia & timfromhcs.*
