# HCSUDA V13 — Evidenzindex

Ausgangs-SHA für alle V13-Artefakte: `d85d408aa36564a220fd6813d3eea504c5393a62`
(`main`, 2026-12-04). Rohartefakte liegen unter `artifacts/v13/d85d408/` und sind nicht in Git
eingecheckt; dieses Verzeichnis indexiert sie.

| Evidenz | Pfad | Belegte Aussage |
|---|---|---|
| Studio-Übersicht 1440×900 | `artifacts/v13/d85d408/studio-overview-1440x900.png` | Redesign rendert, Live-Telemetrie |
| Route-Sweep | `artifacts/v13/d85d408/routes/route-sweep.json` | 9/9 Bereiche, korrekte Panelsichtbarkeit, gültige Screenshots |
| 9 Route-Screenshots | `artifacts/v13/d85d408/routes/route-*-1280x800.png` | je Bereich ein Screenshot |
| E2E-Workflows | `artifacts/v13/d85d408/e2e/e2e-workflows.json` | 12 Workflows, 200 %-Zoom (640 px), 390 px, Self-Test |
| E2E-Screenshots | `artifacts/v13/d85d408/e2e/studio-*` | Selftest, Zoom-Reflow, Mobil-Reflow |
| Android Emulator | `artifacts/v13/d85d408/android/emulator-chat.png` | neue Chat-UI auf API 35 |
| Android Self-Test | Emulator `files/selftest.json` | `SELFTEST_PASS`, ORT 1.18.0, vocab 49152 |
| Android Chat | Emulator `files/last_answer.txt` | `Hello! How can I help you today?` |
| Benchmarks (Roh) | `artifacts/v13/d85d408/bench/hcsbench-device{0,1}.jsonl` | per-Repetition-Proben, Vulkan + CPU |
| Bench-Tabelle | `python scripts/check_bench_table.py` → `BENCH_TABLE_PASS rows=8` | README-Tabelle == Generator |

## Ausgeführte Vertragssuiten (alle Exit 0)

- `tests/ui/check_a11y.ps1` → `PASS … (19 checks)`
- `tests/ui/check_routes.ps1` → `{"result":"PASS","tabs":9}`
- `tests/ui/check_keyboard.ps1` → `{"distinct_focusable":40,"result":"PASS"}` (4×)
- `tests/ui/check_e2e_workflows.ps1` → `{"result":"PASS","workflows":12}`
- `tests/ui/capture_ui.ps1 -Viewport 1440,900` → `PASS`

## Anmerkung zur Zeitmessung

`hcsbench` misst **Submit+Wait (Host-Wall-Clock)** inklusive Übergabe/Synchronisation, nicht reine
Kernel-Gerätezeit. Rohproben enthalten `samples_ms`; Aggregate werden ausschließlich über den
geprüften Generator gebildet. Keine Fremdhardware-Übertragung.
