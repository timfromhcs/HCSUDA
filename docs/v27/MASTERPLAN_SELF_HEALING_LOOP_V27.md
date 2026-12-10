# Masterplan V27 — Self-Healing Loop Agent: Big-Version, Perfect Visual, Rust/CUDA Port, Hard Gates

> **Owner / Attribution:** HCSMedia & `timfromhcs`.
> **Type:** active engineering contract; supersedes nothing silently — V26 remains historical evidence, V15 release plan remains `proposed` until this plan fulfils its gates.
> **Created:** 2026-12-10T19:10Z · **Working copy:** `D:\HCSUDA` · **Authoritative plan chain:** Owner request → `AGENTS.md` → this plan → `docs/STATUS_CURRENT.md` (SSOT release/version) → `docs/v27/*` (living ledger) → V26/V25/V15 evidence archives.
> **Trigger:** “weiter bis perfekt visual und code und rust cudaport erweitern erst websearch dann project search dann noch längererer self healing agents md big version update fix plan mit gate main merge release built lokal cloud readme alles proofen aktuell benchmarked alles neue screenshots alle nummern richtig aller text ehrlich richtig gutes seo dann wenn der plan als md datei liegt arbeite den autonom ab.”
> **Execution mode:** after this file exists, work it autonomously, one bounded work item at a time, max three evidence-backed repairs per failure, then a precise blocker. No endless loops. `SKIP` is never `PASS`. No invented number, hash, count, benchmark, release or deploy claim.
> **Scope change from V26:** this work item **does** authorise version bump, local build, GitHub release/tag, main merge, cloud deploy/readme proof and SEO metadata edits (explicit in the request). It still does **not** authorise model downloads, 9B/Vulkan full-model runs (B-007), training, driver/BIOS/pagefile changes, or self-declared stability without final review.

---

## 0. Executive summary (honest)

The repository is stronger in code than in evidence. MSVC and MinGW native lanes exist; MinGW was fixed in V26 (SIGSEGV from a dangling temporary `initializer_list`, plus a `WinMain` shim) and now builds plus 15/15 CTest. But almost every narrative surface is stale: docs still cite `51ba2d9`, `a1f1882` or `6f30b5f` while `HEAD == origin/main == 567b06b`; `CITATION.cff` says `1.0.0-rc.1`; the GitHub About box has **no topics**, a stale homepage (`webgpu-demo-eta.vercel.app`) and an overlong description; only four screenshots are current; light theme, tablet viewport, reduced-motion rendering and ARIA trees have no proof; CTest counts `SKIP` as `Passed`; the Rust port has 53 tests but no `sm_61` allowlist, no real `cudaLaunchKernel`, always-success sync stubs and three integer PTX opcodes emitted as `f32`.

External research adds a clear boundary: `cudarc 0.19.10` offers dynamic-loading CUDA 12.0–12.9 bindings and a safe launch builder; NVIDIA’s newer `cuda-rust` stack (cuda-oxide/cutile) requires a pinned Rust 1.99.1 and is a separate upstream ecosystem. HCSUDA will first extend its **own** dependency-free crates (`sm_61`, typed IR/PTX parity, real launch-status mapping), not import an unbounded external crate set. For visuals, Playwright’s deterministic approach (two identical screenshots, `stylePath`/`mask`, ARIA snapshots, per-platform baselines) is the reference; our captures will be truthfully labelled and a committed capture script will replace ad-hoc screenshots. For release, `gh release create … --verify-tag --generate-notes` plus SHA256SUMS is the reference path; `gh` 2.106.1 is installed and authenticated. For SEO, GitHub searches name/description/topics by default and social preview should be 1280×640, <1 MB.

The gates below are ordered so that no release claim can outrun its build, no cloud claim can outrun its commit, and no screenshot can be presented as an Android/phone proof when it is a browser viewport.

---

## 1. Analysis A — Git, versions, releases, cloud (live + on disk)

### 1.1 Git reality (authoritative)

```text
HEAD = origin/main = 567b06b6554e67b6af1aacd84f2292d5e805b79f
local branch: build/mingw-portability (tracking origin/main)
local main ref: 120d10e… (stale clone ref — never diff against it)
tag v14.0.0 → a1f1882… ; tag v13.0.1 → 6f30b5f…
doc claims: AGENTS.md / PROOFS.md:6 / README.md:57 / v26/STATUS.md:10-11 = 51ba2d9 (stale)
            STATUS_CURRENT.md:11 = a1f1882 (release commit, not current HEAD)
            RELEASE_NOTES.md:3 = 6f30b5f (wrong: that is v13.0.1)
```

**Decision V27-REC-001:** Git is the only authority for SHAs. Every sha-bearing document must state `567b06b… (V27 base)` and mark old values historical. No force push, no reset, no deletion of the stale local `main` ref.

### 1.2 Versions

| Source | Value | Status |
|---|---|---|
| `CMakeLists.txt:4`, `hcsuda_version.h:11-16` (ABI 1u:16), `pyproject.toml:7`, `python/hcsuda/__init__.py:18`, `Cargo.toml:6`, `sbom.json:9,14`, README/SSOT | 14.0.0 | consistent |
| `CITATION.cff:9` | `1.0.0-rc.1` | drift, not covered by `check-version-manifest.ps1:3-11` |
| `RELEASE_CHECKLIST.md:1` | v10.1.0 | historical but misleading next to current docs |
| `NEXT_RC_DRAFT_NOTES.md:3` | v4.0.0-rc.2 | historical |
| `STABLE_GATE_STATUS.md:94` | “never stable v9.0.0” | historical contradiction |

**Big-version decision:** bump to **15.0.0** across all product surfaces, including `CITATION.cff`, SBOM, release notes/history, STATUS_CURRENT, PROOFS, README and Cargo. V15 had a proposed plan but no implementation; V27 now executes the parts that are real and leaves owner-only gaps visible.

### 1.3 GitHub release/tag state

