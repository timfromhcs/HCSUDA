# AGENTS_HCSUDA_V29 — Termux Mobile Agent, Agentic Studio, Trained Diffusion Runtime, Hardened v17.0.0

> **Owner / Attribution:** HCSMedia & `timfromhcs`.
> **Status:** active proposed engineering contract. It becomes executable when the GOAL in §14 is set.
> **Created:** 2026-12-10T22:35Z. **Base repository:** `D:\HCSUDA`, published stable `v16.0.2` @ `73774cb`, current `main` includes docs/V28.1 follow-ups `08fe43d` → `5b32996`.
> **Trigger:** Owner request 2026-12-10T22:19Z — Termux in APK, ChatGPT-like but agentic UI with tools, custom trained diffusion LLM for the app, Hugging Face models + in-app download, skills and MCPs, Termux per-hand control and preinstalled skills/MCPs, everything benchmarked, Desktop app at Codex App level with different logos and better backend, better compile, all versions new, new README with no stale claims, visual QA screenshots, Android VM tests, downloads allowed, web search first, then plan, then autonomous execution.
> **Authority:** Owner → `AGENTS.md` rules → this plan → `docs/STATUS_CURRENT.md` (published truth) → `docs/v29/*` (current ledger) → V28/V27 archives. Chat history is never truth.
> **Execution:** one bounded package at a time, three evidence-backed repairs per failure, then a precise blocker. `SKIP` is never `PASS`. No invented hash, count, benchmark, training loss, model quality or CI status. No self-declared stability before the final gates.

---

## 0. Executive summary — honest starting point

The desktop side already has a real loopback REST bridge (`hcsbridge-rest`), an embedded Studio SPA, 12 read-only MCP tools, a bounded HF downloader with `.part`/range-resume, a local agent-bench suite, and V28.1 visual/CUDA/benchmark audits. It is **not** a Codex-class app: the "agent stream" in `rest_server.cpp` is a deterministic string generator, there are no conversation threads, tool cards, approvals, plan viewer, worktree isolation, skills registry, live MCP client, or true chunked SSE (`await r.text()` with `Content-Length`).

The Android side is a Java widget app (`com.hcsuda.shwty`, minSdk 24, target 35) using ONNX Runtime `model_int8.onnx` (SmolLM2-135M-int8), local tools (`calc`, `rsi`, `train`, `image`, `web`, `/selftest`, `/gguf`) and an install dialog for the 5.38 GiB Qwen3.5-9B GGUF. There is **no** Termux, PTY, JNI module, foreground service, Compose/WebView, NDK project, Gradle project, or current APK/AAR/model asset in the tree. SDK 35, build-tools 35.0.1, platform-tools 37.0.3, cmdline-tools 22.0, emulator 37.3.10, API-35 x86_64 image, AVD `hcsuda_v26`, JBR 25.0.4.1 and Android Studio are locally available. NDK is not installed; Gradle distribution is not found.

Web research (three waves) establishes the realistic outer bounds:
- **Termux** is a Linux-environment app with bootstrap packages; embedding it requires a pinned bootstrap, app-private rootfs, PTY, bounded process spawn and no root. The official `Termux:API` plugin is a separate app with exported intents; reproducing it inside HCSUDA must be labelled a local bridge, not the official plugin.
- **Agentic UI** best practice: progressive-disclosure skills (`SKILL.md` name/description loaded first), tool-call cards with arguments/results, explicit Allow/Ask/Deny approval, plan/worktree/diff panes, streaming chunks and resumable context. Codex App's differentiator is orchestration: project threads, isolated worktrees, visual diff review, scheduled tasks, shared MCP config.
- **Mobile inference** best practice: in-process llama.cpp through JNI with `arm64-v8a`, `GGML_NATIVE=OFF`, `GGML_CPU_ALL_VARIANTS=ON`, `GGML_BACKEND_DL=ON`, KleidiAI, `useLegacyPackaging=true`, `DownloadManager` for GGUF, mmap not heap, `n_threads` limited to big cores, thermal-headroom adaptation, pp/tg reported separately, cold vs hot benchmarks.
- **HF download** best practice: `hf_hub_download`/`hf` CLI with pinned `revision`, `--include` for a single quant, `--local-dir`, `--dry-run`, SHA-256 when available, `.part` resume and `HF_HUB_OFFLINE=1` for cached loads.

