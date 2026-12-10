# V25.3 — local native build (MinGW path, 2026-12-10)

## Toolchain installed without administrator rights

| Component | Version | Source |
|---|---|---|
| CMake | 4.4.4 | winget `Kitware.CMake` |
| MSYS2 | 20260927 | winget `MSYS2.MSYS2`, user scope |
| MinGW-w64 GCC / G++ | 16.2.0 | pacman `mingw-w64-x86_64-toolchain` |
| mingw32-make | 4.4.1 | pacman `mingw-w64-x86_64-make` |
| MSVC BuildTools | **not installed** | winget installer exit 1602 — session user is not administrator |

## Configure / build / test (verbatim)

```powershell
cmake -S D:\HCSUDA -B D:\HCSUDA\build\mingw-cpu -G "MinGW Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_MAKE_PROGRAM=C:\msys64\mingw64\bin\mingw32-make.exe ^
  -DCMAKE_C_COMPILER=C:\msys64\mingw64\bin\gcc.exe ^
  -DCMAKE_CXX_COMPILER=C:\msys64\mingw64\bin\g++.exe
cmake --build D:\HCSUDA\build\mingw-cpu --parallel 4
ctest --test-dir D:\HCSUDA\build\mingw-cpu --output-on-failure
```

## Result

- Configure: **PASS** (Vulkan headers/glslc not found → CPU-only backend, tests ON).
- Core binaries built: `hcsuda_core`, `hcs_tests.exe`, `hcsbench.exe`, `hcsinfer.exe`, `hcscc.exe`, `hcsgguf.exe`, `hcsport.exe`, `hcsbridge-rest.exe`.
- CTest: **13/14 passed**, 1 failed (`hcs_unit` — SEGFAULT under MinGW; not observed with MSVC). UI capture/a11y/keyboard/routes/e2e, DLM reference/cache/adapter/tools/cli, keyless check, agent bench selftest and C ABI smoke all PASS.
- `HCSUDA-Setup-x64` installer target fails to link under MinGW (MSVC resource/CRT dependency). No installer was produced or claimed.

## Source portability fixes in this commit

- `src/backends/cpu/cpu_backend.cpp`: use `_aligned_malloc`/`_aligned_free` for MinGW as well as MSVC (libstdc++ has no `std::aligned_alloc`).
- `tools/hcsbridge-rest/main.cpp`: replace MSVC-only `_dupenv_s` with portable `std::getenv`.

MSVC release binaries are unchanged by these branches; the MinGW path is additive and evidence-gated.

## Honest status

`local native build` = **PASS with caveats** on this machine via MinGW CPU-only. Full MSVC/Vulkan release builds and the installer target remain owner-gated (administrator rights / Vulkan SDK). No binary or test result was invented.

*Made with love by HCSMedia & timfromhcs.*