`gh release list` shows `HCSUDA v14.0.0 - stable (hardened)` latest, tag `v14.0.0`, 7 assets (CPU EXE 2,457,088 B `3b9b8b77…`; Vulkan EXE 3,485,184 B `7f5ec581…`; wheel 5,484 B `6831f750…`; three `.sha256` sidecars; `SHA256SUMS-v14.0.0.txt` 304 B). No `v15.0.0` tag/release. `gh` 2.106.1 is installed at the WinGet path and authenticated as `timfromhcs` via `GH_TOKEN` with `repo` scope. `dist/` holds nine wheels (10.2.0rc3 … 14.0.0) but no sidecars or sums; `.venv-cuda-pascal/` stays untracked.

Release path for V27: build final assets → generate sidecars and `SHA256SUMS-v15.0.0.txt` **after** the final binaries exist → `git tag -a v15.0.0 <commit>` + push tag → `gh release create v15.0.0 --verify-tag --title … --generate-notes --notes <honest summary> <assets>`. Verify with `gh release view v15.0.0 --json tagName,isPrerelease,assets` and an external `gh api` read. Never replace published assets (checksums may already be recorded).

### 1.4 Cloud / Vercel

Live `get_alias` for `hcsuda-webgpu-demo.vercel.app` returns deployment `dpl_8PuJc9vC3QtDwUr3gJ4k1bcjvZk5`, project `prj_sj7sURiAN6jSKyagjjWOIor9eBV9` (older docs cite `dpl_D8b8…`). The WebGPU demo is **not** the native runtime. Historical root cause of 404-despite-READY: build from repo root without `rootDirectory: webgpu-demo`; fixed earlier with `projectSettings.rootDirectory = "webgpu-demo"`. For V27, after release, either create a fresh deployment with that rootDirectory or confirm the live alias’s deployment was built from the release commit; then `web_fetch` the alias and require HTTP 200 **and** the expected page content. `"READY"` alone is not proof.

---

## 2. Analysis B — Web research rounds 10–13 (primary sources, upstream-reported)

| Round | Source | Finding | Decision |
|---|---|---|---|
| 10 Rust CUDA | docs.rs/crates.io `cudarc 0.19.10` | Safe driver/NVRTC/cuBLAS wrappers; dynamic loading needs no build-time libs; CUDA 12.0–12.9 supported; `CudaContext`, `CudaStream`, `CudaSlice`, `compile_ptx`, `load_module`, `launch_builder` | **D-REF-001:** reference architecture only. No new external dependency in V27 (no cargo installed yet; supply-chain rules require exact pin/license/SBOM). Extend HCSUDA’s own crates first. |
| 10 Rust CUDA | NVIDIA `cuda-rust` / cuda-oxide / cutile-rs (09.2026) | SIMT Rust→PTX needs pinned Rust 1.99.1; Tile compiles JIT to cubin; PTX is portable to compatible GPUs | **D-REF-002:** do not claim cuda-oxide/cutile integration; HCSUDA keeps PTX-source migration + CPU oracle. |
| 11 SEO | GitHub docs + 2026 guides | Search indexes name, description, topics by default; README only with `in:readme`; topics ≤20, lowercase, ≤50 chars; social preview 1280×640, <1 MB; first-screen README should give one plain sentence + demo + quickstart | **D-REF-003:** set description/topics/homepage via `gh`, add OG/meta/favicon, embed annotated screenshots, grow README to ≥350 honest lines. Social preview upload remains an owner Settings action if no API path is available. |
| 12 Visual | Playwright docs (visual comparisons, aria snapshots, test options) | `toHaveScreenshot` waits for two identical captures; `animations:'disabled'`, `caret:'hide'`, `scale:'css'`; `stylePath`/`mask` hide volatile regions; ARIA snapshots capture roles/names/states; platform-specific baselines; thresholds last | **D-REF-004:** committed capture script + shot list + ARIA JSON; no global tolerance bump; label browser vs Android; no false phone proof. |
| 13 Release | `gh release create` manual + release guides | `--verify-tag` aborts on missing tag; `--generate-notes` respects `.github/release.yml`; checksum file beside assets; draft-first if approval is needed | **D-REF-005:** verify tag first, generate notes, attach sums, read generated notes before treating them as final. |

---

## 3. Analysis C — Code/Rust-CUDA state (what is real)

- Workspace: 5 crates (`hcsuda-ir`, `hcsuda-trans`, `hcsuda-ptx`, `hcsuda-rt`, `hcsuda-dlm`), **zero external dependencies** (`Cargo.lock:5-29`), 53 `#[test]` total (ir 18, trans 15, ptx 14, rt 1, dlm 5).
- HCSIR: 26 ops (`hcsuda-ir/src/lib.rs:63-120`), f32/u32/i32/bool, 8 buffers, f64 scalar interpreter, GLSL-450 lowering.
- Translator: 13 elementwise/scalar/2D forms (`translator.rs:448-536,620-651`), scanner 24 rules (`scanner.rs:38-160`), C++ mirror (`scanner.cpp:17-50`). GLSL output is byte-identical (`trans/end_to_end.rs:87-90`); other parity tests are substring/count asserts.
- PTX: C++ 8 FP32 opcodes (`ptx_import.cpp:177-192`); Rust 8 FP32 + 3 integer (`hcsuda-ptx/src/lib.rs:260-323`).

**Concrete gaps to fix in V27:**

| ID | Gap | Evidence | Fix package |
|---|---|---|---|
| R-01 | `sm_61` absent from BOTH target allowlists; PTX version 6.3 accepted | `hcsuda-ptx/src/lib.rs:226-236,74-84`; `src/translation/ptx_experimental/ptx_import.cpp:154-157` | add `sm_61` with positive/negative tests in both languages |
| R-02 | three Rust integer opcodes emitted as `f32` IR, tests expect `add p0,p1`; no C++ counterpart | `hcsuda-ptx/src/lib.rs:293-317,374`; `ptx/tests/parity.rs:148-173` | typed i32 ops in HCSIR C++/Rust or remove unsupported integer opcodes; no silent f32 relabel |
| R-03 | no `cudaLaunchKernel`; `cudaDeviceSynchronize`/`cudaGetLastError`/`cudaPeekAtLastError`/`cuCtxSynchronize` always success | `hcsuda_cuda_compat.h:70-79,369-375,467`; `mapResult` exists at `:87-99` | track CompatState last error, map launch/sync results, negative FFI tests |
| R-04 | `hcsProgramCreateSpirv`/`hcsKernelFromProgram` in C ABI but not forwarded by shim | `hcsuda.h:129-132`; `exports.c:107-132`; `hcsuda-rt/src/lib.rs:470-480,576-608` | forward program/kernel handles through shim with error mapping |
| R-05 | `api_version_string()` placeholder | `hcsuda-rt/src/lib.rs:621-626` | return real pinned ABI string |
| R-06 | no tensor/MMA ops; wgmma test rejects path | `cuda-api-matrix.md:30`; `ptx/parity.rs:40-43` | record as `UNSUPPORTED`, not silently accepted |
| R-07 | cargo/rustc not installed locally; CI has rust-toolchain job (`:184-196`) | live `Get-Command` negative; `.github/workflows/ci.yml:184-196` | install Rust toolchain (user-level) or record `SKIP` with exact reason |