This plan therefore separates **real product work** from **non-claims**: a tiny synthetic diffusion training runtime can be trained on CPU, but no frontier model is trained here; a Termux-like app-private shell can be built and tested in the AVD, but it is not the official Termux app unless the official bootstrap is actually embedded and verified; a local agentic Studio can reach Codex-level *workflows*, but it remains HCSMedia's own branding and local-first backend.

---

## 1. Web research wave 1 — Termux and Android shell integration

| Source / finding | Decision |
|---|---|
| Termux bootstrap packages are distributed as versioned bootstrap archives; a terminal emulator requires PTY, termios, signal and size handling | V29 will pin one bootstrap archive with repo/file/size/licence/revision/digest and extract it to app-private `files/`; no auto-download at first launch |
| `Termux:API` is a separate app with exported broadcasts for clipboard, SMS, sensors, notifications, camera, etc.; callers need explicit permissions and there is no root requirement | Implement `HcsTermuxBridge` with a **bounded allowlist** of local intents (clipboard, toast, notification, battery, share); label it "Termux-compatible bridge", not official Termux:API |
| Android 12+ background-start restrictions; foreground service + notification required for long shell sessions | Add `FOREGROUND_SERVICE`, `POST_NOTIFICATIONS`, a persistent notification and explicit start/stop controls |
| Android app-private `getFilesDir()` and `DownloadManager` are the safe storage path; no `/system`, no global env, no root | All bootstrap/model files in app-private storage; no system DLL/env changes (AGENTS rule 7) |
| Termux builds llama.cpp via `apt install git cmake libandroid-spawn`; prebuilt Android arm64 llama.cpp binaries exist for device tests | Use prebuilt arm64 binaries over `adb` for benchmark proof; do not claim an embedded llama.cpp JNI unless NDK build succeeds |

## 2. Web research wave 2 — agentic UI, skills, MCP

| Source / finding | Decision |
|---|---|
| Agent Skills spec: directory with `SKILL.md`, YAML `name`/`description`, progressive disclosure (~100 tokens metadata → <5000 token body → resources on demand) | Create `skills/` registry with validated `SKILL.md` files and a discovery endpoint; preinstalled Termux/HCSUDA skills |
| Codex/ChatGPT skills activation: explicit `@`/`$skill` and implicit match on description; descriptions carry routing | Add explicit skill picker and description-based routing in Studio; test trigger queries |
| MCP Apps / Apps SDK: tool results can render UI; use approval, sandboxed UI, no arbitrary remote HTML | Tool cards render structured JSON, never remote HTML; no cloud MCP by default |
| Codex App features: parallel project threads, isolated worktrees, diff pane, Handoff, scheduled tasks, shared MCP config, permissions Ask/Approve/Full | Studio gets threads, worktree selector, plan/diff cards, approval sheet, scheduled-task list and MCP registry — local only |
| Real streaming requires incremental chunks, `EventSource`/`ReadableStream`, `AbortController` | Replace buffered SSE + `await r.text()` with chunked transfer and `ReadableStream` reader; add Stop/Regenerate |
| Approval must show exact effect, files, network and rollback | `ToolCall.authorize()` becomes a real UI sheet; no `window.confirm` for destructive actions |

## 3. Web research wave 3 — mobile inference, HF, benchmarking, desktop parity

| Source / finding | Decision |
|---|---|
| llama.cpp Android NDK: `arm64-v8a`, `ANDROID_PLATFORM=android-28`, `GGML_NATIVE=OFF`, `GGML_OPENMP=OFF`, `GGML_LLAMAFILE=OFF`, `LLAMA_OPENSSL=OFF`, KleidiAI on arm64 | Document as build contract; attempt NDK install via `sdkmanager` and build if time/toolchain allow; otherwise record `TOOLCHAIN_BLOCKED` |
| `GGML_CPU_ALL_VARIANTS=ON` + `GGML_BACKEND_DL=ON` + `useLegacyPackaging=true` are required for runtime-selected kernels; without legacy packaging no backends load | Put these in `docs/v30/BUILD_PROFILE.md`; verify with `aapt`/`adb` if built |
| HF: `hf download <repo> <file> --include "*Q4_K_M*.gguf" --local-dir`, `revision`, `--dry-run`, `.part` resume, `HF_HUB_OFFLINE=1` | Fix current REST/UI SHA drift: pass `revision`, `sha256` and `confirm`; add Cancel; token never in argv |
| Mobile benchmark: pp/tg separate, repeats ± stddev, cold vs hot, thermal headroom, mmap RSS, model size/quant | `docs/v30/MOBILE_BENCHMARKS.md` with raw JSON; never a single tok/s headline |
| Thermal throttling can cut sustained throughput 40–80 % after minutes | Add thermal governor to app: nominal/fair/serious/critical → delay/throttle/stop; record state with each benchmark |
| 4 GB phones: 0.6B Q6_K ~15 tok/s empty, ~11 tok/s at 768 ctx; app latency separate from tok/s | Set mobile default to sub-1B GGUF; no 9B model in app by default; 9B install remains consent-gated and never auto-run |
| Codex App is orchestration, not IDE replacement: threads, worktrees, review, skills, automations | Desktop parity target is workflow parity with own branding/logo, not cloning OpenAI assets |

