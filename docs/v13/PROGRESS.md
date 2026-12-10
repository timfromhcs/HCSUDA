# v13 PROGRESS — commands and results

- W0 PASS: masterplan + loop docs + DESIGN.md exist; `git diff --check` exit 0.
- W1 PASS: `python tools/hcshf/client.py --selftest` → 10/10; token never in argv/URL, consent fail-closed.
- W2 PASS: `python scripts/hcs_convert.py --selftest` → 10/10; ordered stages, LoRA hot-swap rejected, SH/target validation.
- W3 PASS (fixture): `python scripts/hcs_train.py --selftest` → 5/5; real training BLOCKED (GPU_BUDGET, see FAILURES).
- W4 PASS: `python tools/hcsagent/core.py --selftest` → 10/10; goal/resume/budget, Allow/Ask/Deny, gate-edit blocked.
- W5–W8: documented blockers in `docs/v13/FAILURES.md` — no fake PASS.
- Next: W9 version 13.0.0 → builds → release → cloud → README.
