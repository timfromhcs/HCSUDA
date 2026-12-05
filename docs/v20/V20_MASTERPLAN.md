# HCSUDA V20 Masterplan — „REA Agents“: lokale Agent-Loop-Replikation, Runtime-Deepening, MCP/Skill-Installation und Stable-Pfad

Stand: 2026-12-05 (Europe/Berlin). Basis: `main` @ `e1f988a` (V19 `v10.2.0-rc.1` veröffentlicht,
CI success, 252 C++ + 48 Rust Tests grün). Format und Arbeitspakete folgen dem bewährten
v16-Stil (Tabelle ID/Status/Ergebnis, Abschluss, Log). Dieser Plan ist der **aktive** Plan;
V19 ist abgeschlossen (`docs/v19/`).

**Ziel in einem Satz:** Die lokal dokumentierten Gaps (Timeline-Semaphores, Device-local
Memory, Timestamp-Queries, Agent-Loop ohne echte Tool-Calls) werden gegen 2026er SOTA-
Referenzen (OpenHands, mini-swe-agent, Aider, llama.cpp Function-Calling, nvpro/ignis-rs/
Luth-Vulkan-Patterns) legal repliziert — clean-room, kein Code-Diebstahl — als echter
lokaler ReAct-Agent-MCP-Server + OpenCode-Skill installiert, und der Stable-Pfad Richtung
`v10.2.0`/`v10.3.0` wird mit Evidenz abgearbeitet. **Basisdaten (Keys, geklonte Repos,
Modelle) werden nie gepusht.**

---

## 1. Lokale Gaps (verifiziert am 2026-12-05 aus Code + Doku)

| # | Gap | Quelle | Schwere |
|---|---|---|---|
| G1 | HEvent = Flow-Marker, kein Timeline-Semaphore; `HCS_CAP_TIMELINE_SEMAPHORE` ungenutzt | `docs/KNOWN_LIMITATIONS.md` Runtime | P0 |
| G2 | Buffers nur host-visible/coherent; kein Device-local + Staging für Diskrete GPUs | KNOWN_LIMITATIONS „Buffers“ | P1 |
| G3 | Keine GPU-Timestamp-Queries; `hcsbench` misst CPU-Wall-Clock submit+wait | KNOWN_LIMITATIONS | P1 |
| G4 | HCSIR GPU-Subset rein elementwise; Barrier/Atomics/Shared-Memory fehlen im GPU-Pfad | KNOWN_LIMITATIONS | P1 |
| G5 | HCSGraph = lineare Kette, kein echter DAG-Scheduler | KNOWN_LIMITATIONS | P2 |
| G6 | CUDA-Matrix: 14 Reihen „Unsupported“ (Atomics, Coop, Tensor, Managed Memory, …) | `docs/compatibility/cuda-api-matrix.md` | P2 |
| G7 | RSI-Loop/Agent ist Prompt-Heuristik ohne echten Tool-Call-Kreislauf (think→act→observe) | `src/api/rest` Agent-Stream, V11/V12-Pläne | **P0 — Kern dieses Plans** |
| G8 | Kein MCP-Server, der Agent-Tools (search/edit/run) vom lokalen LLM treibt | Repo-Inventar | P0 |
| G9 | Kein OpenCode-Skill/Command für ReAct-Agent-Nutzung | `~/.config/opencode/skills` (leer für agents) | P1 |
| G10 | Keine GPU-Zeit-Benchmarks → Benchmark-Claims bleiben wall-clock | `docs/v9/BENCHMARK_PROTOCOL.md` | P1 |
| G11 | Single-Device-per-Context, kein Multi-GPU/Peer | KNOWN_LIMITATIONS | P3 (nur ADR) |
| G12 | Persistenter Cache nur für Vulkan-Pipelines, nicht HCSIR-Module | KNOWN_LIMITATIONS | P2 |

## 2. SOTA-Referenzen zum legalen Replizieren (Clean-Room, Quellen 2026-12-05)

**Regel:** Algorithmen/Ideen/Muster übernehmen, **keinen Code kopieren**. Jede Replikation
bekommt eigene Tests gegen die eigene Spec und trägt Quelle+Datum in `docs/research/`.

### 2.1 Agent-Loops (für G7/G8/G9)

