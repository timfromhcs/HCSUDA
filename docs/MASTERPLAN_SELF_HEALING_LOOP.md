# Masterplan — Self-Healing Loop (V25.1, 2026-12-09T17:14Z)

> **Owner instruction:** "weiter mit diffusion und inference und gui upgrades mit install knopf und huggingface model downloader keyless optional key in shwty mobile und HCSUDA und CLI Coding besser und alles erst alle Pläne suchen dann von stand jetzt self healing loop masterplan als md schreiben und dann weiter bis ende arbeiten".
> **Authority order:** `AGENTS.md` (operating rules) → `MODEL_TO_DIFFUSION.md` (active DLM addendum) → this masterplan (owner scope extension + loop discipline) → `docs/dlm/*` (live state). Older V1–V24 plans are historical source material only; none is reactivated by this document.

## 1. Current state (measured, not claimed)

- Branch `feat/v24-model-factory-dlm-diffusion` from `b64deb0`; no V25/V25.1 commit. Owner's dirty `tests/unit/test_ir_vulkan.cpp` is preserved and out of scope.
- CPU baseline green: CTest 13/13, Rust `hcsuda-dlm` 5 tests, `cargo fmt/clippy` clean, `git diff --check` 0.
- Diffusion/inference: efficient abliterated teacher `lukey03/Qwen3.5-9B-abliterated-GGUF` @ `dac35c63…` Q4_K_M (5,627,044,704 B, SHA verified, 427 tensors); student `Qwen/Qwen3.5-0.8B-Base` @ `dc7cdfe2…` (SHA verified, 488 tensors, bf16 CPU forward finite). llama.cpp b13099 CPU + Vulkan built; CPU teacher baseline 13.8/5.8 tok/s.
- DLM: hand fixtures, tiny Vulkan kernel parity, CPU LoRA micro-step, bounded post-training, trajectory cache, real CPU teacher top-20 logits and top-k distillation baseline are green (`docs/dlm/STATUS.md`).
- Diffusion LLM reference pinned `f66371d0…` (81 tests pass; one Windows/WSL path case fails and is recorded, not relabelled).
- **Hard halt B-007:** no Vulkan run that loads the 5.63 GB teacher or a full model without a bounded memory plan and explicit owner approval. Tiny bounded `hcsdlm` kernels remain allowed.
- Remaining DLM items DLM-019/020/021/023 stay blocked by owner-gated vision/Safetensors artifacts, missing real evaluation data and owner release decision.

## 2. All plans found (inventory outcome)

- **Active:** `AGENTS.md`, `MODEL_TO_DIFFUSION.md` + `docs/dlm/{STATUS,GATES,DECISIONS,FAILURES,MODEL_CONTRACT,EVIDENCE_INDEX,ARCHITECTURE_INVENTORY,VULKAN_OPERATOR_PARITY}` and `ADR-DLM-006/007/008`.
- **Untracked draft/source:** `newplans/AGENTS (18).md` (full V25 local factory/RSI draft).
- **Historical:** `newplans/AGENTS_V24.md`, `docs/v24/*`, `newplans/AGENTS_V23.md`, `docs/historical/AGENTS_V23.md`, `AGENTSv9.md`, `AGENTSv5stable.md`, `docs/historical/AGENTS_V1.md`, `docs/v9.5/MASTERPLAN.md`, `docs/v10..v22/MASTERPLAN*.md`, `docs/PLAN_*.md`, `docs/MASTERPLAN_V*.md`, `docs/ROADMAP_WAVES.md`, `docs/LIMITLESS_WORK_PLAN.md`, `docs/HANDOFF_PLAN.md`.
- **GUI/mobile/design references:** `src/api/rest/studio/index.html`, `src/api/rest/studio/studio.css`, `docs/architecture/ADR-V21-001-studio-design-tokens.md`, `docs/v13/UI_REDESIGN_SPEC.md`, `docs/v13/V13_MASTERPLAN.md`, `docs/v12/ANDROID_LOCAL_AI_PLAN.md`, `docs/v9.5/MASTERPLAN.md`, `android/shwty-mobile/java/com/hcsuda/shwty/{MainActivity,UiKit,LocalGgufCatalog,LocalEngine,LocalTools,BpeTokenizer}.java`, `ui/assets/brand/*`.
- **Downloader/installer references:** `scripts/hcs_hf_download.py`, `scripts/hcs_hf_catalog.py`, `docs/research/V21_UI_DOWNLOADER_BENCH_RESEARCH.md`, `docs/v21/STATUS.md` (REST `POST /api/v1/models/hf/download` with `confirm:true`), `docs/release/installer.md`, `README.md` shortcuts, `installer/`.
- **CLI references:** `tools/hcsuda/main.cpp`, `tools/hcscoder/main.cpp`, `tools/hcsinfer/main.cpp`, `tools/hcsbridge-rest/main.cpp`, `scripts/hcs_dlm_*.py`.

