# HCSUDA V31 — Android / Qwen Training, Codex-Class IDE, UX, CUDA→Rust and Research Ledger

> Owner / attribution: HCSMedia & `timfromhcs`. Active branch at creation: `feat/v29-platform-lane` @ `3933d75`.
> Supersedes: `AGENTS_HCSUDA_V29.md` (177 lines) and its `docs/v30/*` ledger. V31 is a **new** contract, not a silent amendment: V29 stays as the historical record of the platform lane.
> Published truth: `docs/STATUS_CURRENT.md` (v16.0.2 @ `73774cb`). Development identity: v18.0.0-dev. Never overwrite published truth with development claims.
> Research basis: three websearch rounds and three read-only project subagent audits executed on 2026-12-11; raw findings are summarised in §2 and §3 and must be re-verified before any claim.
> Operating mode: one engineering controller, one active work item, sequential execution, bounded iterations, durable checkpoints, evidence before claims.

---

## 0. Non-negotiable rules (inherited from V29; every one still applies)

1. **Inspect first** — git state, branch, SHA, presets, tests, local diffs, docs, artifacts. Never claim from chat history.
2. **Preserve user work** — no reset, clean, force-push, overwrite or delete of uncommitted work or local models.
3. **Branch only** — reviewable changes, no force push to `main`; release/tag/publish only with explicit owner confirmation.
4. **One active work item** — read-only probes are allowed when safe; writing packages are sequential.
5. **Evidence before claims** — no invented counts, hashes, speeds, training success, proof status or CI status.
6. **Fail closed** — unsupported architecture, tokenizer mismatch, mask leakage, malformed checkpoint, memory budget exceeded, unverified source → structured error.
7. **No machine-risking experiments** — no BIOS, driver, pagefile, system DLL, global env or adb-global settings changes; never force OOM.
8. **No fake CUDA** — user-mode Vulkan/CPU compute and CUDA-source migration only; no CUDA driver/runtime emulation claims.
9. **No second full transformer runtime** — llama.cpp stays the AR teacher engine; HCSUDA owns orchestration, vault, memory planning, APIs, UI, tools, metrics.
10. **No full-model F32 expansion; no UMA double-counting; mmap bytes are not resident RAM.**
11. **Model/data downloads require visible consent** with repo, file, size, licence, revision and digest. Weights, adapters, checkpoints, datasets and `.part` files never enter Git or installers.
12. **No unbounded loops** — bounded repairs, three distinct evidence-backed attempts, then a recorded blocker.
13. **Local-first** — loopback and local-only for training/inference; no cloud training, hosted notebooks, remote inference or data upload without explicit scoped owner approval.
14. **No dead UI** — every stable control has a tested effect. An approval control without a server-side effect gate is forbidden.
15. **External dependencies pinned by exact commit/tag with licence, notice, SBOM and retrieval date.**
16. **Owner controls release exceptions** — agents never self-declare stable.
17. **Research honesty** — a preprint, an unreviewed construction or a machine-checked Lean file is never presented as a settled mathematical fact. "No practical break" must be stated whenever crypto research is mentioned.
18. **Model-quality honesty** — synthetic or fixture training is never presented as a trained DLM or a quality result. Real-weight steps require the actual checkpoint on disk and a matching SHA-256.

## 1. Active halts and hard constraints carried into V31

- **B-007 (2026-12-09T15:59Z):** a Vulkan 9B teacher run with full offload crashed the PC via OOM protection. No Vulkan run loading the 5.63 GB teacher or a full model may be started without a bounded memory plan and explicit owner approval. Tiny bounded kernel tests (`hcsdlm`) remain allowed.
- **Q-NEW-01 / R-03:** inherited open items (external research questions; real `cudaLaunchKernel` parity). They stay open until measured, never silently closed.
- **No tag, push to `main`, GitHub release or cloud deployment** is part of the autonomous V31 execution. A later owner message may authorise a push; until then, all work stays on the feature branch or uncommitted.
- **No 9B model download or load** without a new, explicit consent manifest and a bounded memory plan. Android Qwen work uses the 0.8B student class or synthetic fixtures first.
- **No claim of SHA-256 break, ECDLP break, P-256/secp256k1 compromise, RH proof, VP≠VNP proof or ω=9/4 proof by this project.** Research packages produce pinned, cited status ledgers only.

## 2. Research basis — websearch, three rounds, 2026-12-11

### 2.1 Round 1 — on-device training, Codex design, crypto/proof status

**Mobile training.** `MobileFineTuner` (arXiv 2412.07986, last revised 2025-05-08) demonstrates on-device LoRA fine-tuning for Qwen2.5-0.5B, Llama3.2-1B and Phi-3-mini on Android with memory envelopes reported as 374–1598 MB and per-step times of about 265–1345 ms; it uses aDiff users, some gradients frozen and int4 quantisation, and explicitly reports that training is interactive and local. `MLCOST++` (arXiv 2505.22438) reports on-device fine-tuning for Qwen2.5-0.5B and Llama3.2-1B on Raspberry Pi 5 and an Android phone. `llama.cpp` PR #11116 (2025-12-22) adds CPU LoRA training through `llama.train`, `opt-established`, LoRA rank/alpha and `train-batch`, but notes that Q8_0 embeddings cannot be trained and that end-to-end DPO/SFT is not yet demonstrated. Conclusion: a **bounded** native LoRA micro-step on Android is plausible; a full on-device transformer training stack is not justified by this evidence.