| Referenz | Was wir replizieren | Was wir bewusst nicht tun | Lizenz |
|---|---|---|---|
| **OpenHands** (86k★, MIT, arXiv:2511.03690) | ReAct-Loop + Event-Sourcing (immutable Events, replaybar) + Condenser (Zustandskompression) + MCP-first Dispatch | Docker-Sandbox (zu schwer für lokalen Loop), Cloud-UI | MIT |
| **mini-swe-agent** (Princeton, ~100-Zeilen-Kern, SWE-bench 76.8 %) | Radikale Einfachheit: **nur Bash als Tool**, zustandslos per `subprocess.run`, lineare History | „No compression“-Wette voll übernehmen (wir begrenzen Kontext), Approval-Modi | MIT |
| **Aider** (Apache-2.0) | Git-aware Edit-Zyklus: Edits → lint/test → repair-Reflection (max N Iterationen) | Repo-Map/PageRank-Heuristik (separates Thema) | Apache-2.0 |
| **OpenCode/Anthropic-Editor-Konvergenz** (5/13 Agents nutzen `str_replace_editor`) | Ein Standard-Edit-Tool mit oldString/newString + Fail-Closed bei Mehrfach-Treffern | Eigenes Harness (OpenCode existiert bereits) | MIT |
| **llama.cpp Function-Calling** (chat.h PR #9639, `--jinja`, [OI]-tools, Streaming-Deltas PR #12379, XML-Parser PR #16932) | Lokaler Tool-Call-Kreislauf: `llama-server --jinja` als Backends, [OI]-tools-Schema, Streaming-Akkumulation per Index, `finish_reason:"tool_calls"` | Eigene Parser-Replikation (wir konsumieren den Server-Endpoint) | MIT |

**Architektur-Entscheidung (ADR-V20-001, vor V20-001 zu schreiben):** ReAct (think→act→
observe), MCP-friendly (Built-ins + MCP-Tools), Sandbox = Prozessgrenze + Approval-Liste
(Muster der 2026-Leader: „ReAct für chirurgische Tasks, Plan-Style für autonome Multi-Step“).
Unser Loop ist **klein wie mini-swe-agent, MCP-first wie Goose, ehrlich wie HCSUDA**.

### 2.2 Vulkan-Runtime (für G1/G2/G3/G10)

| Referenz | Was wir replizieren | Quelle |
|---|---|---|
| **Timeline-Semaphore-Muster** | Ein 64-bit-Monotonie-Zähler pro Flow als „Master Clock“; `VkSemaphoreTypeCreateInfo` im pNext; host-signal/wait ersetzt Fence-Polling; Memory-Barrier bleibt getrennt (RAW-Beispiel aus nvpro) | nvpro-samples/vk_timeline_semaphore, Vulkan-Docs „Timeline Semaphores: Master Clock“, Luth multi-queue doc (2026-12-05) |
| **Device-local + Staging-Ring** | Zwei-Pass-Memory-Type-Selection (required+preferred → required-only), `StagingRing`-Muster (per-frame TRANSFER_SRC Ring, 16-Byte-Alignment bump-Alloc), `vkCmdCopyBuffer` + Barrier, Readback-Request-Bundle | ignis-rs README/Memory-Subsystem, Multi-GFX-Benchmark-Report |
| **Timestamp-Query-Ring** | `VkQueryPool` (8-Slot-Ring, kein Blocking), `vkCmdWriteTimestamp` TOP/BOTTOM, `vkGetQueryPoolResults` mit `VK_QUERY_RESULT_64_BIT\|WITH_STATUS`, `timestampPeriod` → ms; Fence des *vorherigen* Frames | Multi-GFX-Benchmark-Report, Vulkan-Docs Profiling |
| **Upload-Timeline (später)** | Transfer-Queue + „latest finished upload“-Timeline statt per-Ressource-Fences | Vulkan-Docs „Synchronization and Streaming“ |

### 2.3 Explizit NICHT repliziert (Legalität/EULA)

- ZLUDA-Binär-Interception (EULA-Verbot, AMD-Ausstieg 2024) — bleibt in `docs/research/`
  als negative Referenz.
- NVIDIA CUBIN/SASS-Decoding; Proprietäre Modell-Gewichte; proprietary UI-Assets.
- **Kein fremder Code wird committed** — nur eigene Implementierungen gegen eigene Spec.

## 3. REA-Agents-Installationsplan auf diesem PC (V20-001–004)

Ziel: ein **echter, lokaler, lauffähiger ReAct-Agent** als MCP-Server + OpenCode-Skill +
Commands — ohne Cloud-Zwang, API-Keys optional.

```
tools/rea_mcp/
  server.py          MCP-stdio-Server (JSON-RPC 2.0, initialize/tools/list/tools/call)
  agent_loop.py      ReAct-Kern: think→act→observe, max_steps-Bound, Event-Log (JSONL, replaybar)
  tools_local.py     Built-ins: fs_read, fs_edit(str_replace fail-closed), bash(approval-liste),
                     hcsuda_probe (lokal: hcsdoctor --json), rg_search
  backend_llama.py   llama-server [OI]-Client (--jinja tools, Streaming-Akkumulation, retry)
  backend_openai_compat.py  optionaler Cloud-Client (liest Key aus lokaler ENV — nie im Repo)
  selftest.py        stdio-Handshake + tools/list + 1 Tool-Call + Loop-Smoke (ohne LLM: scripted policy)
~/.config/opencode/
  skills/rea-agents/SKILL.md      Skill-File (Name/Trigger/Beispiele)
  command/rea.md                  Command /rea "<task>" → startet Loop-Session
  config (mcp add --global)       rea-agents → python tools/rea_mcp/server.py (stdio)
  secrets/rea.env                 OPTIONAL: REA_OPENROUTER_API_KEY=… (NIE im Repo, nie gepusht)
D:\rea\                           Lokale Arbeitsdaten des Agents (Logs/Event-Store), nie im Repo
```

**Backend-Priorität:** 1) lokaler `llama-server --jinja` (bereits via hcsinfer-Toolchain
vorhanden, kein Key nötig, Modelle klein — ehrliche Qualitäts-Grenzen), 2) OpenRouter/
Anthropic via optionaler lokaler Key-Datei. Jede Antwort protokolliert **welches Backend
und Modell** tatsächlich geantwortet hat (V19-Ehrlichkeitsregel).