## 4. Repository truth and current gaps

### 4.1 Android app (`android/shwty-mobile/**`)

- Pure Java 8 widget UI, no Compose/WebView/Kotlin/NDK/PTY/service. `AndroidManifest.xml:3-26`: package `com.hcsuda.shwty`, minSdk 24, target 35, `INTERNET`/`ACCESS_NETWORK_STATE`/`RECORD_AUDIO`, `debuggable=true`, `usesCleartextTraffic=true`, one exported MainActivity.
- `LocalEngine.java`: ONNX Runtime, SmolLM2-135M-int8, 384-token context, 72 max new tokens. `LocalTools.java`: calc/rsi/train/image/web; `train` has `weight_update:false`; `image` is procedural, not a diffusion model.
- `MainActivity.java:205-290`: install dialog shows repo/file/5.38 GiB/Apache-2.0/SHA-256 but **no revision**; does not switch the bundled chat model.
- `LocalGgufCatalog.java`: read-only GGUF header/tensor catalogue, no weights.
- `scripts/build_android_apk.ps1`: headless aapt2 → javac → d8 → jar → `fix_apk_zip.py` → zipalign → apksigner; hardcoded v10.2.0-rc.3 filename vs `--version-name 10.1.0`; fails without `artifacts/android-models` and AAR.
- No APK/AAR/model under `D:\HCSUDA`; `artifacts/` is gitignored.

### 4.2 Desktop / backend

- Studio: 9 tabs, i18n, theme/density, KPI/telemetry, shader canvas, self-test; embedded in REST via `ui_page.cpp:41-50`.
- Agent IDE: SSE endpoint builds the entire body into a string with `Content-Length`; client `await r.text()`; deterministic keyword-generated text (`rest_server.cpp:2134-2331`); raw tool JSON in `<pre>`.
- MCP: 12 read-only tools in `mcp_server.cpp:221-255`; `rea_mcp` has 5 mutating tools with allowlist; Studio shows a static table, no `tools/list`/`tools/call` from chat.
- HF downloader: real `.part`/range/resume/disk-bound/atomic rename, but REST/UI do not pass revision or SHA-256, no cancel button, token passed on command line in `download_jobs.cpp:264-266`. This is an honesty gap to fix.
- `hcsdllm`: loopback fixture server, `synthetic:true`, `supported:false`, `promoted:false`, 20/20 selftest. No real model backend.
- V28.1 audits exist and are current as of `08fe43d`; README/SSOT are reconciled to v16.0.2.

### 4.3 Toolchain

| Available | Missing |
|---|---|
| SDK 35 / build-tools 35.0.1 / platform-tools 37.0.3 / cmdline-tools 22.0 / emulator 37.3.10 / API-35 x86_64 image / AVD `hcsuda_v26` / JBR 25.0.4.1 / Android Studio / MinGW GCC / CMake 4.4.4 / Python 3.11.9 / Rust GNU 1.100.1 | Android NDK, Gradle distribution, debug keystore (script creates it), model/AAR assets, current APK, preinstalled Termux bootstrap |

Downloads are explicitly authorised by the Owner, but every artefact must be recorded with repo, file, size, licence, revision and digest before use; no weights in Git, no `.part` in Git.

---

## 5. Failure taxonomy additions

