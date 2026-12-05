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
| V20-001 | ✅ | **REA-MCP-Server-Kern grün:** `tools/rea_mcp/server.py` (stdio JSON-RPC 2.0: initialize/tools/list/tools/call/ping, Notification-korrekt ohne Response) + 5 fail-closed Built-ins (`rea_fs_read` 64-KiB-Bound, `rea_fs_edit` str_replace fail-closed bei 0/>1 Treffern + CRLF-Erhalt, `rea_bash` Allow-Liste + 120-s-Bound, `rea_rg_search` 200-Lines-Bound, `rea_hcsuda_probe` honest-missing). `selftest.py` über echte Pipes: **`REA_MCP_HANDSHAKE_PASS tools=5 checks=12`** (Handshake, Tools-Liste, fs_read, Edit-Fail-Closed ×2, Edit-Success, Bash-Verweigerung, Bash-Ausführung, rg-Treffer, Probe-Feld, Unknown-Tool). Server-Fehler→`isError`-Result statt Crash. |
| V20-002 | ✅ | **ReAct-Loop + Event-Sourcing grün:** `tools/rea_mcp/agent_loop.py` (think→act→observe, max_steps-Bound, append-only JSONL, Condenser-lite: Kontext fasst alte Observations zusammen, Log behält Volltext) + `test_loop.py`: **`REA_LOOP_PASS events=10 replay=bit-identisch condenser=ok bound=ok`** — REA-G2 (bit-identische Logs bei gleicher Policy), Event-Envelope/Sequenz, Fail-Tool→Observation statt Crash, Replay-Gleichheit, Condenser (40k-Char-Observation im Kontext summiert, im Log voll), max_steps-Bound. Fix währenddessen: Test-Dispatch musste `rea_fail` wirklich failen lassen (Test-Bug, nicht Loop-Bug). |
