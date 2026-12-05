# HCSUDA V19 — Failures

Append-only. Jede ID: Reproduktion, Root-Cause, Fix, Regressionstest, Beweis.

| ID | Paket | Klassifikation | Befund | Status |
|---|---|---|---|---|
| V19-F-001 | V19-009 | SOURCE_REGRESSION | `scripts/check-doc-consistency.ps1` Regex enthielt ein Em-Dash (U+2014) statt ASCII `-` — Gate schlug immer fehl, sobald RELEASE_NOTES-Titel geprüft wurde. Repro: `powershell scripts/check-doc-consistency.ps1` → „release notes title has no identity“. Root-Cause: Editierungs-Kodierungsartefakt aus einer früheren Sitzung. Fix: Em-Dash durch ASCII-Bindestrich ersetzt; zusätzlich Gate-Erweiterung auf „N tests passed, 0 failed“-Format mit Regressionstest `tests/release/test_doc_consistency.ps1` → `DOC_GATE_REGRESSION_PASS`. | ✅ gelöst |
| V19-F-002 | V19-009 | SOURCE_REGRESSION | `hcsuda_shim` (SHARED) brach den Linux-Build: thread_local `g_lastError` ist local-exec TLS, nicht PIC-relozierbar (`R_X86_64_TPOFF32 … incompatible with -shared`). Repro: `cmake --preset linux-cpu && cmake --build --preset linux-cpu` → Linkfehler. Fix: Shim temporär Windows-only (`if(WIN32)` in CMakeLists.txt) mit dokumentierter Begründung; Rust-FFI-Smoke SKIPt ehrlich auf Linux. PIC/TLS-Pass als V20-Thema vermerkt. Beweis: `linux-cpu` 2/2 CTest, 224 passed, 0 failed. | ✅ gelöst (mit dokumentierter Plattformgrenze) |
