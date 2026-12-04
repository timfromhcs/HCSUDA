# SHWTY Mobile — lokaler Chat-Assistent mit RSI, Bild, Tools und Training (Plan)

> **Status:** `Implemented (emulator-proven, partial feature honesty)` · 2026-12-04 · Basis `main` `3e74ba5`
> **Ziel:** Die bestehende SHWTY-Mobile-App (bisher LAN-Client für `hcsbridge-rest`) zu einer
> chat-zentrierten, lokal laufenden App ausbauen: lokal inferieren, RSI-Loop, Bildgenerierung,
> Tool-Nutzung, begrenztes Modell-Training und optionaler Internet-Zugriff — ohne Cloud-Zwang,
> ohne Telemetrie, ohne versteckte Uploads.
> **Wichtig:** Dies ist zuerst ein Plan. Es wird noch kein Produktcode geändert.

---

## 1. Ausgangslage (verifiziert)

| Punkt | Befund | Quelle |
|---|---|---|
| App heute | `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java` (~554 Zeilen), Java 8, Dependency-free LAN-Client: Pairing, `/api/v1/mobile/status`, SSE-Chat, Vision-Frame, Voice | lokale Quelle |
| Build | Headless `scripts/build_android_apk.ps1`: aapt2 link → javac → d8 → zipalign → apksigner (debug), SDK 35 / build-tools 35.0.1, JDK 17 | lokales Skript, `APK_BUILD_PASS` |
| Toolchain | Android SDK 35, NDK `28.1.13356709`, JDK 17 vorhanden; **kein Gradle-Projekt**, kein physisches Testgerät nachgewiesen | lokale Umgebung |
| Modelle (Text) | `Qwen/Qwen2.5-0.5B-Instruct-GGUF`: `license:apache-2.0`, 630 MB GGUF, Chat/Tool-Template. `HuggingFaceTB/SmolLM2-135M-Instruct`: `license:apache-2.0`, ONNX-Variante `onnx-community/SmolLM2-135M-Instruct-ONNX` vorhanden | HuggingFace API, 2026-12-04 |
| Bild | `stabilityai/sd-turbo` ist **nicht** Apache/MIT, sondern Stability AI Community License mit Umsatzschwelle → für „lizenzfrei einfach" nicht geeignet. Apache-2.0-Kandidat `diffusers/tiny-stable-diffusion-torch` existiert, ist aber ein winziger Demo-/Test-pipe und erzeugt keine brauchbaren Bilder | HuggingFace API + LICENSE.md, 2026-12-04 |
| RSI heute | Host: `scripts/hcs_rsi2.py` (Integrity), `scripts/hcs_rsi_loop.py`, REST `/api/v1/rsi/*`, Studio-Train-Tab; Android hat davon nichts | Repo |

**Harte Randbedingungen aus `AGENTS.md`:** lokale-first, kein Telemetrie-/Model-Upload, keine
versteckten Fernzugriffe, keine Modellgewichte in Git, Lizenznachweis + SBOM, Evidence vor Claim,
Fail-Closed bei Unsupported, keine physikalischen Geräte-Claims ohne Gerät.

---

## 2. Zielbild (ehrlich formuliert)

 Eine einzige Chat-Oberfläche im Stil einer modernen Assistenten-App:

- **Chat zuerst:** Nachrichtenblasen, Composer, Streaming-Tokens, klare Status-Anzeige
  (`Ready / Generating / Tool / Error`), kein verstecktes Debug-UI.
- **Lokal:** Das Sprachmodell liegt nach einem expliziten, einmaligen Download auf dem Gerät;
  danach funktionieren Chat, Tools, RSI und Bild **offline**. Kein Model-Upload, keine Telemetrie.
- **Tools:** Lokale Werkzeuge (Rechner, Geräte-/Modellstatus, RSI-Loop, Bild, Einstellungen).
  Internet ist ein **explizites Opt-in pro Anfrage**, default aus; es werden keine Prompts oder
  Modelldaten an einen Remote-Dienst gesendet.
- **RSI:** Ein begrenzter, sichtbarer Zyklus: Antwort → lokale Bewertung → ggf. gespeicherter
  Verbesserungsschritt → nächste Antwort. `promoted` nur bei gemessener Verbesserung.
- **Bild:** Lokale Generierung mit einem Apache-2.0-Demomodell; Qualität und Grenzen werden
  ausgewiesen. Kein „Gemini-/Midjourney-Niveau" behauptet.
- **Training:** Begrenztes On-Device-Adapter-Training (LoRA-ähnlich / letzte Schicht) mit
  festem, lokalem Datensatz; als `experimental` gekennzeichnet. Kein allgemeines LLM-Training.

---

## 3. Widersprüche und Entscheidungen (vor Umsetzung)