**Codex-class IDE.** Published Codex patterns that matter: threads with a thread selector, tool calls executed against worktrees, a review/diff phase, plan mode, approvals with exact effect, subagent delegation, skills and MCP, plus automations/scheduled tasks. OpenAI's Apps SDK UX principles say "extract, don't port": a few atomic tools with minimal inputs/outputs, support for conversational entry and first-run onboarding. Chat-UI research (Appetite UI 2026-11-13, Designify 2026-10-29, mobileappdesign 2026-08-13) converges on: user messages in bubbles, assistant answers full-width, one composer with send→stop in the same position, separate queued/thinking/tool/streaming/done/failed states, empty state with 3–5 concrete prompts, model selector in the header, multi-line grow-and-scroll composer, ARIA live announcements, keyboard navigation, 44–48 dp tap targets, WCAG AA 4.5:1 text and 3:1 non-text contrast, dark mode following the system.

**Crypto/proofs (status only).** SHA-256 remains collision-resistant; NIST's published status is a 2^128 generic collision bound and no practical collision. A 2025 chosen-prefix collision was for SHA-1, not SHA-2. ECDLP claims from late 2026 (Bochum/MPI, Kaarelson, Zhejiang ePrint 2026/3020) are asymptotic and conditional on an unreviewed OpenAI Boolean-tensor-contraction construction; Galbraith and Menezes state there is no impact on P-256, Ed25519 or secp256k1 at deployed sizes. A parameter-fix paper (ePrint 2026/3145) says the deterministic variant is slower than exhaustive search below astronomically large fields. AI-math: Alpöge/Claude RH proof was community-certified by Lean FRO/Mathlib; Anthropic and OpenAI VP≠VNP proofs are machine-checked but not expert-reviewed; OpenAI's ω=9/4 is only partially formalised and conflicts with another preprint; none was peer-reviewed.

### 2.2 Round 2 — CUDA→Rust, ECDLP details, Lean proof detail

**CUDA→Rust.** `cudarc` (Rust) wraps CUDA driver/runtime APIs with safe abstractions for streams, kernels, cuBLAS/cuRAND/cuSOLVER and NVML; `rust-gpu` compiles Rust to SPIR-V for Vulkan rather than porting CUDA to C++ or CUBIN; the CUDA-to-Rust book treats translation as a manual, careful source migration; Triton-style kernel work (Helion, shaderthon) stays in Python-like DSLs and is not a Rust port. Conclusion: extend the existing C++ oracle + Rust parity crates with **new bounded shapes**, and use CPU-oracle differential tests; do not claim automatic translation of matmul, reductions, atomics or cuBLAS.

**ECDLP detail.** ePrint 2026/3187 gives an expected-time classical algorithm `2^{O(b/(log b)^{1/4})}` using Boolean tensor networks and OpenAI's contraction result, explicitly saying the crossover with Pollard's rho lies far beyond P-256/P-521/Ed25519. ePrint 2026/3145 says the deterministic 2026/3020 algorithm is slower than exhaustive search for every prime `2^20 ≤ p < 2^{2^{2^{524279}}}`, and extends it to all curves only under the same unproven premise. Commentaries (postquantum.com 2026-11-26, Mallory 2026-12-04, onchainbeat 2026-11-27) agree: no practical break, Pollard's rho remains the best practical attack, post-quantum migration continues. Lean verification of 2026/3020 covers reasoning built on the OpenAI premise, not the premise itself.

**Lean/AI math detail.** `anthropics/formal-math` contains `zeta23/` (more than two thirds of zeta zeros simple/on critical line, Lean 4 v4.33.0-rc2), `3sum-apsp/` (3SUM O(n^1.9992), APSP O(n^2.99942), Lean v4.33.1) and `vp-vnp/` (VP≠VNP over every field, ~73k lines, Apache-2.0, README says no human checked the proof). The Alpöge RH proof uses Mathlib's own `RiemannHypothesis` statement, 175,187 modules / ~17.4 M lines, only the three standard axioms, independent kernels nanoda/lean4lean and comparator checks; a compact 76,000-line version also passed. OpenAI's `math` repo holds ~721 manuscripts in 373 families, with withdrawals and revisions recorded; its VP≠VNP, LP, Hirsch, sunflower and ω=9/4 claims have partial or lab-run Lean checks, not expert review.

### 2.3 Round 3 — UX, RSI, app icons

**Chat UX.** Seven parts and five states: header, messages, composer, files plus empty/streaming/error/attachment/finished. Keep the composer fixed in place; send becomes stop while streaming; errors stay editable. User messages are bubbles; assistant answers are full-width because they carry tables, sources and actions. Announce a streamed reply once, not word by word. Empty state must offer 3–5 concrete, task-named prompts. Stop must really stop. Bottom sheets, not centred dialogs, on mobile; 44 pt / 48 dp minimum tap targets; WCAG 2.2 AA baseline; respect OS dark mode rather than an app toggle.

**RSI.** The 2026 survey of 1,250 papers separates bounded self-refinement from open-ended RSI and orders evaluators in a verification hierarchy from formal verifiers to intrinsic self-assessment. The "evaluator dilemma" audit of eight systems shows that a rising internal score can be score-gaming: Karpathy's `autoresearch` overrates edits that merely fit more steps into five minutes; hidden-test feedback was cited 69 times on one task. `AI4AI-Bench` reports mean 0.166 and best 0.250 on a scale where 0.1 is the shipped algorithm and 1.0 the optimum. Harness self-improvement work (ModularRSI, RRSI) succeeds when edits are small, general and validated separately. Conclusion: a local RSI loop must be **harness revision with a frozen evaluator, holdout, provenance, and human promotion**, never self-promotion or a model-quality claim.

**App icons.** Android adaptive icons: 108×108 dp layers, logo inside the central 66 dp safe zone and at least 48 dp, clean edges without masks/shadows, foreground + background + optional monochrome layer for Android 13 themed icons; Google Play store icon is a separate 512×512 32-bit sRGB PNG ≤1024 KB with no baked-in corner radius or drop shadow. Avoid text, photos and thin lines. Contrast: 4.5:1 for text, 3:1 for icons/controls. One icon set and one font family; colour roles, not fixed colours.

