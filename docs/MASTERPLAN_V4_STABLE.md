# HCSUDA Masterplan — von `v4.0.0-rc.2` zur nächsten stabilen großen Version `v4.0.0`

> Stand: 2026-11-30. Nachfolger-Major `v5.0.0` ist **nicht** Ziel dieses Plans; er wird in
> `docs/PLAN_V5_MULTIMODAL.md` als Roadmap geführt.<br>
> Regel: **Nichts wird grün markiert, bevor nicht ein echter Build-/Test-/Gate-Output vorliegt.**<br>
> Marken-/Non-Affiliation- und CUDA-Wortwahl bleiben überall verbindlich (AGENTS.md §0).

## 0. Verifizierter Ausgangszustand (heute gemessen)

| Item | Evidenz |
|---|---|
| `main` / `origin/main` | `0137462` (clean, pushed); previous rc.2 release commit `3d9516f` |
| Product/Binary-Version | `4.0.0`; veröffentlichter Tag `v4.0.0-rc.2` |
| Hosted CI | runs `46526542600` (CI, 9/9 jobs) and `46526542620` (wheels, 3/3) on `0137462`: `success` |
| `windows-tests` | **209/209** HCS-Tests, `ctest` **2/2** |
| `windows-cpu-only` | **205/205** HCS-Tests, `ctest` **2/2** |
| Kontrakte | `DOC_CONSISTENCY_PASS tests=209/209`, `OPENAPI_PASS (12/8)`, `SECRET_SCAN_PASS (243 Dateien)`, `ARTIFACT_PASS`, `WASM_TEST_PASS kernels=21` |
| Installer | `artifacts/HCSUDA-Setup-x64.exe`, **unsigniert**, SHA-256 `21000B45…76592` (release notes) |
| Externe Blocker | A1 Signatur, A2 Clean-VM, A3 Cross-Vendor — weiterhin offen |

Details: `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`.

## 1. Definition des Ziels

Die **nächste stabile große Versionsnummer ist `v4.0.0`** (GA des aktuellen 4.0.0-Zweigs).
`v4.0.0` darf erst getaggt und veröffentlicht werden, wenn:

1. alle unten in §2 aufgeführten Agent-Gates grün sind,
2. A1–A3 mit echten Belegen geschlossen sind (nur Eigentümer/Hardware),
3. der finale, signierte EXE-Build mit neuem SHA-256/SBOM/Release-Notes übereinstimmt,
4. README, Pläne, Status, Release-Gates, Known Limitations und `v4.0.0`-Tag dieselbe Wahrheit sagen,
5. kein P0/P1 und kein bekannter kritischer/hoher Sicherheitsfehler offen ist.

Bis dahin bleibt jede öffentliche Formulierung **Release Candidate**. Ein falsch gesetzter
`v4.0.0`-Stable-Tag ist schlimmer als ein verspäteter.

## 2. Gate-Matrix für `v4.0.0` GA

| Bereich | Status heute | Was bis GA fehlt | Wer |
|---|---|---|---|
| C-ABI, 25 Kernels, CPU/Vulkan | Grün | nichts; nach jedem Slice erneut messen | Agent |
| HFlow/HEvent/HGraph, Cache, IR | Grün (linear/experimental ausgewiesen) | nichts; keine Scope-Erweiterung | Agent |
| REST/MCP, Settings, ModelVault, GGUF-Härtung | Grün im dokumentierten Scope | keine neuen Rechte, keine Shell-/Datei-Tools | Agent |
| `hcsinfer` (LLM/Train/Autoresearch/Stream-Quant/ImageStudio) | **Experimental**, echte Läufe dokumentiert | ehrliche Kennzeichnung; keine „stabile Inference"-Behauptung | Agent |
| Python-Wheel `hcsuda` | **Experimental (4.0.0a1)** | Wheels-Build/Gates grün halten; kein PyPI-GA-Claim | Agent |
| Vercel-Studio | Standalone-Demo, HTTP 200 | Demo als Demo beschreiben, keine Runtime-Gleichsetzung | Agent |
| CUDA-Migration | 13 Quellformen + PTX-Subset experimental | CUBIN/SASS `Unsupported`, keine Global-DLL | Agent |
| Release-Artefakt | unsigned EXE + SHA-256 + SBOM | **A1** Signatur, danach Artefakt neu bauen/prüfen | Owner |
| Clean-VM-Installation | nur Referenzmaschine | **A2** Wegwerf-Windows-11-VM, INS-05 | Owner |
| Cross-Vendor-GPU | nur Radeon 680M + CPU | **A3** Intel/NVIDIA, VK-07/VK-08 | Owner |

## 3. Arbeitsphasen (Agent, autonom abarbeitbar)

### M0 — Wahrheit & Pläne (abgeschlossen 2026-11-30)
- [x] SOTA-Recherche mit Quellen: `docs/design/SOTA_LANDSCAPE_2026.md`.
- [x] Masterplan: diese Datei.
- [x] README: SOTA-Tabelle mit Quellen, rc.2, ehrliche Stable/Experimental/Roadmap-Trennung,
  Verweise auf Research/Masterplan, Korrektur `rc.1` → `rc.2`.
- [x] `AGENT_STATUS.md`, `TEST_MATRIX.md`, `KNOWN_LIMITATIONS.md`,
  `STABLE_GATE_STATUS.md`, `RELEASE_NOTES.md`, `RELEASE_CHECKLIST.md`, `publication.md`,
  `PLAN_NEXT_STABLE.md`, `PLAN_NEXT_CYCLE.md`, `PLAN_V4_UNIFIED.md`, `PLAN_V5_MULTIMODAL.md`,
  `sbom.json`: rc.31/v1.0.0-Reste entfernt oder explizit als **Historie** markiert.

