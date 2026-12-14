# HCSUDA V32 — Consented Diffusion Loop: Train, Sweep, Benchmark, Publish, Heal

> Owner / attribution: HCSMedia & `timfromhcs`. Active branch at creation: `feat/v29-platform-lane` @ `3933d7585ac60165d32ef82640298f4b8fa73813` with uncommitted V31 work preserved.
> Supersedes: `AGENTS_HCSUDA_V31.md` (443 lines). V31 ledgers stay as the historical platform lane; V32 is a **self-healing loop contract** with a six-part loop definition, state-bound evidence and typed revision contracts.
> Published truth: `docs/STATUS_CURRENT.md` (v16.0.2 @ `73774cb`). Development identity: v19.0.0-dev. Never overwrite published truth with development claims.
> Explicit owner consent (2026-12-11T15:29Z message): download weights, train and benchmark until a good diffusion LLM exists; invoke **all CLI tools** through a bounded tool-call contract; output English **and** German; sweep diffusion steps 64 → 32 → 16 → 8 and keep the step count with good measured quality; push the resulting model to Hugging Face with a description; make all screenshots current and viewable; fix all bugs; improve UI/UX, GUI and installer GUI; search 3 web rounds, run 3 project subagents, write a longer/better self-healing AGENTS.md plan, then execute it autonomously.
> Operating mode: one active work item, sequential execution, bounded iterations, durable checkpoints, evidence before claims, typed revisions, no silent promotion.

---

## 0. Non-negotiable rules

1. Inspect first — git state, branch, SHA, presets, tests, local diffs, docs, artifacts. Never claim from chat history.
2. Preserve user work — no reset, clean, force-push, overwrite or delete of uncommitted work or local models.
3. Branch only; no force push to `main`; no GitHub release/tag/cloud deploy without explicit owner action. The owner's consent covers **model upload to Hugging Face** and this plan's work, not a Git release.
4. One active work item; read-only probes only when safe.
5. Evidence before claims — commands, exit codes, UTC, hashes and screenshots in `docs/v32/EVIDENCE_INDEX.md`. No invented metrics.
6. Fail closed — tokenizer mismatch, malformed checkpoint, missing SHA-256, tool-schema violation, memory cap exceeded → structured error.
7. No machine-risking experiments — no BIOS/driver/pagefile/system-DLL/global-env/adb-global changes; never force OOM.
8. No fake CUDA — user-mode Vulkan/CPU compute and CUDA-source migration only.
9. No second full transformer runtime — llama.cpp stays the AR teacher engine; HCSUDA owns orchestration, vault, memory planning, APIs, UI, tools, metrics.
10. No full-model F32 expansion; no UMA double-counting; mmap bytes are not resident RAM.
11. Model/data downloads require visible consent with repo, file, size, licence, revision and digest; weights/adapters/checkpoints/datasets/`.part` never enter Git.
12. No unbounded loops — three distinct evidence-backed repairs per failure, then a recorded blocker.
13. Local-first — loopback/local-only training and inference; no cloud training, hosted notebooks or data upload.
14. No dead UI — every stable control has a tested effect; approval controls need a server-side gate.
15. External dependencies pinned by exact commit/tag with licence, notice, SBOM and retrieval date.
16. Owner controls release exceptions — agents never self-declare stable.
17. Self-healing discipline — every revision is typed (`Keep | Patch | Escalate`), bound to a state hash, evaluated by an independent verifier, and written back with a keyed receipt. Stale evidence never authorizes a patch.
18. Model-quality honesty — synthetic fixtures are labelled synthetic; a step sweep reports measured metrics only; no "trained DLM" claim without real weights and a held-out evaluation.
19. Tool-call honesty — only allowlisted, schema-validated, path-contained tools execute; no raw shell from model output; every call is logged with arguments, digest and result.
20. Bilingual contract — every user-facing answer supports English and German; tool-call arguments stay in the canonical language-independent form.

## 1. Inherited halts

- **B-007:** no Vulkan run loading the 5.63 GB teacher or a full 9B model without a bounded memory plan and explicit owner approval. The published dQwen3.5-9B-Base is not loaded here.
- **R-03:** real `cudaLaunchKernel` parity remains open.
- **V31-008/009:** buffered REST transport blocks true SSE and a server-side authorization gate; V32 works around it with typed local tool execution, not fake streaming.
- No Git push/tag/release inside the autonomous goal; Hugging Face model upload is the only explicitly consented remote write.

## 2. Research basis — 3 web rounds, 2026-12-11

### 2.1 Round 1 — dQwen, step sweep, HF upload