## 3. Project audit basis — three read-only subagents, 2026-12-11

### 3.1 Audit A — Android/Qwen training reality

- Real-weight LoRA scripts exist but cannot run: `scripts/hcs_dlm_lora_micro.py:11`, `hcs_dlm_posttrain.py:12`, `hcs_dlm_distill.py:11-13` all require `D:\HCSUDA\models\Qwen3.5-0.8B-Base`, which is absent. `D:\HCSModels` is absent too.
- Synthetic fixtures are honest: `scripts/hcs_dlm_runtime_train.py:38-44,141-142,227-228` marks `synthetic:true`, `promoted:false`; `docs/v28/TRAINING_PROOF.md:3,53-55` says tiny random model, no trained DLM, no pretrained model, no 9B/Vulkan.
- Teacher-logit script `scripts/hcs_dlm_teacher_logits.py:13-19,22-56` uses llama.cpp b13099 CPU top-20 logprobs; the 5.63 GB GGUF and 1.75 GB Safetensors are documented but not on disk (`docs/dlm/MODEL_CONTRACT.md:31,38,54,60`; `docs/dlm/FAILURES.md:19`).
- `LocalEngine.java:24-28,48-68,84-170,189-200` is inference-only SmolLM2-135M-int8; the app's Qwen install dialog (`MainActivity.java:241-266`) is download-only and the local chat engine still uses the bundled ONNX model. `/train` (`LocalTools.java:127-135`) is `weight_update:false, mode:prompt_adapter_demo`.
- Native LoRA code exists: `src/inference/train_adapter/{train_adapter.h:12-74, train_adapter.cpp:188-569}` and QLoRA at `inference_runtime.cpp:1399-1444` (synthetic weights/target), with CTest at `CMakeLists.txt:421-446`.
- CUDA scanner/translator `src/translation/cuda_source/{scanner.cpp:30-49,translator.cpp:139-181,206,252,261-335,363-395}` rejects loops, atomics, cuBLAS/cuDNN and multi-statement kernels; Rust parity crates exist in `crates/hcsuda-{ir,trans,ptx,rt,dlm}`.
- Five gaps: no real weights on disk; no Android Qwen inference or training path; no on-device gradient/checkpoint API; translator cannot port training kernels; evidence/artifact mismatch plus B-007 and debug signing.

### 3.2 Audit B — Codex-class IDE, MCP, skills, RSI

- Studio IDE exists: `src/api/rest/studio/index.html:46,102-155,257-308,361-367`; `app.js:785-796,809-937,1003-1059`; agent stream `rest_server.cpp:2185-2382`.
- **Discrepancy:** E-14 claims true incremental SSE, but the server builds the whole body and `sseResponse()` sets `Content-Length` at `rest_server.cpp:504-512`; no `Transfer-Encoding: chunked` exists. Client-side incremental parsing is real; server-side streaming is not. V31 must fix and re-measure.
- MCP: 12 read-only tools at `mcp_server.cpp:221-256,741-797`; stdio relay `tools/hcsbridge-mcp/main.cpp:1-63`; opt-in HTTP `/mcp` at `rest_server.cpp:1319-1338`; Studio shows a static 12-tool table at `app.js:735-748`; no live `tools/list`/`tools/call`.
- Skills: `skills/*/SKILL.md` and `GET /api/v1/skills` at `rest_server.cpp:989-1033`; Studio never calls it; validator `scripts/check_skills_registry.py:37-65` is outside CTest/CI.
- RSI: `hcs_rsi2.py:239-271` integrity gate; `hcs_rsi_loop.py:62-91,94-100,128-240` bounded traced loop but `safety_ok=False` at 201-205; `/api/v1/rsi/cycle` is a synthetic bounded QLoRA demo with `promoted:false`. No `src/service` RSI service; no `hcsdlm runtime train` subcommand (`tools/hcsdlm/main.cpp:287-309`).
- ADR-009 (`docs/v30/ADR-009.md:11-13`) resolves approval/worktree/plan as not applicable only while all tools are read-only; adding a side-effecting tool is the explicit trigger to implement a server-side gate first.

### 3.3 Audit C — UX, logos, CUDA/Rust, crypto research

- Android UI is code-only: 10 command chips + 4 action chips at `MainActivity.java:159-172`; copy hardcoded in Java; no `strings.xml`, no `res/`, no launcher icon (`AndroidManifest.xml:15,21-29`), no offline guide.
- Palette at `UiKit.java:12-24` (`ACCENT #14E6D0`) diverges from `docs/brand/*.svg` palettes; `docs/v28/UI_UX_AUDIT.md:17` still lists missing monochrome/reversed and 16/32 px icon set.
- Rust workspace and parity crates are mature (`Cargo.toml`, `crates/hcsuda-*`, `docs/architecture/ADR-V19-001.md:4,9`); no active V31 work package; R-03 stays OPEN.
- **Zero** elliptic-curve docs, zero SHA-256 research doc (only `src/model_store/sha256.{h,cpp}`), zero `*.lean` files; Lean appears only as an external cuda-oxide note in `docs/research/SOTA_CUDA_CLONE_LANDSCAPE.md:54,62,67-68`.
- Gates do not cover Android copy/layout, brand assets or research provenance. `docs/v28/UI_UX_AUDIT.md:9` records 3 browser tests SKIP; `tests/android/test_local_chat.ps1:13` still pins `v10.0.0`.

## 4. Scope and non-goals

### 4.1 In scope

