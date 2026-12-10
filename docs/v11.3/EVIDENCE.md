# v11.3 — real CUDA lane and remaining W7 boundaries (2026-12-10)

## Echte CUDA-Lane (PASS)

| Feld | Wert |
|---|---|
| Python | 3.11.9, isoliertes `.venv-cuda-pascal` (kein Global-Env) |
| torch | `2.7.1+cu126`, installiert aus `https://download.pytorch.org/whl/cu126` |
| Gerät | `Tesla P4`, `compute_cap [6,1]`, `cuda.is_available() == true` |
| Thermik vor Lauf | 35 °C / 43 °C, Peak 43 °C < 80 °C Limit |
| FP32-Matmul | 256×256, `max_abs_diff` CPU↔CUDA = `4.1961669921875e-05` ≤ 1e-3 |
| Thermik nach Lauf | 35 °C / 43 °C, Peak 43 °C, kein `THERMAL_GUARD` |
| Ergebnis | `passed: true`, Exit 0 |
| Rohdatei | `docs/v11.3/evidence/cuda-probe.json` |
| Reproduktion | `python scripts\hcs_cuda_probe.py` |

**Ehrliche Nuance:** `torch.cuda.is_bf16_supported()` liefert auf Pascal `true` (Framework-Flag), obwohl die Hardware kein bf16 beschleunigt. Der Probe nutzt ausschließlich `torch.float32`; es wird **kein** bf16-Op und keine bf16-Beschleunigung behauptet. `torch.compile`/Triton/xformers bleiben aus.

**Kein CUDA-Toolkit/Admin nötig:** pip-Runtime-Wheels genügen für echte Tensor-Ops auf dem vorhandenen Treiber 582.78. `nvcc`, CUDA-12.9-Toolkit und ein sm_61-CUDA-Build von llama.cpp bleiben unangetastet (eigene, spätere Owner-Gates).

## W7 — Studio-Canvas-Verdrahtung (BLOCKED, präzise)

- Der Canvas wird von `tools/hcsdllm/server.py` auf `127.0.0.1:8765/ui/canvas` ausgeliefert und verlangt Bearer-Token auf **jedem** Endpoint (V25.3 ADR-V25-018).
- Das Studio wird separat vom C++-REST-Server (`src/api/rest/ui_page.cpp`, `GET /ui/`) ausgeliefert; ein Cross-Origin-Iframe auf den dLLM-Port könnte das Token nicht sicher übergeben, und ein Token in der URL ist verboten.
- Eine sichere Verdrahtung bräuchte entweder (a) einen gemeinsamen Gateway-Prozess mit Cookie-/Header-basierter Session oder (b) direkte SSE-Integration in `studio/app.js` plus `canvas_frame`-Emission im C++-Agent-Stream. Beides ist eine eigenständige Architekturänderung mit C++-Rebuild und darf nicht als kleiner Patch behauptet werden.
- **Entscheidung:** nicht in v11.3 implementiert; Dokumentation in `docs/v11/W5_W6_W7_BACKLOG.md` bleibt der autoritative Stand.

## hcsbridge-rest Scoped-Token-Admission (BLOCKED, präzise)

- `src/api/rest/rest_server.cpp:936-940` prüft einen einzelnen `config.token` via `constantTimeEquals`.
- Die Python-Seite (`hcsdllm`) hat `read`/`inference`/`admin` bereits implementiert; eine C++-Parität erfordert Änderung des Auth-Pfads, der Config-Generierung (`generateToken`) und der Tests (`tests/unit/test_rest.cpp`) sowie einen MSVC-Rebuild.
- **Entscheidung:** als eigenes, testbares v11.4-Package vorgesehen; hier nicht halbfertig eingebaut.

## Fixture-Parität (PASS, ohne Modell-Download)

- `scripts/hcs_dlm_reference.py selftest` → Exit 0.
- CPU-Matmul-Oracle ↔ Tesla-P4-FP32 ↔ `hcsdllm`-Fixture-Snapshots: deterministisch und `synthetic:true`; echte GGUF-Modell-Parität bleibt NOT RUN (kein freigegebener Download).

## Release-Entscheid

In v11.3 wurde **kein** neues Produktbinary geändert (nur Python-Probe + Docs); deshalb wurde bewusst **kein** neuer Stable-Tag erzeugt. Der letzte gültige Stable-Release bleibt `v11.0.1` mit den real gebauten Installern und Wheel. Diese Evidenz wird über `main` und das WebGPU-Cloud-Deploy veröffentlicht, nicht über einen erfundenen Patch-Release.

*Made with love by HCSMedia & timfromhcs.*
