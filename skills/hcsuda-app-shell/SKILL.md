---
name: hcsuda-app-shell
description: Operate the SHWTY Mobile app-private shell (/shell echo, pwd, ls, cat), install the signed APK in the Android VM, read on-device proofs and run local inference benchmarks. The shell is app-private, not official Termux and not root.
---

# SHWTY Mobile app-private shell

Use this skill for on-device work in the Android VM (`hcsuda_v26`).

## Discovery (metadata only, ~100 tokens)

- Allowlist: `echo`, `pwd`, `ls`, `cat` only; 3 s timeout; 16 KiB output cap; cwd under `getFilesDir()`.
- Label: "app-private shell (not Termux)". No PTY, no `pkg`, no `/data/data/com.termux`, no external Termux app, no root.

## Body

1. Build: `powershell -File scripts/build_android_apk.ps1` (headless aapt2 → javac → d8 → zipalign → apksigner; JBR 25 via `JAVA_HOME`; debug-signed only).
2. Install: `adb install -r artifacts/SHWTY-Mobile-v17.0.0.apk`.
3. Verify: launch with `--es selftest 1`, then `adb exec-out run-as com.hcsuda.shwty cat files/selftest.json` and confirm `shell.ok == true`.
4. Benchmarks report prefill/decode separately, cold and hot, with thermal state; never a single tok/s headline.
5. The 5.38 GiB Qwen3.5 GGUF install stays consent-gated; no 9B Vulkan full-model run (B-007).

## Resources on demand

- `docs/v30/EVIDENCE_INDEX.md` — build, install and selftest evidence.
- `AGENTS_HCSUDA_V29.md` §15/§16 — ADR-007 shell options and ADR-008 mobile build contract.
- `docs/v30/ASSET_CONSENT.md` — asset digests and quarantined bootstrap.
