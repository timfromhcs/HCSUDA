# V38-001 Full-Model Diffusion Sampling — measured 2026-12-14

Script: `scripts/hcs_v38_sample.py` (DiffuQwen35 via AutoModel, CPU fp32, load 7.2 s).
Method: all-MASK start (MASK_TOKEN_ID 248061), greedy confidence-ordered unmasking.

| Fixture | One-shot | steps=4 | steps=8 | steps=16 |
|---|---|---|---|---|
| 100..107 ×2 | exact 0.0 / acc 0.0 | 0.0 / 0.0 (4.0 s) | 0.0 / 0.0 (8.0 s) | 0.0 / 0.0 |
| 500..503 ×4 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| 42/7 pattern | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |

Output degeneriert auf Token 198 (16× wiederholt). Befund: Die Sampling-Schleife
funktioniert mechanisch am echten Backbone, aber das Basismodell ist kein
Copy-Verhalten auf arabischen ID-Folgen trainiert — es bleibt bei seiner
Sprach-Token-Verteilung. Der Slice-Befund (Exact 0,0) wird damit auf Vollmodell-Ebene
nicht widerlegt, sondern erklärt: Ohne Sampling-Training (Masken-Ziel auf echten
Sequenzen über viele Schritte) bleibt das Unmasking-Verhalten eine untrainierte Fremdaufgabe.
Der Posttrain-Lauf (V37: 8,867→7,910 Held-out) ist der gemessene erste Schritt in diese
Richtung; mehr Schritte/Daten sind der Folgeschritt (Rezept in V36/V37).
Rohdaten: `artifacts/v38/sampling.json`.