**Approval-Modell (Sicherheit):** `bash` nur mit Allow-Liste (`git status`, `ctest`,
`cargo test`, `rg`, `python tests/...`), Writes nur innerhalb `D:\HCSUDA` und `D:\rea`,
`fs_edit` fail-closed bei Mehrfach-Treffern (OpenCode-Muster), Event-Log ist append-only.

## 4. Arbeitspakete (v16-Stil, ein aktives Paket, Checkpoint je Paket)

| ID | Paket | Abnahme |
|---|---|---|
| V20-000 | ADR-V20-001 (ReAct+MCP-friendly+Sandbox-Modell) + Repo-Baseline + `.gitignore`-Härtung (`*.env`, `D:\rea`, `artifacts/local/`) | ADR committed, `git check-ignore` beweist Ausschluss |
| V20-001 | **REA-MCP-Server-Kern:** `server.py` (stdio JSON-RPC: initialize, tools/list, tools/call, ping) + 5 Built-in-Tools fail-closed | `selftest.py` → `REA_MCP_HANDSHAKE_PASS tools=5`, echo-Init über echte Pipe |
| V20-002 | **ReAct-Loop + Event-Sourcing:** `agent_loop.py` (max_steps, JSONL-Events replaybar, Condenser-lite: ältere Observations → Summary) | `selftest.py --loop scripted` → `REA_LOOP_PASS steps≤6 events=N replay=bit-identisch` |
| V20-003 | **llama.cpp-Backend:** `backend_llama.py` gegen lokalen `llama-server --jinja` (tools-Schema, Streaming-Delta-Akkumulation, Backend-/Modell-Protokoll) | Smoke mit laufendem Server → `REA_LLM_TOOLCALL_PASS tool=<name>`; ohne Server → ehrlicher SKIP |
| V20-004 | **Installation:** `opencode mcp add rea-agents --global`, Skill-File `~/.config/opencode/skills/rea-agents/SKILL.md`, Command `/rea`, Key-Skeleton in `~/.config/opencode/secrets/rea.env` (optional, lokal) | `opencode mcp list` zeigt `rea-agents connected`; Skill/Command-Dateien existieren; `git status` saubé (nichts davon im Repo) |
| V20-005 | **Erste echte Agent-Aufgabe im Repo:** Loop führt eine kleine, echte V20-Aufgabe aus (z. B. Doc-Typo-Fix oder Test-Run-Report) mit vollständiger Event-Trail-Evidenz | `D:\rea\events\<ts>.jsonl` + Abschiedsreport; Änderungen landen als normaler Commit mit Loop-Referenz |
| V20-006 | **Timeline-Semaphore-Replikation (G1):** Flow-Timeline hinter Capability-Gate (`timelineSemaphore`), host-signal/wait, Fence-Fallback unverändert | Neuer C++-Test: `flow_timeline_signal_wait_pass`; Validation-Layer 0 neue Fehler; Fallback-Pfad unverändert grün |
| V20-007 | **Timestamp-Queries (G3/G10):** QueryPool-Ring (8 Slots) im Vulkan-Backend, `hcsbench --gpu-time` Spalte, Protokoll-Update (GPU-ms vs wall-clock getrennt) | Benchmarks zeigen echte GPU-ms auf 680M; README/Bench-Tabelle generiert aus Rohdaten |
| V20-008 | **Device-local + Staging-Ring (G2):** Two-Pass-Memory-Type-Selection, Staging-Ring (per-frame TRANSFER_SRC), Copy+Barrier-Pfad hinter Capability-Gate; UMA bleibt direkter Pfad | Tests: discrete-sim (best-effort) + 680M unverändert grün; Memory-Accounting aktualisiert |
| V20-009 | **HCSIR-GPU-Erweiterung (G4):** `and/or/xor/shl/shr` (aus V19-006) im GLSL-Lowering auf GPU (bereits in V19 lower_glsl vorhanden) → echter Vulkan-Dispatch-Test | `hcsir_generated_bitwise_runs_on_vulkan` PASS |
| V20-010 | Stable-Pfad: 6-Preset-Sweep + Gates + `v10.2.0`- oder `v10.3.0-rc.1`-Tag-Entscheidung (Owner) | Alle Gates grün, Release-Kandidat dokumentiert |

