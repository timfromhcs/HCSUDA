# V44 Status — execution ledger (plan: AGENTS_HCSUDA_V44.md)

```text
UTC: 2026-12-14
published: v17.0.1 (signed installer); V44 = dev stand on feat/v44-formats-training
```

| Package | Status | Evidence |
|---|---|---|
| V44-001 GGUF→ONNX | DONE | `scripts/hcs_v44_gguf_to_onnx.py`: 284 tensors → ONNX 1,504,797,373 B, `onnx.checker PASS`, identity outputs for first 3 tensors. Weight container, **not** an executable graph (labeled in script + plan §0.2) |
| V44-002 ONNX→GGUF roundtrip | DONE | back-conversion F32 GGUF 1,504,803,040 B; `hcsgguf` v3/284 tensors; sample max diffs 0.0 (3 tensors × first 1000 values) |
| V44-003 From-scratch (suite) | DONE | teacher corpus `docs/v44/teacher_corpus.txt` (45,535 B repo-docs text): dense 5.7437→2.9139 (495k params), moe 5.7016→2.7802 (429k), 300 steps each, suite's own Q8 export |
| V44-004 GUI progress | DONE | Train tab verified live in browser: RSI canvas + real server values ("Latest RSI loss 1.120 over 5 samples" after clicking Run RSI Step); shots `studio-train-tab.png` `A28D2115…`, `studio-train-rsi.png` `E34B3979…` |
| V44-005 Bench battery | DONE | `scripts/hcs_v44_bench_all.py` → `BENCH_ALL_PASS` (SWE real-bugs, V32 bench, RSI, WASM) in `docs/v44/BENCHMARKS.md` |
| V44-006 Final gates + merge | IN PROGRESS | this PR |

Research: 10 project (P1–P10) + 10 web (W1–W10) rounds. Halts unchanged: B-007, A2, A3, R-03.
Best published custom artifacts remain: slice `v36/adapter.pt` (NLL 1.128787),
LoRA-long `v43/lora_long/adapter_model.safetensors` (held-out 6.158).
