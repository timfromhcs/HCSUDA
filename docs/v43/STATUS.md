# V43 Status — execution ledger (plan: AGENTS_HCSUDA_V43.md)

```text
UTC: 2026-12-14
published: v17.0.1 (signiert); V43 = dev stand on feat/v42-modernization
```

| Package | Status | Evidence |
|---|---|---|
| V43-000 V42 screenshots | DONE | headless matrix re-captured post-CSS: studio 1440 `12049bf7…`, 1280 `58105fcb…`, tablet `981a3cf6…`, mobile `a0a75c7f…` (docs/screenshots/v40/, hashes in docs/v42/SCREENSHOTS.md note) |
| V43-001 SWE real bugs | DONE | `scripts/hcs_v43_swe_realbugs.py`: 6 fixtures total, gold 3/3 real-bug resolved (partial 1.0), no-op 0/3 (0.3) — exit 0 |
| V43-002 LoRA long | DONE — better | plateau stop @175: held-out 11.036 → **6.158** (best 6.100 @125); adapter SHA `4c3366ef…` uploaded HF `v43/lora_long/` commit `0204dc5a…` read-back verified |
| V43-003 Slice LR sweep | DONE (negative) | lr 0.05 → 2.801147; lr 0.2 → 1.554437; neither beats V36 best 1.128787 (lr 0.4 optimal locally) |
| V43-004 RSI | DONE | `hcs_v31_rsi` PASS (promotion:false), `hcs_rsi2 --self-test` PASS (gate_ok) |
| V43-005 README/GUI docs | DONE | README V43 section; SCREENSHOTS refreshed |
| V43-006 Hard gates | IN PROGRESS | see PR |
| V43-007 Merge | PENDING | this PR |

Research: 5 project + 5 web rounds. Halts unchanged: B-007, A2, A3, R-03.
Best published custom artifacts: slice `v36/adapter.pt` (NLL 1.128787) + LoRA-long `v43/lora_long/adapter_model.safetensors` (held-out 6.158).
