# W1 — PIN_AUDIT (CVE-2026-133710 und llama.cpp-Pins)

> Gate: keine offene High-Severity-CVE im Release-Pin. Datum: 2026-12-10.

## CVE-2026-133710

| Feld | Wert | Quelle |
|---|---|---|
| Schwere | HIGH, CVSS 4.0 = 8.5 / CVSS 3.1 = 7.8 | CVE.org, VulnCheck, ENISA EUVD-2026-131537 |
| Betroffen | llama.cpp `>= b11003, < b12556` (b11003–b12555) | CVE.org, VulnCheck, cve.now |
| Fix | **b12556**, Patch `50518b64c6f2191a116d2760042f106c4b3387d7`, PR #32601 | GitHub ggml-org/llama.cpp |
| Auslöser | Integer-Overflow in `load_arch_hparams()` des `hrm_text`-Loaders: gemoddete Layer-Faktoren umgehen Block-Count-Check → Heap-OOB-Write, potenziell Code-Execution; erfordert Laden einer präparierten HRM-GGUF | VulnCheck |
| KEV | nicht gelistet; kein öffentlicher Exploit bekannt (Stand 2026-11-20) | cve.now / ENISA |
| EPSS | 0,31 % (30-Tage-Prognose) | ENISA |

## Projekt-Pin

| Pin | Commit | Verhältnis zur CVE | Bewertung |
|---|---|---|---|
| **`b13099`** (`AGENTS.md`, `docs/dlm/DECISIONS.md`, `MODEL_CARD.md`) | `6668410446f992b372f645730ba25ec98c2439ea` | b13099 > b12556 → **außerhalb des betroffenen Bereichs** | **SAFE** (CVE nicht anwendbar) |
| **winget `ggml.llamacpp` b13095** (2026-12-10 installiert) | `de96f03cd`, Version `1.1.1-dev (build 13095)` | b13095 > b12556 → **SAFE** | **SAFE** |

Das Projekt war in dieser Hinsicht also nicht blockiert: die in `docs/dlm/STATUS.md` (HCSInfer-Ökosystem) genannte Blockade betrifft einen **anderen, älteren Pin**. Für HCSUDA v11 gilt: `b13099` bleibt Pin, ergänzt um eine dokumentierte Mindestversion `>= b12556` als CVE-Floor.

## Entscheidungen

- **V11-D-001:** CVE-Floor `llama.cpp >= b12556` in `docs/v11/PIN_AUDIT.md` und README dokumentieren; kein Downgrade unter b12556.
- **V11-D-002:** b13099 bleibt AR-Teacher-Pin (immer noch passend für Pascal-12.4-Plan aus V25.3). Winget b13095 wird nur als **Backend-Realitätsprobe** verwendet, nicht als Release-Pin.
- **V11-D-003:** Kein v11-Stable, solange ein *tatsächlich verwendeter* Pin unter b12556 liegt; Gate in `FAILURES.md` als `CVE_OPEN` modelliert.
- **V11-D-004:** v1.0.0-Linie (2026-11-13) wird für v12 evaluiert (OCP-FP8-KV, Vulkan-Prefill-FlashAttention, SSRF/CORS-Härtung); FP8-KV bleibt auf Pascal verboten (FP32-Regel).

## Evidenz

- `docs/v11/evidence/backend-llama-b13095.json`
- Web: `cve.org/CVERecord?id=CVE-2026-133710`, `vulncheck.com/advisories/llama-cpp-b11003-before-b12556...`, `euvd.enisa.europa.eu/vulnerability/CVE-2026-133710`, `github.com/ggml-org/llama.cpp/releases/tag/b12556`.

*Made with love by HCSMedia & timfromhcs.*