`TERMUX_BOOTSTRAP_MISSING`, `PTY_UNVERIFIED`, `FOREGROUND_SERVICE_MISSING`, `NDK_MISSING`, `GRADLE_MISSING`, `MODEL_ASSET_MISSING`, `REVISION_MISSING`, `SHA_CLAIM_UNBACKED`, `TOKEN_IN_ARGV`, `SSE_BUFFERED`, `APPROVAL_MISSING`, `SKILLS_REGISTRY_MISSING`, `MCP_CLIENT_MISSING`, `WORKTREE_MISSING`, `THERMAL_UNPROVEN`, `APK_UNSIGNED`, `AVD_ONLY`, `PHYSICAL_QA_OWNER`, `MODEL_QUALITY_UNPROVEN`.

Repair policy: three distinct evidence-backed attempts, then blocker. No system DLL/root/driver/pagefile change, no OOM force, no 9B Vulkan full run (B-007).

---

## 6. Work packages V29-000 … V29-040

| ID | Package | Gate |
|---|---|---|
| V29-000 | Create ledger `docs/v30/{STATUS,EVIDENCE_INDEX,FAILURES,DECISIONS,GATES,RELEASE}.md` | files exist |
| V29-001 | Install/verify toolchain: Android NDK via sdkmanager, Gradle distribution, JBR path, AVD boot | `sdkmanager --list_installed`, `gradle --version`, `adb devices` |
| V29-002 | Pin and download Android assets: ONNX model/tokenizer/AAR (existing pinned rev) + optional small GGUF; record consent manifest with size/licence/revision/digest | files exist + hashes |
| V29-003 | Pin and download Termux bootstrap archive; extract to app-private test dir; verify with `adb shell ls` | bootstrap present, digest checked |
| V29-004 | Implement `HcsTermuxBridge` (bounded process spawn, PTY, allowlisted Termux:API-like intents, foreground service) in Java/JNI where needed | `adb shell` proves `echo`/`pwd`/`ls` inside app-private rootfs |
| V29-005 | Add Termux skills/MCP preinstall pack: `SKILL.md` registry + MCP tool manifest, discovery endpoint | selftest validates frontmatter and tools |
| V29-006 | Fix HF download honesty: send `revision` + `sha256`, verify digest, add Cancel button, remove token from argv | REST/UI contract test green |
| V29-007 | Agentic Desktop shell: conversations, tool cards, Allow/Ask/Deny sheet, plan viewer, worktree/diff card, Stop/Regenerate, true chunked SSE | UI contract + screenshots |
| V29-008 | Skills/MCP client in Studio: dynamic `tools/list`, skill picker, local-only execution policy | MCP contract test + UI proof |
| V29-009 | Branding: own logo/favicon/social preview variants, explicitly not OpenAI assets | brand gate + visual proof |
| V29-010 | Mobile diffusion runtime: tiny trained synthetic adapter with checkpoint digest; integrate app tool call (no pretrained model claim) | training proof + app tool test |
| V29-011 | Build signed debug APK with v17.0.0 identity; install in AVD; screenshot app shell/chat/Termux/model download | `aapt dump badging`, `adb install`, screenshots |
| V29-012 | Benchmarks: mobile pp/tg or ONNX tokens/s, cold/hot, thermal state, raw JSON | `docs/v30/MOBILE_BENCHMARKS.md` |
| V29-013 | README/docs full rewrite to v17.0.0 with no stale claims; visual QA refresh | doc gates green |
| V29-014 | Full local + hosted gates, version bump, release, cloud, commit, push | G1–G12 |
| V29-015 | Final handoff report with owner blockers | goal_report |

---

## 7. Hard gates

| Gate | Requirement | Evidence |
|---|---|---|
| G1 | Toolchain: NDK/Gradle/AVD verified or precise blocker | commands + versions |
| G2 | All downloaded assets have consent manifest with repo/file/size/licence/revision/digest | manifest + hashes |
| G3 | Termux-like shell works in AVD inside app-private rootfs; no root/system change | `adb logcat`/screenshot |
| G4 | Foreground service + notification + bounded process spawn | manifest + run proof |
| G5 | HF download passes revision/SHA/cancel/token-not-argv contract | test output |
| G6 | Desktop agentic shell: threads, tool cards, approval, plan, stream, stop/regenerate | UI test + screenshots |
| G7 | Skills/MCP registry with progressive disclosure and local-only policy | selftest + tools/list proof |
| G8 | Trained synthetic diffusion adapter with digest; no model-quality claim | training proof |
| G9 | APK builds and installs in AVD with v17.0.0 identity and screenshots | badging + adb + PNGs |
| G10 | Mobile benchmarks raw, cold/hot, thermal, non-comparable | JSON + doc |
| G11 | Docs/README/visual QA honest and version-consistent | doc gates + grep |
| G12 | Release v17.0.0, assets + SHA256SUMS, main/tag, cloud alias HTTP 200, rollback | API + fetch |
| G13 | Owner blockers recorded: A1/A2/A3, B-007, R-03, Q-NEW-01, social-preview, physical QA | docs sampling |