- **dQwen3.5** (arXiv 2609.20751, 2026-09-17; AntonXue/dQwen code; `UT-IFML/dQwen3.5-0.8B-Base`): masked diffusion LM adapted from Qwen3.5-0.8B, hybrid attention (bidirectional attention, causal Gated DeltaNet), 0.75 B total params, BF16 Safetensors 1.5 GB, Apache-2.0, revision `6dbda9fa4b46a39c70898f71b22cc35b09ebdba9`, tokenizer 20 MB, `model.safetensors` SHA prefix `ef14cffbe345`. The 0.8B base has no instruction tuning; its paper reports MMLU 32.62, GSM8K 8.49, HumanEval 28.05 after 50 B tokens — **not a quality target for V32**. Code requires CUDA/Triton for GDN kernels; V32 does **not** claim to run that training stack locally on CPU.
- **Step sweep evidence:** ICLR 2026 schema-scaffolding paper reports near-perfect structure validity/field completeness/schema compliance at **8 steps** with self-adaptive scaffolding versus <65 % baseline even at 32 steps; more steps can degrade content ("overthinking"). Prophet/SDLIM work shows GSM8K accuracy highly sensitive to step budget (7.7 at 16 vs 77.1 at 256 steps on LLaDA-8B) so a small student needs a measured sweep, not an assumed step count. CDLM reports 3.4–7.9× refinement-step reduction and 3.6–14.5× latency reduction with consistency fine-tuning.
- **Agentic/tool-call reality check (ACL 2026):** dLLMs often fail strict JSON schemas under diffusion noise; lightweight guardrails recover only 21 % parse / 14 % semantic on BFCL. MASSIVE-Agents (52 languages) and Lost-in-Execution show parameter-value language mismatch as a dominant failure; preserving English parameter strings while translating the surrounding query reduces execution errors. V32 therefore uses **grammar/schema-constrained tool calls with canonical argument values**, not raw JSON hope.
- **HF upload:** `hf upload <repo> <local> <path>` creates a repo if absent; `huggingface_hub 2.7.0` CLI exists at `.venv-cuda-pascal/Scripts/hf.exe`; model card `README.md` carries YAML metadata (`license`, `base_model`, `language`, `tags`). Upload needs a token from the authenticated environment; the key is never printed.

### 2.2 Round 2 — self-healing loops, installer GUI, 8-step quality

- **Self-healing evidence:** "Looping Is Not Reliability" (arXiv 2607.24604) shows forced revision **degrades** current correctness from 0.820 after one revision to 0.673 after two while ever-correct rises — stale traces harm correct starts. Its typed evidence envelope `E=(h_code,h_suite,execution_id,payload)` binds a patch to the exact current state; mismatch means refresh/Keep/Escalate, never patch. "Loop Engineering" (arXiv 2611.18571) defines a six-part loop `L=⟨T,K,A,V,S,W⟩`: trigger, context projection, authority boundary, verifier, stop condition, write-back rule. "Harnesses That Improve Themselves" (arXiv 2611.22299) warns against prompt bloat, benchmark gaming and evaluator tampering; modular gated evolution beats full rewrites. Anthropic's multi-agent patterns favour generator-verifier and orchestrator-subagent with distilled findings.
- **Installer GUI:** Windows Installer supports full/reduced/basic/none UI levels, embedded custom UI DLL, accessibility via `Control_Next`, keyboard tab order, Help-field names, contrast/High Contrast testing, and silent install option. V32's setup EXE is currently headless (`tools/hcsuda_setup/main.cpp:138-144` force `SW_HIDE`/`CREATE_NO_WINDOW`); a bounded custom dialog must disclose components, footprint, destination, backend and driver prerequisites before copy, with keyboard/a11y support and silent mode preserved.
- **Step quality:** schema scaffolding saturates at 16 steps and is near-perfect at 8; hallucination rate can be lowest at 8 steps. V32 sweeps 64→32→16→8 and keeps the **lowest step count whose held-out metrics stay within a declared tolerance of the best**, with the tolerance recorded before the sweep.

### 2.3 Round 3 — dQwen consent details, screenshot gallery, tool schemas

- dQwen3.5-0.8B-Base: 1.53 GB repo, 11 files, Apache-2.0, no gate, revision `6dbda9fa…`, `model.safetensors` ~1.5 GB, tokenizer 20 MB; `Qwen/Qwen3.5-0.8B-Base` is the base model. This satisfies "consent für gewichte" once recorded in `CONSENT.md` with these exact values.
- Screenshot automation: Playwright `toHaveScreenshot()` creates baselines, compares with pixelmatch (`threshold 0.2`, `maxDiffPixels`), waits for two stable frames, disables animations; stable names, fixed viewport, masked dynamic content. HTML diff galleries make reviews visible. V32 adds a local static gallery that indexes every screenshot with SHA-256, size and scope, plus a chat-rendered view.
- Tool schemas: JSON Schema with `type/function/name/description/parameters`, strict mode, `additionalProperties:false`, required list; local models need native chat-template tool calls or grammar-constrained decoding (GBNF); prompted JSON is the least reliable path. V32 uses a canonical tool-call envelope with schema validation and an allowlisted runner.

## 3. Project audit basis — 3 read-only subagents, 2026-12-11

### 3.1 Audit A — training, benchmark, HF publish

- No weights on disk: `models/` has only `dlm_runs/trajectory_cache_selftest.jsonl`; `D:\HCSModels` absent; no safetensors/gguf/pt/part anywhere.
- Real-weight scripts `hcs_dlm_lora_micro.py:11,21-23`, `hcs_dlm_posttrain.py:12,91-93`, `hcs_dlm_distill.py:11-12` expect `models/Qwen3.5-0.8B-Base` and **have no `--self-test`/`--dry-run`**; `teacher_logits.jsonl` absent.
- Synthetic fixtures are runnable: `hcs_dlm_runtime_train.py:38-44,141-142`, `hcs_dlm_reference.py:60-121`, `hcs_dlm_adapter.py:15-57`, `hcs_dlm_trajectory_cache.py:87-102`.
- No 64→32→16→8 sweep; only fixed constants (`posttrain.py:16`, `runtime_train.py:41`, `distill_run.py:176`, `adapter.py:16`).
- Benchmarks measure tiny AR keyword behaviour and CPU/Vulkan kernels (`run_v95_benchmarks.py`, `run_v95_holdout.py`, 35 baseline JSONs), **not DLM diffusion quality by step count**.
- HF download exists (`hcs_hf_download.py`, `download_jobs.cpp`); **upload/push code absent**; `hf.exe` 2.7.0 present in `.venv-cuda-pascal`.
- Five gaps: weights+approval; claimed dry-run missing; no sweep; no publish path; benchmark/evidence mismatch.