1. Real-weight readiness and a bounded Android/Qwen training lane (student class ≤1 B, CPU/NDK or ONNX, explicit consent).
2. A Codex-class Windows Studio: true streamed SSE, server-side tool authorization, side-effecting-tool gate, diff/worktree/plan surfaces backed by real data, live MCP tools/list and skills picker, evidence-gated harness-revision RSI.
3. A simpler Android app with a local offline guide, task-named starter prompts, cleaned chip/layout/composer, accessible texts, system dark mode, and an adaptive/icon set consistent with the brand SVGs.
4. More CUDA→Rust: new bounded shapes against the C++ oracle with byte-identical parity tests; explicit non-support list for training kernels.
5. Research ledgers: elliptic curves, SHA-256, and AI-math Lean-proof status with pinned sources, licences, retrieval dates and explicit "no break / not settled" language.
6. Durable docs, gates, evidence and a v18.0.0-dev identity without touching published v16.0.2.

### 4.2 Out of scope / non-goals

- No SHA-256 collision or preimage break, no ECDLP break, no practical attack on P-256/secp256k1/Curve25519.
- No claim that RH, GRH, VP≠VNP, ω=9/4, Hirsch or any other open math problem is settled by this project.
- No pretrained-quality DLM claim without weights on disk and a real evaluation.
- No 9B Vulkan full-model run; no B-007 violation.
- No automatic CUDA kernel translation for matmul/reductions/cuBLAS/cuDNN; no CUBIN/SASS emulation.
- No push/tag/release/cloud deploy inside the autonomous goal.
- No new remote service, hosted notebook or cloud training.

---

## 5. Work packages — V31-000 → V31-021

One package active at a time. Each ends with build/test evidence, checkpoint, status and a UTC entry in `docs/v31/EVIDENCE_INDEX.md`. `SKIP` is never `PASS`. A package without measured evidence is `PENDING`, never `DONE`.

### V31-000 — Ledger and reconciliation

**Goal.** Create `docs/v31/{STATUS.md,EVIDENCE_INDEX.md,FAILURES.md,DECISIONS.md,GATES.md,CONSENT.md,RESEARCH_SOURCES.md,RELEASE.md}` and reconcile V29/V30 state against this contract. Record branch, HEAD, published truth and every inherited halt.

**Inputs.** `AGENTS_HCSUDA_V29.md`, `docs/v30/*`, `docs/STATUS_CURRENT.md`, git state, three subagent audits (§3).

**Steps.**
1. Capture `git status --short`, `git branch --show-current`, `git rev-parse HEAD`, `git log --oneline -5` verbatim.
2. Copy forward open failures: B-007, Q-NEW-01, R-03, bootstrap quarantine, debug signing, absent weights, SSE discrepancy.
3. Record the exact line/file inventory from §3 as "inherited facts, not re-verified in V31 until each package measures them".
4. Create a package table with all 22 packages and no `DONE` entries.

**Evidence.** commands + exit codes + UTC in EVIDENCE_INDEX; all ledger files created; `git diff --check` clean.

**Gate.** G0 — ledger complete and self-consistent; no invented state.

### V31-001 — Research source ledger and provenance

**Goal.** Turn §2 into a machine-checkable `docs/v31/RESEARCH_SOURCES.md` with one row per source: title, author/org, URL, publication/retrieval date, licence where applicable, claim, verification level, and the exact V31 package that may use it.

**Steps.**
1. Re-open the URLs in §2 with `fetch_fetch` or `webfetch` and record which are reachable; a dead link becomes `SOURCE_UNREACHABLE`, not a deleted fact.
2. Assign verification levels: `COMMUNITY_CERTIFIED` (RH Lean), `MACHINE_CHECKED_LAB_CI` (VP≠VNP), `PARTIAL_LEAN` (ω=9/4, LP, Hirsch), `UNREVIEWED_PREPRINT` (ECDLP papers), `DOCUMENTATION` (Android/MCP/Codex docs), `MEASURED_LOCAL` (subagent audits).
3. For every crypto/math row, add the exact caveat string: "No practical break / not settled; project makes no claim."
4. Hash any downloaded PDF/JSON artefact into `artifacts/research/` (gitignored) and record SHA-256; never commit third-party text.

**Evidence.** source table + fetch exit codes + local SHA-256 values.
**Gate.** G1 — every cited claim has a source row and a verification level; no unsupported claim remains in the plan.

### V31-002 — Consent manifests for new assets

**Goal.** Before any download, add `docs/v31/CONSENT.md` rows for: Qwen3.5-0.8B-Base Safetensors (1,746,942,600 B, LFS `c2b1e5a1…bab6c`, Apache-2.0, revision `dc7cdfe2…`, HF), any Qwen GGUF (revision + LFS + licence), optional ORT mobile training AAR/NDK components, and research PDFs. Each row: repo, file, size, licence, revision, digest, purpose, memory cap, and owner approval state.

**Rules.** No download without a row marked `OWNER_APPROVED`. No weights or `.part` in Git. Teacher 9B GGUF stays `NOT_REQUESTED` unless a new owner decision and a bounded memory plan exist.

**Evidence.** consent table; `git check-ignore` proof for asset paths.
**Gate.** G2 — no asset is fetched without an approved row.

### V31-003 — Real-weight readiness for the 0.8B student

**Goal.** If and only if V31-002 is approved, fetch `Qwen/Qwen3.5-0.8B-Base` via `scripts/hcs_hf_download.py` (revision + SHA-256 pinned, token via stdin), verify SHA-256 and Safetensors tensor inventory with `scripts/hcs_dlm_inventory.py`, and place under `models/Qwen3.5-0.8B-Base/` (gitignored).

