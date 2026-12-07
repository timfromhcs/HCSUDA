# ADR-V21-001 — Studio Design-Tokens ohne Framework-Wechsel; Semantic-Layer über Legacy-Aliase

Status: Accepted (2026-12-07)
Kontext: Studio ist Vanilla JS/CSS in 3 Dateien (index.html 26 KB, app.js 49 KB,
studio.css 17 KB), eingebettet in die EXE. V9-Kontrakt §9.1 verlangt ADR vor Frontend-
Entscheidungen. V21 fügt 4 neue Flächen hinzu (Setup, Model-Hub, Agent-Bench, Distill).

## Entscheidung

1. **Kein Framework, kein Build-Step-Wechsel.** Vanilla bleibt (Bundle-Größe, Offline,
   Wartung, existierende Tests). Erneute Bewertung erst wenn eine Fläche nachweislich
   ohne Komponentenmodell nicht wartbar bleibt.
2. **3-Layer-Token-Architektur** (Muster: Cortex/Pithyx, s. Research-Spiegel):
   - Primitives: `--hcs-cyan-300/400/500`, `--hcs-blue-*`, `--hcs-obsidian-*` (Raw-Werte).
   - Semantic (die Components-lesende Schicht): `--hcs-bg-primary/-secondary/-tertiary/-inset`,
     `--hcs-text-primary/-secondary/-muted`, `--hcs-border-subtle/-default/-strong`,
     `--hcs-accent/-hover/-soft`, `--hcs-status-ok/-warn/-err/-info`,
     `--hcs-density-row`, `--hcs-duration-fast/-std`.
   - Legacy-Aliase: die bestehenden `:root`-Vars (`--bg`, `--panel`, `--line`, `--accent`,
     …) werden auf die Semantic-Schicht gemappt, sodass bestehende Klassen unverändert
     funktionieren (Migration ohne Rewrites).
3. **Dark-first bleibt** (HCS-Identität); Light-Theme existiert als vollwertige
   Semantic-Belegung (`:root[data-theme="light"]`), nicht als Nachpflege.
4. **Zahlen:** `font-variant-numeric: tabular-nums` für alle Metric-/Benchmark-Klassen
   (Triamorph-Muster).
5. **Motion:** nur transform/opacity; `prefers-reduced-motion: reduce` → 1ms-Durations.
6. **Kontrast-Gate:** `tests/ui/check_a11y.ps1` erhält einen Token-Check, der die
   Semantic-Werte beider Themes parst und 4.5:1 (Text) / 3:1 (Grafik) erzwingt.

## Alternativen

- Framework-Migration (React/Preact): verworfen — Bundle-Größe, CI-Komplexität, ADR-Pflicht,
  Test-Rewrites ohne Nutzen für die 4 neuen Flächen.
- Tailwind-Utility-Wechsel: verworfen — gleiche Nachteile plus Inline-Klassen-Dichte im
  Embedded-HTML.
- Nur Legacy-Vars weiterführen ohne Semantic-Layer: verworfen — neue Flächen würden
  Inkonsistenzen erben, Kontrast-Gate wäre nicht systematisch prüfbar.

## Konsequenzen

- studio.css wächst um einen organisierten Token-Block; kein HTML-Rewrite nötig.
- Neue Flächen nutzen ausschließlich Semantic-Tokens; Code-Review prüft das.
- Der Kontrast-Test wird Teil der CI-Vertrags-Gates (Doc-Gate-Niveau).

*Made with love by HCSMedia & timfromhcs.*