| Wunsch | Konflikt | Entscheidung |
|---|---|---|
| „nichts extern", aber Modell von HuggingFace | Ein Download ist extern | **Einmaliger, explizit bestätigter Asset-Fetch** mit gepinnter Revision + SHA-256 + LICENSE-Datei. Danach offline. Kein Auto-Download beim Start, keine Fern-API. |
| „Internet-Tool" | Verletzt Local-First, wenn automatisch | Tool `web_fetch` ist default **`off`**. Pro Anfrage bestätigen; URL-White-list, Timeouts, Antwortgrößenlimit, keine Prompt-/Modelldaten im Request. |
| „eigene Modelle trainen" | Volltraining eines 0,5B-Modells auf Phone ist nicht realistisch | Nur bounded Adapter-/Head-Training mit kleinem Modell und festem Korpus; Status `experimental`, mit Speicher-/Zeitlimit und Abbruch. |
| „Bildgenerierung wie Gemini" | Kein Apache-2.0-Modell mit Gemini-Qualität verfügbar | Apache-2.0 Tiny-SD-Demo oder proceduraler Fallback; ehrlich als Demo bezeichnen. Bessere Modelle nur mit geprüfter Lizenz + Owner-Freigabe. |
| „alles eingebaut" | ONNX-/GGUF-Runtime ist eine Fremdbibliothek | Laufzeit wird als **gepinnte, lizenzierte Abhängigkeit** eingebettet (ORT Mobile MIT bzw. llama.cpp MIT), nicht als externer Dienst. SBOM und Notice Pflicht. |

---

## 4. Umsetzungsphasen (nacheinander, ein aktiver Arbeitspunkt)

### Phase A — Asset- und Lizenz-Gate (P0, kein Produktcode)
1. HuggingFace-Metadaten und `LICENSE`/`LICENSE.md` für Kandidaten pinned speichern:
   - `HuggingFaceTB/SmolLM2-135M-Instruct` + `onnx-community/SmolLM2-135M-Instruct-ONNX` (Apache-2.0 prüfen).
   - `diffusers/tiny-stable-diffusion-torch` (Apache-2.0, Qualität prüfen) oder alternativ Apache-2.0-proceduraler Generator.
2. SHA-256 und Revisionen in `docs/v12/ANDROID_MODEL_PROVENANCE.md` festhalten; Modelle **nicht** in Git.
3. ADR `ADR-AND-001`: ONNX Runtime Mobile vs. GGUF/llama.cpp JNI — Kriterien Lizenz, APK-Größe,
   Tokenizer-Kompatibilität, NDK-Buildbarkeit, Offline-Fähigkeit, Getestetheit.
4. Exit: jede verwendete Datei hat Lizenz + Hash + dokumentierten Zweck; nichts mehr „unbekannt".

### Phase B — Runtime-Gate (P0)
1. ONNX-Runtime-Mobile-AAR (gepinnte Version, MIT) in den Headless-Build integrieren; fallback
   GGUF/JNI nur wenn ONNX scheitert oder messbar schlechter ist.
2. Minimaler Inferenzpfad: Tokenizer → Prompt-Template → generieren → Stream-UI; bounded Context,
   bounded Tokens, cancellation, Memory-Cap, klare Fehler.
3. Test: deterministischer Prompt, Antwort nicht leer, Abbruch funktioniert, 2× Load/Unload ohne
   Wachstum. Kein Hardware-Claim ohne Gerät.

### Phase C — Chat-UI und Tool-Layer (P1)
1. Single-Activity-Chat: Nachrichtenliste, Composer, Statusleiste, Modell-/RSI-Status, Settings-Drawer.
2. Tool-Registry mit expliziten Aktionen und Bestätigung: `calc`, `device_status`, `rsi_step`,
   `image_generate`, `model_status`, `web_fetch` (default aus).
3. Tool-Calls werden in der UI sichtbar; unbekannte Tools fail closed.
4. Test: JVM-Unit-Tests für Tool-Parsing, Chat-Store, Prompt-Building; Android-Build grün.

### Phase D — RSI + Training (P1, experimental)
1. RSI-Schleife: Antwort → lokaler Score (z. B. Regel-/Referenz-basiert, kein Fabricated Loss) →
   Adapter-/Prompt-State speichern → nächste Runde. `promoted` nur bei gemessener Verbesserung.
2. Bounded Training: kleiner ONNX-Trainingsgraph oder Head-Update, feste Daten, 1–N Schritte,
   Checkpoint mit Hash, Abbruch, Speicherlimit.
3. Test: deterministischer Fixture-Datensatz, 2 Zyklen, Checkpoint wiederherstellbar, negative
   Fälle (korrupt/unknown) fail closed. Label: `experimental`, nicht „allgemeines LLM-Training".

### Phase E — Bild (P1, experimentell)
1. Apache-2.0 Tiny-SD-ONNX exportieren und einbinden; promt -> Bild, begrenzte Auflösung.
2. Wenn das Modell qualitative Mindestanforderungen nicht erfüllt:prozeduraler Fallback und
   klare Anzeige „Demo, kein fotorealistisches Modell". Kein versteckter Remote-Service.