**Steps.**
1. Dry-run the URL and digest check without writing.
2. Download with `--sha256` and bounded `--max-bytes`.
3. Inventory: parameter count, tensor table, dtype, tokenizer config; fail closed on mismatch.
4. Re-run the three existing real-weight scripts in `--self-test`/dry mode only: `hcs_dlm_lora_micro.py`, `hcs_dlm_posttrain.py`, `hcs_dlm_distill.py`. Do not claim training success yet.

**Evidence.** exact commands, digest, inventory JSON, exit codes.
**Gate.** G3 — checkpoint present with matching SHA-256, or a precise `WEIGHTS_NOT_AVAILABLE` blocker and all later training packages stay `PENDING`.

### V31-004 — ADR-010: Android Qwen inference lane

**Goal.** Decide, with evidence, how the app can serve Qwen-class inference without breaking memory limits.

**Options.**
- **A — ONNX export of Qwen3.5-0.8B** (int8/uint8), ORT Mobile 1.18.0 already in the APK; bounded sequence length; no teacher; must measure APK/model size and memory.
- **B — llama.cpp Android JNI** using the ADR-008 NDK/CMake contract (`BUILD_SHARED_LIBS=ON`, `GGML_BACKEND_DL=ON`, `GGML_CPU_ALL_VARIANTS=ON`, `LLAMA_BUILD_COMMON=ON`, `useLegacyPackaging=true`, NDK `29.0.14206865`, CMake 3.31.6); CPU only; GGUF pinned by revision and SHA-256.
- **C — keep SmolLM2 ONNX and add Qwen only as a metadata/catalog entry** until A or B is measured.

**Default.** C first (honest metadata), then A if the export fits a 600 MB app-private budget, then B if A fails. Never B with the 9B GGUF under B-007.

**Evidence.** ADR file with measured sizes and memory plan; no build claim.
**Gate.** G4 — ADR accepted with a bounded memory plan.

### V31-005 — Android Qwen metadata and consent UX

**Goal.** Wire `LocalGgufCatalog.java:10-97` into a visible, honest "Model vault" sheet: show repo, revision, file size, licence, SHA-256, `installed: false`, and "chat engine still uses bundled SmolLM2". Reuse the existing consent dialog at `MainActivity.java:241-266` and the downloader at `268-309`.

**Steps.** Add a `Catalog` chip; render read-only metadata; keep install/download behind explicit confirm; never auto-load a model into `LocalEngine` without a verified digest.

**Evidence.** APK screenshot + `selftest.json` flag; no install of a 5.63 GB file.
**Gate.** G5 — metadata visible and honest; no unverified model load.

### V31-006 — Native Android LoRA micro-step bridge

**Goal.** Add a bounded JNI path from the app to the existing native trainer (`src/inference/train_adapter/train_adapter.h:12-74`) for a **synthetic-token, real-or-fixture-weight** embedding/LoRA micro-step with SHA-256 checkpoint, no GPU and no cloud.

**Constraints.** CPU only; max 32 tokens, rank ≤8, one step, 3 s timeout on UI thread; fail closed if no weights; every result JSON carries `synthetic`, `weight_update`, `digest`, `elapsed_ms`, `memory_peak_bytes`; app label must never say "trained model".

**Steps.**
1. Add `android/shwty-mobile/jni/train_bridge.cpp` with `Java_com_hcsuda_shwty_LocalTools_nativeMicroStep` calling `hcs::train::trainNativeLoraSelfTest` or `trainFromScratchRandomInit`.
2. Extend `scripts/build_android_apk.ps1` to compile the bridge with NDK `29.0.14206865` and include `.so` for `arm64-v8a` and `x86_64` only, with `useLegacyPackaging=true`.
3. Expose `/train-native` in `LocalTools.java` and a chip; write proof to `files/native_train.json`.
4. Verify in AVD: digest non-empty, `weight_update:false` for fixture mode, no crash, bounded time.

**Evidence.** NDK build log, APK SHA, AVD proof file, exit codes.
**Gate.** G6 — native micro-step runs in AVD with bounded memory and honest labels.

### V31-007 — Real-weight micro-step (conditional)

**Goal.** Only if G3 passed: repeat V31-006 with the verified 0.8B student weights, one bounded LoRA step on a fixed synthetic token batch, checkpoint digest, and a held-out token-loss delta. Label: `synthetic_batch_real_weights`, `promoted:false`.

**Steps.** Reuse `hcs_dlm_lora_micro.py` logic; record loss before/after, digest, steps, memory; no quality claim; no teacher; no Vulkan.

**Evidence.** JSON proof + digest + before/after values.
**Gate.** G7 — measured real-weight step or explicit blocker; never a quality claim.

### V31-008 — Server-side true SSE

**Goal.** Fix the V29 evidence discrepancy: `rest_server.cpp:2254-2382` must stream events as they are produced instead of buffering into `Content-Length`.

**Steps.**
1. Add a streaming response helper that writes `HTTP/1.1 200 OK`, `Content-Type: text/event-stream`, `Cache-Control: no-store`, `Connection: close` and no `Content-Length`, flushing each SSE frame.
2. Emit `thought`/`tool_call`/`tool_result`/`token`/`rsi`/`done` as they happen; keep the same event schema.
3. Add a test that opens the socket, reads the first event before the stream completes, and asserts no `Content-Length` header.
4. Re-run the Playwright Studio check and save a fresh screenshot.

**Evidence.** raw socket transcript + REST test + screenshot.
**Gate.** G8 — first event arrives before completion; header absent; no regression in OpenAPI 47/47.

### V31-009 — Tool authorization gate (ADR-009 trigger)

**Goal.** Add **one** bounded side-effecting tool so approval becomes real: `hcsuda_write_note` writes a UTF-8 note under a fixed workspace directory, with explicit `path`, `content`, `effect`, `files`, `network: false`, `rollback: delete-created-file`.

