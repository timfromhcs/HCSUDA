# HCSUDA v14 HARDEN — Self-Healing Build/Test/Fix loop bis alle Gates hart sind

> Active with `goal v14`. 2026-12-10. Owner: HCSMedia & `timfromhcs`.
> Current stable: v13.0.1 in preparation (v13.0.0 published); truth: `docs/STATUS_CURRENT.md`.

## 0. Ziel

Alle dokumentierten Blocker und weichen Stellen in einen **harten, wiederholbaren Build/Test/Fix-Loop** überführen: Android SDK installiert, Docs-Links grün, MCP-Tools verified/hardened, Mobile APK gebaut, alle Versionen/README/Releases aktuell und ehrlich. `SKIP` bleibt nie `PASS`.

## 1. Research (3 Runden 2026-12-10)

### Runde 1 — Android SDK

- Offizielle cmdline-tools: `https://dl.google.com/android/repository/commandlinetools-win-15859902_latest.zip`, SHA-256 `90ae805d20434428bffcb699c290860f19bb5f66a67e6b330067e3de801fb04a` (Arm Learning Paths, 2026).
- Struktur **muss** `ANDROID_HOME/cmdline-tools/latest/{bin,lib,NOTICE.txt,source.properties}` sein — kein doppeltes `cmdline-tools/cmdline-tools`.
- Pakete: `sdkmanager --sdk_root=... "platform-tools" "platforms;android-35" "build-tools;35.0.0"`, Lizenzen `sdkmanager --licenses` (CI: `for(...){'y'} | sdkmanager --licenses`).
- `sdkmanager` ist deprecated zugunsten `android sdk`; für bestehende Skripte bleibt sdkmanager nutzbar.
- `ANDROID_HOME` auf SDK-Root setzen, nicht auf `latest`; `platform-tools` und `cmdline-tools/latest/bin` in PATH.

### Runde 2 — MCP-Tools/Design/Code

- Tool = Modell entscheidet, Resource = App/Kontext, Prompt = User. Nicht alles in Tools verwandeln (Agent Best Practices, mcptest.io).
- Tool-Namen ASCII `[A-Za-z0-9_.-]`, 1–128 Zeichen, stabil, eindeutig; Beschreibung: wann/wann nicht, Seiteneffekte, Auth, Ergebnis; Schema `additionalProperties:false`, enums/lengths/ranges; `outputSchema` + `structuredContent` **und** Textblock.
- `tools/list` nach Auth filtern (`cacheScope:"private"`), deterministische Reihenfolge, `ttlMs`; Tool-Liste klein halten (Kontextkosten); keine doppelten Tools.
- Idempotenz-Key für Writes, preview/commit trennen, `readOnlyHint`/`destructiveHint` sind **nur Hints** — Serverseitige Auth zwingend.
- stdio: absoluter Pfad, geprüftes Package, minimale Env, keine Secrets in Env-Prozessen, Kindprozess bei Host-Exit beenden. HTTP: loopback + Token, Origin/Host validieren, TLS, Rate-Limits, Body-Größen, kein arbitrary URL fetch.
- OWASP: scoped Credentials pro Server, kein Token-Sharing, Tool-Definitionen (inkl. Schema/Annotations) hashen, Sandbox, Human-in-the-Loop bei sensitiven Aktionen, OS-Keychain für Tokens — nie Klartext in Config.

### Runde 3 — Link-Checks & Self-Healing-Loop-Design

- Interne Links (relativ + Anchors) **müssen** den Build brechen; externe Links nur periodic melden (lychee `--offline --include-fragments` für PR, scheduled job für extern, 404/410 fail, 429/403/3xx warn).
- Finding und Fixing trennen (Neomanex): Sweep schreibt nie, Heal urteilt nie; ein Defekt = eine Arbeitseinheit; Done erst nach unabhängigem Re-Check.
- Narrow Mapping Tools statt langem Prompt (Link Integrity Agent): Route→Source-Mapping, Plan-before-Act, Fixture für End-to-End, unabhängiger Re-Crawl + Human Review vor Merge.
- DWP: Touched Surface (planned vs actual, consumers, risk class), Gates nach Risiko, Gates vor Fix gegen seeded defect falsifizieren, Final Review vor irreversiblen Schritten.

## 2. Lokaler Link-Check (bereits ausgeführt)

- README: 26 relative Links, **0 broken**.
- `docs/**/*.md`: 55 Links, **1 broken**: `docs/v12/V12_MASTERPLAN.md → ../../NEWPLAN.md` (Datei existiert nicht).
- Repair 1: Link auf `../MASTERPLAN_SELF_HEALING_LOOP.md` umgestellt, Historen-Hinweis ergänzt.
- Nächster Gate: `python scripts/hcs_link_check.py` → 0 broken, Exit 0. Dauerhaft in CI als `lychee --offline --include-fragments` empfohlen (Round 3), hier stdlib-Variante für Build-Gate.

## 3. Harte Waves

| Wave | Ziel | Gate |
|---|---|---|
| H0 | Android SDK + Platform 35 + Build-Tools 35 | `sdkmanager --version`, `adb version`, `Test-Path platforms/android-35`, `build-tools/35.0.0`, License files |
| H1 | Link-Check-Skript + alle Docs-Links grün | `hcs_link_check.py` Exit 0, 0 broken |
| H2 | MCP-Tool-Contract (narrow tools, Schemas, Hints, Idempotenz, Auth) | `tools/hcsmcp/contract.py --selftest` Exit 0 |
| H3 | Mobile APK Build mit installiertem SDK | `gradlew assembleDebug` Exit 0, APK + SHA256 oder `APK_BLOCKED` mit Befehl/Exit |
| H4 | Version 14.0.0 + README/Releases/Status synchron | DOC/VERSION/SECRET PASS, `git diff --check` |
| H5 | MSVC CPU/Release CTest 100 %, Wheel, Installer | 14/14 + 15/15, Artefakte + SHA256 |
| H6 | Final Review → Stable Release v14.0.0 → Cloud → README | `gh release view`, Vercel READY, Docs aktuell |

**Loop pro Package:** CAPTURE → FALSIFY → CLASSIFY → HYPOTHESIS → MINIMAL → VERIFY → RECORD → REFLECT → REPLAY → REVIEW → REPEAT. Max 3 Repairs; then Blocker + independent safe work. Find ≠ Fix; Re-Verify durch separaten Befehl; kein Self-Declared-Pass.

## 4. Definition of Done

- [ ] Android SDK vollständig installiert und versioniert belegt.
- [ ] `hcs_link_check.py`: 0 broken interne Links/Anchors; externe Links nur gemeldet.
- [ ] MCP-Contract-Selftest grün, Tool-Schemas strict, Auth/Hints/Idempotenz geprüft.
- [ ] APK gebaut und mit SHA256 belegt oder präziser Blocker.
- [ ] Version 14.0.0 konsistent; alle Docs/Releases auf aktuellem Stand.
- [ ] MSVC-Builds grün; Stable Release + Cloud READY.
- [ ] A1/A2/A3/B-007/B-006 ehrlich dokumentiert, nie Fake-PASS.

*Made with love by HCSMedia & timfromhcs.*