**Endless-Loop-Betrieb:** Reminder-Automation (15-Min-Takt) stößt „nächstes offenes Paket
aus §4 abarbeiten + Checkpoint committen“ an; Stop-Kriterium je Paket wie V19 (Abnahme oder
3 evidenzgeleitete Ansätze → klassifizieren); **kein unbegrenzter Unattended-Modus** — der
Reminder ist Anstoß, keine Selbstausführung.

## 5. Basisdaten-Politik (nie pushen)

| Daten | Ort | Git? |
|---|---|---|
| API-Keys (`REA_OPENROUTER_API_KEY`, …) | `~/.config/opencode/secrets/rea.env` | **nie** (außerhalb Repo + `.env`-Ignore) |
| Geklonte SOTA-Repos (OpenHands etc., falls gezogen) | `D:\rea\upstream\` | **nie** |
| Agent-Event-Logs, Loop-Arbeitsdaten | `D:\rea\events\` | **nie** |
| Lokale Modelle/GGUF | bestehende Modellpfade (modell-vault) | **nie** |
| Eigener Code (server.py, agent_loop.py, …) | `tools/rea_mcp/` | **ja** (MIT, unser Code) |
| MCP/Skill-Registrierung | `~/.config/opencode/…` | **nie** (User-Konfig) |

Doppelte Absicherung: `.gitignore`-Einträge + `SECRET_SCAN` erweitert um
`REA_[A-Z_]*KEY`-Muster + Pre-Push-Check `git status --ignored`.

## 6. Gates (V20)

| Gate | Kriterium |
|---|---|
| REA-G1 | MCP-Handshake + Tools-List über echte Pipe (kein Mock) |
| REA-G2 | Loop-Replay: zwei Läufe mit gleicher Policy → bit-identisches Event-Log |
| REA-G3 | Jede LLM-Antwort nennt Backend+Modell; ohne Backend → ehrlicher SKIP |
| REA-G4 | `opencode mcp list` zeigt connected; Skill/Command existieren außerhalb des Repos |
| REA-G5 | Kein Key/Datum aus §5 im Index (`git status --ignored` + SECRET_SCAN) |
| RT-G1 | Timeline-Semaphore: Validation-Layer 0 neue Fehler; Fence-Fallback unverändert |
| RT-G2 | GPU-Timestamps: hcsbench --gpu-time auf 680M mit echten Werten, Tabelle generiert |
| RT-G3 | Staging-Ring: UMA-Pfad unverändert (kein Perf-Regression > 5 % Median) |
| G-Sweep | 6-Preset-Sweep + alle bekannten Gates vor jedem Merge/Tag |

## 7. Log

- 2026-12-05: V20-Plan erstellt nach lokaler Gap-Analyse (17 Limitationen, 14 CUDA-Unsupported)
  und SOTA-Research (OpenHands/mini-swe-agent/Aider/OpenCode-Harness-Vergleiche 2026-03…11,
  llama.cpp Function-Calling PRs #9639/#12379/#16932, nvpro Timeline-Sample, ignis-rs Memory,
  Luth Multi-Queue, Vulkan-Docs Profiling/Streaming). V20-001 startet.

*Made with love by HCSMedia & timfromhcs.*