---

## 4. Analysis D — Visual/SEO state (what is real)

- 58 screenshot files total; only **4** are current/evidence-backed (`docs/screenshots/v26/*`, 2026-12-10). Everything else is versioned provenance (`v10`, `v13` route sweeps, etc.).
- Studio has real design tokens (`studio.css:15-108`), theme toggle (`app.js:1079-1096`), density toggle, reduced-motion CSS, skip link, `aria-pressed`, `aria-live`, responsive breakpoints at 960/640 px and real reflow checks (`check_e2e_workflows.py:278-339`).
- Gaps: no light-theme screenshot; no tablet viewport; reduced motion checked only as a string (`check_a11y.ps1:102`) with two different values (`studio.css:114-121` 1ms vs `:397-399` .001ms); settings theme select not coupled to `data-theme` (`app.js:614-621`); no ARIA tree snapshots; no committed deterministic capture script; FIX-004 (`SKIP` counted as Passed) still open; no favicon (local server 401); no description/OG meta in `studio/index.html:3-7`; WebGPU demo equally thin (`webgpu-demo/index.html:1-6`).
- Live SEO: description exists but >120 chars, homepage stale (`webgpu-demo-eta.vercel.app`), topics `[]`; social preview not verifiable via API and no local image exists.
- README: 250 lines, definition after badges, no embedded screenshots; target ≥350 lines with first-screen one-liner and annotated images.

---

## 5. Failure taxonomy (extended from V26)

Inherited: `LEDGER_CONFLICT`, `STALE_REF`, `BUILD_PORTABILITY`, `SKIP_AS_PASS`, `UNVERIFIED_EXTERNAL_CLAIM`, `DLL_PATH_MISSING`, `VULKAN_FULL_MODEL_OOM` (B-007), `TOOLCHAIN_MISSING`, `CUDA_ARCH_UNSUPPORTED`, `CUDA_LAUNCH_UNVERIFIED`, `PARITY_BREAK`, `QUALITY_REGRESSION`, `OWNER_ACCESS_REQUIRED`, `THERMAL_GUARD`, `DOC_DRIFT`, `AUTH_SURFACE_GAP`, `ORPHAN_GPU_PROCESS`.

New in V27: `PTX_TYPE_MISMATCH` (integer opcode emitted as f32), `ARIA_EVIDENCE_MISSING`, `VISUAL_BASELINE_MISSING`, `SEO_FIELD_MISSING`, `RELEASE_ASSET_MISSING`, `CLOUD_COMMIT_MISMATCH`, `CITATION_DRIFT`, `RELEASE_NOTE_WRONG_SHA`.

**Repair policy:** three materially different, evidence-backed attempts per failure. Then a blocker with exact command, exit code and missing input. No bypass, no relabel, no endlessly retrying a blocked gate.

---

## 6. Work packages (execute in this order after this file exists)

### Phase 0 — REC (reconcile reality)

| ID | Package | Gate |
|---|---|---|
| V27-000 | Create `docs/v27/{STATUS,EVIDENCE_INDEX,FAILURES,DECISIONS,GATES,VISUAL_QA,SEO}.md` | files exist |
| V27-001 | Update all SHA claims to `567b06b…` with historical labels; no stale `51ba2d9` presented as current | grep shows no unlabelled stale SHA |
| V27-002 | Bump version 14.0.0 → 15.0.0 in CMake, header, pyproject, `__init__.py`, Cargo.toml/lock, sbom, CITATION, README, STATUS_CURRENT, PROOFS, release notes/history | `VERSION_MANIFEST_PASS base=15.0.0` + `DOC_CONSISTENCY_PASS version=15.0.0` |
| V27-003 | Fix RELEASE_NOTES wrong SHA and RELEASE_HISTORY/CHECKLIST context | doc gate |
| V27-004 | Re-run baseline gates on the bumped tree | all exit 0 recorded |

### Phase 1 — Code / Rust-CUDA port

| ID | Package | Gate |
|---|---|---|
| V27-010 | Install Rust toolchain locally (user-level, no sudo/admin) or record precise `TOOLCHAIN_MISSING` blocker | `cargo --version` exit 0 or blocker |
| V27-011 | R-01: add `sm_61` to Rust and C++ PTX allowlists with positive/negative tests | `cargo test -p hcsuda-ptx` green; C++ ptx tests green |
| V27-012 | R-02: typed integer parity — either real i32 IR/PTX semantics in both languages or remove unsupported opcodes with explicit `UNSUPPORTED` tests | no f32/i32 mismatch remains |
| V27-013 | R-03/R-05: real launch/sync error propagation in compat layer and `api_version_string()` | negative FFI tests pass |
| V27-014 | R-04: forward `hcsProgramCreateSpirv`/`hcsKernelFromProgram` through shim + Rust rt with error mapping | C ABI smoke test passes |
| V27-015 | R-06: document MMA/tensor ops as `UNSUPPORTED` with reject tests | no false accept |
| V27-016 | Run full Rust suite + CI-equivalent commands, record exact counts | `cargo test/build/fmt/clippy` exit 0; counts recorded |

### Phase 2 — Visual perfect-proof

