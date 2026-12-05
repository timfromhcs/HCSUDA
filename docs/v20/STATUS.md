# HCSUDA V20 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Plan: `docs/v20/V20_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-05 (Plan-Phase)

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | `docs/v20/V20_MASTERPLAN.md` erstellt: 12 lokale Gaps kartiert (G1–G12), SOTA-Referenzen mit Lizenz (OpenHands MIT, mini-swe-agent MIT, Aider Apache-2.0, llama.cpp MIT, nvpro/ignis-rs/Luth-Docs), Installationsarchitektur `tools/rea_mcp/` + OpenCode-Skill/Command, Basisdaten-Politik §5 (nie pushen), 11 Arbeitspakete, 12 Gates. |
| V20-000 | ⏳ | ADR-V20-001 + `.gitignore`-Härtung — als nächstes. |
| V20-001…010 | ⬜ | offen. |

## Log

- 2026-12-05: Plan erstellt; Reminder-Loop konfiguriert; V20-000 begonnen.

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | Masterplan erstellt (Gaps G1–G12, SOTA §2, Installationsplan §3, Pakete §4, Daten-Politik §5, Gates §6). Commit `cdacf0e`. |
| V20-000 | ✅ | ADR-V20-001 (ReAct + MCP-friendly + Prozess-Sandbox + Approval-Liste + Event-Sourcing + Condenser-lite) committed; `.gitignore` gehärtet (`rea/`, `upstream/`, `*.env`), SECRET_SCAN erweitert (REA_*/OpenRouter/Anthropic-Patterns) → `SECRET_SCAN_PASS (507 files)`; `git check-ignore` beweist `rea/test.env`-Ausschluss. Commit `0eb00e1`. |
| V20-001…010 | ⬜ | offen — V20-001 (REA-MCP-Server-Kern) startet als nächstes. |