3. Test: ein Prompt, PNG gültig, Größenlimit, Abbruch; Qualität nur visuell mit Label bewertet.

### Phase F — Tests, Doku, Release (P1)
1. Headless APK-Build + `apksigner verify`, SHA-256,SBOM mit ORT/Modell-Lizenzen.
2. `docs/v9/UI_TEST_MATRIX.md`, `CLAIMS_LEDGER.md`, `KNOWN_LIMITATIONS.md`, Evidence Index,
   `docs/v12/ANDROID_MODEL_PROVENANCE.md` aktualisieren.
3. Neue APK als Prerelease mit ehrlichen Notes; Device-Run bleibt externer Blocker, falls kein
   physisches Gerät/emulator verfügbar ist.

---

## 5. Akzeptanzkriterien (messbar)

- [ ] Alle eingebetteten Modelle und Bibliotheken: License-Datei + Hash + Revision im Repo dokumentiert; keine Gewichte in Git.
- [ ] Nach dem ersten expliziten Download: Chat, RSI, Bild und Tools laufen mit `airplane mode`-ähnlichem Offline-Test (keine ausgehenden Requests).
- [ ] `web_fetch` ist default aus, zeigt pro Anfrage eine Bestätigung und sendet keine Prompts/Modelldaten.
- [ ] RSI meldet `promoted` nur aus gemessener Verbesserung; Checkpoints sind versioniert und hashverifiziert.
- [ ] Bildgenerierung ist als Demo gekennzeichnet; keine aliasierten Qualitätsversprechen.
- [ ] Training ist auf kleine Daten/Schritte begrenzt, abbrechbar und als experimentell gekennzeichnet.
- [ ] Headless Build + `apksigner verify` + SHA-256 + SBOM grün; UI-/Protokoll-Tests grün.
- [ ] Kein Claim „Gemini-Niveau", „allgemein trainiertes LLM", „Internet standardmäßig" oder „auf allen Geräten getestet".

---

## 6. Risiken / externe Blocker

| Risiko | Status | Umgang |
|---|---|---|
| Kein physisches Android-Gerät | Externer Blocker | Build/Unit/Protokoll-Tests lokal; Device-Run als blocker recorden, nicht simulieren |
| ONNX-/GGUF-Laufzeit passt nicht in APK-Größe oder NDK | Offen | ADR messen; ggf. kleinere Variante / GGUF-Pfad; nie Gewichte in Git |
| Apache-2.0-Bildmodell liefert unbrauchbare Bilder | Wahrscheinlich | Demo-Label oder prozeduraler Fallback; kein Remote-Service |
| Internet-Tool missverstanden als Cloud-Assistent | Design-Risiko | Default off, pro Anfrage bestätigen, UI-Text explizit |
| Training auf Phone zu langsam / zu speicherhungrig | Wahrscheinlich | Bounded Schritte, Abbruch, experimenteller Status; ggf. nur Head-Adapter |

---

## 7. Reihenfolge

1. Phase A (Lizenz/Provenance + ADR) — **zuerst**.
2. Phase B (Runtime + Chat).
3. Phase C (Tools/UI).
4. Phase D (RSI + Training).
5. Phase E (Bild).
6. Phase F (Tests/Doku/Release).

Freigabe für Produktcode erst nach Phase A; bis dahin bleibt dieses Dokument der einzige Stand.

---

## 8. Umsetzungsstand (2026-12-04)

- **Phase A–F productiv umgesetzt, mit ehrlichen Abweichungen:** Apache-2.0-Modell und MIT-Laufzeit
  sind in `docs/v12/ANDROID_MODEL_PROVENANCE.md` gepinnt; `scripts/download_android_assets.py`
  lädt sie explizit; Gewichte liegen nur unter `artifacts/` und nicht in Git.
- **Chat/RSI/Tools/Bild/Training** sind im Emulator nachgewiesen
  (`docs/v12/ANDROID_EMULATOR_EVIDENCE.md`): `Hello! How can I help you today?`,
  `SELFTEST_PASS`, `rsi.json` mit 2 Zyklen und Checkpoint-Hash.
- **Abweichungen vom ursprünglichen Ziel:** Bild ist prozeduraler Canvas-Demo-Generator
  (kein Apache-2.0-Diffusionsmodell mit Nutzungsqualität verfügbar); Training ist ein
  Prompt-/Beispiel-Digest ohne Gewichtsupdate (`weight_update:false`); `web` ist standardmäßig
  aus und benötigt explizites Opt-in. Kein Gemini-Niveau, kein physisches Gerät.
- **Offen:** physische ARM64-Geräte, echte Diffusions-/Trainingsmodelle mit geprüfter Lizenz,
  On-Device-Gewichtsupdates und ein Release-Signaturpfad für die APK.