## 3. Work lanes and packages

### Lane A — Diffusion + inference (CPU first, Vulkan only tiny kernels)

| ID | Package | Gate |
|---|---|---|
| A-000 | Keep DLM-000…018 green; extend sampler equivalence fixtures and bounded post-training | CTest + fixture evidence |
| A-001 | Wire `hcs_dlm_reference`/`hcs_dlm_adapter` into a reproducible CLI command (`hcsuda dlm run`) | CLI smoke + JSON output |
| A-002 | Real teacher trajectory cache growth with bounded prompts and explicit `Q4_K_M` label | Cache digest + provenance |
| A-003 | Document and gate DLM-019/020/021 blockers; no promotion without real data | `docs/dlm/STATUS.md` honesty |
| A-004 | Bounded Vulkan memory plan draft only (no run) for future owner approval | Written plan, no execution |

### Lane B — GUI upgrades (Studio + SHWTY Mobile)

| ID | Package | Gate |
|---|---|---|
| B-000 | Load design system; inspect Studio DOM/CSS and SHWTY `UiKit`/`MainActivity` | Design-token and a11y conformance notes |
| B-001 | Studio "Install / Download model" button with keyless HF access and optional token field, explicit confirmation, `.part` resume, SHA check, no silent upload | UI test + C ABI/REST contract test |
| B-002 | SHWTY Mobile model catalog/download screen: keyless by default, optional token stored locally and never logged, same confirmation/hash rules | Android build/test or precise blocker |
| B-003 | Status surfaces: real backend state, no dead controls, cancellation and error text | UI test matrix + screenshots when possible |
| B-004 | Installer shortcuts/README alignment with new button | `installer.md`/README evidence |

### Lane C — CLI coding quality

| ID | Package | Gate |
|---|---|---|
| C-000 | Add `hcsuda dlm` subcommands (reference fixtures, adapter, teacher capture, distill, inventory) delegating to existing scripts | `hcsuda dlm --help` + smoke |
| C-001 | Consistent structured JSON/errors and exit codes across DLM scripts | Script selftests |
| C-002 | Keep `hcscoder`/`hcsinfer` unaffected; run full build/test matrix | CTest 13+/Rust gates |

### Lane D — Self-healing loop discipline

1. **Observe:** git status/branch/SHA, `docs/dlm/STATUS.md`, BUILD/TEST evidence, failure ledger.
2. **Choose one package** from A/B/C by dependency and owner safety; never parallelise mutations.
3. **Minimal reversible diff** following existing conventions; no new parallel downloader, no second runtime.
4. **Verify:** focused test first, then full preset (`cmake --preset windows-tests`, `ctest --preset windows-tests`), Rust `cargo test/fmt/clippy`, `git diff --check`.
5. **Record:** exact commands, exit codes, counts, hashes and paths in `EVIDENCE_INDEX.md`; update `STATUS.md` checkpoint and `GATES.md`.
6. **Reflect:** on failure, classify (`HCSUDA_REGRESSION`, `UPSTREAM`, `DRIVER_OR_HARDWARE`, `MODEL_ARTIFACT`, `MEMORY_BUDGET`, `TEST_INFRASTRUCTURE`, `OWNER_ACCESS_REQUIRED`), try at most three materially different evidence-backed repairs, then write a precise blocker and switch to independent safe work.
7. **Repeat** until every package is green or precisely blocked; never relabel `SKIP` as `PASS`, never bypass a gate, never commit without explicit owner request.

## 4. Non-negotiable rails during this masterplan

- B-007 Vulkan halt stays in force. No driver/pagefile/BIOS/global env changes. No cloud training, remote inference or data upload.
- HF download remains keyless by default; an optional token is opt-in, local-only, never logged or committed. Exact repo/file/size/license/digest must be shown before transfer; `.part` + atomic rename + SHA-256; existing `scripts/hcs_hf_download.py` is reused, not replaced.
- Weights, adapters, datasets, `.part` files and tokens never enter Git or installers.
- No dead UI: every stable control has a tested effect and truthful status text.
- Owner's dirty `tests/unit/test_ir_vulkan.cpp` remains untouched.
- No commits/PRs unless explicitly requested.

## 5. Definition of done ("bis Ende")

Every package in A/B/C has either measured evidence in `docs/dlm/EVIDENCE_INDEX.md` or a precise blocker in `docs/dlm/FAILURES.md`; `STATUS.md` and `GATES.md` match the files on disk; all repo gates green on the final working tree; no hidden claims about vision DLM, 9B conversion, real-data quality, Vulkan full-model runs or stable release. Owner-controlled items are reported, never self-declared.
