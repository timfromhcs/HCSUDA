# HCSUDA Masterplan — `v5.0.0` Stable

> **Date:** 2026-12-01  
> **Target:** `v5.0.0` stable release (installer EXE, Python wheels, green Cloud CI, benchmarks, proof screenshots, updated `README.md`)  
> **Reference Hardware:** AMD Ryzen 7 7735HS (8C/16T) + AMD Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315), Windows 11 Pro 10.0.26200  
> **Honesty Rule:** Nothing is marked green without real build/test/benchmark/CI output. External blockers (OV/EV Authenticode signing cert, disposable Clean-VM, physical Intel/NVIDIA GPUs) are never fabricated or bypassed.

---

## 0. Consolidated Baseline State (`4d7c7aa` on `codex/v5-foundations`)

- Consolidated `codex/v5-foundations` + `codex/v5-jobs` (14 commits ahead of `main` `592fe65`).
- Includes:
  - Shader intake & Vulkan submission hardening (`3d291ba`)
  - MSVC core archive relinking fix (`a071e62`)
  - MCP dual-era stdio (`2025-11-25`) + opt-in authenticated loopback HTTP (`974b3b9`, `c78072a`)
  - Bounded HTTP framing on loopback (`4f725c4`)
  - Bounded local translation jobs (`38ce6d7`)
  - Local model identity verification & native `argv` launch (`e66e0f5`)
  - External backend deadlines & output bounds (`3f71d2d`)
  - Atomic training checkpoint publishing (`a8ae6dc`)
  - `ImageStudio` alignment & valid BMP dimensions (`55a9107`)
  - SHA-pinned GitHub Actions CI + native tool interface tests (`4d7c7aa`)

---

## 1. Execution Phases to `v5.0.0` Stable

### Phase 0 — Branch Consolidation & Baseline Verification
- [x] Fast-forward `codex/v5-foundations` to `codex/v5-jobs` (`4d7c7aa`).
- [ ] Run `windows-tests` build + CTest + native Python tool tests (`test_rest_framing.py`, `test_stdio.py`, `test_training_checkpoint.py`, `test_image_studio.py`, `test_manifest.py`, `test_process_adapter.py`).
- [ ] Run contract gates (`check-secrets.ps1`, `check-openapi.ps1`, `check-doc-consistency.ps1`, `check-shader-coverage.ps1`, `test-wasm.mjs`).

### Phase 1 — Version `5.0.0` & Core V5 Foundations (Waves 1–2)
- [ ] Bump version to `5.0.0` across `CMakeLists.txt`, `python/pyproject.toml`, `include/hcsuda/hcsuda_version.h`, `installer/`, `docs/release/sbom.json`.
- [ ] Verify Vulkan memory pressure / OOM cap & descriptor-pool bounds in `test_vulkan.cpp`.
- [ ] Verify C ABI v1, 25 built-in kernels, HCSIR/HCS-PIR verifier & GLSL/SPIR-V lowering, `hcsport` 13 CUDA source forms + PTX subset.
- [ ] Verify REST v1 + OpenAPI + MCP dual-era conformance (`test_stdio.py`, `test_sdk.py`, `test_rest_framing.py`).

### Phase 2 — Model Vault & Local LLM Qualification (Wave 3)
- [ ] Verify `qwen2.5-1.5b-instruct-q4_k_m.manifest.json` via `verify_model_manifest.py` against local GGUF.
- [ ] Run real `hcsinfer llm` on Radeon 680M (Vulkan via `llama-cli.exe`) and CPU (`--cpu`), recording real tokens/s and bounded memory.
- [ ] Verify `HddRamStreamBuffer` (`stream-quant` F16/Q8_0/Q4_0) and `hcsgguf --tensors`.

### Phase 3 — Multimodal V5.1–V5.4 Completion (Waves 4–6)
- [ ] **V5.1/V5.2 (Image Studio):** `ImageStudio` Auto-Fit, 2×/4× upscaling & Lightroom grading, `hcsinfer image` + `test_image_studio.cpp` / `test_image_studio.py`.
- [ ] **V5.3 (Video Pipeline):** Bounded frame-chunked video pipeline validation & UMA budget throttling tests (`hcsinfer video` / `Wan2.1-T2V-1.3B-Q3_K_S.gguf` probe/validation).
- [ ] **V5.4 (Training & J-Space):** `train-scratch`, `autoresearch`, atomic checkpoints (`test_training_checkpoint.py`), `JSpaceProjector` & GGUF tensor editor (`test_v3_jspace_and_gguf_editor.cpp`).

### Phase 4 — Real Benchmarks & Proof Screenshots
- [ ] Run `hcsbench --device 0 --reps 25 --warmup 5 --json` on Radeon 680M vs Ryzen 7 7735HS CPU AVX2; store baseline JSON in `benchmarks/baselines/radeon680m-2026-12-01-v5.json`.
- [ ] Capture real proof screenshots (no mockups):
  - `docs/screenshots/ui-dashboard.png` (live local Control Center served by `hcsbridge-rest.exe` on Radeon 680M)
  - `docs/screenshots/studio-upscale-2x.png` / `.bmp` (real `hcsinfer image-studio` proof)
  - `docs/screenshots/webgpu-studio.png` (standalone Vercel WebGPU/WASM demo if live)

### Phase 5 — V5 Installer EXE, Python Wheels & Full Profile Matrix (Waves 8–9)
- [ ] Build `artifacts/HCSUDA-Setup-x64.exe` + `.sha256` + `docs/release/sbom.json`.
- [ ] Run `scripts/check-artifact.ps1`, `tests/installer/test_installer.ps1`, `tests/installer/test_upgrade.ps1`, `tests/installer/test_cross_version_upgrade.ps1`.
- [ ] Build & verify Python wheel `artifacts/wheels/hcsuda-5.0.0-py3-none-any.whl` (`tests/python/test_hcsuda_py.py`).
- [ ] Verify all CMake presets: `windows-tests`, `windows-cpu-only`, `windows-validation`, `windows-release`, `windows-analyze`.

### Phase 6 — Documentation Overhaul, `README.md`, Cloud CI & GitHub Release `v5.0.0`
- [ ] Update `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/KNOWN_LIMITATIONS.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/release/RELEASE_NOTES.md`, `docs/release/RELEASE_CHECKLIST.md`, `CITATION.cff`, and **`README.md`** (last, 100% matching measured outputs).
- [ ] Pass `check-doc-consistency.ps1`, `check-openapi.ps1`, `check-secrets.ps1`, `check-shader-coverage.ps1`, `test_doc_consistency.ps1`.
- [ ] Merge `codex/v5-foundations` → `main` and push to `origin/main`.
- [ ] Wait for GitHub Actions `CI` and `Python Wheels (Cross-Platform)` to finish **100% green** in the cloud.
- [ ] Create annotated tag `v5.0.0` and GitHub Release `v5.0.0` with `HCSUDA-Setup-x64.exe`, `.sha256`, `hcsuda-5.0.0-py3-none-any.whl`, and `sbom.json`.

---

*Made with love by HCSMedia & timfromhcs.*
