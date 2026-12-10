# DLM GATES — work-package and hard-gate ledger

Legend: `GREEN` (measured, artifact-backed), `PARTIAL`, `PENDING`, `BLOCKED` (exact input missing), `SKIP` (never a PASS).

## Work packages (addendum §14)

| ID | Status | Gate evidence / blocker |
|---|---|---|
| DLM-000 freeze manifests/licenses | PARTIAL | live revisions + LFS digests documented; `local_verification` corrected to `downloaded:false` — model files absent on disk; final license bundle pending |
| DLM-001 hardware probe | GREEN | redacted profile + CTest/Rust baseline archived 2026-12-09 |
| DLM-002 DiffusionLLM pin/tests | PARTIAL | commit `f66371d0…`; 81 tests pass; 1 Windows/WSL path failure recorded (no relabel to PASS) |
| DLM-003 Qwen3.5 tensor inventory | PARTIAL | 427 GGUF + 488 Safetensors tensor inventories documented from a prior session; files absent, no local hash re-verification; combined `architecture_report.json` pending |
| DLM-004 AR teacher baseline | PARTIAL | CPU llama.cpp smoke green (13.8 prefill / 5.8 decode t/s); Vulkan 9B run HALTED by OOM (B-007) — not a pass |
| DLM-005 0.8B CPU load/forward | PARTIAL | documented prior-session config/tokenizer load and bf16 CPU forward with logits (1,3,248320); files absent on disk, no local re-check; independent cross-check pending |
| DLM-006 tiny DLM math reference | GREEN | hand-checked mask/CE/denoise fixtures (`hcs_dlm_reference`), CPU/Vulkan parity kernels (`hcs_dlm_vulkan`); both in CTest 10/10 |
| DLM-007 design A/B/C ADR | PARTIAL | Design A selected on config+tensor evidence; formal A/B/C comparison later |
| DLM-008 conversion wrapper | PENDING | `initialized_untrained` contract defined, no promoted wrapper yet |
| DLM-009 attention/mask correctness | GREEN (fixture-level) | block mask matrix oracle + hand CE/denoise fixtures; no future-block leakage in reference math |
| DLM-010 CPU LoRA micro-step | GREEN | finite grads, loss decrease, atomic checkpoint, deterministic reload |
| DLM-011 short diffusion post-training | GREEN (fixture-only) | bounded CPU LoRA run; held-out synthetic NLL improved; checkpoint/reload exact; not a real-data claim |
| DLM-012 teacher trajectory cache | GREEN | resumable/deduped cache plus 4 real CPU teacher top-20 logit records with provenance |
| DLM-013 distillation baseline | GREEN (fixture-scale) | real CPU teacher top-20 logits, tokenizer alignment verified, KL improved, finite grads, atomic checkpoint; not a real-task quality claim |
| DLM-014 coding/tool specialization | PARTIAL | schema fixtures green with quarantine, no tool execution; model quality not measured |
| DLM-015 sampler optimization | PARTIAL | bounded reference sampler; correctness first, no speed claim |
| DLM-016 HCSUDA CPU runtime adapter | PARTIAL | bounded reference sampler with cancellation, memory cap, digest; C ABI/REST wiring pending |
| DLM-018 Rust port | GREEN (math parity) | `hcsuda-dlm` 5 tests, fmt/clippy clean; GPU/Rust inference port not claimed |
| DLM-019 vision-conditioned DLM | BLOCKED | text DLM not promoted; vision GGUF not downloaded; separate milestone |
| DLM-020 direct 9B conversion | BLOCKED | canonical Safetensors teacher deferred; no parameter-preserving 9B DLM |
| DLM-021 final evaluation/model card | GREEN (evidence-only) | honest measured table + explicit non-claims; no promoted model |
| DLM-022 Studio/packaging | GREEN | APK v10.2.0-rc.3 built, README/install/test aligned, `LOCAL_INSTALL_BAT_PASS`, debug/release boundary explicit |
| DLM-023 release candidate | BLOCKED | owner-controlled stable decision after all gates |

## Masterplan GUI/CLI gates