| ID | Package | Gate |
|---|---|---|
| V27-020 | Commit `docs/scripts/capture-screenshots.mjs` + `docs/v27/VISUAL_SHOTLIST.json` (viewport/DPR/locale/timezone fixed, animations disabled, caret hidden, `fonts.ready`, token from server stderr/env, volatile values masked) | script exists and is executable via node |
| V27-021 | ≥6 current shots: desktop dark 1280×800, desktop light 1280×800, tablet 820×1180, mobile 390×844, reduced-motion 1280×800, dashboard 1440×900 | all PNGs non-empty, declared byte sizes in VISUAL_QA |
| V27-022 | ARIA tree snapshots via `Accessibility.getFullAXTree`, masked, committed under `docs/screenshots/v27/aria/`; check mode compares | `python tests/ui/capture_aria.py … --check` exit 0 |
| V27-023 | FIX-004: `SKIP` must not be counted as `PASS` in UI CTest wrappers | CTest output prints truthful SKIP counts |
| V27-024 | Theme drift: couple settings select to `data-theme`; unify reduced-motion value; extend a11y contrast to light pairs | a11y gate green for both themes |
| V27-025 | Add favicon + OG/description meta to Studio and WebGPU demo; create `docs/assets/social-preview.png` 1280×640 <1 MB | file sizes + meta checks |
| V27-026 | Update `docs/v27/VISUAL_QA.md` with provenance, bytes, per-file `last_reviewed`, browser-vs-Android truth | manifest complete |

### Phase 3 — Benchmarks, SEO, README

| ID | Package | Gate |
|---|---|---|
| V27-030 | Re-run hcsbench 30/5 on final binaries; save raw UTF-8 JSON; record verified counts and gaps | BENCH proof updated, no invented speedup |
| V27-031 | README ≥350 honest lines: first-screen one-liner, 3 embedded annotated screenshots with alt text, quickstart, proof links | line count + link check |
| V27-032 | Live SEO: `gh api PATCH` description ≤120 chars + homepage alias; `PUT /topics` with the real topic list; verify via `gh api` | live description/topics/homepage match plan |
| V27-033 | Social preview upload: try `gh api` repository social-preview endpoint; if unsupported, record `SEO_OWNER_ACTION` with exact Settings steps | either uploaded and verified or precise owner action |
| V27-034 | Write `docs/v27/SEO.md` with before/after values and verification commands | file + verification |

### Phase 4 — Hard gates (ordered)

| Gate | Requirement | Evidence | On fail |
|---|---|---|---|
| G-REC | V27-000…004 done; all SHAs/versions honest | gates exit 0 + grep | `LEDGER_CONFLICT` |
| G-RUST | V27-010…016 done; 53+ tests green, sm_61 typed correctly | cargo/CTest logs | `PARITY_BREAK`/`TOOLCHAIN_MISSING` (SKIP honest) |
| G-VISUAL | V27-020…026 done; ≥6 shots + ARIA + no SKIP-as-PASS | manifest + capture check | `VISUAL_BASELINE_MISSING` |
| G-BENCH | fresh raw JSON + verified counts + honest gaps | BENCH proof | `UNVERIFIED_EXTERNAL_CLAIM` |
| G-LOCAL | full local build + CTest + cargo + repo gates on final tree | exact commands/exit codes | `BUILD_PORTABILITY` |
| G-README | README ≥350, first screen, screenshots, proof links | line/link check | `DOC_DRIFT` |
| G-VERSION | 15.0.0 everywhere including CITATION/SBOM | version gate | `CITATION_DRIFT` |
| G-RELEASE | tag v15.0.0 on final commit, `gh release view` stable, assets + SHA256SUMS after build | release API | `RELEASE_ASSET_MISSING` |
| G-MAIN | `origin/main == main == release commit` | `git rev-parse` | `STALE_REF` |
| G-CLOUD | alias deployment == release commit (or explicitly documented dashboard rootDirectory) + HTTP 200 | `get_alias` + fetch | `CLOUD_COMMIT_MISMATCH` |
| G-HONESTY | A1/A2/A3/B-006/B-007/FIX-004/Q-NEW-01 and all SKIPs visible | sampling docs/README | `HONESTY_VIOLATION` |

**Order is binding:** no tag/release before G-LOCAL/G-README/G-VERSION; no cloud claim before G-RELEASE/G-MAIN; no “stable” word before G-HONESTY and the final review.

---

## 7. Loop discipline

1. Observe (git, docs, logs, gates). 2. Classify with failure ID. 3. Choose one package. 4. State one-sentence hypothesis. 5. Minimal reversible diff. 6. Focused test. 7. Full suite + `git diff --check`. 8. Record command/exit/UTC/bytes. 9. Reflect on root cause. 10. Three-repair bound. 11. Safe switch on blocker. 12. Two-plane check (proposer cannot edit evaluator/holdout/gates). 13. Non-regression first. 14. Repeat until DoD or precise blocker.

Rails: no model download/9B/Vulkan full run (B-007), no driver/BIOS/pagefile/global env changes, no forced OOM, no token in command line, no secrets/weights/`.part` in Git or installer, no cloud training/data upload, no self-promotion, no `SKIP → PASS`.

---

## 8. Checkpoint format

```text
UTC + local time / timezone
branch / HEAD / origin/main / main / tag
version across all seven sources
active package ID + plane
files changed (exact paths)
commands executed verbatim (with PATH/env prelude)
exit codes decimal + hex where relevant
test counts selected/passed/skipped/failed
hardware/OS/driver/toolchain versions
screenshot files + byte sizes + scope (browser vs AVD)
benchmark files + sample counts + verified counts
SEO before/after + verification command
release/tag/assets + SHA-256 sums
cloud deployment id + alias + HTTP status
known regressions/blockers + next single action
```

Ledger: `docs/v27/STATUS.md`, `EVIDENCE_INDEX.md`, `FAILURES.md`, `DECISIONS.md`, `GATES.md`, `VISUAL_QA.md`, `SEO.md`.

---

## 9. Definition of Done

- [ ] Version 15.0.0 in all seven sources, CITATION included.
- [ ] All stale SHAs labelled historical; `567b06b…`/final release SHA correct everywhere.
- [ ] Rust port extended (sm_61, typed parity, launch status, program/kernel forwarder, real API string) with green tests or a precise blocker.
- [ ] ≥6 current screenshots + ARIA snapshots + committed capture script + no SKIP-as-PASS.
- [ ] Fresh benchmarks with raw JSON and honest verified counts.
- [ ] README ≥350 lines with first-screen definition and annotated screenshots.
- [ ] Live GitHub description/topics/homepage verified; social preview uploaded or exact owner action recorded.
- [ ] Local build, all gates, release with assets/sums, main merge, cloud HTTP 200 and README proof all verified with commands/exit codes.
- [ ] No false claim about models, training, 9B, Vision DLM, Vulkan full model, phone QA or signing.

