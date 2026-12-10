# V28 Training proof — synthetic CPU diffusion runtime (2026-12-10T20:31Z)

> This is a **runtime test on a tiny randomly initialised synthetic model**. It is not a trained DLM, not dQwen3.5 equivalence, and not evidence of model quality. No model file was downloaded or loaded; `models/` contains no GGUF/Safetensors (E-05).

## Command and result

```text
python scripts/hcs_dlm_runtime_train.py selftest
  → DLM_RUNTIME_TRAIN_SELFTEST_PASS, EXIT=0
python scripts/hcs_dlm_runtime_train_test.py
  → DLM_RUNTIME_TRAIN_TEST_PASS, EXIT=0
ctest --test-dir build/mingw-cpu --output-on-failure
  → 17/17 CTest targets (14 passed, 3 explicitly Skipped), EXIT=0
```

## Measured configuration

| Field | Value |
|---|---|
| backend | `torch-cpu` (torch 2.7.1+cu126 in `.venv-cuda-pascal`, auto-re-exec from system Python) |
| version / seed | 16.0.0 / 9501 |
| model | embedding + positional parameters + 1 TransformerEncoderLayer (dim 32, 2 heads) + linear head |
| vocab / seq / mask_id | 32 / 32 / 32 |
| objective | masked diffusion CE on masked positions only, survival `alpha_t = 1 - t` |
| schedule | `t = 0.5 + 0.4*random()`, deterministic per seed; corruption `u = ((i*7+3+seed) % 11)/11` |
| optimizer | AdamW lr 0.005, grad-norm clip 1.0, 40 steps |
| loss first5 → last5 | **3.536922883987427 → 0.44153578877449035** |
| loss min / max | 0.2651508152484894 / 4.090818881988525 |
| checkpoint | `artifacts/dlm_runtime_train/latest.pt` SHA-256 `b6b7c5004c334c672a2d807562319ee63435ef393bef7a51658579d8b62938e6` |
| state digest | `24677b6510fe3a51198c52c8e8b75be9b1319c2b4d03db900a79cf4585abaf4e` |
| reload max logits delta | **0.0** |
| flags | `synthetic:true`, `promoted:false`, no URL/remote field |

## Gates satisfied

- finite loss for every step; loss decreases across the seeded schedule;
- real backward pass and optimizer step (not a fixture-only loss print);
- atomic checkpoint with SHA-256 and reload identity;
- constrained to loopback/offline: no model download, no llama.cpp, no Vulkan, no network call;
- registered as two CTest targets with `DEPENDS` ordering.

## V29 CI patch — torch-free backend

Hosted CI for `700d811` failed because the runner has no `torch`. The script now falls back to a stdlib-only synthetic masked-diffusion optimiser:

| Backend | Path | Measured loss first5 → last5 | Checkpoint |
|---|---|---|---|
| `torch-cpu` | local venv, auto-re-exec from system Python | 3.536922883987427 → 0.44153578877449035 | `b6b7c500…` |
| `python-stdlib` | forced with `HCS_DLM_RUNTIME_FORCE_STDLIB=1`, equivalent to hosted CI | 3.3920854477369553 → 2.1436842053951772 | `719677a7…` |

Both backends perform a real optimizer update and checkpoint reload with delta 0; `hcs_dlm_runtime_train_test.py` accepts either backend. CTest with the forced fallback: 19/19 targets, EXIT=0.

## Non-claims

No pretrained model trained or converted, no teacher logits used, no KL distillation claimed, no 9B/Vulkan run (B-007), no quality metric, no DLM promotion, no dQwen3.5 parity. The PyTorch warning about missing NumPy is an environment warning from torch import; the test does not use NumPy.

*Made with love by HCSMedia & timfromhcs.*
