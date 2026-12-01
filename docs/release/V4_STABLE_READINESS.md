# v4.0.0 stable — Release-Readiness-Kit (vorbereitet, NICHT publiziert)

> Status 2026-11-30: **vorbereitet, nicht ausgeführt.** Der aktuelle, ehrliche Release ist
> `v4.0.0-rc.2`. Ein stabiler Tag `v4.0.0` darf erst nach A1–A3 erstellt werden.
> Autoritativ: `docs/MASTERPLAN_V4_STABLE.md`.

## 1. Was vor dem Tag zwingend grün sein muss

| Gate | Command / Beleg | Erwartung |
|---|---|---|
| Code | `cmake --preset windows-tests && cmake --build --preset windows-tests --parallel && ctest --preset windows-tests --output-on-failure` | `ctest` 2/2, `hcs_tests.exe` N/0 (N aus Output lesen) |
| CPU-only | gleich mit `windows-cpu-only` | 2/2, 0 Failures |
| Validation | `ctest --preset windows-validation --output-on-failure` | 2/2, zero validation errors |
| Analyze/Release | `--preset windows-analyze` / `--preset windows-release` bauen | keine Warnings, Release `ctest` 2/2 |
| Kontrakte | `check-doc-consistency.ps1`, `check-openapi.ps1`, `check-secrets.ps1`, `check-artifact.ps1`, `check-shader-coverage.ps1`, `node webgpu-demo/test-wasm.mjs` | alle `*_PASS` |
| Hosted CI | `gh run list --commit <final-commit>` | CI 9/9 (oder mehr) `success`, plus Wheels 3/3 |
| Owner A1 | `signtool sign /sha1 <thumb> /fd SHA256 /tr <RFC3161> artifacts\HCSUDA-Setup-x64.exe` + `signtool verify /pa` | echtes Signatur-Output, kein Fake |
| Owner A2 | Wegwerf-VM: Checksum, EXE, `hcsdoctor --json`, `hcsbench --device 0`, Uninstall | INS-05 in TEST_MATRIX |
| Owner A3 | Intel + NVIDIA: `hcsdoctor --json`, ctest, hcsbench | VK-07/VK-08 in TEST_MATRIX |

## 2. Reihenfolge am Tag der Veröffentlichung

1. Letzten Code-Commit pushen und hosted CI abwarten; echte Run-ID notieren.
2. `installer/make_installer.ps1` aus dem **finalen** `windows-tests`-Build ausführen →
   `artifacts/HCSUDA-Setup-x64.exe` + `.sha256`.
3. A1: EXE signieren und mit `signtool verify /pa` prüfen. Danach den SHA-256 direkt
   aus der signierten Datei neu berechnen und die Prüfsummendatei aktualisieren. Den
   Installer-Build aus Schritt 2 dabei nicht erneut ausführen, da er die EXE überschreibt.
   ```powershell
   $exe = 'artifacts/HCSUDA-Setup-x64.exe'
   $hash = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
   Set-Content -LiteralPath "$exe.sha256" -Value "$hash  HCSUDA-Setup-x64.exe" -Encoding ASCII
   ```
4. SBOM-Properties (`docs/release/sbom.json`): `version=4.0.0`, `release=v4.0.0`,
   `artifact_sha256=<hash der signierten EXE>`; danach `check-artifact.ps1`.
5. `README.md` (Badge/Status „stable"), `RELEASE_NOTES.md`, `RELEASE_CHECKLIST.md`,
   `STABLE_GATE_STATUS.md`, `publication.md`, `TEST_MATRIX.md`, `AGENT_STATUS.md`,
   `KNOWN_LIMITATIONS.md`, `MASTERPLAN_V4_STABLE.md`: alle auf `v4.0.0` und echte Zahlen.
6. `check-doc-consistency.ps1` muss `version=4.0.0 tag=v4.0.0 tests=<N>/<N>` melden.
7. Annotierten Tag `v4.0.0` erstellen und pushen; GitHub Release mit EXE, `.sha256`, SBOM, Notes.
8. CI auf dem Tag-Commit muss ebenfalls grün sein; Run-ID in `TEST_MATRIX.md` CI-01.

```powershell
git tag -a v4.0.0 -m "HCSUDA 4.0.0 stable"
git push origin v4.0.0
gh release create v4.0.0 artifacts\HCSUDA-Setup-x64.exe artifacts\HCSUDA-Setup-x64.exe.sha256 docs\release\sbom.json --title "HCSUDA v4.0.0" --notes-file docs\release\RELEASE_NOTES.md
```

## 3. Weigerungsregeln

* Kein Tag, solange A1/A2/A3 offen sind — auch nicht „vorläufig stable".
* Keine Behauptung „SOTA", „100 % CUDA", „CUBIN/SASS läuft", „faster than CUDA".
* Kein Treiber-, Loader- oder globales DLL-Upgrade; Installer bleibt user-mode.
* Keine Secrets, Modelle oder Logs im Release; SBOM und Notices müssen zur EXE passen.
* `hcsinfer`, `agent-bench`, PTX-Subset und Python-Wheel bleiben auch nach `v4.0.0` experimentell,
  solange ihre eigenen Gates nicht bestehen.

## 4. Nicht erledigt (bewusst)

* Keine neue EXE in `artifacts/` kopiert: die dort liegende Datei ist der **publizierte rc.2-Asset**
  (SHA-256 `21000B45…76592`). Ein Neubau aus geänderter Source würde die Konsistenz-Gates mit
  dem publizierten Tag brechen. Der finale Build erfolgt erst in Schritt 2/3 oben.
* Kein Tag, kein GitHub Release, kein Signaturversuch ohne Zertifikat.

---

*Made with love by HCSMedia & timfromhcs.*
