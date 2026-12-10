# v11.2 — native MSVC build and pipeline-cache fix (2026-12-10)

## Toolchain (newly available)

| Component | Version | Evidence |
|---|---|---|
| MSVC BuildTools | 17.14.46, MSVC `14.44.35207`, `cl.exe` Hostx64/x64 | winget install exit 0 after retry with `--override "--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --quiet --wait --norestart"` (earlier exit 1602 without `--norestart`) |
| CMake | 4.4.4 | winget |
| Vulkan SDK | 1.4.363.0, `glslc.exe` in `C:\VulkanSDK\1.4.363.0\Bin` | winget install exit 0; `VULKAN_SDK` env set for build |
| llama.cpp (probe) | b13095 Vulkan build | `winget install ggml.llamacpp`; Vulkan sees only Quadro P400, Tesla P4 (TCC) not exposed |

## Bug fixed — `vulkan_pipeline_cache_persists_across_contexts`

- **Symptom:** `hcs_unit` failed only on the Vulkan preset (`test_vulkan.cpp:476 found=0`), CPU preset passed 14/14.
- **Root cause (measured):** driver returned `vkGetPipelineCacheData` size **6790 bytes** (`VK_SUCCESS`), but `savePipelineCache()` rejected any size with `size % 4 != 0`. Vulkan pipeline-cache data is opaque; 4-byte alignment is not required.
- **Fix:** removed the `% 4` guard in `src/backends/vulkan/vk_backend.cpp`; cache data is wrapped in our own `CacheHeader` with explicit `dataBytes`, so arbitrary opaque sizes are safe.
- **Diagnostics removed** after confirmation; no debug code remains.

## Builds and tests (verbatim results)

| Preset | Configure | Build | CTest |
|---|---|---|---|
| `windows-cpu-only` | PASS, Vulkan OFF, tests ON | PASS, binaries + `HCSUDA-Setup-x64.exe` | **14/14, 100 %**, exit 0 |
| `windows-release` | PASS, Vulkan ON, tests ON | PASS, binaries + `HCSUDA-Setup-x64.exe` | **15/15, 100 %**, exit 0 |

`hcs_unit` reports `281 registered` tests; after the fix the full Vulkan CTest suite is green.

## Artifacts (SHA-256)

| File | Bytes | SHA-256 |
|---|---|---|
| `HCSUDA-v11.0.1-Setup-x64-CPU.exe` | 2437632 | `594a1934bf42506008d96dcf3375e285e8c3bb2e5892665f1083862a78f3ae41` |
| `HCSUDA-v11.0.1-Setup-x64-Vulkan.exe` | 3466752 | `59b50a07c89abf9564e1d9f8487984ff7ecde88cd19fb78167486c958dbdf3db` |
| `hcsuda-11.0.1-py3-none-any.whl` | 5489 | `4b71f74a9909cdcb232caa638c0856f6499640719fb5eed4c77c679c45730f0e` |

Installers remain **unsigned** (A1); no Authenticode claim.

## Still honestly open

- CUDA toolkit / torch / real P4 GPU lane: not installed (would need separate admin-approved setup); no CUDA benchmark or parity claim.
- Cross-backend model parity: still NOT RUN without an approved model download.
- Studio canvas wiring and `hcsbridge-rest` role unification: unchanged from `docs/v11/W5_W6_W7_BACKLOG.md` (now feasible with MSVC, but not in this patch).

*Made with love by HCSMedia & timfromhcs.*
