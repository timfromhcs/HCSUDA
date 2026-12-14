# V38-006 Signing-Optionen (A1) — Entscheidungsvorlage für den Owner

Stand der Recherche: 2026-12-14 (Microsoft Learn „Code signing options", Azure Artifact
Signing, ReleaseFlow SmartScreen Guide 2026).

| Option | Vertrauen | Kostenrahmen (Richtwerte aus der Recherche) | Aufwand |
|---|---|---|---|
| **Azure Artifact Signing** (empfohlen von Microsoft) | Voll (Microsoft-verankert, SmartScreen-fähig) | nutzungsbasiert, kleine Volumina günstig (Cent-Beträge/Signatur) | Azure-Account + Identity-Verifikation, `signtool` bleibt gleich |
| OV-Code-Signing-Zertifikat (USB/KMS-Token) | Voll, Reputation wächst mit Downloads | ~100–300 €/Jahr | Hardware-Token oder Cloud-KMS, jährliche Erneuerung |
| EV-Zertifikat | Sofort-Reputation | ~300 €+/Jahr | wie OV, mehr Prüfung |
| Selbstsigniert | **Kein** SmartScreen-Vertrauen; Warnungen bleiben | kostenlos | nur für interne Tests sinnvoll |

Konkreter CI-Weg (sobald Owner ein Verfahren gewählt hat): Signier-Schritt hinter
`if: vars.HCSUDA_SIGNING_ENABLED == 'true'` im Release-Workflow, Secrets nur als
OIDC-Federation (Azure) oder KMS-Handle — niemals Schlüssel im Repo.
Bis dahin bleibt der Installer unsigniert und die SHA-256-Summe das Verifikationsmittel
(A1 bleibt offen und wird in jeder Release-Doku so benannt).
