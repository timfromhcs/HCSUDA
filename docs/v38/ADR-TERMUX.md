# ADR-Entwurf: Termux-Einbettung in SHWTY Mobile — NICHT übernehmen, Option C bleibt

Status: **Entwurf, Unterschrift ausstehend (Owner)** · Datum: 2026-12-14

## Befund
- `termux-app` ist unter **GPLv3-only** lizenziert (LICENSE.md im Upstream-Repo, Recherche W4).
- Eine Einbettung der Termux-App/-Bibliotheken in SHWTY Mobile würde die Auslieferung des
  Gesamtwerks unter GPLv3 auslösen (Copyleft) — inkompatibel mit der aktuellen MIT-Linie
  des SHWTY-Codes und der Release-Politik.

## Entscheidung (Vorschlag)
**Option C bleibt der Weg:** die vorhandene app-private Shell (`LocalTools.shell`,
begrenzt auf `echo/pwd/ls/cat` plus native Micro-Step-Features) ist lizenzsauber,
beweisbar (AVD: `ls` exit 0, Label „app-private shell (not Termux)") und erfüllt den
Bedarf ohne Fremdcode.

## Verworfene Alternativen
- Termux-App bündeln (GPLv3-Konflikt, s. o.)
- Termux als separate Installation voraussetzen (Support-/UX-Kosten, keine Out-of-box-Erfahrung)

## Konsequenzen
Keine Lizenzänderung in V38. Falls der Owner Termux-Fähigkeiten produktseitig will,
müssen sie als eigenentwickelte Shell-Erweiterungen unter der Projektlizenz entstehen
(umfangreicher als Option C, eigener Plan nötig).

Owner-Unterschrift: ______________________  Datum: __________
