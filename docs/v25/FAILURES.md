# V25.3 Failures / blockers — append-only

> **Rule:** `SKIP` is never `PASS`. Every entry has command, exit code and missing input. Max three materially different repairs, then blocker + independent safe work.

## F-V25-000 — inherited B-007 (OPEN, no retry authorised)

- **Command (old machine):** `llama-cli.exe -m models\Qwen3.5-9B-abliterated-Q4_K_M.gguf … -ngl 99`
- **Exit code:** none (OOM protection crashed the PC).
- **Rule:** Vulkan full-model/9B stays halted; CUDA gets its own capped preflight; never `-ngl 99`.

## F-V25-001 — inherited B-006 (OPEN, infrastructure)

- DiffusionLLM `test_slurm_launcher_has_valid_bash_syntax` on Windows/WSL, exit 127. 81 passed / 1 failed; not relabelled.

## F-V25-002 — inherited B-001 (STALE, evidence conflict)

- Claim "no teacher/student artifact local" conflicts with `docs/dlm/MODEL_CONTRACT.md` (`downloaded:true`). Resolution package D-006; history preserved.

## F-V25-003 — inherited B-002 (SUPERSEDED)

- Old `.part` remains on old machine; gitignored; never delete user models; not in Git/installer.

## F-V25-004 — no full toolchain on this PC (PARTIAL repair)

- Commands: `nvcc --version`, `cmake --version`, `rustc --version` initially CommandNotFoundException.
- Repair 1: winget CMake 4.4.4 → **installed** (E-025).
- Repair 2: winget MSVC BuildTools 17.14.46 with `--override` → installer exit **1602**, user is not administrator.
- Repair 3: not attempted (would require elevation/owner action).
- **BLOCKER:** `TOOLCHAIN_MISSING` — native C++ build cannot run without MSVC. Recorded as `SKIP`, never `PASS`. Python gates and wheel remain available.

## F-V25-005 — release drift (OPEN, Hard Gate)

- GitHub latest `v10.1.0` (2026-12-04); README/version manifest `v10.2.0-rc.3`; local tag `v10.2.0-rc.3` at `167f00f`, no tag on HEAD (E-027/E-028).
- **Resolution:** REL-005 publishes a new release from the current tree with explicit notes; README updated to the published tag (X-007/X-008).

## F-V25-006 — thermal risk on Tesla P4 (MITIGATED, not waived)

- P4 is fanless; external reports of 91 °C throttle (Round 6, `upstream-reported`).
- **Control:** `THERMAL_GUARD` at ≥ 80 °C in `hcsdllm` preflight; unit-tested (E-022). No long CUDA run without temperature evidence.

## F-V25-007 — cloud release target (OPEN until deployment)

- v10.1.0 notes name `https://hcsuda-webgpu-demo.vercel.app` as a cloud artifact; Vercel project `prj_sj7sURiAN6jSKyagjjWOIor9eBV9` found.
- **Rule:** report `requires_user_action` if deployment cannot be completed; never claim a cloud deployment that did not happen.

*Made with love by HCSMedia & timfromhcs.*