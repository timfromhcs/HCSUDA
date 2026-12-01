# Test evidence

## Baseline 592fe65655d537fb8c626ee48156524d96ee9d68, 2026-12-01

- Windows 11 Pro build 26200, Ryzen 7 7735HS, AMD Radeon Graphics, Windows driver `32.0.21043.12001`. CMake 4.4.0, MSVC 19.44.35228.0, Windows SDK 10.0.26100.0, Vulkan SDK 1.4.357.0 and Node 22.23.1.
- [Hosted CI run 46534137958](https://github.com/timfromhcs/HCSUDA/actions/runs/46534137958): nine successful jobs, including the Linux CPU job. The exact baseline has no wheel workflow run in `gh run list --commit`.
- Local clean-profile commands: `cmake --preset <profile> --fresh`, `cmake --build --preset <profile> --clean-first --parallel 4`, `ctest --preset <profile> --output-on-failure -V`. Per-phase logs are in `logs/v5-baseline/`. Analyze uses the build only.
- Local contract commands `powershell -NoProfile -File scripts/<check>.ps1`: document consistency (published 212/212 count), OpenAPI (12 paths, 8 required), secrets (246 tracked files), RC artifact (1,718,784 bytes, SHA prefix `21000b45af3ba0fb`, imports checked), shader coverage (25/25). Each exited 0. `node webgpu-demo/test-wasm.mjs`: 21 kernels, exit 0.
- A1: current-user certificate store returned zero signing certificates. A2: local VM enumeration with `Get-VM` returned an access error. A3: Windows device inventory showed the AMD device and a virtual display adapter. The clean-VM and Intel/NVIDIA Vulkan release tests require separate environments.
- Windows Vulkan and Vulkan validation each reported 212 test invocations, 0 failures, 2 explicit symlink skips and 2/2 CTest targets. CPU-only reported 208 invocations, 0 failures, 16 explicit skips and 2/2 targets. The baseline runner includes skips in its invocation count. Validation logs confirm the layer was enabled.
- `hcsdoctor --json`: Vulkan API 1.4.315, device ID 5761, PCI vendor ID 4098, Vulkan-encoded driver version 8388961 and 25 registered kernels.
- Built an unsigned baseline installer into `logs/v5-baseline/installer-smoke/artifacts/` from the clean `windows-tests` build. SHA-256 `BE47FA0FADEA3445B5D55C502253AE29E7C693BCB1599EAAE0639F83FA383D44`, 8,295,936 bytes. The local artifact checker reported `imports_checked=True`.
- The baseline native EXE installed and reinstalled into isolated per-user directories on the reference OS. The installed `hcsdoctor --json` succeeded. Uninstall removed the executable and Start Menu shortcut, kept the model-directory sentinel, and left the SHA-256 of the system Vulkan loader unchanged. This covers the reference OS smoke test. Clean-VM and cross-version verification for the final candidate remain open.
- `windows-release`: configure/build and CTest 2/2; 212 invocations including 2 skips. `windows-analyze`: configure/build exited 0 with no MSVC warnings in the captured output.
- Ubuntu under WSL: fresh archive of the exact baseline, CMake 4.2.3, Ninja 1.13.2, GCC 15.2.0. `cmake --preset linux-cpu && cmake --build --preset linux-cpu --parallel 4 && ctest --preset linux-cpu --output-on-failure -V` exited 0. CTest 1/1; 208 invocations, 15 explicit skips, with additional tests returning early on unavailable Vulkan.
- [Hosted Windows tests job](https://github.com/timfromhcs/HCSUDA/actions/runs/46534137958/job/142255492616) printed that Vulkan headers or glslc were absent and configured the CPU backend. Local Windows hardware evidence is recorded separately above.

## Runtime hardening — 3d291bab09843a467b17b929947967270a1ea76e

- Used the same hardware and toolchain and rebuilt via `cmake --build --preset <profile> --parallel 4`. `ctest --preset <profile> --output-on-failure -V`. `windows-tests`, `windows-release`, and `windows-validation` each passed 213 tests and skipped 2 Windows symlink cases, CTest 2/2. Validation enabled `VK_LAYER_VALIDATE_SYNC=1` and `VK_LAYER_SYNCVAL_SUBMIT_TIME_VALIDATION=1`; the log contained no validation errors or synchronization hazards.
- `windows-cpu-only` passed 183 tests and skipped 27, CTest 2/2. `windows-analyze` build exited 0 with no MSVC warnings in the log.
- Ubuntu under WSL: fresh archive of the commit, CTest 1/1, 185 passed and 25 skipped using GCC 15.2.0. Compilation and tests exited 0. Logs: `logs/v5-verification/final/`.
- Native installer staged from the runtime slice, SHA-256 `85F79D5E6E443E79B0F190C6946C76F3F4E51D58F1CAE3F291CF8BFEB17EDFAD`, 8,323,584 bytes. The release artifact checker verified checksums and imports for the new build and the published `v3.0.0-rc.2` upgrade source.
- `tests/installer/test_cross_version_upgrade.ps1` succeeded in a redirected per-user profile on the reference OS. The sentinel survived upgrade and uninstall, the installed binaries were removed and the system loader hash was identical.
- Reference-host performance sample: `hcsbench --device 0 --reps 25 --warmup 5 --size 262144 --mat 128 --json`, 18/18 verified rows on each commit. JSON files with medians and p10/p90 are under `logs/v5-verification/benchmark/`. One paired sample is insufficient for an optimization claim.

## MCP and existing inference adapter smoke

- `974b3b9`: `python tests/mcp/test_stdio.py build/windows-tests/RelWithDebInfo/hcsbridge-mcp.exe` passed legacy frame limits, modern discovery, tools and error fixtures. `test_sdk.py` passed SDK 1.27.2 legacy and SDK 2.3.0 auto-selection of both eras. SDK installation was isolated under the ignored logs directory.
- `a071e62`: forced the real MCP cache TTL to change temporarily in the core archive, rebuilt the target, verified the updated response, restored the source byte-for-byte, and verified the restored response after rebuilding. This exercised the nonincremental link fix with both code revisions.
- Existing external adapter: `hcsinfer llm --model <SmolLM2-135M-Q4_K_M.gguf> --prompt "Complete the phrase in English: The capital of France is" --max-tokens 12 --ctx 256` with `--ngl 99` and `--cpu`. Existing llama.cpp build 12128 at `d7b289683`, SHA-256 for the model verified against the inventory. Both requests produced text and exited 0. Neither output correctly completed the phrase. Treat this as a process/generation smoke test, with CPU and requested Vulkan settings, and keep inference quality and actual layer-offload accounting open.
