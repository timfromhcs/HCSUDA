# HCSUDA — AGENTS V39: Signatur (selbstsigniert, ehrlich), Docker-GPU auf der Tesla P4, Agent-Terminal-Tool in Android, neue Modelle trainieren + benchmarken

> **Owner-Auftrag:** Signatur nach bester Lösung selbst machen (alles erlaubt, auch
> Docker/GPU installieren/einrichten — immer die **P4**, nicht die Quadro);
> Termux-ähnliche Shell **in** der Android-App als **Agent-Tool** (nicht für den User);
> neue Modelle trainieren + benchmarken; erst Blocker im Projekt + Web suchen (10 Runden),
> dann neuer Plan, dann autonom bis zum Ende.
> **Vorgänger:** V28–V38 (V38 schloss die offenen Punkte teilweise). Veröffentlicht: **v17.0.0**.
> Halts, die trotz „alles erlaubt“ bestehen bleiben: **B-007** (kein 9B-Full-Lauf — OOM-Crash-Schutz
> ist keine Formsache), keine Gewichte in Git, keine privaten Schlüssel im Repo,
> `SKIP ≠ PASS`, keine Systemänderung ohne dokumentierten Rückweg (Driver-Mode nur reversibel).
> *Made with love by HCSMedia & timfromhcs.*

## 0. Blockers & ehrliche Grenzen (aus den 10 Runden)
1. **Signatur:** Azure Artifact Signing (Microsoft-Empfehlung, W2) braucht einen Azure-Account
   mit Identitätsprüfung — kann der Agent nicht allein einrichten. Lokal machbar heute:
   **selbstsigniertes Code-Signing-Zertifikat** (CurrentUser-Speicher, signtool vorhanden)
   ⇒ kryptographisch gültige Signatur, Kette **untrusted**, SmartScreen-Warnung bleibt
   (W1: selbst signiert schafft keine Reputation). Das ist ehrlich besser als unsigniert
   (Integrität + reale Publisher-Angabe prüfbar), aber kein Vertrauens-Ersatz für Azure.
   Privater Schlüssel bleibt **nur** im lokalen Zertifikatspeicher, nie im Repo.
2. **Docker-GPU:** P4 läuft im **TCC-Modus**; unter WSL2/Docker ist sie für NVML unsichtbar
   (V38-Befund; W3/W4: Pascal-P40 läuft unter Docker, wenn die Karte im WDDM-Modus ist).
   Moduswechsel `nvidia-smi -g 0 -dm 0` braucht **Admin + Neustart**. Der Agent ist nicht
   elevated (gemessen `IsInRole(Administrator)=False`) → UAC-Dialog an den Owner; ohne
   Klick kein Wechsel; mit Klick wirkt er erst nach Reboot. Display-GPU (Quadro) wird nicht angefasst.
3. **Agent-Terminal (statt User-Termux):** Die app-private Shell existiert (Allowlist
   echo/pwd/ls/cat, AVD-beweisen). V39 erweitert sie **nur als Agent-Tool** (kein
   User-Terminal, keine interaktive Session): `df`, `date`, `uname` dazu, weiterhin
   Allowlist + app-private Wurzeln + Größenlimits (W5: Allowlist-Sandbox-Design).
4. **Training:** Neue Modelle nur gegen vorregistrierte Baselines im selben Lauf
   (Beststand: Slice-NLL 1,128787; LoRA-Loop bewiesen). Upload nur bei gemessener Verbesserung.

## 1. Recherche — 5 Projekt-Runden (2026-12-14)
- **P1 Signing:** Kein Signier-Schritt im Repo (grep: nur ein Dataset-Prompt-Eintrag);
  `signtool.exe` (SDK 10.0.26100) vorhanden; Release-Workflow baut unsigniert.
- **P2 GPU-Modi:** `nvidia-smi`-Liste: GPU0 = Tesla P4 (TCC), GPU1 = Quadro P400 (WDDM, Display).
  Docker-Daemon 29.7.2 läuft, CPU-Container OK, `--gpus all` → NVML-Fehler.
- **P3 Shell-Tool:** `LocalTools.shell` Allowlist {echo,pwd,ls,cat} mit Fehlertext;
  UI-Chip „Shell“ führt `ls` aus; Transkript-Beweis im AVD vorhanden.
- **P4 Training:** V36-Slice-Harness (best 1,128787), V36-LoRA-Skript (AutoModel-Fallback,
  manuelles CE-Loss-Ziel), `hcs_v37_train.py` (Teacher-Fixtures wirkten negativ in Gen2).
- **P5 Release-Bau:** `installer/make_installer.ps1` nimmt `build\windows-tests\RelWithDebInfo`
  (CI) — lokal liegt der Setup-Build im `windows-release`-Verzeichnis; signierbar ist das
  Ergebnis beider Presets, CI-Build ist der veröffentlichte.

## 2. Recherche — 5 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 Selbstsigniert vs. SmartScreen:** Signatur ≠ Reputation; selbstsigniert zeigt
  „Herausgeber unbekannt“, schützt aber Integrität und bleibt mit `signtool verify` prüfbar.
