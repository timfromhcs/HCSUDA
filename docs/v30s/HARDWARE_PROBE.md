# V30S Hardware Probe — measured 2026-12-14 (read-only)

Commands: `Get-CimInstance Win32_Processor/PhysicalMemory/VideoController/LogicalDisk/OperatingSystem/PageFileUsage`, `nvidia-smi`, `vulkaninfo --summary`, tool `--version` sweep.

| Item | Measured value |
|---|---|
| CPU | Intel Xeon E5-1620 0 @ 3.60 GHz, 4 cores / 8 logical, Socket CPU0 |
| RAM | 15.93 GiB total (6× Micron DDR3-1600: 2+4+2+4+2+2 GiB); ~8.1 GiB free at probe time |
| Pagefile | C:\pagefile.sys 4608 MiB allocated, peak 67 MiB |
| GPU display | NVIDIA Quadro P400, 2048 MiB, WDDM, driver 582.78, Vulkan 1.4.312, conformance 1.4.1.3 (only Vulkan device listed) |
| GPU compute | NVIDIA Tesla P4, 7680 MiB, TCC, cc 6.1 (historical probe docs/v11.3), 27 °C idle — NOT a Vulkan device in vulkaninfo |
| Virtual display | Parsec Virtual Display Adapter 0.45.0.0 |
| Disk C: | SSD P3-256, 237.3 GiB, 78.9 GiB free |
| Disk D: | HDD WD10EZEX, 931.5 GiB, 851.5 GiB free |
| OS | Windows 11 Pro for Workstations, 10.0.26200, x64 |
| Tools | CMake 4.4.4; Git 2.55; gh 2.106.1 (timfromhcs); Python 3.11.9 (no torch in default env) + 3.14.7 shim; cargo/rustc 1.100.1; Node 26.15/npm 11.21; ninja NOT in PATH (linux preset CI-only); Vulkan SDK 1.4.363 |

Budget consequence (plan §3.4): 9B Q4_K_M weights alone ≈5.24 GiB + KV/workspace/runtime
on 15.93 GiB RAM / 2 GiB P400 VRAM ⇒ B-007 halt stands. 0.8B consented weights
(models/dQwen3.5-0.8B-Base present) are the only real-weight path.
AVX2 presence on E5-1620 (Sandy Bridge-EP) must not be assumed — README AVX2 badges
are claims to verify, not facts (V30-013).
