# HCSUDA V25.3 — local dLLM facade (`hcsdllm`)

> **Status:** GREEN at fixture level (14/14 selftest, 9/9 regression test). **Not** a model server: the backend is explicitly `synthetic:true`, `supported:false`, `promoted:false`. No weights, no network, no cloud.
> **Authority:** `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md` §10/§12, ADR-V25-016…019.

## Start

```powershell
python tools\hcsdllm\server.py --selftest
python tests\scripts\test_hcsdllm.py
$env:HCSDLLM_TOKEN = "local-secret"
python tools\hcsdllm\server.py --port 8765
```

The token is printed **once to stderr** when no token is supplied. It is never logged in responses, never placed in a command line, and never stored on disk. Bind is forced to `127.0.0.1`; a non-loopback bind is refused with `AUTH_SURFACE_GAP` (ADR-V25-018).

## Endpoints (token required on **every** route)

| Route | Method | Purpose |
|---|---|---|
| `/health` | GET | liveness, version, `synthetic:true` |
| `/v1/models` | GET | OpenAI-compatible list, `supported:false` |
| `/v1/chat/completions` | POST | OpenAI-shaped chat; `stream:true` emits `thought`, `canvas_frame`, `done` |
| `/api/v1/dllm/generate` | POST | `prompt`, `steps`, `block_size`, `seed`, `mask_policy`, `force_single_batch`, `backend`, `weights`, `kv`, `confirm` |
| `/api/v1/dllm/status` | GET | backend, device, compute cap, budget, thermal, `supported:false`, `promoted:false` |
| `/api/v1/dllm/jobs/{id}` | GET/DELETE | status / cancel (no orphan process) |
| `/ui/canvas` | GET | self-contained vanilla HTML/JS denoise viewer |

All error bodies are structured: `{"error":{"code":...,"message":...}}` with stable codes (`AUTH_REQUIRED`, `MEMORY_BUDGET`, `THERMAL_GUARD`, `INVALID_INPUT`, `NOT_FOUND`, `JOB_NOT_FOUND`, `UNSUPPORTED_BACKEND`, ...).

## Canvas viewer

`/ui/canvas` serves one self-contained fragment (no CDN, no framework). It renders `canvas_frame` snapshots with a scrub slider, replay and final-frame button, a separate collapsible thought channel, a permanent `synthetic` badge, `aria-live="polite"` step updates, `prefers-reduced-motion` support and a `2px solid var(--accent)` focus ring. A simulated frame is **never** labelled as model output.

## Fail-closed preflight

Every generate/chat request calls `scripts/hcs_mem_budget.py:plan()` before any work. `REJECT` returns `MEMORY_BUDGET` with no allocation. GPU temperature ≥ 80 °C returns `THERMAL_GUARD` with no retry (ADR-V25-021). On hosts without `nvidia-smi`, thermal is `available:false` and the CPU path is allowed — recorded, not hidden.

## Honest scope

- No SGLang, vLLM, dlmserve or PolyForm-NC code or dependency.
- No model download, no GGUF load, no training, no remote inference.
- The fixture produces deterministic masked snapshots for **contract testing only**.
- A real AR/block-diffusion backend stays PENDING until D-004 is green and the owner approves a model.

*Made with love by HCSMedia & timfromhcs.*