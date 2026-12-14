# V45 Status — execution ledger (plan: AGENTS_HCSUDA_V45.md)

```text
UTC: 2026-12-14
published: v17.0.1 (signed); V45 = dev stand → release 17.0.2 at the end
```

| Package | Status | Evidence |
|---|---|---|
| V45-001 Slice long (cosine) | DONE — **better** | 2000 iters cosine 0.4→0.02: held-out 3.462565 → **0.981602** (curve: 250:1.491, 750:1.034, 1500:0.983, 2000:0.982); beats V36 best 1.128787; uploaded HF `v45/adapter.pt` commit `b7eecc5c…` + metrics `085efadf…`, read-back 5993 B |
| V45-002 LoRA resume | DONE (negative) | from V43 adapter @ lr 5e-4: held-out 6.158 → 6.197, plateau-stop @50 — V43 adapter remains best LoRA, resume **not** uploaded |
| V45-003 Backend wiring | DONE | `/api/v1/rsi/status` now includes `training:{slice_heldout_nll:0.981602, lora_heldout_loss:6.157602, sources:2}` (live-verified; promotion stays false); Studio train tab shows the line (browser-verified, shot `27560A7E…`) |
| V45-004 Mobile A11y | DONE (code) | chips 48dp min-height + content descriptions (Modelle/Send), APK rebuild + AVD check in progress |
| V45-005 Bench battery + README | DONE | `docs/v44/BENCHMARKS.md` battery PASS (re-run in gates); README V45 section |
| V45-006 Hard gates | IN PROGRESS | this PR |
| V45-007 Release 17.0.2 | PENDING | after merge: bump → tag → workflow → sign asset → docs |

Research: 10 project (P1–P10) + 10 web (W1–W10) rounds. Halts unchanged: B-007, A2, A3, R-03.
Best artifacts now: slice `v45/adapter.pt` (0.981602), LoRA `v43/lora_long/` (6.158).