### 3.2 Audit B — UI/UX, installer, screenshots

- Studio has 9 panels (`index.html`), 1,324-line `app.js`, 424-line `studio.css`; static 12-tool MCP table at `app.js:735-748`; two `window.confirm()` calls; partial i18n.
- Android UI is fully programmatic (878-line `MainActivity.java`, 17 chips, 4 dialogs); **no `res/`, no `strings.xml`, no launcher icon**; offline guide and model vault added in V31.
- Installer: silent headless EXE, no WiX/MSI/custom dialog; `tools/hcsuda_setup/main.cpp:138-144` hides window; docs say not done: signing, SBOM, MSI, upgrade test.
- Screenshots: 74 assets across versions; only v27 + 3 v31 marked current; **no HTML gallery/viewer**; 3 images embedded in README.
- Bug lists: `docs/v31/FAILURES.md` 15 rows; `docs/v28/UI_UX_AUDIT.md` P0/P1/P2.
- Five gaps: gallery + re-capture; installer GUI; Android resources/icon/chips; live agent diagnostics + dynamic MCP; bug closure with real (non-SKIP) tests.

### 3.3 Audit C — tool calls, RSI, bilingual

- CLI/REST/MCP tool surfaces exist; 12 MCP tools with real `inputSchema` at `mcp_server.cpp:221-256`; 5 REA tools with full schemas at `tools/rea_mcp/server.py:37-102`.
- DLM tool fixtures at `hcs_dlm_tool_fixtures.py:7-13` validate one schema and report `executed_tools:0`; no live tool execution.
- Studio renders tool cards but has no live schema wiring (`app.js:859-935`); V31-012 PENDING.
- RSI exists as harness revision (`hcs_v31_rsi.py`, ADR-014) with `promotion:false`, frozen evaluator, holdout, 3 revisions.
- Bilingual exists only in UI/agent replies (`app.js:1-92`, `rest_server.cpp:2295-2307`); no EN/DE DLM output contract.
- AGENTS line counts: V29 251, V31 443, V28 1,254, V24 2,435 — V32 must exceed V31 and be a stronger self-healing contract.
- Five gaps: DLM→CLI execution; EN/DE diffusion contract; live tool schema in Studio; RSI model quality with owner approval; server-side side-effect authorization.

## 4. Scope and non-goals

### 4.1 In scope

1. Record owner consent with exact dQwen/student manifest and download via the existing verified downloader.
2. Build a bounded local diffusion training lane with a **64→32→16→8 step sweep**, per-step checkpoint digests and a held-out DLM benchmark.
3. Give the resulting DLM a canonical JSON-Schema tool-call contract wired to allowlisted CLI tools, with EN/DE prompts and language-independent arguments.
4. Publish the best measured checkpoint to Hugging Face with a bilingual model card, licence, base-model metadata, digest and reproduction limits.
5. A typed state-bound self-healing loop that executes this plan package by package.
6. Fix documented UI/UX/bugs, add an installer GUI with prerequisite disclosure, refresh and view all screenshots.
7. Keep published v16.0.2 truth intact; mark v19.0.0 artefacts development-only.

### 4.2 Out of scope / non-goals

- No claim that a tiny local sweep reproduces dQwen3.5 paper quality; no 9B/Vulkan full-model run under B-007.
- No cloud training, no hosted notebook, no remote inference, no data upload beyond the consented HF model repo.
- No raw shell execution from model output; no unrestricted tool call.
- No GitHub push/tag/release/cloud deploy inside the goal.
- No SHA-256/ECDLP break or settled-math claim (V31 ledgers remain authoritative).

---

## 5. Self-healing loop contract L = ⟨T, K, A, V, S, W⟩

### 5.1 Trigger T

A package starts only when: (a) its input state hash is measured, (b) all prerequisites are `DONE` or explicitly `BLOCKED` with reason, (c) no inherited halt forbids the action, (d) the owner consent row exists when a download/publish is involved. Trigger sources: package order, a failed gate, a verifier rejection, or a new owner instruction. Idle polling is not a trigger.

### 5.2 Context projection K

Give the worker only the last accepted checkpoint, the failing evidence IDs, the relevant file paths and the current git state hash. Never inject the entire chat history or stale claims. A revision proposal must carry `base_state_hash`; if it does not match the current hash, the verifier returns `STALE_STATE` and the worker refreshes context once, then escalates after three attempts.

### 5.3 Authority boundary A

The agent may edit code, docs, tests and local artefacts on the branch. It may not: push to `main`, tag, create a GitHub release, deploy to cloud, change system settings, download unconsented weights, or publish to HF without the explicit consent row. Model upload is authorized only for the repo named in `docs/v32/CONSENT.md` with the exact digest and model card recorded.

### 5.4 Verifier V

Every package has an independent verifier command recorded before execution: CTest, Python validator, curl/fetch, HF metadata read, screenshot hash check, or `git diff --check`. Verifier output is typed: `PASS | FAIL | SKIP | BLOCKED | STALE_STATE`. `SKIP` never equals `PASS`. A revision that fails the verifier is kept in the ledger as rejected evidence, never silently discarded.

### 5.5 Stop condition S

Stop a package when: gate PASS with evidence; or three distinct evidence-backed repairs failed; or a halt/owner decision is required; or the budget of the package is exhausted. Record the exact stop reason. Never continue with an unverified claim.