## 10. Non-claims

No DLM training/promotion, no 9B conversion, no Vision DLM, no Vulkan full-model run, no CUDA kernel binary/CUBIN/SASS, no external Rust crate dependency added in V27, no model download, no Authenticode, no clean-VM or physical-phone QA, no GPU timestamp claim on fresh P400 data without `--gpu-time`, no cloud training, and no claim that a browser viewport screenshot is an Android/phone proof. All external numbers in §2 are upstream-reported.

## 11. First actions after this file exists

`V27-000` → `V27-001` → `V27-002` (big-version bump) → `V27-010` (toolchain) → `V27-011`…`016` (Rust port) → `V27-020`…`026` (visual) → `V27-030`…`034` (bench/SEO/README) → final gates in order. Update `docs/v27/STATUS.md` after every package. No commit until G-REC/G-RUST/G-VISUAL/G-BENCH are recorded; then commit, merge, tag, release, cloud deploy in that order.

---

## 12. Vollständiges Planinventar (historisch vs. aktiv)

| Planlinie | Kern | Status 2026-12-10 |
|---|---|---|
| V1–V8 | C ABI, CPU/Vulkan, HCSIR, CUDA-Source-Subset, Wheels, Installer | historisch (`docs/MASTERPLAN_V4…V8_STABLE.md`) |
| V9 / V9.5 | Release-Gates, UI-Testmatrix, RSI, SHWTY Mobile | historisch (`docs/v9/**`, `docs/v9.5/MASTERPLAN.md`) |
| V10–V13 | RC-Härtung, REST-Rollen, agentische Plattform, UI-Redesign | umgesetzt (`docs/v10…v13/**`) |
| V14–V18 | KPI/UX, Kontrast, Prefill/Decode, Vault-Filter, v14.0.0 | umgesetzt (`docs/v14…v18/**`) |
| V19–V22 | Rust-CUDA-Clone, HCSIR-Parität, GGUF-Dequant, V22-Premise widerlegt | historisch/teilumgesetzt (`docs/v19…v22/**`) |
| V23/V24 | Qwen4-35B → 9B → durch DLM-Addendum superseded | historisch (`docs/historical/**`, `docs/v24/**`) |
| DLM | Qwen3.5 0.8B Hybrid-Block-DLM, CPU-Oracle-first | aktiv, Fixture-Forschung (`MODEL_TO_DIFFUSION.md`, `docs/dlm/**`) |
| V25 / V25.3 | Two-Plane-RSI, Memory Ledger, hcsdllm-Fassade, Hard Gate | historischer Checkpoint (`docs/v25/**`) |
| V26 | Reconciliation → Build/Test/Fix → Hard Gate; MinGW-Fix | abgeschlossen, Evidence (`docs/v26/**`) |
| V15 Release-Plan | proposed v15.0.0 with G-DOCS/G-VISUAL/G-SEO/G-RELEASE | **wird jetzt durch V27 ausgeführt**, soweit echt |
| **V27** | Big-Version, Perfect Visual, Rust/CUDA Port, Hard Gates | **dieser Plan, aktiv** |

Lesereihenfolge für Agenten: V27 → `AGENTS.md` → `docs/STATUS_CURRENT.md` → `docs/v27/*` → bei Bedarf V26/V25/V15 als Archiv. Chat-Verlauf ist nie Wahrheit.

---

## 13. Widerspruch-Register V27 (verpflichtend)

| ID | Widerspruch | Auflösung |
|---|---|---|
| X-01 | Doku-SHA `51ba2d9` vs. Real-HEAD `567b06b` | Git gewinnt; alte Werte historisch labeln |
| X-02 | `STATUS_CURRENT.md:11` `a1f1882` vs. HEAD | `a1f1882` = v14-Release-Commit, nicht aktuell |
| X-03 | `RELEASE_NOTES.md:3` `6f30b5f` als v14-Commit | falsch; `6f30b5f` = v13.0.1; korrigieren |
| X-04 | `CITATION.cff` 1.0.0-rc.1 vs. 14.0.0 | auf 15.0.0 heben; Gate um CITATION erweitern |
| X-05 | README Cloud `dpl_D8b8…` vs. Live-Alias `dpl_8PuJc9v…` | `get_alias` gewinnt; Doku aktualisieren, HTTP 200 erneut messen |
| X-06 | GitHub-Homepage `webgpu-demo-eta.vercel.app` vs. Alias | auf `https://hcsuda-webgpu-demo.vercel.app` setzen |
| X-07 | Topics `[]` vs. 20-Topic-Plan | echte 20 Topics per `gh api` setzen, live verifizieren |
| X-08 | `SKIP` wird von CTest als Passed gezählt | FIX-004: truthful count; SKIP nie als PASS |
| X-09 | Light-Token existiert, aber kein Light-Shot | neue Shots + Kontrast-Gate für beide Themes |
| X-10 | Settings-Theme-Select ohne `data-theme`-Kopplung | koppeln; Drift oxidiert nicht als „design choice" |
| X-11 | Reduced motion 1ms vs. .001ms + String-Test | einen Wert, berechnete Dauer testen |
| X-12 | Rust integer Ops als f32 emittiert, Tests erwarten f32 | typisierte Semantik oder explizit UNSUPPORTED; kein falscher Parity-Claim |
| X-13 | `sm_61` fehlt in C++ und Rust Allowlist | beide ergänzen + Positiv/Negativ-Tests |
| X-14 | `cuda*Sync/GetLastError` immer Success | echten Last-Error in CompatState + `mapResult` |
| X-15 | README 250 Zeilen/keine eingebetteten Shots vs. SEO-Ziel ≥350 | ausbauen, aber nur mit echten Beweisen |
| X-16 | Social Preview gefordert, `docs/assets/` fehlt | Bild erzeugen; Upload-Gate oder `SEO_OWNER_ACTION` |
| X-17 | WebGPU-Demo zeigt „v3.0.0-rc.1" vs. Release v14 | Demo ist eigenständig; kein Commit-Behauptungs-Claim; Metadata ergänzen |
| X-18 | Release-Assets in v14 vorhanden, `artifacts/` lokal fehlt | neue Assets nach finalem Build erzeugen, nicht erfinden |

