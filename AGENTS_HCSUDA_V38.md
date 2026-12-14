# HCSUDA — AGENTS V38: Offene Punkte schließen — Full-Model-Diffusion-Sampling, PTX-Korpus, SSE-Transport, HF-Binary-Upload, Signing/Clean-VM/Docker-GPU/Termux-Entscheidungsartefakte

> **Owner-Auftrag:** Zu den offenen Punkten aus den Web-Runden (6) und Projekt-Suchen (6)
> einen neuen Plan im Stil der alten (nur besser), basierend auf dem gesamten Chat-Verlauf,
> dann autonom abarbeiten. **Vorgänger:** V28–V37 (V37 konsolidiert; dieser Plan schließt
> ihre offenen Fäden). Veröffentlichter Stand: **v17.0.0** (Tag auf `2e22fae`, PRs #7/#8/#9).
> Halts unverändert: **B-007** (kein 9B-Full-Lauf), A1/A2/A3, R-03 (dort, wo nicht enger eingegrenzt).
> *Made with love by HCSMedia & timfromhcs.*

## 0. Was „offen“ war und was davon in V38 ehrlich schließbar ist

| Offener Punkt (Quelle) | V38-Behandlung |
|---|---|
| Diffusion-Sampling nur am Slice gemessen, Exact 0,0 (V36/V37) | **Echtes Full-Model-Sampling** am `DiffuQwen35`-Backbone messen (V38-001) — Slice-Befund bleibt als Struktur-Erklärung stehen |
| PTX-Korpus nur 11 Tests, keine %-Aussage (V35-004) | Korpus um Pascal-`sm_61`-Opcodes erweitern + messen (V38-002) |
| SSE gepuffert statt gestreamt (V31-008) | Transport-Lesung + ehrliche Teil-/Volllösung mit Test (V38-003) |
| Authorization-Gate für Tool-Side-Effects (V31-009) | Token-Rollen (read/inference/admin) existieren im REST-Transport; MCP-Tools sind read-only by design → Nachweis + Doku statt Umbau (V38-004) |
| LoRA-Binary (1,28 MB) nicht auf HF (V36) | Upload-Versuch über HF-MCP mit Read-back (V38-005) |
| A1 Signing ungelöst | Owner-Artefakt: Vergleich + konkreter Pfad (Azure Artifact Signing) (V38-006) |
| A2 Clean-VM fehlt | Windows-Sandbox-Konfiguration als Artefakt + Laufversuch, wenn Feature verfügbar (V38-007) |
| Docker-GPU NVML-Fehler (V34) | Ursachen-Doku (TCC/WDDM-Mix, bekanntes WSL2-Problem) + Owner-Optionen (V38-008) |
| Termux-Lizenz (V29-003) | ADR-Entwurf: termux-app ist GPLv3-only → Option C bleibt; Unterschrift = Owner (V38-009) |
| 1B-MoE aus dem Nichts (V37) | Bleibt dokumentierte Hochrechnung; kein Fake-Training. HF-Jobs-Option wird als Owner-Pfad mit Kostenwarnung geführt (kein Start ohne Freigabe) |
| Installer-Dialog-Screenshot PARTIAL (V32 G12) | Neuer Versuch über Sandbox/Desktop-Capture; sonst PARTIAL bleibt |

## 1. Recherche — 6 Projekt-Runden (2026-12-14, Code-Befunde)
- **P1 SSE:** `rest_server.cpp:508` sendet `text/event-stream` mit `Content-Length`
  (gepufferte Gesamtsantwort); Handler `/api/v1/agent/stream` (:2185) baut die Events
  vollständig im Speicher. Echter Live-Stream braucht eine Callback-Kette Handler→Socket.
- **P2 Auth:** `tokenRoleRank` (:886) — Rollen `read`/`inference`/`admin`, 403
  `role_forbidden` bei zu niedriger Rolle für die Methode (:1065). Transport-Gate existiert;
  V31-009s Sorge (Studio-seitige Tool-Ausführung) ist damit auf REST-Ebene adressiert;
  MCP-Tools sind durchweg read-only (status/list/probe/translate/inspect).
- **P3 PTX:** `crates/hcsuda-ptx/tests/parity.rs` — 11 Tests, inkl.
  `sm61_target_is_allowed_but_sm60_is_not`, `supported_opcodes_lower_and_compile_like_cxx`.
  Korpus-Erweiterung = neue Snippets im selben Stil (C++-Orakel-Vergleich ist eingebaut).
- **P4 DiffuQwen35:** `modeling_dqwen3_5.py` — `MASK_TOKEN_ID=248061`, `forward(...,
  compute_logits=True)` liefert Logits (B,L,V). Iteratives Unmasking am Vollmodell ist
  direkt implementierbar (LoRA-Lauf hat Forward seq16 in ~2 s gemessen).
- **P5 MCP:** `tools/call` implementiert (:741), `initialize` auf Modern-Protokoll
  bewusst unavailable (stateless 2026-07-28), `resources/list|prompts/list` nur non-modern.
  Entspricht der Spec-Richtung (Runde W4 in V35); kein offener Funktions-Bug.
- **P6 Installer:** `HCSUDA-Setup-x64.exe` existiert im Release-Build; Dialog per
  MessageBox im Setup-Code (`/q` = silent). Desktop-Screenshot braucht GUI-Automation
  oder Sandbox (W2).

## 2. Recherche — 6 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 Signing 2026:** Microsoft empfiehlt **Azure Artifact Signing** (ehem. Trusted Signing);
  OV/EV-Zertifikate und SmartScreen-Reputation im Vergleich (ReleaseFlow/Microsoft Learn).
  Selbstsigniert ⇒ kein Vertrauen. → V38-006: Azure-Pfad als Empfehlung mit Kostenrahmen.
- **W2 Clean-VM:** Windows Sandbox (.wsb) ist der leichteste disposable Desktop
  (Microsoft Learn); offline mit deaktiviertem Netz/Clipboard testbar, LogonCommand-Skripte
  möglich. → V38-007 liefert die .wsb-Datei und versucht den Lauf auf diesem Host.
- **W3 Tesla P4 + WSL2/Docker:** Bekanntes Muster TCC+WDDM-Gemisch ⇒ NVML sieht die
  Tesla unter WSL2/Docker nicht (NVIDIA-Forum + microsoft/WSL#12835). Umschalten der P4
  auf WDDM würde die exklusive Compute-Nutzung beenden (Display-Stack-Gefahr) — Owner-Entscheid.
- **W4 Termux-Lizenz:** `termux-app` ist **GPLv3-only** (LICENSE.md). Einbetten der App/im
  Bibliotheksverbund würde Copyleft auslösen. → Option-C-Shell bleibt die lizenzsaubere Linie.
- **W5 Chunked/SSE in C++:** Chunked Transfer Encoding braucht einen schreibenden
  Producer mit Flush pro Chunk (`cpp-httplib`-Muster: Content-Provider-Callback).
  Unser `handleRequest`-String-Modell muss dafür um eine Streaming-Senke ergänzt werden.
- **W6 Diffusion-Sampling-Eval:** Confidence-Unmasking ist der Standard-Baseline-Decodierer;
  Remasking-Effekte sind setting-abhängig (arXiv:2606.12232). → V38-001 misst greedy
  Confidence-Unmasking am Vollmodell über Schrittzahlen 4/8/16/32 und berichtet Exact/NLL.

## 3. Pakete V38-001 … 010
- **V38-001 Full-Model-Diffusion-Sampling.** `scripts/hcs_v38_sample.py`: `DiffuQwen35`
  per AutoModel laden (CPU fp32, seq32), auf Copy-Fixtures (Token-IDs aus dem echten
  Vokabular, MASK 248061) iterativ höchskonfident-unmasken; Schritte {4,8,16,32};
  Metriken: Exact-Match, Token-Accuracy, Zeit. Baseline = einmaliger Masken→Argmax-Versuch.
  *Verifier:* `docs/v38/SAMPLING_RESULT.md` mit Zahlen + Laufzeit; kein Slice mehr.
- **V38-002 PTX-Korpus-Erweiterung.** In `crates/hcsuda-ptx/tests/parity.rs` neue
  `sm_61`-Snippets für bisher ungetestete akzeptierte Opcodes (aus der C++-Allowlist
  abgeleitet), je als Rust↔C++-Orakel-Vergleich. *Verifier:* `cargo test -p hcsuda-ptx`
  grün mit neuer Testzahl; `docs/v35/PTX_COVERAGE.md` mit neuem Korpusstand.
- **V38-003 SSE-Transport.** Zuerst Handler+Socket-Lesung: wenn der Agent-Stream die
  Events sequentiell erzeugt, Streaming-Senke (Callback `writeChunk`) einführen und
  `Transfer-Encoding: chunked` für `/api/v1/agent/stream` nutzen; sonst ehrlicher
  Architektur-Befund + Design-Doku in `docs/v38/SSE_DESIGN.md` (kein Fake-Streaming).
  *Verifier:* Unit-Test (Rest) + manueller Curl-Beweis mit Zeitmarken der Chunks **oder**
  Blocker-Record mit konkretem Umbauplan.
- **V38-004 Auth-Nachweis.** Bestehende Rollen-Tests lokalisieren/ergänzen: Unit-Test,
  dass `read`-Token auf POST (Download-Job/Translation/Setup) 403 liefert und `admin`
  durchkommt (falls Testlücke: kleinen Test in `test_rest.cpp` ergänzen).
- **V38-005 HF-LoRA-Binary-Upload.** `adapter_model.safetensors` (1,281,104 B) per
  HF-MCP (`--base64`) in `v36/lora/` hochladen, Read-back (Größe + LFS-OID gegen lokale
  SHA-256 `13ee6715…` prüfen, soweit die API es hergibt). Fehlschlag = Blocker + CLI-Befehl für Owner.
- **V38-006 Signing-Artefakt.** `docs/v38/SIGNING_OPTIONS.md`: Azure Artifact Signing
  (empfohlen) vs OV/EV vs selbstsigniert, Kostenrahmen aus W1, konkreter CI-Signier-Schritt
  als auskommentiertes Workflow-Snippet (kein Secret, kein Fake-Sign).
- **V38-007 Clean-VM-Artefakt.** `scripts/sandbox/hcsuda-install-test.wsb` (gemappter
  artifacts-Ordner, LogonCommand führt Installer still aus + schreibt Log) + Laufversuch,
  falls Windows-Sandbox-Feature auf diesem Host verfügbar ist; sonst Blocker mit Anleitung.
- **V38-008 Docker-GPU-Befund.** `docs/v38/DOCKER_GPU.md`: TCC/WDDM-Ursache (W3), was
  `nvidia-smi` im Container bräuchte, Optionen (P4→WDDM-Umschaltung = Owner, native
  Linux-Boot = Owner, Cloud-GPU = Freigabe nötig). Keine Systemänderung durch den Agenten.
- **V38-009 Termux-ADR.** `docs/v38/ADR-TERMUX.md` (Entwurf): GPLv3-Befund (W4),
  Option C als Entscheidung, Unterschriftsfeld Owner. Kein Code.
- **V38-010 Final-Gates + Merge.** Alle Gates (CTest, Rust, Repo-Skripte, neue Validatoren),
  Screenshots falls UI berührt, PR nach `main`, Merge bei grüner CI. **Kein neues Release**
  in V38 (Dev-Stand; v17.0.0 bleibt die publizierte Linie, nächste Version entscheidet der Owner).

## 4. Stop-Regeln
Wie V37 §3. Jede Behauptung mit Messung im Ledger (`docs/v38/STATUS.md`). Teilweise
Lösungen werden als PARTIAL gelabelt (z. B. SSE-Framing ohne Live-Generierung), nie als DONE verkauft.

*Made with love by HCSMedia & timfromhcs.*