### 5.6 Write-back W

Write back a keyed receipt: `evidence_id`, UTC, command, exit code, state hash before/after, verifier type, revision kind (`Keep | Patch | Escalate`), files touched, and next trigger. A `Patch` may only touch the files named in the receipt. A `Keep` records that no change was needed. An `Escalate` names the owner decision.

### 5.7 Typed revision contract

```text
Revision := { id, base_state_hash, kind: Keep|Patch|Escalate,
              target_files[], diff_lines <= 40, verifier, expected_gate,
              evidence_refs[], promoter: human_only }
```

A revision older than one package, or built on a different state hash, is invalid. Small general diffs beat rewrites (audit §2.2). The promoter field is always `human_only`; the agent records but never promotes.

## 6. Work packages V32-000 → V32-021

One active package at a time; each ends with evidence, checkpoint and typed receipt. `SKIP` is never `PASS`.

### V32-000 — Loop ledger and state binding

Create `docs/v32/{STATUS,EVIDENCE_INDEX,FAILURES,DECISIONS,GATES,CONSENT,RESEARCH_SOURCES,RELEASE,RECEIPTS}.md` and `docs/v32/adr/`. Capture git state, inherited halts and V31 uncommitted work. Define the pre-run verifier set. Gate G0: ledger complete, state hash recorded, no invented state.

### V32-001 — Research source pinning

Move §2 into `docs/v32/RESEARCH_SOURCES.md` with URL, retrieval date, verification level and caveat. Re-fetch dQwen model card, arXiv 2609.20751, ICLR schema-scaffolding PDF, ACL agentic reality check, self-healing papers and installer docs. Mark unreachable sources `SOURCE_BLOCKED`. Gate G1: every claim pinned.

### V32-002 — Owner consent manifest for weights and publish

`docs/v32/CONSENT.md` rows:
- `UT-IFML/dQwen3.5-0.8B-Base`, `model.safetensors`, ~1.5 GB, Apache-2.0, revision `6dbda9fa4b46a39c70898f71b22cc35b09ebdba9`, LFS SHA prefix `ef14cffbe345`, purpose local diffusion training, host memory cap 4 GiB.
- Alternative `Qwen/Qwen3.5-0.8B-Base`, `model.safetensors`, 1,746,942,600 B, Apache-2.0, revision `dc7cdfe2…`, digest `c2b1e5a1…bab6c`, cap 4 GiB.
- Publish target `timfromhcs/hcsuda-dqwen3.5-0.8B-dlm`, licence Apache-2.0, `base_model: UT-IFML/dQwen3.5-0.8B-Base`, exact checkpoint digest recorded before upload.
Mark all three `OWNER_APPROVED` with the 2026-12-11T15:29Z message as source. Gate G2: no download/upload without an approved row.

### V32-003 — Verified weight acquisition

Use `scripts/hcs_hf_download.py` with revision and `--sha256`, token via stdin, bounded `--max-bytes`, `.part` resume, and atomic rename into gitignored `models/dQwen3.5-0.8B-Base/`. Verify `config.json`, tokenizer inventory and Safetensors header with `hcs_dlm_inventory.py`. Fail closed on digest mismatch. Gate G3: weights present with recorded SHA-256 or a precise blocker.

### V32-004 — Bounded local diffusion training lane

Add `scripts/hcs_v32_train.py`: CPU-only, stdlib/torch optional, loads the verified student in local-only mode, one bounded masked-token denoising LoRA-style micro-step per config, writes checkpoint + digest + loss + memory to `artifacts/v32/runs/<steps>/`. No 9B, no Vulkan, no cloud. Reuse `src/inference/train_adapter` oracle concepts; fail closed if the checkpoint digest is absent. Gate G4: one real-weight step measured with digest.

### V32-005 — Step sweep 64 → 32 → 16 → 8

Add `scripts/hcs_v32_sweep.py` driving V32-004 for `STEPS in [64,32,16,8]` with a fixed seed and fixed synthetic-but-real-weight token batches. For each step count record checkpoint SHA-256, held-out masked-token NLL, schema validity, tool-call schema validity, EN/DE output adherence, latency and memory. Keep the **smallest** step count within the pre-registered tolerance (declared in the script before running, e.g. 5 % relative NLL) of the best measured NLL. Raw JSON under `artifacts/v32/sweep.json`. Gate G5: four measured rows and a selected step count with justification.

### V32-006 — DLM benchmark and quality gate

Add `scripts/hcs_v32_bench.py`: held-out set with EN and DE prompts, 20 masked-token completion cases, 10 tool-call cases with JSON Schema, 10 schema/adherence cases. Metrics: masked-token NLL, exact tool-name/argument match, schema validity, EN/DE language adherence, hallucination proxy, latency by step count. Fail closed on missing checkpoint digest. Gate G6: benchmark JSON with per-step metrics and no quality claim beyond measured values.

### V32-007 — Canonical CLI tool-call contract

Define `docs/v32/TOOL_CONTRACT.md` and `scripts/hcs_v32_tool_call.py`: tool envelope `{"tool": "<allowlisted>", "arguments": {...}, "lang": "en|de", "trace_id": "..."}`. Tools: read-only local probes plus the existing CLI allowlist (`hcsuda`, `hcsdoctor`, `hcsbench`, `hcsinfer`), path containment, no raw shell, argument JSON Schema with `additionalProperties:false`, canonical EN argument values even for DE prompts. Every call writes a receipt with digest. Gate G7: 1 valid and ≥6 rejected fixture cases, `executed_tools` counted honestly, no shell execution.