Regel: Kein Widerspruch wird durch Umschreiben einer Zahl gelöst, die nicht durch Datei, Befehl oder API belegt ist.

---

## 14. Web-Recherche im Detail (Round 10–13)

### 14.1 cudarc 0.19.10 (docs.rs / crates.io)

- Safe Driver-, NVRTC-, cuRAND-, cuBLAS-, cuBLASLt-, NCCL- und cuDNN-Wrapper; drei Link-Modi: dynamic load, dynamic link, static link.
- `dynamic-loading` benötigt keine Bibliotheken zur Build-Zeit — attraktiv für eine optionale Pascal-Lane.
- Unterstützte CUDA-Versionen 11.4–11.8 und 12.0–12.9; CUDA 13.0–13.4 in aktueller Fassung. Pascal sm_61 ist also im 12.x-Fenster erreichbar, nicht unter CUDA 13.
- Kern-API: `CudaContext::new(0)`, `default_stream()`, `clone_htod`, `alloc_zeros`, `nvrtc::compile_ptx`, `ctx.load_module`, `module.load_function`, `stream.launch_builder(...).arg(...).launch(LaunchConfig::for_num_elems(n))`, `clone_dtoh`.
- **Entscheidung:** Referenzarchitektur; kein Import ohneCargo-Installation, License-Review, exakten Pin und SBOM-Eintrag. V27 erweitert die vorhandenen null-Dependency-Crates.

### 14.2 NVIDIA cuda-rust / cuda-oxide / cutile-rs

- Zwei Kernel-Modelle: SIMT (`cuda-oxide`, Rust→PTX, Rust 1.99.1 gepinnt) und Tile (`cutile-rs`, Rust≥1.89, JIT zu CUBIN).
- Laufzeit: `cuda-bindings`, `cuda-core`, `cuda-core-derive`, `cuda-async`.
- PTX ist architektur-portabel zum Treiber; Tile ist architektur-agnostisch.
- **Entscheidung:** Keine Integration in V27. HCSUDA behauptet keine cuda-oxide/cutile-Kompatibilität.

### 14.3 GitHub SEO 2026

- Ohne `in:readme` durchsucht GitHub standardmäßig nur Repository-Name, Description und Topics.
- Description: eine klare English-Sentence, ideal ≤120 Zeichen; Homepage ist kein direkter Ranking-Faktor, aber der nächste Klick.
- Topics: maximal 20, lowercase, Zahlen/Hyphen, ≤50 Zeichen; echte, gebräuchliche Tags wählen.
- Social Preview: PNG/JPG/GIF <1 MB, ≥640×320, 1280×640 empfohlen; Name + Ein-Satz-Wert + Produktansicht; Upload über Settings (API-Pfad prüfen).
- README: erste Zeilen = Name, klare Definition, Demo/Quickstart; zentrale Aussagen als Text, nicht nur Bild.
- **Entscheidung:** Description/Topics/Homepage per `gh` setzen; README ausbauen; Social-Preview-Bild erzeugen und Upload verifizieren oder als Owner-Aktion dokumentieren.

### 14.4 Playwright Visual QA

- `toHaveScreenshot` wartet auf zwei identische Aufnahmen; Standard `animations:'disabled'`, `caret:'hide'`, `scale:'css'`.
- `stylePath` blendet volatile Bereiche aus; `mask` überdeckt sie; `maxDiffPixels`/`threshold` erst nach Ursachenbereinigung, nie als globaler Hebel.
- ARIA-Snapshots (YAML des Accessibility Tree) prüfen Bedeutung, nicht nur Aussehen.
- Baselines sind browser-/plattformspezifisch; gleiche Umgebung für Erzeugung und Vergleich.
- **Entscheidung:** Commit-Skript + Shotlist + ARIA-JSON + Manifest; Browser-Shots nie als Android-/Telefon-Beweis ausgeben.

### 14.5 gh Release

- `gh release create <tag> --verify-tag --title … --generate-notes --notes <summary> <assets>`; `--verify-tag` verhindert versehentlichen Tag auf falschem Branch.
- `--generate-notes` respektiert `.github/release.yml`; generierte Notes vor Finalisierung lesen.
- SHA256SUMS neben den Assets erzeugen, nachdem die finalen Binaries fertig sind; veröffentlichte Assets nicht ersetzen.
- **Entscheidung:** Tag erst nach G-LOCAL/G-README/G-VERSION; Release erst nach Tag-Push; Cloud erst nach Release.

---

## 15. Rust-CUDA-Code-Landkarte

| Modul | Pfad | Realität |
|---|---|---|
| IR | `crates/hcsuda-ir/src/lib.rs:63-120` | 26 Ops, f32/u32/i32/bool, 8 Buffer, f64-Interpreter, GLSL-450-Lowering, 18 Tests |
| Translator | `crates/hcsuda-trans/src/translator.rs:448-536,620-651` | 13 Formen; Scanner 24 Regeln (`scanner.rs:38-160`); C++-Spiegel `src/translation/.../scanner.cpp:17-50`; 15 Tests |
| PTX Rust | `crates/hcsuda-ptx/src/lib.rs:74-84,226-236,260-323` | Version 6.3 akzeptiert; Allowlist ohne sm_61; 8 FP32 + 3 Integer-Opcodes; 14 Tests |
| PTX C++ | `src/translation/ptx_experimental/ptx_import.cpp:154-157,177-192` | Allowlist ohne sm_61; 8 FP32-Opcodes |
| Runtime | `crates/hcsuda-rt/src/lib.rs:470-480,576-608,621-626` | Built-in-Kernel namentlich; `api_version_string()` Placeholder; 1 Test |
| DLM Rust | `crates/hcsuda-dlm/**` | 5 Tests, CPU-Oracle, keine MMA/Tensor-Ops |
| C ABI | `include/hcsuda/hcsuda.h:129-132`, `src/core/shim/exports.c:107-132` | Program/Kernel-Symbols deklariert, nicht geforwardet |
| Compat | `hcsuda_cuda_compat.h:70-79,87-99,369-375,467` | `mapResult` vorhanden; Sync/GetLastError Always-Success |
| CI | `.github/workflows/ci.yml:184-196` | Rust-Jobs definiert; lokal kein cargo |