- **W2 Azure Artifact Signing:** Microsoft-verwaltete Zertifikate, Quickstart mit
  Account-Erstellung + Identity-Verifikation + Rollen (OIDC für CI). Owner-Schritt.
- **W3 TCC→WDDM:** Moduswechsel per `nvidia-smi -g <gpu> -dm 0` (WDDM) / `-dm 1` (TCC),
  setzt Adminrechte voraus und wird typischerweise erst nach Neustart wirksam; danach
  ist die Karte wieder im Display-Stack sichtbar.
- **W4 Docker+Pascal:** Tesla-P40-Guide (schmared) belegt Docker+WSL2+CUDA auf Pascal
  im WDDM-Modus; Docker-Doku: GPU-Support unter Windows nur via WSL2-Backend.
- **W5 Agent-Shell-Safety:** Allowlist + Sandbox-Wurzeln + Output-Limits + kein interaktiver
  Zugriff für Nutzer sind der dokumentierte Stand der Technik für Agent-Terminals.

## 3. Pakete V39-000 … 007
- **V39-000 Signier-Skript + Zertifikat.** `scripts/sign_release.ps1`: erzeugt bei Bedarf ein
  selbstsigniertes Code-Signing-Zertifikat (CurrentUser\My, CN=HCSUDA Self-Built,
  SHA256, 3 Jahre), signiert mit RFC3161-Zeitstempel (DigiCert), verifiziert mit
  `signtool verify /pa` und `Get-AuthenticodeSignature`, gibt Thumbprint + Status ehrlich aus.
  Kein Schlüssel-Export ins Repo. Optionaler CI-Schritt (Secret-gated) wird als auskommentierter
  Block im Release-Workflow dokumentiert.
- **V39-001 Installer signieren + testen + veröffentlichen.** Frischer `windows-release`-Build
  (Setup-EXE), signieren, Silent-Install-Test gegen Sandbox-Verzeichnisse (bestehender
  `tests/installer/test_setup_exe.ps1`-Pfad), dann Asset in GitHub-Release v17.0.0 per
  `--clobber` ersetzen, `SHA256SUMS.txt` neu erzeugen + hochladen, Download-Re-Verifikation.
  **Vorher** Hash des unsignierten Assets im Ledger festhalten; Doku-PR aktualisiert alle Hash-Stellen.
- **V39-002 Docker-GPU P4.** Aktuellen Modus dokumentieren; erhöhten Moduswechsel versuchen
  (UAC an Owner, Timeout-begrenzt). Danach `nvidia-smi`-Modus + Docker-Smoke erneut messen.
  Ergebnis ehrlich: angewendet+Reboot nötig / abgelehnt / nicht angewendet — inkl. Rückweg-Befehl
  (`-dm 1` für TCC). Kein Quadro-Eingriff.
- **V39-003 Agent-Terminal erweitern.** Allowlist um `df` (freier Platz der Files-Wurzel),
  `date` (fester Format-String), `uname` (fester `Android`-String aus `Build`-Info, keine
  nativen Aufrufe darüber hinaus) ergänzen; Fehlertexte aktualisieren; **keine** neue User-UI
  (weiter nur Agent-Chip/Tool-Pfad). APK neu bauen, AVD-Beweis: `/shell df` + `/shell date` per UI.
- **V39-004 Neue Modelle trainieren + benchmarken.**
  (a) Slice Gen3: Init = Basismodell, Fixtures = V34-Set + Teacher-Fixtures vereint,
  960 Iterationen, Kriterium vorregistriert: Held-out-NLL < 1,128787.
  (b) LoRA: 30 Schritte auf Pattern-Sequenzen (echte Token-IDs, kausales Ziel),
  Loss auf gehaltenem Pattern-Batch vor/nach. Upload nur bei Verbesserung (Slice) bzw.
  LoRA-Binary-Ersatz nur bei besserem Held-out-Loss.
- **V39-005 Benchmark-Tabelle.** Trainingsraten (Schritte/s, Tok/s), LoRA-Loss-Kurve und
  Slice-NLL-Vergleich in `docs/v39/BENCHMARKS.md`; keine Hochrechnung als Messung verkaufen.
- **V39-006 Final-Gates.** CTest, Rust, Repo-Gates, APK-Bau, Installer-Silent-Test (signiert),
  Secret-Scan nach Staging.
- **V39-007 PR + Merge + Doku-Folge.** Code-PR mergen; danach ( falls Asset ersetzt wurde )
  Doku-PR mit neuen Hashes + STATUS_CURRENT; Abschlussbericht auf Deutsch.

## 4. Stop-Regeln
Je Paket ≤3 Versuche → Blocker mit Evidenz. UAC/Neustart/Owner-Klicks werden nie simuliert.
Signatur-Status wird wörtlich berichtet (`signtool`/`Get-AuthenticodeSignature`-Ausgabe),
auch wenn er „UnknownError/UntrustedRoot“ lautet.

*Made with love by HCSMedia & timfromhcs.*
