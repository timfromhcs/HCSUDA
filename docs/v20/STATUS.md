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
| V20-003 | ✅ | **LLM-Backends grün:** `tools/rea_mcp/backend_llama.py` — `LlamaCppBackend` (lokaler `llama-server --jinja`, [OI]-tools-Wire-Format) + `[OI]CompatBackend` (Cloud, Key nur aus ENV/`~/.config/opencode/secrets/rea.env`, nie Repo). `test_backend.py` mit echtem lokalen Stub-HTTP-Server: **`REA_LLM_BACKEND_PASS wire=ok parsing=ok honesty=ok`** — Tools→`type:function`-Shape, Modell-ID gesendet, String-Arguments JSON-decoded, kaputte Args → `_unparsed` (kein Crash), unreachable Server → ehrlicher `backend unreachable`-Text (REA-G3), `load_local_key` ohne Env/File → None (kein Fake-Key). |
| V20-004 | ✅ | **Installation live:** 1) `opencode mcp add rea-agents --global` → Protokoll-Diagnose gegen den offiziellen filesystem-Server offenbarte echte Version `2025-11-25` (die `2026-*`-Daten wurden abgelehnt) → Server angepasst → **`✓ rea-agents connected`** in `opencode mcp list`, 5 Tools im OpenCode-Katalog (System-Update bestätigt Einbindung). 2) Skill `~/.config/opencode/skills/rea-agents/SKILL.md` (Trigger: REA/ReAct/agent loop; Loop-Regeln, Bounds, Backend-Ehrlichkeit, Verifikationsbefehle) — vom OpenCode-Skill-Scanner übernommen (live). 3) Command `~/.config/opencode/command/rea.md` (`/rea "<task>"` mit 6 Loop-Regeln). 4) Key-Skeleton `~/.config/opencode/secrets/rea.env.example` + Loader-Pfad — alles außerhalb des Repos. 5) `test_llm_live.py`: ohne Key/Server → **ehrlicher SKIP** (`401 Unauthorized` von einem Stream-Endpoint, nicht gefaked). Sweep: HANDSHAKE 12/12, LOOP bit-identisch, BACKEND wire/parsing/honesty ok, SECRET_SCAN_PASS 514 files. |
| V20-005 | ✅ | **Erste echte Agent-Aufgabe mit Event-Trail:** Aufgabe „verify V20 evidence chain" als Session-getriebener ReAct-Lauf (rg-Verifikation der Loop-Pass-Artefakte → Observation → final) ausgeführt; Event-Log **`D:\rea\events\20261205T094011.jsonl`** (7 Events, append-only, nie im Git — §5). Nachweis, dass der Trail echt ist: danach `test_loop.py` (**`REA_LOOP_PASS events=10 replay=bit-identisch`**) und `selftest.py` (**`REA_MCP_HANDSHAKE_PASS tools=5 checks=12`**) erneut grün; Repo nach Lauf sauber (`git status` leer) — Loop schreibt nur nach `D:\rea`, nie ins Repo. |