**Erweiterungsreihenfolge:** Toolchain → sm_61 → Typ-Parität → Launch-Status → Shim-Forwarder → API-String → UNSUPPORTED-Tests → Gesamtsuite. Jeder Schritt hat einen fokussierten Test vor dem Gesamtlauf.

---

## 16. Visuelle Akzeptanzmatrix

| Zustand | Viewport | Semantische Erwartung | Visueller Bereich |
|---|---|---|---|
| Desktop Dark | 1280×800 | eine H1, Theme-Button mit `aria-pressed`, Navigation erreichbar | Seite |
| Desktop Light | 1280×800 | identische Struktur, Light-Tokens, Kontrastpaare geprüft | Seite |
| Tablet | 820×1180 | Layout ohne horizontales Scrollen, Tabs erreichbar | Seite |
| Mobile | 390×844 | Skip-Link fokussierbar, Karten untereinander, keine Clipping | Seite |
| Reduced Motion | 1280×800 | gleiche Inhalte, berechnete Transition ≤1ms | betroffene Komponente |
| Dashboard | 1440×900 | KPI-Karten mit Textwerten (Zahlen nicht nur Bild) | KPI-Bereich |
| ARIA | alle | Rollen/Namen/States stabil, fluktuierende Werte maskiert | Accessibility Tree |

Einzelne Komponenten-Screenshots sind stabiler als Full-Page; Full-Page nur für Layout-Komposition. Jede Datei trägt `scope: browser|android-vm`, `captured_at`, `commit`, `last_reviewed`, `bytes`, `masked`.

---

## 17. Deterministisches Capture-Protokoll

1. Server lokal starten: `hcsbridge-rest.exe --port <frei>` (Loopback), Token aus stderr lesen, nie in CMD-Line.
2. Node-Skript `docs/scripts/capture-screenshots.mjs` mit Shotlist: `viewport`, `deviceScaleFactor`, `locale='de-DE'`, `timezoneId='Europe/Berlin'`, `colorScheme`, `reducedMotion`.
3. `page.goto`, `document.fonts.ready` awaited; `page.mouse.move(-1,-1)`; `animations:'disabled'`, `caret:'hide'`, `scale:'css'`.
4. Masken: Uhrzeit/Zeitstempel, Portnummern, Tokens, laufende Jobs; `stylePath` für dynamische Banner.
5. Zwei identische Aufnahmen abwarten, dann schreiben; Dateiname enthält Viewport + Theme.
6. ARIA: CDP `Accessibility.getFullAXTree`, Knoten auf role/name/value/state reduzieren, Masken anwenden, JSON speichern; `--check` vergleicht.
7. Manifest `docs/v27/VISUAL_QA.md` mit Bytes, Scope, Commit, `last_reviewed`.
8. Keine Toleranz-Erhöhung ohne untersuchten Diff;阈值 per Assertion, nie global.

---

## 18. SEO-Feld-Protokoll

| Feld | Vorher (live) | Ziel | Verifikation |
|---|---|---|---|
| description | langer Satz mit Sonderzeichen, >120 | eine klare englische Sentence ≤120 | `gh api repos/timfromhcs/HCSUDA --jq .description` |
| homepage | `https://webgpu-demo-eta.vercel.app` (stale) | `https://hcsuda-webgpu-demo.vercel.app` | `gh api … --jq .homepage` |
| topics | `[]` | 20 echte Topics (vulkan, cpu, cuda, llama-cpp, local-ai, edge-ai, onnx, gguf, diffusion, agent, mcp, rust, cpp, windows, android, offline-ai, inference, self-healing, webgpu, developer-tools) | `gh api … --jq '.topics|length'` = 20 |
| social preview | kein Bild | `docs/assets/social-preview.png`, 1280×640, <1 MB | Dateigröße + Upload-Status oder `SEO_OWNER_ACTION` |
| README | 250 Zeilen, Shots nur verlinkt | ≥350 Zeilen, 3 eingebettete Shots mit `alt`, Definition vor Badges | `wc -l` + Link-Check |

`gh repo edit` kann Description/Homepage/Topics setzen; alternativ `gh api -X PATCH` und `gh api -X PUT /topics`. Social Preview wird über die GitHub-Settings hochgeladen; falls kein API-Pfad verfügbar ist, wird das als Owner-Aktion mit exakten Schritten dokumentiert, nie als PASS.

---

## 19. Release-Asset- und Checksum-Protokoll

```text
1. G-LOCAL: cmake --build build/mingw-cpu --parallel 4  → EXIT 0
2. ctest --test-dir build/mingw-cpu --output-on-failure → 15/15
3. python -m pip wheel python/ --no-deps -w dist/       → hcsuda-15.0.0-py3-none-any.whl
4. Kopiere HCSUDA-Setup-x64.exe nach HCSUDA-v15.0.0-Setup-x64-CPU.exe (und Vulkan-Variante,
   falls aus dem windows-release-Build erzeugbar; sonst ehrlich als entfällt markieren)
5. Für jedes Asset: Get-FileHash -Algorithm SHA256 → <asset>.sha256
6. SHA256SUMS-v15.0.0.txt aus den finalen Dateien erzeugen
7. git tag -a v15.0.0 <final-commit> && git push origin v15.0.0
8. gh release create v15.0.0 --verify-tag --title "HCSUDA v15.0.0" \
     --generate-notes --notes "<ehrliche 3-Satz-Zusammenfassung>" <assets> SHA256SUMS-v15.0.0.txt
9. gh release view v15.0.0 --json tagName,isPrerelease,assets
```

Kein `artifacts/`-Ordner wird erfunden; falls nur der CPU-Installer lokal gebaut werden kann, werden die fehlenden Vulkan-Assets als `RELEASE_ASSET_MISSING` dokumentiert statt behauptet. Veröffentlichte Assets werden nicht überschrieben.

---

## 20. Cloud-Deploy-Protokoll

