# V25.3 Decisions — rationale ledger

> Owner decisions are quoted verbatim and never paraphrased. Engineering decisions link to ADR-V25-*.

- **D-V25-000 (owner, verbatim):** "Weil das geht hier und an diese Maschine angepasst und verbessert mit CUDA" — machine-scoped CUDA permission. `AGENTS.md` rule 8 stays global; ADR-V25-001.
- **D-V25-001 (owner, verbatim):** "dann autonom im endless loop bis ende abarbeiten" — bounded-until-DoD loop. ADR-V25-010.
- **D-V25-002:** Three research rounds before the plan. Consequence: V25.2 Round docs are the basis.
- **D-V25-003:** CUDA 12.9 + Python 3.11 + torch 2.7.1+cu126 pinned. ADR-V25-002.
- **D-V25-004:** Memory Budget Ledger shared across backends; B-007 adapted not waived. ADR-V25-003/009.
- **D-V25-005:** dLLM server is a thin local façade. ADR-V25-004.
- **D-V25-006:** RSI stays a harness loop with frozen model. ADR-V25-005.
- **D-V25-007:** Clone source-level only. ADR-V25-006.
- **D-V25-008:** UI keeps embedded vanilla HTML/CSS/JS. ADR-V25-007.
- **D-V25-009:** Doc counters generated from source. ADR-V25-008.
- **D-V25-010 (owner, verbatim, 2026-12-10):** "verschiebe es auf festplatte D" — `D:\HCSUDA` is the working copy, `C:` is the untouched backup. ADR-V25-024.
- **D-V25-011 (owner, verbatim, 2026-12-10):** "mach dann 3 Websearch runden dazu" — three additional rounds (4–6) executed; findings in V25.3 §3.
- **D-V25-012 (owner, verbatim, 2026-12-10):** "schreib einen deutlich ausführlicheren längeren Self healing loop masterplan" — V25.3, ~695 lines.
- **D-V25-013 (owner, verbatim, 2026-12-10):** "arbeite de autonom bis zum ende ab bis hard gate neues release main merge und cloud release build ging lokal auch und readme aktuellkster stand" — Hard Gate §20; explicit release/merge authorization.
- **D-V25-014:** Two-Plane admission control; proposer cannot edit evaluator/holdout/gate/budgets/audit. ADR-V25-011.
- **D-V25-015:** Non-regression on protected cases outranks local trigger gain. ADR-V25-012/014.
- **D-V25-016:** Three RSI splits and human owner gate. ADR-V25-013.
- **D-V25-017:** Canvas visualization is a self-contained vanilla fragment with `synthetic:true` always visible. ADR-V25-017.
- **D-V25-018:** Token auth on every endpoint; no `/invocations`-style gap. ADR-V25-018.
- **D-V25-019:** FP32-only on Pascal; thermal guard at ≥ 80 °C. ADR-V25-020/021.
- **D-V25-020:** Native C++ build recorded as `TOOLCHAIN_MISSING` (MSVC exit 1602, no admin) — no fabricated build claim.

*Made with love by HCSMedia & timfromhcs.*