| Gate | Status | Evidence / blocker |
|---|---|---|
| Studio install button | GREEN | `hfInstallBtn` + `installRecommendedModel` + status region; static gate + CTest |
| Studio keyless + optional token | GREEN | default empty token; per-job `token` parsed by REST and passed to `DownloadJobs`; never stored/logged |
| SHWTY Mobile install | GREEN | Install dialog + keyless optional token + `.part`/SHA gate compiled into debug APK; `APK_BUILD_PASS` 157,689,052 B, SHA sidecar verified |
| CLI `hcsuda dlm` | GREEN | 9 subcommands, help, focused smoke + CTest |
| DLM-018 Rust port | PENDING | parity + `clippy -D warnings` |
| DLM-019 vision-conditioned DLM | PENDING | separate milestone after text DLM |
| DLM-020 direct 9B conversion | PENDING | adapter-only or `LOCAL_HARDWARE_LIMIT` |
| DLM-021 final evaluation/model card | GREEN (evidence-only) | `docs/dlm/MODEL_CARD.md`, no invented metrics |
| DLM-022 Studio/packaging | GREEN | `docs/dlm/PACKAGING_EVIDENCE.md`, APK + installer alignment |
| DLM-023 release candidate | PENDING | owner-controlled stable decision |

## Numerical gates (addendum §11.1)

Fixture-level subset GREEN via DLM-006/009/010/011/012/013: hand mask schedule, mask/unmask inverse, attention visibility matrix, seeded micro-step, finite loss/gradients, checkpoint identity, tokenizer round-trip, no future-block leakage, no protected-token corruption. Full-model numerical gates remain PENDING until a promoted model exists.

## Quality gates (addendum §11.2/§11.3)

All PENDING: fixed-corruption NLL; masked-token accuracy by noise/position; ECE calibration; held-out generation; reasoning/math; coding patch acceptance; tool-call JSON validity; multi-turn retention; refusal drift; zero NaN/Inf; 100 % deterministic restart; material improvement over untrained initialization; no memory breach. Speed is reported with raw samples, never used alone for promotion.

## Additive Vulkan DLM gates (ADR-DLM-006)

| Gate | Status | Requirement |
|---|---|---|
| V-DLM-I1 kernel parity | GREEN | hcsdlm verify: corrupt (exact), masked CE (float tolerance), denoise (exact), LoRA SGD; CTest hcs_dlm_vulkan 9/9 suite |
| V-DLM-I2 sampler equivalence | PARTIAL | tiny denoise step parity green; full reference-vs-Vulkan sampler on a real DLM checkpoint pending |
| V-DLM-I3 memory budget | BLOCKED | B-007: Vulkan 9B `-ngl 99` crashed the PC with OOM protection; no large-model Vulkan run without bounded plan + owner approval |
| V-DLM-T1 finite Vulkan step | GREEN | masked CE loss/grad and LoRA SGD match CPU oracle with finite values in hcsdlm train (tiny bounded tensors only) |
| V-DLM-T2 deterministic resume | PENDING | checkpoint/reload identical under seeded config |
| V-DLM-T3 held-out improvement | PENDING | trained > untrained on fixed-corruption NLL/accuracy |
| V-DLM-T4 0.8B/9B Vulkan claim | BLOCKED | 9B Vulkan run HALTED by OOM (B-007); 0.8B/9B Vulkan training/inference claims require a bounded memory plan and owner approval |

## Halt rule (2026-12-09T15:59Z)

After B-007, no Vulkan run that loads the 5.63 GB teacher or a full model may be started on this PC. Tiny bounded kernel tests (hcsdlm) remain allowed. Do not retry the failed offload with different flags, do not change driver/pagefile/BIOS, and do not classify the halt as a skip.

## Supporting build gates (2026-12-09)

- `cmake --preset windows-tests` + full build: green; `ctest --preset windows-tests`: 9/9 passed, 0 failed.
- `scripts/check-shader-coverage.ps1`: `SHADER_COVERAGE_PASS shaders=39 build_list=39`.
- `git diff --check`: exit 0 (only pre-existing CRLF warning on owner-owned `tests/unit/test_ir_vulkan.cpp`).
- llama.cpp b13099 CPU + Vulkan builds green (Vulkan `ggml-vulkan.dll` 43,608,576 B).

## Hard boundaries

- A trained 0.8B student from a 9B teacher is labelled **hybrid block-diffusion student distilled from Qwen3.5-9B-Abliterated**, not a converted 9B.
- No vision-DLM claim before V2 gates; no GGUF DLM support before a runtime/metadata contract exists.
- `SKIP` never equals `PASS`. No bypassing a gate to obtain a green status.