**Steps.**
1. Server-side `POST /api/v1/agent/tools/authorize` records a one-shot decision (`allow`/`deny`) keyed by call id, with exact effect rendered from the tool schema.
2. `POST /api/v1/agent/stream` emits `tool_call` with `requires_approval:true`, then blocks that call until authorization is recorded.
3. Studio implements an Allow/Deny sheet showing exact effect, files, network and rollback; both buttons have tested effects.
4. Add CTest + REST framing tests for allow, deny, expiry and path containment (no `..`, fixed root only).

**Evidence.** tests proving deny prevents the write and allow creates exactly one file with a digest; screenshot of the sheet.
**Gate.** G9 — authorization gate measured; no dead controls.

### V31-010 — Diff, worktree and plan surfaces with real data

**Goal.** Make Codex-class surfaces honest by backing them with real local data.

**Steps.**
1. `GET /api/v1/ide/diff` returns a read-only unified diff of tracked working-tree changes (bounded 256 KiB, no mutate).
2. Worktree selector lists Git worktrees by running `git worktree list --porcelain` read-only via a bounded helper; selecting a worktree changes the tree endpoint root, not the repo state.
3. Plan viewer renders the current V31 package table from `docs/v31/STATUS.md` (metadata only) and the RSI cycle plan steps from `/api/v1/rsi/cycle`.
4. Studio panels show these with copy buttons and clear "read-only" labels.

**Evidence.** live REST responses + screenshot + tests.
**Gate.** G10 — every surface shows real data and has no unchecked mutating effect.

### V31-011 — Skills in Studio and CI

**Goal.** Close audit B gap: Studio consumes `GET /api/v1/skills`, offers an explicit skill picker and description-based hint, and the validator becomes a CTest/CI target.

**Steps.**
1. `app.js` fetches skills on IDE tab activation, renders a `<select id="ideSkillSelect">` with `name`/`description`; choosing a skill injects a scoped prompt prefix, never executes skill body.
2. Add `scripts/check_skills_registry.py` to `CMakeLists.txt` as a CTest and to `.github/workflows/ci.yml`.
3. Negative test: a SKILL.md with missing frontmatter fails the validator with exit 2.

**Evidence.** CTest green, fetch response, screenshot.
**Gate.** G11 — skills visible and validated in CI; SKIP never PASS.

### V31-012 — Live MCP tools/list and tools/call in chat

**Goal.** Replace the static 12-tool table at `app.js:735-748` with the real MCP method set over the existing HTTP transport (`MCP-Protocol-Version`, `Mcp-Method`, `Mcp-Name` at `rest_server.cpp:1319-1338`).

**Steps.**
1. Studio calls `tools/list` and renders name/description/input schema from the response.
2. A tool-card action calls `tools/call` for read-only tools only; side-effecting tools route through V31-009 authorization.
3. Keep stdio MCP binary unchanged; add a REST framing test for both headers and both methods.

**Evidence.** live tools/list JSON + screenshot + REST test.
**Gate.** G12 — displayed tools equal server tools; calls measured.

### V31-013 — Evidence-gated harness-revision RSI

**Goal.** Per §2.3, implement a bounded **harness revision** loop, not model self-improvement.

**Constraints.** Frozen evaluator, held-out split, provenance for every revision, small general diffs only, independent safety verdict (`safety_ok` must come from outside the loop), human promotion. No weight updates, no self-promotion, no hidden-score feedback to the proposer.

**Steps.**
1. Add `scripts/hcs_v31_rsi.py` that reads a fixed task set, proposes one bounded change to a prompt/tool/policy file, evaluates on held-out cases, and writes a JSON lineage with `proposed`, `kept`, `reason`, `digest`.
2. Add `--max-revisions 3`, `--max-diff-lines 40`, and a stop on first non-regression failure.
3. Wire a read-only "RSI lineage" table into the Studio Train & RSI panel (`index.html:257-308`, `app.js:1003-1059`).
4. CTest regression with a deterministic fixture; no torch required.

**Evidence.** lineage JSON + CTest + screenshot.
**Gate.** G13 — lineage complete, promotion always `false` for the agent, owner gate visible.

### V31-014 — Android UX: guide, copy, layout

**Goal.** Implement the simpler app from §2.3/§3.3.

**Steps.**
1. Add `res/values/strings.xml` and move all user-facing copy from `MainActivity.java:108-206,241-266,350-405` into resources.
2. Add an **Offline local guide** screen (bottom sheet) with four sections: "What works offline", "Models and consent", "Data never leaves this device", "How to recover". Use task-named prompts, not capability flattery.
3. Reduce 14 chips to a primary set of 4 (`Ask`, `Models`, `Guide`, `Status`) plus an overflow sheet; keep `/shell`, `/train-native`, `/rsi` in overflow with honest labels.
4. Composer: one rounded field, grows to a capped height then scrolls; send becomes stop in the same position; disabled when empty; error keeps the draft; streaming announced once via `contentDescription`/accessibility.
5. Assistant answers full-width with readable line length; user messages as bubbles; code blocks get language label + copy; tables scroll horizontally.
6. Dark mode follows system; one font family; accent roles from `UiKit.java:12-24` only; contrast 4.5:1 text / 3:1 controls; tap targets ≥48 dp; `contentDescription` for every non-TextView control.
7. Update `tests/android/test_local_chat.ps1:13` from `v10.0.0` to the current APK path and add screenshot checks for the guide screen.

**Evidence.** rebuilt APK, AVD screenshots of empty/guide/streaming states, accessibility dump, test log.
**Gate.** G14 — guide present, chips reduced, all copy resources, no dead control, a11y dump clean.

### V31-015 — Adaptive icon and brand consistency

**Goal.** Close audit C gap: real Android launcher icon and consistent brand assets.