No release before G9/G10/G11; no cloud claim before G12; no "stable" before G13.

---

## 8. Loop discipline

Observe → classify → one package → hypothesis → minimal reversible diff → focused test → full gates → record UTC/command/exit → reflect → three-repair bound → safe switch → two-plane check → non-regression → repeat until DoD/precise blocker. Rails: no model download without consent manifest, no weights/`.part` in Git, no root/system DLL/pagefile/driver change, no cloud training, no token in argv, no `SKIP→PASS`, no self-promotion, no published tag move.

---

## 9. Checkpoint format

UTC/local/tz · branch/HEAD/origin/main/tag · active package · files changed · commands verbatim incl. env prelude · exit codes · test counts · asset manifest (repo/file/size/licence/revision/digest) · APK badging/hash · AVD state/screenshots · benchmark raw paths · release/cloud IDs · blockers · next single action.

Ledger: `docs/v30/*.md`.

---

## 10. Definition of Done

- [ ] NDK/Gradle/AVD toolchain established or precisely blocked.
- [ ] Termux-like app-private shell with PTY and foreground service demonstrably runs in AVD.
- [ ] HF downloader passes revision/SHA/cancel/no-token-in-argv contract.
- [ ] Studio has agentic threads/tool-cards/approval/plan/worktree/stream/stop and dynamic skills/MCP.
- [ ] Tiny synthetic diffusion adapter trained with digest, no pretrained-model claim.
- [ ] v17.0.0 APK builds, installs and is screenshotted in AVD.
- [ ] Mobile benchmarks raw with cold/hot and thermal state.
- [ ] README/docs/visual QA reconciled to v17.0.0.
- [ ] Release, main, cloud, rollback verified; owner blockers visible.

## 11. Non-claims

No official Termux app embedded unless its exact bootstrap is verified; no Termux:API official plugin claimed; no root access; no frontier/custom production diffusion LLM trained; no 9B/Vulkan full-model run; no physical phone QA; no hosted SWE-bench score; no OpenAI/Codex asset copying; no Authenticode; no self-declared stable beyond published evidence.

---

## 12. Appendix — research-source index

- llama.cpp `docs/build.md` + `docs/android.md`: Android NDK flags, KleidiAI, Termux build, prebuilt arm64 binaries.
- Agent Skills spec / OpenAI Codex build-skills / Strands AgentSkills: SKILL.md frontmatter, progressive disclosure, explicit/implicit invocation.
- MCP Apps / Apps SDK / agentic UI 2026: tool-result cards, approval, sandboxed rendering.
- Codex App comparisons (learn.chatgpt.com docs via third-party summaries): threads, worktrees, diff, Handoff, skills, automations, permissions.
- HF `hf_hub_download`/`hf download` docs: revision, include patterns, local-dir, dry-run, offline mode.
- Mobile benchmark sources: llama-bench pp/tg methodology, thermal throttling studies, Galaxy A05s/Firebase Test Lab data, MLC-LLM Android.
- Termux bootstrap/Termux:API docs: app-private rootfs, exported intents, Android background limits.

---

## 13. Appendix — repository evidence index

`android/shwty-mobile/AndroidManifest.xml:3-26` · `MainActivity.java:108-170,205-290,298-377,405-505,651-769` · `LocalEngine.java:24-170` · `LocalTools.java:28-194` · `LocalGgufCatalog.java:10-97` · `scripts/build_android_apk.ps1:6-119` · `scripts/download_android_assets.py:7-34` · `src/api/rest/studio/{index.html:102-146,app.js:766-832}` · `src/api/rest/rest_server.cpp:2134-2331` · `src/api/mcp/mcp_server.cpp:221-255,738-807` · `src/service/download_jobs.cpp:251-344` · `tools/hcsdllm/server.py:88-119,403-416` · `tools/hcsagent/core.py:17-79` · `tools/agent_bench/**` · `docs/v28/{UI_UX_AUDIT,VISUAL_QA,HARDWARE_PROFILE,CUDA_COMPATIBILITY,BENCHMARKS,RELEASE_CHECKLIST,UNSUPPORTED_CATALOGUE}.md` · `docs/STATUS_CURRENT.md` · `docs/PROOFS.md`.

