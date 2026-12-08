# V21 Evidence Index (2026-12-07)

| Item | Evidence | Location |
|---|---|---|
| V21 masterplan (3 research rounds) | Sources + retrieval dates + decisions | `docs/v21/V21_MASTERPLAN.md` |
| ZLUDA interop decision | ADR-V21-001, no code, opt-in lane | `docs/v9/ADR-V21-001-zluda-interop.md` |
| Closed-format legal gate | Three-wall clean-room protocol, owner table (empty) | `docs/v21/V21_CLOSED_FORMAT_PROTOCOL.md` |
| `dequant_q8_0_f32` | exact vs CPU oracle, unit tests, manifest | `tests/fixtures/kernels/dequant_q8_0_f32.manifest.json`, `test_kernels_extra.cpp` |
| `dequant_f16_f32` | bit-exact f16 widening test | `tests/fixtures/kernels/dequant_f16_f32.manifest.json` |
| `gemv_q8_0_f32` | oracle test + bench row 256x1024 **0.218 ms** verified | `tests/fixtures/kernels/gemv_q8_0_f32.manifest.json`, `hcsbench --json` |
| `gemv_f16_f32` | oracle test incl. odd-tail rows | `tests/fixtures/kernels/gemv_f16_f32.manifest.json` |
| Hardware profile / fit | live 680M UMA probe (usable 5.1 GiB), 6 classes tested | `tests/unit/test_hardware_profile.cpp` |
| HF catalog / download | offline selftest + fail-closed live probes | `scripts/hcs_hf_catalog.py`, `tests/api/test_rest_framing.py` (45/45) |
| Mobile `/gguf` catalog | `APK_BUILD_PASS` 157,689,052 B | `artifacts/SHWTY-Mobile-v10.1.0.apk` |
| Readiness audit | G0–G13 table, A1–A3 visible | `docs/v21/V21_READINESS_AUDIT.md` |
| rc.3 release | tag `v10.2.0-rc.3` @ `167f00f`, CI success `47933791470`, digest-verified download-backs (Vulkan `9069cfdf…`, CPU `b3e0a4d3…`, wheel `d90fd020…`) | GitHub Releases |
| Benchmarks | `benchmarks/baselines/radeon680m-2026-12-07-v10rc3.json`, `ryzen7735hs-cpu-2026-12-07-v10rc3.json` (30 raw samples/row) | `BENCH_TABLE_PASS rows=8` |
| CI green streak | success on `7fb38f4`, `e7f4c1e`, `d4c1aba`, `72dd91d`, `a6e6d5e`, `4b63e92`, `167f00f` | GitHub Actions |
| `gemv_q8_0_f32` re-measured | 256x1024 **0.193 ms** verified | `hcsbench --json` |
| `gemv_f16_f32` bench | 256x1024 **0.439 ms** verified | `hcsbench --json` |
| `dequant_q8_0_f32` re-measured | n=1Mi **0.180 ms** verified | `hcsbench --json` |
| `dequant_f16_f32` bench | n=1Mi **0.218 ms** verified | `hcsbench --json` |
| `/api/v1/kernels` + Studio table | OpenAPI 46 paths, live 46/46, unit auth/content test, 5/5 UI suites, embedded-UI check, screenshot | `docs/screenshots/v13/studio-kernel-registry-1280x900.png` |
| Program-path compatibility | `dequant_q8_0` + `gemv_q8_0` dispatch via generic `hcsProgramCreateSpirv`/`hcsKernelFromProgram` vs CPU oracle | `tests/unit/test_ir_vulkan.cpp` |
| chipStar oracle (pinned, deferred) | v1.3.0 MIT verified; LLVM 18-20 prerequisite vs host 21 — honest blocked note | `docs/research/SOTA_CUDA_CLONE_LANDSCAPE.md` |
| Mobile selftest gguf probe | catalog probe in `SELFTEST_PASS`, `APK_BUILD_PASS` 157,689,052 B | `artifacts/SHWTY-Mobile-v10.1.0.apk` |
## 2026-12-08: V22 seed scan (GitHub API only — no web claims)

- Method: `gh api search/repositories` (tracked, reproducible queries). No websearch available
  in this session; anything unverifiable stays out of the plan.
- Signals: `razoring/diffusion.gguf` (diffusion weights in GGUF container — matches the V21
  GGUF-reader investment), `aurora`-style pure-compute Vulkan rasterizer ICDs, Pythonic Vulkan
  kernel packages (`vkcascade`).
- V22 candidate work items (to be specified in a V22 masterplan before implementation):
  1. Diffusion-in-GGUF reader extension (map UNet/VAE tensors from the same container).
  2. Pythonic kernel surface on top of `/api/v1/kernels` registry.
  3. Vulkan 1.4 pure-compute feature adoption behind capability gates.
- Status: scan only; nothing implemented or claimed from this pass.
| V21.1a/b split GEMV | `gemv_q8_0_split_f32` 256x1024 ks=32 **0.146 ms verified** in hcsbench (25.7% faster than simple 0.197 ms); A/B probe 0.114 vs 0.200 ms (1.75x); tuning matrix kSplits 4/8/16/32 → plateau 0.135, best 0.1205 | `tests/fixtures/kernels/gemv_q8_0_split_f32.manifest.json`, `tests/unit/test_kernels_extra.cpp`, `hcsbench --json` |