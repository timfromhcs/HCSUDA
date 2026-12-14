# V37 Training Recipe — pre-registered 2026-12-14 (before any V37 run)

Teacher = this agent (fixture generation, disclosed synthetic) + Born-Again self-distillation.
Student = dQwen slice model (V34/V36 harness family, `scripts/hcs_v36_train.py` base +
new `--teacher-fixtures` / `--init-adapter` options in `scripts/hcs_v37_train.py`).

## Teacher fixtures (agent-generated, synthetic)
File: `docs/v37/teacher_fixtures.json` — token sequences in the slice vocabulary
(1..25 + MASK 32 replacing the V32 pattern tokens), categories:
EN-copy, EN-shift(+10 mod 25), DE-copy, DE-shift, TOOL-call-pattern, reverse.
Count: 36 sequences (length 8). Generated at recipe time, fixed before training.

## Generation 2 (Born-Again)
- Teacher for gen-2 = V36 attempt-2 model (base slice + delta c2707cc1…).
- Student init = gen-1 model (delta applied), trains a new delta2 on the same
  held-out split (seed+777 eval as in V34/V36) + teacher fixtures.
- Pre-registered success: held-out NLL(gen2) < 1.128787 (V36 attempt-2 stand)
  **or** < gen-1 measured in the same run. Otherwise record as-is (attempt budget 3 total).
- HF upload only if strictly better than 1.128787 (Read-back-SHA Pflicht).

## MoE-from-scratch (separate script, V37-003)
Toy-scale pipeline proof, not a 1B claim: embedding dim 32, 4 layers, MLP experts ×4
Top-2 routing vs dense baseline at matched parameter count, same generated token data,
same step budget. Success = report curves honestly either way; 1B extrapolation in
`docs/v37/MOE_1B_HOCHRECHNUNG.md` from measured step rates.