---

## 14. Former GOAL section (moved)

The GOAL block was moved to §17 after amendment A1 was inserted. This heading is retained only to keep historical references stable; it has no operative text.

---

## 15. Amendment A1 — web-research correction and error review (2026-12-11T12:55Z)

This amendment supersedes conflicting text in §§1–6, 8 and the current `docs/v30/*` checkpoint. Evidence: web research wave 4 (§16) and the local verification commands recorded in `docs/v30/EVIDENCE_INDEX.md`.

### 15.1 Confirmed factual errors in the inherited plan/ledger

| ID | Error | Evidence | Correction |
|---|---|---|---|
| E-01 | `docs/v30/STATUS.md` says "next: install NDK/Gradle, boot AVD" while `ASSET_CONSENT.md` claims NDK/Gradle installed | NDK `29.0.14206865` present, AVD `hcsuda_v26` present, no Gradle found anywhere | STATUS rewritten; NDK/AVD/JBR verified, `GRADLE_MISSING` reopened |
| E-02 | Bootstrap manifest 32,979,540 B / `4a4cb1ac…` vs actual 23,092,115 B / `9285d3d7…` | `Get-FileHash` on `artifacts/termux-bootstrap/bootstrap-x86_64.zip` | Row quarantined; V29-004 cannot use it until a digest matches an official release |
| E-03 | Gradle "installed to temp" | no `gradle*` directory in `C:\Gradle`, `D:\Gradle`, `.gradle` or Temp; no wrapper in repo | re-download with consent manifest or use the Android Studio bundled Gradle |
| E-04 | PATH `java` is `1.8.0_502` | `java -version` | use `C:\Program Files\Android\Android Studio\jbr` (25.0.4.1) via `JAVA_HOME` in every build command |
| E-05 | §3 llama.cpp flags omit `BUILD_SHARED_LIBS=ON` | llama.cpp `ggml/src/CMakeLists.txt`: `GGML_BACKEND_DL requires BUILD_SHARED_LIBS` | add `BUILD_SHARED_LIBS=ON`, `LLAMA_BUILD_COMMON=ON`, CMake 3.31.6, `useLegacyPackaging=true` |
| E-06 | Termux bootstrap "extract to app-private test dir and run" | termux-packages wiki: bootstraps are compiled for `com.termux` / `/data/data/com.termux/files`; Android 10+ W^X blocks exec from `filesDir` | V29-003/-004 revised to options A/B/C below |
| E-07 | Naming collision: contract called V29, ledger `docs/v30/`, while `docs/v29/` is the *previous* V29 ledger | README §V28/V29 | this contract = V29 platform plan, ledger namespace `docs/v30/`; `docs/v29/` stays historical |
| E-08 | G12/§14 imply the agent may publish/tag/push | AGENTS rule 16 | release actions require explicit owner confirmation; no self-declared stable |

### 15.2 Revised Termux work packages (ADR-007)

- **Option C (default, G3):** bounded app-private shell via `ProcessBuilder("/system/bin/sh", "-c", …)` with an allowlist (`echo`, `pwd`, `ls`, `cat`), cwd under `getFilesDir()`, bounded stdout/stderr and timeout. Honest label: **app-private shell**, not Termux. Achievable in the AVD without extra downloads.
- **Option A (owner-gated):** official Termux app plus `com.termux.permission.RUN_COMMAND` (dangerous permission, `allow-external-apps=true`, `<queries>`). No embedding; external app dependency; not silent on first run.
- **Option B (owner-gated):** standalone Termux SDK / proot with `PROOT_LOADER` in `nativeLibraryDir`, rootfs in app-private storage; needs GPL/LGPL review (proot/talloc) and per-ABI rebuild for `com.hcsuda.shwty`; no GPU acceleration.
- V29-003 becomes "verify/quarantine bootstrap + owner choice A/B/C"; V29-004 implements C now, A/B only after an owner ADR.

### 15.3 Corrected mobile build contract (ADR-008)