**Steps.**
1. Add `android/shwty-mobile/res/mipmap-anydpi-v26/ic_launcher.xml` with foreground/background/monochrome layers; drawables under `res/drawable/` derived from `docs/brand/shwty-mark.svg` at 108 dp canvas, logo 58–60 dp inside the 66 dp safe zone, clean edges, no shadows.
2. Add a 512×512 sRGB PNG store icon under `docs/brand/` with no baked radius/shadow.
3. Add 16/32 px monochrome/reversed variants and a small brand gate script that checks presence, safe-zone metadata and contrast ratios.
4. Align `docs/brand/*.svg` palettes with `UiKit.java:12-24`; if a brand change is needed, present owner-selectable variants instead of self-declaring.

**Evidence.** icon XML + PNG sizes + gate output + launcher screenshot.
**Gate.** G15 — adaptive icon installs, monochrome variant present, contrast measured.

### V31-016 — CUDA→Rust parity expansion

**Goal.** More port coverage without claiming unsupported shapes.

**Steps.**
1. Extend the C++ scanner classification with three **triage-only** shapes: `matmul-loop`, `reduction-atomic`, `cublas-call`, reported as `ManualPort`/`Unsupported` with exact reason strings; keep `"translated":0` unless a real translation is implemented.
2. Add two bounded translator shapes against the C++ oracle: (a) 2-D row-major elementwise with a constant scalar, (b) a fixed-size 32-lane reduction written as a bounded unrolled expression with no atomics. Each must produce byte-identical HCSIR JSON in `crates/hcsuda-trans/tests/parity.rs`.
3. Add a CPU-oracle differential test for each Rust shape (input → Rust output vs C++ oracle output, exact match) under `crates/hcsuda-rt/tests/`.
4. Run `cargo test`, `cargo fmt --check`, `cargo clippy -- -D warnings` and record exact versions.
5. Keep R-03 (`cudaLaunchKernel`) OPEN unless a real parity measurement closes it.

**Evidence.** parity JSON digests, cargo logs, CTest, exact toolchain versions.
**Gate.** G16 — byte-identical parity for every new shape; unsupported list explicit; no fake translation.

### V31-017 — Elliptic-curve and SHA-256 research ledger

**Goal.** Produce `docs/v31/research/ELLIPTIC_CURVE.md` and `SHA256_STATUS.md` with pinned sources and explicit caveats.

**Content requirements.**
- ECDLP: Pollard rho `Θ(√r)` remains the best practical attack; list ePrint 2026/3020, /3145, /3187, Bochum/MPI and Kaarelson preprints with dates and verification levels; record Galbraith/Menezes assessments; state "no practical break of P-256, secp256k1, Ed25519" in the first paragraph.
- SHA-256: FIPS 180-4 construction, generic collision `2^128`, SHA-1 chosen-prefix collision is not SHA-2, NIST status; no collision/preimage claim for SHA-256.
- Include a tiny **local toy** only: a bounded toy finite-field DLP demo and a SHA-256 test-vector check implemented in existing `src/model_store/sha256.cpp` tests; never a real attack on a deployed curve.
- Every source row carries URL, retrieval date (2026-12-11), licence where applicable and a local SHA-256 if a file is cached.

**Evidence.** doc files + source table + tiny test output.
**Gate.** G17 — first paragraph caveat present in both docs; no claim of break; sources pinned.

### V31-018 — AI-math Lean proof tracker

**Goal.** Produce `docs/v31/research/AI_MATH_LEAN.md` tracking the November 2026 claims with verification levels from §2.2/§2.3.

**Rows (status only).** Alpöge/Claude RH + GRH (community-certified, Mathlib statement, 175,187 modules, 3 axioms, independent kernels); compact 76k-line version (checks passed); Anthropic VP≠VNP (~73k lines, lab CI, no human expert check, Apache-2.0); OpenAI VP≠VNP (partial Lean, no expert check); OpenAI LP/Hirsch/sunflower (partial Lean, Kalai blog reaction); ω=9/4 (partial Lean, conflicting preprint); 3SUM/APSP (Lean); zeta23 (Lean). Add "no peer review; project makes no claim" per row.

**Steps.** Re-check each repository URL with fetch; record HTTP status; cache nothing third-party in Git; add a script `scripts/check_research_ledger.py` that validates required columns and the caveat string.

**Evidence.** ledger + fetch statuses + validator output.
**Gate.** G18 — every row has a verification level and caveat; no settled-fact language.

### V31-019 — Documentation and version honesty to v18.0.0-dev

**Goal.** Update README, `docs/STATUS_CURRENT.md` (published truth stays v16.0.2), `docs/v31/*`, screenshots and benchmarks to a consistent development identity.

**Rules.** Keep published v16.0.2 unchanged; mark all v18.0.0 artefacts as development-only; never say "released", "stable", "trained model", "break" or "proved" without the measured evidence and caveats. Keep `check-doc-consistency.ps1`, `check-version-manifest.ps1`, `check-secrets.ps1`, `check-openapi.ps1`, `git diff --check` green.

**Evidence.** gate logs + updated files.
**Gate.** G19 — doc gates green; no stale v17.0.0-only claims left; all research caveats present.

### V31-020 — Full gate run and visual QA

**Goal.** One final measured run: CTest all targets, Python REST framing, Rust cargo test/fmt/clippy, skills validator, research ledger validator, doc/version/secret/openapi gates, AVD selftest + guide + native micro-step screenshots, Studio SSE/tool-authorization/skills screenshots.

**Evidence.** one consolidated `docs/v31/FINAL_GATES.md` with commands, exit codes, counts and UTC.
**Gate.** G20 — every gate PASS or an explicit SKIP/blocked reason; `SKIP` never `PASS`.