### V32-008 — Bilingual output contract

Add `scripts/hcs_v32_bilingual.py`: paired EN/DE prompts for the same intent; assert language adherence by marker tokens and schema validity for tool calls; report `by_language` metrics like `v95_holdout_metrics.py:158-202`. No translation claim beyond tested cases. Gate G8: EN and DE rows with measured adherence.

### V32-009 — Studio live tool schema and diagnostics

Replace static table at `app.js:735-748` with `tools/list` rendering from the existing `/mcp` HTTP headers; render `inputSchema`; add a read-only agent plan/heartbeat panel bound to `/api/v1/rsi/status` and the V32 step sweep JSON. No approval control until V32-010's server gate exists. Gate G9: browser proof that displayed tools equal server tools and sweep status is visible.

### V32-010 — Server-side authorization for side effects

Implement `POST /api/v1/agent/tools/authorize` with one-shot allow/deny keyed by call id, exact effect/files/network/rollback from the tool schema, and path containment. Wire one bounded side-effecting tool (write a note under a fixed workspace dir). Studio sheet with Allow/Deny; deny measured to prevent the write. Gate G10: authorization proof with digest, no dead control.

### V32-011 — Screenshot refresh and gallery

Add `scripts/hcs_v32_screenshots.py` to inventory all `docs/screenshots/**` files with byte size, SHA-256, scope tag and UTC; re-capture current Studio (all 9 tabs, EN/DE, dark/light) and Android states (guide, vault, native step, service); write a self-contained `docs/v32/SCREENSHOTS.html` gallery with thumbnails, filters and hashes, and render it in chat via `desktop_chat_html_render`. Gate G11: every current screenshot has a hash and is viewable; historical shots marked historical.

### V32-012 — Installer GUI

Extend `tools/hcsuda_setup/main.cpp` with a bounded Win32 dialog: components, disk footprint, destination, selected backend, driver prerequisites, keyboard tab order, accessible names, silent `/q` path preserved. No system DLL/driver changes. Gate G12: dialog screenshot + silent install test + system-file hash guard green.

### V32-013 — UI/UX and GUI bug closure

Work the documented rows: `docs/v31/FAILURES.md` (15 rows), `docs/v28/UI_UX_AUDIT.md` P0/P1/P2, Android `strings.xml` migration + chip reduction to four primary controls + adaptive launcher icon from `docs/brand/shwty-mark.svg`, Studio theme-drift and reduced-motion regression tests, convert hosted UI SKIPs to real coverage where the environment permits. Every closure needs a verifier and a screenshot; no `SKIP` counted as `PASS`. Gate G13: closed rows have evidence; remaining rows have precise reasons.

### V32-014 — Publish the model to Hugging Face

Only after V32-005/006 measured a selected step count and checkpoint digest. Use `.venv-cuda-pascal/Scripts/hf.exe` with HF_TOKEN from the environment (never printed):
1. `hf repo create timfromhcs/hcsuda-dqwen3.5-0.8B-dlm --type model --exist-ok`;
2. `hf upload` the checkpoint, tokenizer/config files and a bilingual `README.md` model card;
3. card metadata: `license: apache-2.0`, `base_model: UT-IFML/dQwen3.5-0.8B-Base`, `language: [en, de]`, tags `diffusion-language-model`, `hcsuda`, `step-8-or-selected`;
4. card states exact metrics, step sweep table, digest, reproduction commands, limitations and **no quality claim beyond measured values**;
5. read back the repo metadata and verify the uploaded file digest matches the local one.
Gate G14: repo URL, file list, SHA-256 match and card text recorded; no token logged.

### V32-015 — Self-healing loop receipts audit

Replay the typed receipts in `docs/v32/RECEIPTS.md`: every `Patch` had a matching state hash and verifier; every `Escalate` names an owner; no `STALE_STATE` patch was applied; three-repair rule respected. Add `scripts/hcs_v32_receipts.py` as a CTest. Gate G15: `RECEIPTS_PASS` with counts by kind.

### V32-016 — Documentation and version honesty

Update README, `docs/STATUS_CURRENT.md` (published stays v16.0.2), `docs/v32/*` and HF card links to a consistent v19.0.0-dev identity. Keep all repository gates green. Gate G16: doc/version/secret/openapi gates pass.

### V32-017 — Full gate run

One consolidated run: CTest, Python validators, REST framing, `hf` metadata read-back, screenshot hash inventory, installer silent+GUI test, `git diff --check`. Write `docs/v32/FINAL_GATES.md` with commands, exit codes, counts, UTC. Gate G17: every gate PASS or explicit SKIP/BLOCKED reason.

### V32-018 — Owner blocker ledger

`docs/v32/RELEASE.md`: owner actions still required (Git push/tag/release, physical QA, B-007, release signing), plus what was consented and executed (weights, HF model upload). Gate G18: no unauthorised Git/remote action.

## 7. Gate summary

| Gate | Package | Meaning |
|---|---|---|
| G0 | 000 | ledger + state hash, no invented state |
| G1 | 001 | research pinned |
| G2 | 002 | consent rows approved |
| G3 | 003 | weights verified or precise blocker |
| G4 | 004 | one real-weight step measured |
| G5 | 005 | four-step sweep with selected count |
| G6 | 006 | DLM benchmark JSON |
| G7 | 007 | tool contract fixtures, no raw shell |
| G8 | 008 | EN/DE adherence measured |
| G9 | 009 | live tool schema + diagnostics |
| G10 | 010 | server-side authorization real |
| G11 | 011 | screenshots current and viewable |
| G12 | 012 | installer GUI + silent path |
| G13 | 013 | UI/UX bugs closed with evidence |
| G14 | 014 | HF repo + card + digest match |
| G15 | 015 | typed receipts valid |
| G16 | 016 | docs honest, gates green |
| G17 | 017 | consolidated final run |
| G18 | 018 | owner blockers visible |