```text
1. get_alias hcsuda-webgpu-demo.vercel.app → deploymentId merken
2. Falls deploymentId != Release-Commit:
   vercel_create_deployment mit name/project, gitSource main@<release-commit>,
   projectSettings {framework: null, rootDirectory: "webgpu-demo"}
3. get_alias erneut → neue deploymentId
4. web_fetch/HTTP-GET auf Alias → Status 200 + erwarteter Seiteninhalt
5. Dokumentieren: deploymentId, alias, HTTP-Status, UTC, commit
```

`dpl_8PuJc9vC3QtDwUr3gJ4k1bcjvZk5` ist der aktuelle Alias-Stand (19:00Z), nicht mehr `dpl_D8b8…`. Ein READY-Deployment ohne HTTP-200 ist kein Gate-Pass. Die Demo zeigt historisch „v3.0.0-rc.1"; das ist kein Commit-Beweis und wird als solcher dokumentiert.

---

## 21. Gate-Befehlsreferenz (exakt, vor Final Tree neu zu messen)

```powershell
git diff --check
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-secrets.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-openapi.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-doc-consistency.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-version-manifest.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-shader-coverage.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-artifact.ps1 -Exe build\mingw-cpu\HCSUDA-Setup-x64.exe
python scripts\check_bench_table.py
python scripts\check_supply_chain.py
python scripts\hcs_ui_keyless_check.py check
python tools\hcsdllm\server.py --selftest
python tests\scripts\test_hcsdllm.py
python scripts\hcs_mem_budget.py selftest
python scripts\hcs_rsi2.py --self-test
python tests\python\test_hcsuda_py.py
$env:PATH = "C:\msys64\mingw64\bin;" + $env:PATH
cmake --build build\mingw-cpu --parallel 4
ctest --test-dir build\mingw-cpu --output-on-failure
cargo build --workspace
cargo test -p hcsuda-ir -p hcsuda-trans -p hcsuda-ptx -p hcsuda-rt -p hcsuda-dlm
cargo fmt -- --check
cargo clippy --workspace --all-targets -- -D warnings
node docs\scripts\capture-screenshots.mjs --shotlist docs\v27\VISUAL_SHOTLIST.json --out docs\screenshots\v27
python tests\ui\capture_aria.py --server build\mingw-cpu\hcsbridge-rest.exe --baseline docs\screenshots\v27\aria --check
gh api repos/timfromhcs/HCSUDA --jq '{description,homepage,topics:(.topics|length)}'
gh release view v15.0.0 --json tagName,isPrerelease,assets
git rev-parse HEAD origin/main main v15.0.0
```

Jeder Befehl wird mit Exit-Code und UTC in `docs/v27/EVIDENCE_INDEX.md` protokolliert. Ein negativer Exit wird nie durch Umdeutung in PASS verwandelt.

---

## 22. Decision log V27 (vorab festgehalten)

| ID | Entscheidung | Grund |
|---|---|---|
| D-000 | Git SHAs sind SSOT, Dokumente folgen | `git rev-parse` vs. vier Doku-SHAs |
| D-001 | Big-Version 15.0.0, nicht rc | Owner verlangt „big version"; vorheriger v15-Plan war proposed |
| D-002 | Keine externen Rust-Crates in V27 | keinCargo lokal, Supply-Chain-Pflicht, null-Dependency-Architektur erhalten |
| D-003 | sm_61 in C++ und Rust, nie nur einseitig | sonst neue Parity-Lücke |
| D-004 | Integer-Ops typisiert oder UNSUPPORTED, nie f32-getarnt | aktuelle Tests behaupten f32 für i32 |
| D-005 | Echte Launch-/Sync-Fehler statt Always-Success | `mapResult` existiert bereits, Stubs sind irreführend |
| D-006 | ≥6 Screenshots + ARIA, Scope-Labels pflicht | Browser ≠ Android-Vm ≠ Telefon-QA |
| D-007 | SKIP bleibt SKIP | CTest zählte es fälschlich als Passed |
| D-008 | Release erst nach lokalem Build und README | kein Release ohne Artefakt |
| D-009 | Cloud erst nach Release/Tag | alias == commit muss prüfbar sein |
| D-010 | Social Preview nur mit echtem Upload als PASS | sonst `SEO_OWNER_ACTION` |

---

## 23. Ownership- und Sicherheitsmatrix

| Aktion | Erlaubt in V27? | Bedingung |
|---|---|---|
| Rust-Toolchain user-level installieren | ja | kein Admin, kein globaler Env-Müll |
| Version/Dateien ändern | ja | nach REC-Beleg, `git diff --check` |
| Commit/Merge/Push | ja | explizit im Owner-Auftrag; kein Force-Push, keine Nutzerarbeit überschreiben |
| Tag + GitHub Release | ja | nach G-LOCAL/G-README/G-VERSION; `--verify-tag` |
| Vercel Deployment/Alias | ja | rootDirectory `webgpu-demo`; HTTP 200 |
| SEO-Metadaten per gh | ja | verifizieren, keine Keyword-Stuffing-Behauptung |
| Modellarbeit/Training/9B | nein | B-007 + keine Owner-Freigabe in diesem Auftrag |
| Vulkan-Fullmodellauf | nein | B-007 hart |
| Treiber/BIOS/Pagefile/System-DLL | nein | Rule 7 |
| Token in CMD-Line | nein | stderr/env/response file |
| SKIP → PASS | nie | Rule: Evidence before claims |

---

## 24. Historische Evidenz, die nicht neu behauptet wird

- V26: MinGW-Fix Exit 0, CTest 15/15, hcs_tests 279/283 (4 SKIP), V26-Masterplan 380 Zeilen, Android-VM-Screenshots, frische P400/CPU-Benchmarks, Commit `567b06b` auf `origin/main`.
- V25: Memory Ledger 12/12, hcsdllm 20/20 + 9/9, RSI-Split 0.8/0.1/0.1 seed 9501, P4-FP32-Parität 4.5776e-05 @43 °C.
- DLM: 427/488 Tensor-Inventare, CPU-Fixtures GREEN, kein promotetes Modell.
- Alte Releases: v14.0.0 mit 7 Assets, v13.0.1/v13.0.0/v12/v11 historisch.
- Alle obigen Zahlen sind Quellen zugeordnet und werden nicht als neue V27-Messung ausgegeben, solange sie nicht auf dem finalen Tree neu gemessen wurden.

---

*Made with love by HCSMedia & timfromhcs.*