### V31-021 — Owner blockers and release preparation

**Goal.** Produce `docs/v31/RELEASE.md` listing exactly what needs owner action: any weight download approval, Termux A/B licence decision, release signing keystore, push/tag/GitHub release/cloud approval, physical arm64 QA, and B-007. No autonomous push, tag or publish.

**Evidence.** release ledger + final report.
**Gate.** G21 — no unauthorised release action; all blockers visible.

## 6. Gate summary

| Gate | Package | Meaning |
|---|---|---|
| G0 | 000 | ledger complete, no invented state |
| G1 | 001 | every cited claim pinned and levelled |
| G2 | 002 | no asset without approved consent |
| G3 | 003 | weights verified or precise blocker |
| G4 | 004 | Android Qwen ADR with memory plan |
| G5 | 005 | model vault honest |
| G6 | 006 | native micro-step bounded in AVD |
| G7 | 007 | real-weight step measured or blocked |
| G8 | 008 | true SSE measured |
| G9 | 009 | tool authorization real, no dead UI |
| G10 | 010 | diff/worktree/plan backed by real data |
| G11 | 011 | skills in Studio and CI |
| G12 | 012 | live MCP tools/list and tools/call |
| G13 | 013 | RSI harness lineage, human promotion |
| G14 | 014 | Android guide, copy, a11y |
| G15 | 015 | adaptive icon and brand gate |
| G16 | 016 | CUDA→Rust byte-identical parity |
| G17 | 017 | crypto caveats and pinned sources |
| G18 | 018 | Lean tracker with verification levels |
| G19 | 019 | docs honest, gates green |
| G20 | 020 | consolidated final measured run |
| G21 | 021 | owner blockers visible, no unauthorised release |

## 7. Failure taxonomy additions

`WEIGHTS_NOT_AVAILABLE`, `CONSENT_NOT_APPROVED`, `MEMORY_PLAN_MISSING`, `SSE_BUFFERED_NOT_STREAMED`, `AUTHORIZATION_GATE_MISSING`, `DEAD_UI_CONTROL`, `WORKTREE_DATA_MISSING`, `SKILL_VALIDATOR_NOT_IN_CI`, `MCP_TOOLS_STATIC`, `RSI_SELF_PROMOTION_BLOCKED`, `ANDROID_COPY_NOT_RESOURCED`, `ADAPTIVE_ICON_MISSING`, `PARITY_NOT_BYTE_IDENTICAL`, `UNSUPPORTED_CUDA_SHAPE`, `RESEARCH_SOURCE_UNREACHABLE`, `PROOF_STATUS_UNVERIFIED`, `STALE_VERSION_CLAIM`, `RELEASE_OWNER_CONFIRMATION_PENDING`, plus inherited `B-007`, `R-03`, `Q-NEW-01`.

## 8. ADRs to write during execution

- **ADR-010** Android Qwen lane (§V31-004): options A/B/C, memory cap, no 9B under B-007.
- **ADR-011** Native Android LoRA bridge: allowed shapes, time/memory caps, honest labels.
- **ADR-012** True SSE response contract: headers, flush points, event schema compatibility.
- **ADR-013** Tool authorization: exact effect/files/network/rollback, one-shot decisions, path containment.
- **ADR-014** RSI as harness revision: frozen evaluator, held-out, human promotion, no self-promotion.
- **ADR-015** Brand/icon system: adaptive layers, safe zone, monochrome, palette roles.
- **ADR-016** CUDA→Rust supported/unsupported shapes and parity rules.

## 9. Durable evidence rules

- Every package appends to `docs/v31/EVIDENCE_INDEX.md`: UTC, verbatim command, workdir, exit code, measured values, hashes, and the file paths of proofs/screenshots.
- Screenshots live under `docs/screenshots/v31/` with names `<package>-<state>.png`; never claim a UI state without one.
- Research files under `docs/v31/research/` carry retrieval dates and caveat strings; cached third-party files live in gitignored `artifacts/research/` only.
- Artifacts (APK, weights, AAR, GGUF, `.part`) stay under gitignored `artifacts/` or `models/`; `git check-ignore` evidence required.
- A package is `DONE` only when its gate is PASS with evidence. Otherwise it is `PENDING`, `BLOCKED`, or `SKIPPED` with a precise reason.

## 10. GOAL — final objective of this plan

> **GOAL (V31):** Execute this plan on `D:\HCSUDA` one bounded package at a time from V31-000 to V31-021. Produce a real-weight-ready Android/Qwen lane with honest synthetic-vs-real labels; a Codex-class Windows Studio with true SSE, server-side tool authorization, live MCP tools and skills, real diff/worktree/plan surfaces and evidence-gated harness-revision RSI; a simpler offline-first Android app with a local guide, resourced copy, accessible layout and a proper adaptive icon; expanded CUDA→Rust parity coverage; and pinned research ledgers for elliptic curves, SHA-256 and AI-math Lean proofs with explicit no-break/no-settled caveats. Keep published v16.0.2 truth intact, mark all v18.0.0 artefacts development-only, and finish with G0–G21 measured in `docs/v31/FINAL_GATES.md` and all owner-only blockers listed in `docs/v31/RELEASE.md`.
>
> Hard limits: never push, tag, publish a GitHub release or deploy to cloud without explicit owner confirmation; no self-declared stable; respect B-007 (no 9B/Vulkan full-model run); no root, system DLL, global env or adb-global settings changes; no weights or `.part` in Git; three evidence-backed repairs per failure then a precise blocker; `SKIP` is never `PASS`; no claim of SHA-256/ECDLP break or settled math proof.

This GOAL block is the terminal section. When this file exists, the controller sets it as the active goal and works one bounded package at a time until the final report.