## 8. Failure taxonomy additions

`STALE_STATE`, `REVISION_UNBOUND`, `VERIFIER_MISMATCH`, `PROMOTER_NOT_HUMAN`, `WEIGHT_DIGEST_MISMATCH`, `STEP_SWEEP_INCOMPLETE`, `TOOL_SCHEMA_VIOLATION`, `RAW_SHELL_BLOCKED`, `LANG_ADHERENCE_FAIL`, `SCREENSHOT_HASH_MISSING`, `INSTALLER_UI_MISSING`, `HF_PUBLISH_UNAUTHORIZED`, `HF_UPLOAD_DIGEST_MISMATCH`, plus inherited B-007, R-03, SSE_BUFFERED_NOT_STREAMED, AUTHORIZATION_GATE_MISSING.

## 9. ADRs to write

- **ADR-017** State-bound typed revisions and the six-part loop.
- **ADR-018** Step-sweep selection rule and pre-registered tolerance.
- **ADR-019** Canonical JSON-Schema tool-call envelope and allowlisted runner.
- **ADR-020** Bilingual EN/DE DLM output contract.
- **ADR-021** HF publish scope, card metadata and digest read-back.
- **ADR-022** Installer GUI disclosure and silent path.

## 10. Evidence and receipt rules

- `docs/v32/EVIDENCE_INDEX.md`: UTC, verbatim command, workdir, exit code, measured values, hashes, proof/screenshot paths.
- `docs/v32/RECEIPTS.md`: one row per revision with `id`, `base_state_hash`, `kind`, `target_files`, `verifier`, `expected_gate`, `evidence_refs`, `promoter:human_only`.
- Screenshots under `docs/screenshots/v32/`, indexed with SHA-256 and scope; gallery `docs/v32/SCREENSHOTS.html`.
- Weights/checkpoints under gitignored `models/` and `artifacts/v32/`; `git check-ignore` proof required.
- A gate is PASS only with verifier evidence; `SKIP` never PASS; `BLOCKED` requires a precise owner/halt reason.

## 11. Terminal GOAL

> **GOAL (V32):** Execute this self-healing loop plan on `D:\HCSUDA` one bounded package at a time from V32-000 to V32-018. With the owner's explicit consent, acquire the verified 0.8B dQwen/Qwen student, train a bounded local diffusion lane, sweep steps **64 → 32 → 16 → 8** with per-step digests and held-out metrics, keep the smallest step count within the pre-registered tolerance, benchmark EN/DE output and JSON-Schema CLI tool calls, publish the best checkpoint to the consented Hugging Face repo with a bilingual card and verified digest, refresh and display all screenshots via a local gallery, close documented UI/UX/GUI/installer bugs with tested fixes, and run every package through the typed state-bound loop `L=⟨T,K,A,V,S,W⟩` with receipts and independent verifiers. Keep published v16.0.2 truth intact, mark v19.0.0 artefacts development-only, finish with G0–G18 measured in `docs/v32/FINAL_GATES.md` and owner blockers in `docs/v32/RELEASE.md`.
>
> Hard limits: no Git push/tag/release/cloud deploy without explicit owner action; Hugging Face upload only to the consented repo with the exact digest; no self-declared stable; respect B-007 (no 9B/Vulkan full-model run); no root/system-DLL/global-env/adb-global changes; no weights/`.part` in Git; three evidence-backed repairs then a precise blocker; `SKIP` never PASS; no raw shell from model output; no SHA-256/ECDLP break or settled-math claim.

This GOAL block is the terminal section. When this file exists, the controller sets it as the active goal and works one bounded package at a time until the final report.

---

## 12. Loop operating templates

### 12.1 Trigger checklist (copy into every package start)

```text
[ ] UTC recorded
[ ] git branch + HEAD + dirty-file list captured
[ ] input state hash = sha256(sorted relevant file paths + contents)
[ ] prerequisite packages DONE or BLOCKED with reason
[ ] inherited halts checked (B-007, R-03, no autonomous Git release)
[ ] consent row exists if download/upload is involved
[ ] verifier command written down BEFORE the first edit
[ ] owner-only decisions listed, not silently assumed
```

A missing checkbox is `STALE_STATE`; refresh once, then `Escalate` after three attempts.

### 12.2 Context projection template

```text
package: V32-__
accepted_checkpoint: E-__ (UTC, gate, digest)
state_hash_before: <sha256>
allowed_files: <paths from the typed revision>
blocked_evidence: <IDs and one-line reasons>
halts: <active>
verifier: <exact command>
expected_gate: G__
```

No other history is loaded. The worker never reads a prior plan version as authority; `AGENTS_HCSUDA_V32.md` is the only authority.

### 12.3 Verifier matrix