`ANDROID_ABI=arm64-v8a`, `ANDROID_PLATFORM=android-28`, `CMAKE_TOOLCHAIN_FILE=<NDK>/build/cmake/android.toolchain.cmake`, CMake `3.31.6`, `BUILD_SHARED_LIBS=ON`, `GGML_NATIVE=OFF`, `GGML_OPENMP=OFF`, `GGML_LLAMAFILE=OFF`, `LLAMA_OPENSSL=OFF`, `LLAMA_BUILD_COMMON=ON`, `GGML_BACKEND_DL=ON`, `GGML_CPU_ALL_VARIANTS=ON`, `GGML_CPU_KLEIDIAI=ON` only inside the ALL_VARIANTS build, and `packaging.jniLibs.useLegacyPackaging=true`. NDK pin `29.0.14206865`. Without `BUILD_SHARED_LIBS=ON` configure fails; without legacy packaging no backend `.so` loads. Keep as `docs/v30/BUILD_PROFILE.md`.

### 15.4 Revised gate expectations

G3 = Option-C shell proof in AVD (no Termux claim). G4 = foreground service plus bounded spawn; the phantom-process-killer limitation is documented and **no adb global settings change** is made. G8 is unchanged (synthetic adapter). G12 requires explicit owner confirmation before tag/push/cloud publish; the agent prepares artifacts and records blockers only.

### 15.5 Failure taxonomy additions

`BOOTSTRAP_DIGEST_MISMATCH`, `WXM_EXEC_BLOCKED`, `TERMUX_PATH_BOUND`, `GRADLE_NOT_FOUND`, `JAVA_HOME_MISPIN`, `PHANTOM_PROCESS_LIMIT`, `LICENCE_REVIEW_PENDING`, `RELEASE_OWNER_CONFIRMATION_PENDING`.

## 16. Research wave 4 — sources

- termux/termux-packages wiki "Termux execution environment" and "For maintainers / Bootstraps": bootstraps compiled for the `com.termux` rootfs path; zips shipped as `libtermux-bootstrap.so` under `jniLibs` with `useLegacyPackaging=true`.
- Jobians gist "running-linux-on-android-proot" (2026-08-03): W^X blocks exec from `filesDir`; `PROOT_LOADER` must come from `nativeLibraryDir`; GPL/LGPL proot/talloc obligations.
- ggml-org/llama.cpp `ggml/src/CMakeLists.txt`, `docs/android.md`, discussion #23954, workflow `build-android.yml`: `GGML_BACKEND_DL` requires `BUILD_SHARED_LIBS`; `ALL_VARIANTS` + `BACKEND_DL` are the compatibility/performance pair; KleidiAI belongs inside ALL_VARIANTS; NDK `29.0.14206865`, CMake 3.31.6.
- durableagent Termux startup research: RUN_COMMAND dangerous permission, `allow-external-apps=true`, Android 12+ background-start limits, phantom-process killer.

---

## 17. GOAL — final objective of this plan

> **GOAL (V29, as amended by §15):** Execute this plan on `D:\HCSUDA` until its Definition of Done is met: verify the Android toolchain with explicit consent manifests (NDK/AVD/JBR verified, Gradle reopened), build and test a bounded **app-private shell** (Option C) with foreground service in the Android VM and no Termux claim, quarantine the mismatched bootstrap pending owner choice A/B, fix HF download revision/SHA/cancel/token handling, bring the Desktop Studio to Codex-App-level agentic workflows with own branding and dynamic skills/MCP, train a tiny synthetic diffusion adapter with a digest and no model-quality claim, build/install/screenshot a v17.0.0 APK with the ADR-008 build contract, benchmark mobile inference with cold/hot and thermal evidence, rewrite README/docs/visual QA to v17.0.0 without stale claims, pass G1–G13, **prepare** the release for explicit owner confirmation (no agent tag/push/cloud publish), and report with precise owner-only blockers (A1/A2/A3, B-007, R-03, Q-NEW-01, social-preview upload, physical QA, Termux option A/B licence). No root, no system DLL/env change, no adb global settings change, no 9B/Vulkan full-model run, no cloud training, no self-declared stability beyond verified evidence.

This GOAL block is the terminal section. When this file exists, the controller sets it as the active goal and works one bounded package at a time until the final report. Sections 15–16 supersede conflicting earlier text.

*Made with love by HCSMedia & timfromhcs.*
