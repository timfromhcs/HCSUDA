# V26 Evidence index — commands, exit codes, UTC

> Legend: all commands were executed in `D:\HCSUDA` with PowerShell 5.1. `PATH` prelude where noted:
> `$env:PATH = "C:\msys64\mingw64\bin;" + $env:PATH`. No invented hashes, counts or exit codes.

## Git / state (2026-12-10T17:03Z)

| # | Command | Result |
|---|---|---|
| E-01 | `git status --short --branch` | `## build/mingw-portability...origin/main`, `?? .venv-cuda-pascal/`, `?? dist/` |
| E-02 | `git rev-parse HEAD; git rev-parse origin/main; git rev-parse main` | `51ba2d9…`, `51ba2d9…`, `120d10e…` |
| E-03 | `git branch -vv` | local `main [origin/main: behind 30]`; `feat/v25-cuda-self-healing-loop 3949cdb` divergent |
| E-04 | `git diff --stat main...HEAD` | 85 files / 4808 insertions — **irrelevant**, stale local ref; correct target is `origin/main` |
| E-05 | `git diff --check` | EXIT=0 |

## Toolchain (2026-12-10T17:05Z)

| # | Command | Result |
|---|---|---|
| E-06 | `cmake --version`, `ctest --version` | 4.4.4 / 4.4.4 |
| E-07 | `python --version` | 3.11.9 |
| E-08 | `Get-Command cl, rustc, cargo` | not found in current PATH |
| E-09 | `Test-Path C:\msys64\mingw64\bin\{gcc,mingw32-make,gdb}.exe` | True / True / True |

## FIX-001 — MinGW SIGSEGV (2026-12-10T17:20Z)

| # | Command | Result |
|---|---|---|
| E-10 | `$env:PATH=…; & D:\HCSUDA\build\mingw-cpu\hcs_tests.exe` (before fix) | `RUN rest_v11_inference_contract_is_truthful`, EXIT=`-1073741819` (0xC0000005) |
| E-11 | `gdb -batch -ex run -ex "bt 25" --args …hcs_tests.exe` | `SIGSEGV in strlen`, `findOnPath(char const*)`, `resolveAdapter(...)`, `handleRequest(...)`, `test_rest_v11_inference_contract_is_truthful()` |
| E-12 | `cmake --build build\mingw-cpu --target hcs_tests --parallel 4` | EXIT=0 after patch |
| E-13 | `$env:PATH=…; & …hcs_tests.exe` (after fix) | `279 tests passed, 4 skipped, 0 failed (283 selected)`, EXIT=0 |
| E-14 | `ctest --test-dir build\mingw-cpu -R hcs_dlm_vulkan -V` | initial `Not Run` because `hcsdlm.exe` had not been built by the targeted build, not a CMake defect |
| E-15 | `cmake --build build\mingw-cpu --parallel 4` (before FIX-003) | EXIT=2, `undefined reference to 'WinMain'` in `HCSUDA-Setup-x64.exe` |
| E-16 | `cmake --build build\mingw-cpu --parallel 4` (after FIX-003) | EXIT=0, all targets including installer built |
| E-17 | `ctest --test-dir build\mingw-cpu --output-on-failure` | `100% tests passed out of 15`, EXIT=0, 29.05 s |
| E-18 | `git diff --check` after all edits | EXIT=0 |
| E-19 | `python scripts/check_bench_table.py` (before / after README table regeneration) | EXIT=1 `README.md does not contain the generated benchmark header` → EXIT=0 `BENCH_TABLE_PASS rows=8` |
| E-20 | `powershell -File scripts/check-artifact.ps1 -Exe build/mingw-cpu/HCSUDA-Setup-x64.exe` | `ARTIFACT_PASS sha256=c4864900033e674e bytes=7900574 imports_checked=False`, EXIT=0; default path `artifacts/HCSUDA-Setup-x64.exe` absent |
| E-21 | `sdkmanager "build-tools;35.0.1" "emulator" "system-images;android-35;default;x86_64"` + `avdmanager create avd -n hcsuda_v26 ...` | build-tools, emulator 37.3.10 and Android 35 x86_64 image installed; AVD created |
| E-22 | `emulator.exe -avd hcsuda_v26 -no-window -no-snapshot -gpu swiftshader_indirect -no-boot-anim` | WHPX operational, `sys.boot_completed=1`, `ro.build.version.sdk=35`, `wm size=1080x2400` |
| E-23 | `adb shell screencap -p /sdcard/...` + `adb pull ... docs/screenshots/v26/...` | `android-vm-boot-1080x2400.png` 1,347,200 B; `android-vm-settings-1080x2400.png` 141,601 B |
| E-24 | Playwright `setViewportSize` 390x844 / 1280x800 + `page.screenshot` | `studio-mobile-390x844.png` 90,714 B; `studio-desktop-1280x800.png` 183,470 B |
| E-25 | `hcsbench --json --device {0,1} --reps 30 --warmup 5` | 24 rows each; P400 24/24 verified, Xeon CPU 18/24 verified; raw UTF-8 JSON in `benchmarks/baselines/*2026-12-10-v26.json` |

## Patch summary (exact files)

| File | Change | Reason |
|---|---|---|
| `src/api/rest/rest_server.cpp` | `findOnPath` null/empty guard; `resolveAdapter` takes `const char* const*, size_t` instead of a temporary `initializer_list`; call site uses a stable `const char* const candidates[1]` | MinGW dangling backing array from ternary `initializer_list`; E-10/E-11 |
| `tools/hcsuda_setup/main.cpp` | `WinMain` shim under `__MINGW32__` forwarding to `wWinMain` | MinGW CRT expects ANSI `WinMain`; E-15/E-16 |

## External research (primary sources, upstream-reported, never HCSUDA-measured)

| Source | Fact used |
|---|---|
| arXiv 2609.20751 + HF `UT-IFML/dQwen3.5-0.8B-Base` + `AntonXue/dQwen` | hybrid 3:1 GDN/attention DLM; attention-only bidirectional; Apache-2.0; requires torch 2.7.1+cu128 / transformers>=5.13 / Triton CUDA → not directly usable on Pascal |
| llama.cpp PR #19468/#19504/#14644/#14771/#20455 + `examples/diffusion/README.md` | Qwen3.5 AR supported; diffusion CLI supports Dream/LLaDA/RND1; no published dQwen3.5 diffusion GGUF path; Vulkan fused-GDN gap upstream-reported |
| PyTorch #157517 + NVIDIA CUDA 12.9 notes + wheel analyses | Pascal cu126 window 2.6.0–2.14.1; cu128/CUDA 13 remove sm_60/61; P4 fanless thermals |

*Made with love by HCSMedia & timfromhcs.*