| Work type | Verifier | PASS condition | FAIL condition |
|---|---|---|---|
| Docs/ledger | `check-doc-consistency.ps1`, `check-version-manifest.ps1`, `check_research_ledger.py` | exit 0 and named PASS token | any error or missing caveat |
| C++/REST | `cmake --build`, `ctest`, `test_rest_framing.py` | build 0, all required tests pass, 47/47 routes | compile error, test failure, route gap |
| Python scripts | `python -B <script>` | named PASS token and JSON shape | traceback or missing token |
| Android | `build_android_apk.ps1`, `adb install`, `uiautomator dump`, `run-as cat` | build 0, install Success, proof file contains expected keys |_missing proof, crash, UnsatisfiedLinkError |
| Screenshots | `hcs_v32_screenshots.py` | SHA-256 + size + scope recorded for every current shot | unhashed or stale shot |
| HF publish | `hf repo details`/tree read-back | uploaded file SHA-256 equals local digest | mismatch or missing card |
| Installer | GUI screenshot + silent `-WindowStyle Hidden` test + system-file hash guard | dialog visible with disclosures, silent path exit 0, hashes unchanged | hidden-only UI or changed system file |

### 12.4 Receipt schema (example)

```json
{
  "id": "V32-005-r2",
  "utc": "2026-12-11T__:__:__Z",
  "base_state_hash": "sha256:...",
  "kind": "Patch",
  "target_files": ["scripts/hcs_v32_sweep.py"],
  "diff_lines": 31,
  "verifier": "python -B scripts/hcs_v32_sweep.py",
  "expected_gate": "G5",
  "evidence_refs": ["E-__"],
  "verifier_result": "PASS",
  "promoter": "human_only",
  "next_trigger": "V32-006"
}
```

`Keep` receipts have `target_files: []` and `diff_lines: 0`. `Escalate` receipts must name the owner decision and halt work on that package.

## 13. Diffusion benchmark definitions

### 13.1 Metrics (computed by `hcs_v32_bench.py`)

- **masked_token_nll**: mean negative log-likelihood over held-out masked positions, lower is better; computed from the local checkpoint only.
- **schema_validity**: fraction of structured outputs that parse against the declared JSON Schema with `additionalProperties:false`.
- **tool_call_exact**: fraction of tool calls with exact function name, exact argument keys and exact canonical argument values.
- **lang_adherence_en / lang_adherence_de**: fraction of outputs whose language marker matches the requested language; arguments are not translated.
- **hallucination_proxy**: fraction of answers containing a token not present in the provided context for closed-book cases.
- **decode_ms / memory_peak_bytes / checkpoint_digest**: measured per step count.

### 13.2 Pre-registered selection rule

Before running the sweep, the script writes `SELECTION_RULE` to `artifacts/v32/sweep.json`: `best_nll = min(masked_token_nll over steps)`, `tolerance = 0.05 * best_nll`, `selected = min(steps where nll <= best_nll + tolerance)`. The rule is hashed into the sweep JSON; changing it after seeing results is `PROMOTER_NOT_HUMAN` and invalidates the sweep. If no step count qualifies, `selected = 64` with reason `NO_SMALLER_STEP_WITHIN_TOLERANCE`.

### 13.3 Fixture integrity

All prompts and expected values are stored in `tests/fixtures/v32/*.json` with a SHA-256 recorded in the benchmark JSON. No network fetch during evaluation. The held-out split is disjoint from the training batch and its prompts are never passed to the revision proposer (ADR-014 discipline).

## 14. UI/UX and installer fix backlog (audit-linked)

| ID | Source | Fix | Verifier |
|---|---|---|---|
| BUG-01 | `app.js:735-748` static MCP table | bind to `/mcp` `tools/list` with `inputSchema` | V32-009 browser proof |
| BUG-02 | `docs/v28/UI_UX_AUDIT.md:9-11` 3 UI SKIPs | add theme-drift + reduced-motion + a11y regression tests where environment permits | CTest, recorded SKIP reasons |
| BUG-03 | `MainActivity.java:159-175` 17 chips | reduce to Ask/Models/Guide/Status + overflow sheet | AVD screenshot + chip count |
| BUG-04 | no `res/`/`strings.xml` | extract user-facing copy, keep English/German pairs | resource gate + app screenshot |
| BUG-05 | no launcher icon | adaptive foreground/background/monochrome from `docs/brand/shwty-mark.svg` | launcher screenshot + icon gate |
| BUG-06 | `tools/hcsuda_setup/main.cpp:138-144` silent only | add bounded disclosure dialog, preserve silent path | GUI + silent tests |
| BUG-07 | `docs/v31/FAILURES.md:10-11` SSE/auth gate | V32-010 server-side token authorization with exact effect | deny/allow proof |
| BUG-08 | `docs/v31/FAILURES.md:19` debug signing | record owner keystore requirement; no fake release | RELEASE.md ledger |
| BUG-09 | `docs/v28/UI_UX_AUDIT.md:13-14` theme/200 % proof | capture 200 % zoom and reduced-motion screenshots | screenshot hashes |
| BUG-10 | 74 screenshots with no gallery | V32-011 inventory + HTML gallery | gallery hash + chat render |

A bug is closed only when its verifier PASSes and a receipt exists; otherwise it stays open with a precise reason.

## 15. Hugging Face publish runbook (V32-014)

### 15.1 Preconditions

- `docs/v32/CONSENT.md` publish row `OWNER_APPROVED`.
- `docs/v32/FINAL_GATES.md` shows G5/G6 PASS with selected step count and checkpoint digest.
- Local `hf.exe` version and token presence checked without printing the token.
- Model card text reviewed for exact metrics, limitations and no overclaim.

### 15.2 Commands (token from environment, never echoed)

```powershell
$env:HF_TOKEN = <from authenticated environment>
& "D:\HCSUDA\.venv-cuda-pascal\Scripts\hf.exe" repo create `
    timfromhcs/hcsuda-dqwen3.5-0.8B-dlm --type model --exist-ok
