# v13 FAILURES / blockers (append-only)

| ID | Status | Command / source | Missing input | Rule |
|---|---|---|---|---|
| F-V13-001 | OPEN | diffusion LoRA train skeleton `python scripts\hcs_train.py --selftest` PASS; real training not run | GPU >= 18 GiB not available (P4 = 8 GiB); no dataset, no owner consent | no fake training, `TRAIN_BLOCKED` |
| F-V13-002 | OPEN | `python scripts\hcs_convert.py --selftest` PASS; real GGUF/ONNX conversion not run | model download consent + disk budget + toolchain (`optimum`, ORT, MNNConvert) | fixture only, `CONVERT_FIXTURE` |
| F-V13-003 | OPEN | Mobile overhaul design in `DESIGN.md`; no APK rebuild in v13 wave | Android SDK build + device QA; Google Drive OAuth credentials | `MOBILE_BLOCKED` with reason |
| F-V13-004 | OPEN | Studio EXE deep-link/tray/auto-update not wired in C++ | Windows resources/icon set + MSVC resource compile + owner design approval | `DESIGN_BLOCKED`, no fake EXE |
| F-V13-005 | OPEN | `Get-AuthenticodeSignature` on installers | SignPath OSS certificate + owner approval per release | A1_OPEN + SHA256, never self-signed |
| F-V13-006 | OPEN | Web search/browser/files connectors in Mobile | API keys (Exa/Tavily/Brave), OAuth, device QA | Allow/Ask/Deny default ask, no bundled keys |
| F-V13-007 | OPEN | abliterated models | explicit owner request + isolated, network-free environment + held-out judge | v13 does not load/deploy them |
| F-V13-008 | OPEN | clean-VM install (A2), physical Intel/NVIDIA QA (A3) | VM/host and hardware | owner gates |

Repair bound: three materially different attempts, then blocker + independent safe work. `SKIP` never `PASS`.
