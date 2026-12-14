# V38 Status — execution ledger (plan: AGENTS_HCSUDA_V38.md)

```text
UTC: 2026-12-14
base: main @ c37663d (v17.0.0 published; tag v17.0.0 auf 2e22fae)
```

| Package | Status | Evidence |
|---|---|---|
| V38-001 Full-model sampling | DONE (measured, negative) | `docs/v38/SAMPLING_RESULT.md`: loop works, backbone collapses to token 198, exact 0.0 all step counts |
| V38-002 PTX corpus | DONE | parity.rs 11 → **13 tests** (mov-alias + sm_61 multi-op chain), `cargo test -p hcsuda-ptx` green |
| V38-003 SSE transport | PARTIAL (framing done) | chunked transfer live-verified (15 events, `docs/v38/sse_probe.py`); live generation remains documented follow-up in `SSE_DESIGN.md` |
| V38-004 Auth gate | DONE (evidence) | role ranks unit-tested (`test_rest.cpp:68ff`), 403 `role_forbidden` in transport (:1065); MCP tools read-only by design |
| V38-005 HF LoRA binary | DONE | `adapter_model.safetensors` 1,281,104 B uploaded, commit `b074f2b9…`, stat read-back exists=true |
| V38-006 Signing options | DONE (owner doc) | `docs/v38/SIGNING_OPTIONS.md` (Azure Artifact Signing empfohlen) |
| V38-007 Clean-VM sandbox | BLOCKED (host) | `scripts/sandbox/hcsuda-install-test.wsb` geliefert; WindowsSandbox.exe auf diesem Host nicht vorhanden (Feature nicht installiert / Elevation nötig) — Lauf beim Owner |
| V38-008 Docker GPU | DONE (finding) | `docs/v38/DOCKER_GPU.md`: TCC/WDDM-Ursache, Optionen ohne Systemänderung |
| V38-009 Termux ADR | DONE (draft) | `docs/v38/ADR-TERMUX.md`: GPLv3-Befund, Option C bleibt, Unterschrift Owner |
| V38-010 Final gates + merge | IN PROGRESS | gates below |

Research: 6 project searches + 6 web rounds (plan §1–2). Halts unchanged: B-007, A1–A3, R-03.