& "D:\HCSUDA\.venv-cuda-pascal\Scripts\hf.exe" upload `
    timfromhcs/hcsuda-dqwen3.5-0.8B-dlm `
    "artifacts/v32/best_checkpoint" "." --commit-message "v32 measured DLM checkpoint"
```

### 15.3 Model card template (bilingual)

```yaml
---
license: apache-2.0
base_model: UT-IFML/dQwen3.5-0.8B-Base
language:
- en
- de
tags:
- diffusion-language-model
- hcsuda
- tool-call
- step-sweep
---
```

Body sections: **EN** — what this is, exact step count, sweep table, metrics, tool-call schema, reproduction commands, limitations, no quality claim beyond measured values. **DE** — dieselben Fakten auf Deutsch, keine zusätzlichen Behauptungen. Include base-model attribution (AntonXue et al., arXiv 2609.20751, Apache-2.0) and the local checkpoint SHA-256.

### 15.4 Read-back

`hf repo details`/tree listing must show the checkpoint, tokenizer/config files and README; re-download the checkpoint digest or use the Hub LFS SHA returned by the API and compare to the local SHA-256. Any mismatch is `HF_UPLOAD_DIGEST_MISMATCH` and blocks G14.

## 16. Risk register

| Risk | Impact | Mitigation |
|---|---|---|
| 0.8B diffusion weights cannot be loaded on CPU (custom code/Triton dependency) | V32-004/005 blocked | fail closed with `WEIGHT_RUNTIME_UNSUPPORTED`; fall back to synthetic fixture sweep with explicit label; no fake real-weight claim |
| Step sweep shows 8 steps much worse than 64 | wrong model published | pre-registered tolerance selects the smallest qualifying count; if none qualifies, select 64 with recorded reason |
| Tool-call schema violated under DE prompts | unusable bilingual agent | canonical argument values, grammar/schema validation, `LANG_ADHERENCE_FAIL` gate |
| HF token unavailable or upload rejected | publish blocked | `HF_PUBLISH_UNAUTHORIZED` blocker; no retry with a different token source; owner asked to sign in |
| Installer dialog breaks silent path | deployment regression | keep `/q` and `-WindowStyle Hidden` test green; dialog only for interactive launch |
| Self-healing revision uses stale state | corrupts working tree | state hash binding + `STALE_STATE` + three attempts then escalate |
| Uncommitted V31 work overwritten | owner work lost | never reset/clean; all writes additive; receipts list touched files |

## 17. Daily execution protocol

1. Start with the trigger checklist (§12.1) and record the state hash.
2. Work one package; append evidence as commands complete, not at the end.
3. Run the pre-registered verifier; record `PASS | FAIL | SKIP | BLOCKED | STALE_STATE`.
4. Write the typed receipt before moving to the next package.
5. Update STATUS/GATES/FAILURES/DECISIONS in the same turn as the evidence.
6. If a repair fails three times, write `Escalate` with the precise owner decision and stop that package.
7. Never push/tag/release; HF upload only under V32-014 and only after G14 preconditions.

## 18. Research URL appendix

- dQwen model card: https://huggingface.co/UT-IFML/dQwen3.5-0.8B-Base
- dQwen paper: https://arxiv.org/abs/2609.20751
- dQwen code: https://github.com/AntonXue/dQwen
- ICLR 2026 schema scaffolding: https://proceedings.iclr.cc/paper_files/paper/2026/file/6d716f78d14affd43a5ad5911599ef8e-Paper-Conference.pdf
- ACL 2026 agentic reality check: https://aclanthology.org/2026.acl-long.2036/
- Self-healing reliability: https://arxiv.org/abs/2607.24604
- Loop engineering: https://arxiv.org/abs/2611.18571
- Harness self-improvement: https://arxiv.org/abs/2611.22299
- Windows Installer UI: https://learn.microsoft.com/en-us/windows/win32/Msi/using-the-user-interface
- Windows Installer accessibility: https://learn.microsoft.com/en-us/windows/win32/msi/accessibility
- Playwright visual comparisons: https://playwright.dev/docs/test-snapshots
- Hugging Face tool use: https://huggingface.co/docs/transformers/main/chat_extras
- Local tool calling: https://llmconfigurator.com/en/guides/coding-agents/tool-calling-local-models
- MASSIVE-Agents: https://aclanthology.org/2025.findings-emnlp.1099.pdf
- BFCL: https://proceedings.mlr.press/v267/patil25a.html

## 19. Migration note from V31

V31 remains the platform ledger; V32 consumes it as input truth. All V31 screenshots under `docs/screenshots/v31/` stay valid historical evidence. V31 uncommitted work must be committed or preserved before V32-000 writes anything. The V31 blockers (weights consent, SSE transport, tool authorization, installer GUI, resources) are either resolved by this owner message or explicitly carried forward; none is silently closed.

## 20. Glossary

- **State hash** — SHA-256 over the relevant files at package start; binds a revision to the exact state it was proposed against.
- **Typed revision** — `Keep | Patch | Escalate` with target files, diff cap, verifier and promoter field.
- **Verifier** — independent command whose output decides gate status; never the same command that produced the change.
- **Promoter** — only a human may promote a revision to a stable release or a model publication beyond the consented scope.
- **Canonical argument** — language-independent tool parameter value; DE prompts do not translate argument strings.
- **Pre-registered tolerance** — selection threshold fixed before the sweep; changing it after seeing results is a promotion violation.
- **Receipt** — keyed write-back record linking a revision to evidence and the next trigger.

This file is the terminal authority for V32. No other plan is reactivated implicitly.