**Gate M0:** `DOC_CONSISTENCY_PASS version=4.0.0 tag=v4.0.0-rc.2 tests=212/212` — PASS.

### M1 — In-flight-Arbeit fertiggestellt (2026-11-30)
- [x] `tools/hcsinfer/main.cpp`: `agent-bench` ehrlich als **3-Prompt-Smoke-Test (nicht SWE-bench)**
      bezeichnet; JSON-Ausgabe escapet; Logik in `runAgentSmoke()` überführt.
- [x] `ImageRequest` (init-img, lora-dir, strength, vae-tiling) validiert und
      `buildImageCommand()` als reine, testbare Funktion bereitgestellt; `--strength` nur mit
      `--init-img`, Bereich 0..1.
- [x] `.github/workflows/wheels.yml`: glob-basierter `pip install` behalten und lokal verifiziert
      (`WHEEL-01`: 3/3 hosted Wheel-Jobs grün).
- [x] Zwei Regressionstests in `tests/unit/test_train_and_compat.cpp` (INF-01/INF-02).

**Gate M1:** `windows-tests` 212/212, `windows-cpu-only` 208/208, `windows-validation` 212/212,
alle `ctest` 2/2, Analyze/Release sauber — PASS.

### M2 — RC-Härtung (regulärer Loop)
- [ ] Jede echte, sicher testbare Lücke in den eigenen Modulen mit rot→grün-Regression schließen;
      keine Änderung nur „weil es aussieht".
- [x] Nach jedem Slice: Build (Release/CPU-only/Validation/Analyze) + CTest + Kontrakte — 2026-11-30 grün.
- [x] Keine neue Abhängigkeit ohne Lizenz-/SBOM-Prüfung; keine Fake-Metriken, keine Secrets.

**Gate M2:** alle Profile grün, `git diff --check` sauber, SBOM unverändert oder begründet aktualisiert.

### M3 — Release-Readiness-Kit vorbereiten (aber **nicht** publizieren)

Vorbereitet: `docs/release/V4_STABLE_READINESS.md` (Kommandos, Reihenfolge, Weigerungsregeln).
Der finale EXE-Build und die Checksum-Erstellung erfolgen erst nach A1/A2/A3.
- [ ] Finalen EXE aus dem dann aktuellen `main` bauen, SHA-256 berechnen.
- [ ] `RELEASE_NOTES.md`, `RELEASE_CHECKLIST.md`, `publication.md`, SBOM-Properties, README-Badge
      auf `v4.0.0` vorbereiten; Commands mit echtem Tag, aber ohne Ausführung dokumentieren.
- [ ] Artefakt-Scan: keine `nvcuda.dll`/`cudart`/`vulkan-1.dll`-Importe, keine Secrets.

**Gate M3:** Kit vollständig; Tag/Release weiterhin **nicht** erstellt, solange A1–A3 offen sind.

### M4 — Owner-Gates A1–A3 (nicht durch Agenten erfüllbar)
Exakte Kommandos und Weigerungsregeln: `docs/release/EXTERNAL_BLOCKERS.md`.
- **A1:** OV/EV-Zertifikat, `signtool sign /fd SHA256 /tr <RFC3161>`, `signtool verify /pa`.
- **A2:** disposables Windows-11-x64-VM ohne Dev-Tools: Checksum, EXE, `hcsdoctor --json`,
  `hcsbench --device 0`, Uninstall; INS-05.
- **A3:** Intel Arc/Iris + NVIDIA mit aktuellen Treibern: `hcsdoctor --json`, ctest, hcsbench; VK-07/08.

### M5 — Veröffentlichung `v4.0.0` (nur wenn §1 vollständig)
- [ ] Annotierter Tag `v4.0.0`, GitHub Release mit signiertem EXE, `.sha256`, SBOM, Notes.
- [ ] README/UI/Release-Notes auf „stable" umstellen; RC-Hinweise entfernen.
- [ ] CI-Lauf auf dem Tag-Commit muss 9/9 (oder mehr) grün sein; echte Run-ID dokumentieren.

**Exit:** `v4.0.0` ist stabil, wenn M0–M5 mit Output belegt sind. Andernfalls bleibt `v4.0.0-rc.2`
bzw. ein neuer RC ehrlich ausgewiesen.

## 4. Danach: `v5.0.0` (nur Outlook, keine Zusage dieses Plans)

`docs/PLAN_V5_MULTIMODAL.md`: Multi-Resolution-/Video-Pipeline, tiled ONNX-4×-Upscaler,
Multi-LoRA, natives Qt/WebView2-Studio, GUI-Installer, PyPI-GA und Cross-Vendor-QA.
Jedes dieser Elemente braucht eigene Gates; keines darf in die `v4.0.0`-Stable-Kommunikation.

## 5. Arbeitsregeln

1. Kleinste vertikale Scheibe → Implementierung → rot/grün-Regression → Build → Tests → Docs → Commit.
2. Kein Gate ohne echten Output grün; keine Cover-Behauptungen („SOTA", „100 % CUDA", „faster than CUDA").
3. Kein Kernel-/Treiber-/DLL-Eingriff; `vulkan-1.dll` bleibt Systemdatei; kein globales `nvcuda.dll`.
4. Keine Secrets, Modelle, Logs oder Crash-Dumps im Git; SBOM und Notices aktuell halten.
5. Bei externem Blocker: blockieren und dokumentieren, nie umgehen oder simulieren.

---

*Made with love by HCSMedia & timfromhcs.*
