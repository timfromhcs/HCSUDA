# Masterplan v15 — Self-Healing Loop für Visual Evidence, README/SEO, Logo, Release & Cloud (Handoff an neuen Agenten)

> **Status:** proposed. Written 2026-12-10. **Owner:** HCSMedia & `timfromhcs`.
> **Working copy:** `D:\HCSUDA`; backup `C:\Users\t666m\Documents\Standardprojekt\HCSUDA`.
> **Current published stable:** `v14.0.0` (see `docs/STATUS_CURRENT.md`, `docs/PROOFS.md`).
> **Instruction for the next agent:** Work this file as the authority, in bounded self-healing loops, until every Hard Gate in §8 is PASS or documented as a precise owner blocker. Do not start before reading `AGENTS.md`, `MODEL_TO_DIFFUSION.md`, `docs/KNOWN_LIMITATIONS.md`, `docs/v14/HARDEN_PLAN.md`, this file and `git status`. Do not rely on chat history. `SKIP` is never `PASS`.
> **Stop condition:** §8 complete → report; no unbounded looping, no gate bypass.

---

## 0. Warum dieser Plan

Der Nutzer fordert: neue Screenshot-Evidence, längere README, bessere Logos, Release/Cloud **und** lokale Harte Gates, GitHub-README-SEO, Visual QA, sowie Prüfung des Vercel-Links ("wird nicht angezeigt"). Die drei Research-Runden und die Vercel-Prüfung sind bereits erledigt; dieser Plan überführt die Ergebnisse in einen ausführbaren, wiederholbaren Self-Healing-Loop für den nächsten Agenten.

---

## 1. Oberste Regeln (unverhandelbar)

1. `AGENTS.md` (16 Regeln) > `MODEL_TO_DIFFUSION.md` > dieser Plan > `docs/v14/*` > `docs/v13/*` > `docs/v12/*`.
2. Keine erfundenen Screenshots, Hashes, Build-, Deploy- oder Benchmark-Ergebnisse. Jede Behauptung braucht Datei + Befehl + Exit-Code + UTC.
3. Kein Treiber-/BIOS-/Pagefile-/Global-Env-Change; kein CUDA-13 auf sm_61; kein bf16/FP8-Hardware-Claim; keine abliterated Modelle; keine Modell-Downloads/Trainings ohne sichtbare Freigabe; kein Self-Signed-"Signatur"-Claim.
4. `gates/` ist Read-Only für den Proposer; Judge/Evaluator ≠ Executor; maximal 3 materially verschiedene Repairs pro Failure, dann Blocker in `docs/v15/FAILURES.md` und sichere unabhängige Arbeit.
5. Vor Tag/Publish immer Final Review; Review-Ergebnis in `docs/v15/PROGRESS.md`.
6. Readme, Releases, Status, Proofs und Code müssen **gleichzeitig** aktuell sein — kein "README sagt v15, Release sagt v14".

---

## 2. Research Runde 1 — Screenshot-Evidence & Visual QA

Quellen (2026-12-10): `kevinpatrickrobbins/codebase-audit visual-assets.md`, `playwright.dev/docs/test-snapshots`, `irurueta.com Visual Regression Testing`, `testland.io Playwright Visual Regression in CI`, `screenery.dev screenshot-automation`, `qaskills.sh visual-testing-dynamic-content-masking`, `varmabudharaju/shotlist`.

| Erkenntnis | Konsequenz für v15 |
|---|---|
| Screenshot nur, wenn Pixel Information tragen. Nie Text/Code/JSON/Terminal/Stacktrace screenshotten — das ist unsearchbar, uncopybar, unübersetzbar und für Screenreader unsichtbar. | Screenshots nur für Studio-Layout, Canvas-Zustand, Dark/Light, Mobile-Chat. Befehle/Exit-Codes/Metriken bleiben Markdown-Tabellen. |
| Skriptgesteuerte Capture (Playwright): Viewport 1280×800 (und 390×844 mobile), `deviceScaleFactor:2`, Clock/Daten fixieren, PII/Tokens maskieren, auf echten Zustand warten (`expect visible`), nicht `sleep`, auf Region clippen, Slug+State-Namen (`settings--connected.png`). | `docs/scripts/capture-screenshots.ts` (oder Python-Äquivalent) als Single Source of Truth; PNGs werden vom Skript erzeugt und committet. |
| Determinismus: gleiche Render-Umgebung (Container/pin Browser), `animations:'disabled'`, Caret aus, `prefers-color-scheme` explizit, `document.fonts.ready`, Viewsport/DPR/Locale/Timezone fixieren. Mask statt Toleranz erhöhen. | Capture-Skript pinnt Kontext; `shotlist check`/Playwright `toHaveScreenshot` als Drift-Gate; Baselines nur in CI-Image erzeugen. |
| Aria-Snapshots (DOM/A11y) sind maschinenstabil und diffsicher, Pixel-Baselines ergänzen sie. Drei Vergleichsfamilien: Pixel, Perceptual, DOM. | `hcs_ui_a11y` / `hcs_ui_keyboard` (DOM) + wenige Pixel-Baselines für Canvas/Studio. |
| `index.html` + `manifest.json` als Proof-Report; `check --json` für CI; Drift mit baseline/current/diff 3-up. | `docs/v15/evidence/VISUAL_QA.md` mit Manifest, Gallery-Link, Drift-Status. |
| README-Screenshots altern: `@latest` URL (stable URL, wechselnder Inhalt) statt manuell neu verlinken. | Falls externer Host nicht verfügbar: lokale PNGs + Capture-Skript + `@latest`-ähnliche stabile Pfade in Docs. |

**Bestandsaufnahme (bereits im Repo):** `docs/screenshots/android/emulator-chat.png`, `android-chat-v14.png`, `android-transcript-replay.png`, `android-timing.png`, `docs/v25/canvas-*.png` (teilweise), `docs/v10/`, `docs/screenshots/v13/` (Ziel). Diese sind historisch und **nicht** automatisch regenerierbar — mit `last_reviewed` und Capture-Quelle versehen oder als veraltet markieren.

---

## 3. Research Runde 2 — GitHub README SEO & Discovery

Quellen: `rankbox.xyz/blog/github-seo`, `codetrendy.com/blog/github-repository-topics-description-search`, `docs.github.com Searching for repositories`, `markepear.dev/blog/github-search-engine-optimization`, `naumanm.dev GitHub-visibility-SEO`, `gitwow.org/github-seo`, `studio1hq.com/readme-best-practices`, `codetalenthub.io/readme-best-practices`, `docs.github.com classifying-your-repository-with-topics`.

| Feld | Wirkung | v15-Aktion |
|---|---|---|
| Repo-Name | Google-Titel, GitHub-Search | `HCSUDA` bleibt (Marker); Description/Topics tragen die Keywords. |
| **Description** | Title + Meta-Description + Search | Ein Satz: *"HCSUDA is a local-first Vulkan/CPU compute runtime with HCSIR and CUDA-source migration, a Studio cockpit and an Android companion for on-device AI inference and agentic tools."* (exakt so in About setzen) |
| **Topics** (≤20, lowercase, ≤50 chars) | GitHub-Search + Topic-Pages | `vulkan`, `cpu`, `cuda`, `llama-cpp`, `local-ai`, `edge-ai`, `onnx`, `gguf`, `diffusion`, `agent`, `mcp`, `rust`, `cpp`, `windows`, `android`, `offline-ai`, `inference`, `self-healing`, `webgpu`, `developer-tools` |
| Website | nofollow-Link, next click | `https://hcsuda-webgpu-demo.vercel.app` (nach §5 verifiziert) oder Docs-Seite. |
| **Social Preview** | Shared-Link-Card | PNG 1280×640, <1 MB, solider Hintergrund,name + Einzeiler + Produktvisual. `docs/assets/social-preview.png` im Repo + Upload in GitHub Settings. |
| README erste Zeilen | Google-Snippet, AI-Quotes | Definition VOR Badges/Logo: "HCSUDA is ..." als erster Satz nach `# HCSUDA`. |
| Badges | Trust vs. Noise | 3–5 funktionale Badges: CI, Release, License, Platform. "Made with love" ist Vanity → aus Demo-Block entfernen, am Ende darf bleiben. |
| Demo/Proof | Entscheidung in 1 Bildschirm | 3 annotierte Screenshots oder GIF aus aktuellem Build, mit `alt`, dark/light. |
| Quick Start | <5 Befehle | Am ersten Bildschirm, nicht drei Screens tiefer. |
| Länge | ~800–1500 Wörter für hohe Conversion | Aktuelle README ist ~240 Zeilen — auf ~350–450 Zeilen erweitern mit Current Status, Visual Proof, Comparison, Architecture, Benchmarks, Docs-Map, Limitations, Release-History. **Keine leeren Floskeln.** |
| Releases | eigene crawlable Pages | Jede Version mit Notes + Assets + SHA256; `RELEASE_HISTORY.md` aktuell. |
| Community Profile | Trust | CODE_OF_CONDUCT, CONTRIBUTING, Issue-Templates vorhanden? Prüfen; falls nicht, anlegen. |

**Wichtig:** GitHub durchsucht ohne `in:readme` **nur** Name, Description, Topics. README-SEO wirkt für Google/AI und `in:readme`, aber die About-Felder sind der Hebel für GitHub-Search.

---

## 4. Research Runde 3 — Vercel "wird nicht angezeigt" (Root Cause & FIX, bereits angewendet)

Quellen: `imidef.com Vercel deploy not reflected checklist`, `vercel.com/docs/deployments/promoting-a-deployment`, `ultralab.tw Vercel cron alias not production`, `vercel.com/docs/cli/alias`, `tech.rebounder.jp Vercel traps`, `vercel.com/docs/domains/managing-dns-records`, `community.vercel.com/.../45674`.

### Gemessener Zustand vor dem Fix

- `fetch https://hcsuda-webgpu-demo.vercel.app` → **HTTP 404 NOT_FOUND** (Browser-Titel `404: NOT_FOUND`, `fra1::wjp62-1796921585692-85bbaac16151`).
- `vercel_get_alias` → Alias existiert, `deploymentId dpl_An8xKBis4gH7LLkcMaaLca4NiaWL`, `aliasError:null`, `deletedAt:null`, `READY`.
- Auch die Hashed-URL und alle drei Aliase lieferten 404 → kein Client-Cache/DNS-Problem.
- `vercel_list_deployment_events(builds=1)` zeigte: Clone von `main@e8b8f5b`, `Running "vercel build"`, `Build Completed in /vercel/output [196ms]`, **`Skipping cache upload because no files were prepared`**.
- **Root Cause:** Deployment wurde aus dem Repo-Root gebaut; dort liegt keine Vercel-app. `webgpu-demo/` wurde nicht als `rootDirectory` gesetzt → leerer Output → 404 an allen URLs.

### Angewendeter Fix (Evidenz)

`vercel_create_deployment` mit `projectSettings: {"framework": null, "rootDirectory": "webgpu-demo"}` und `gitSource` auf `main@e8b8f5b…`:
- Deployment `dpl_8PuJc9vC3QtDwUr3gJ4k1bcjvZk5`, `readyState: READY`, `aliasError:null`.
- Aliase: `hcsuda-webgpu-demo.vercel.app`, `-hcsmediacorp.vercel.app`, `-git-main-hcsmediacorp.vercel.app`.
- `fetch` auf Alias **und** Hashed-URL → HTTP 200 mit `HCSUDA V3 — WebGPU · WASM · J-Space ...`.

**Merksatz für den nächsten Agenten:** 404 trotz `READY` + gültigem Alias zuerst die **Build-Events** prüfen ("no files prepared") und `rootDirectory` korrigieren — nicht DNS/Cache/alias neu zuweisen. Bei echten Control-Plane/Edge-Fällen (Community #45674)三条 IDs vergleichen: Alias-`deploymentId`, `targets.production.id`, `crons.deploymentId`;然后 `vercel promote <url> --scope=<team>`. Alias-Follow bei Redeploy nicht annehmen — bei jedem Release `get_alias` und HTTP-Check wiederholen.

---

## 5. Zielbild v15

| Ebene | Ziel |
|---|---|
| Visual Evidence | Reproduzierbares Capture-Skript, 6–10 Screenshots (Studio/Canvas/Mobile/Dark/Light), Aria-Snapshots, `VISUAL_QA.md` mit Manifest + Drift-Status. |
| README | ≥350 Zeilen, Definition im ersten Satz, 3–5 Badges, Visual Proof, Quick Start, Comparison, Limitations, Docs-Map; Links alle grün (`hcs_link_check.py` 0 broken). |
| Logo/Brand | `docs/assets/hcsuda-logo.svg` (embedded, `currentColor`, 3 Varianten: light/dark/icon), `social-preview.png` 1280×640 <1 MB, Favicon, README-Header mit Text nicht nur Bild. |
| Release/Cloud | `v15.0.0` stable, Assets + SHA256, Cloud READY **mit HTTP-200-Beweis auf dem Alias**, `get_alias.deploymentId` == Release-Commit. |
| Lokal | MSVC CPU 14/14 + Release 15/15, Wheel, Installer + SHA256, `DOC/VERSION/SECRET/LINK/DESIGN/AUDIT` Gates grün. |
| SEO | Description/Topics/Website/Social Preview gesetzt (Owner-Zugang nötig → falls nicht automatisierbar, als `SEO_OWNER_ACTION` dokumentieren). |
| Ehrlichkeit | A1/A2/A3/B-007/B-006, keine echte Diffusion-Trainings-/Modell-Evidenz, kein abliterated Model — überall transparent. |

---

## 6. Waves & Touched Surfaces (Self-Healing-konform)

| Wave | Ziel | Touched Surface | Risk | Gate (exit 0) |
|---|---|---|---|---|
| V0 | Ledger-Dateien `PLAN.md`/`FINDINGS.md`/`PROGRESS.md`/`CHECKPOINT.md`/`CONTRACT.md`/`FAILURES.md` | docs/v15/* | n/a | Dateien + `git diff --check` |
| V1 | Link-Check & README-Struktur | README.md, docs/** | isolated/seam | `hcs_link_check.py` 0 broken, `DOC_CONSISTENCY_PASS` |
| V2 | Capture-Skript + Screenshots + Aria | docs/scripts/, docs/screenshots/v15/, tests/ui | seam | `capture-screenshots` Exit 0, `VISUAL_QA.md`, Drift-Check |
| V3 | Logo/Icon-Set + Social Preview + Favicon | docs/assets/, studio/index.html, studio.css | seam | `DESIGN_AUDIT` PASS, PNG <1MB 1280×640 |
| V4 | README-Erweiterung + SEO-Felder (soweit automatisierbar) | README.md, .github/*, docs/assets/ | seam/shared | README ≥350 Zeilen, Description/Topics in `docs/v15/SEO.md` dokumentiert |
| V5 | Version 15.0.0 + Releases/Status/Proofs synchron | Version-Header, CMake, pyproject, Docs | shared/core | VERSION + DOC + SECRET + LINK PASS |
| V6 | Lokaler Build + Wheel + Installer + SHA256 | build/, dist/ | shared/core | MSVC 14/14 + 15/15, SHA256SUMS |
| V7 | Cloud-Deploy mit `rootDirectory: webgpu-demo` | Vercel project | seam/shared | `get_alias` == Release-Commit **und HTTP 200** |
| V8 | Final Review + Stable Release + README | tag, release, README | shared/core | §8 Hard Gate |

**Loop pro Package:** CAPTURE → FALSIFY (Gate vor Fix rot sehen) → CLASSIFY (stabile ID + Risk Class) → HYPOTHESIS (ein Satz vor Edit) → MINIMAL (ein Work Item) → VERIFY (exakter Befehl, leere Selektion = Fehler) → RECORD (Exit-Code + Evidencepfad + UTC) → REFLECT → REPLAY (Holdout, 0 Regressionen) → REVIEW → REPEAT.

---

## 7. Evidence- und Datei-Vertrag

```text
docs/v15/MASTERPLAN_V15_SELF_HEALING_LOOP.md   dieser Plan
docs/v15/{PLAN,FINDINGS,PROGRESS,CHECKPOINT,CONTRACT,FAILURES}.md   Loop-State
docs/v15/VISUAL_QA.md                          Screenshot-Manifest + Drift + Aria-Ergebnis
docs/v15/SEO.md                                Description/Topics/Website/Social-Preview-Status
docs/v15/VERCEL_EVIDENCE.md                    404-Root-Cause + Fix + HTTP-200-Beweis
docs/v15/evidence/*.json                       Rohdaten (Befehle, Exit-Codes, UTC)
docs/scripts/capture-screenshots.*             Single Source of Truth für alle Screenshots
docs/assets/hcsuda-logo.svg, social-preview.png, favicon.svg
docs/screenshots/v15/*.png                     generierte Proofs
```

Jede Datei hat `last_reviewed` und `source:`-Hinweis. Ein Screenshot ohne Capture-Quelle ist veraltet, nicht Evidence.

---

## 8. Hard Gates v15.0.0

| Gate | Befehl / Beweis (exit 0 = PASS) | Bei Fail |
|---|---|---|
| G-DOCS | `DOC_CONSISTENCY_PASS version=15.0.0`, `VERSION_MANIFEST_PASS`, `hcs_link_check.py broken=[]` | Blocker mit Datei |
| G-VISUAL | `capture-screenshots` Exit 0, `VISUAL_QA.md` mit ≥6 Shots + Aria + `last_reviewed`, Drift-Check Exit 0 | `VISUAL_BLOCKED` mit fehlendem Browser/Runner |
| G-BRAND | Logo SVG, 3 Varianten, Social Preview 1280×640 <1 MB, Favicon, `DESIGN_AUDIT` PASS | `BRAND_BLOCKED` |
| G-README | README ≥350 Zeilen, erster Satz Definition, 3–5 Badges, Visual Proof, Quick Start, Limitations, Docs-Map | `README_BLOCKED` |
| G-SEO | Description/Topics/Website/Social Preview per `SEO.md` belegt; Owner-Teile als `SEO_OWNER_ACTION` | `SEO_OWNER_ACTION` (kein Fake) |
| G-LOCAL | MSVC `windows-cpu-only` 14/14 + `windows-release` 15/15, Wheel + Installer + SHA256SUMS | `BUILD_BLOCKED` mit Pin |
| G-CLOUD | Vercel `readyState: READY`, `get_alias.deploymentId` == Release-Commit, `fetch https://hcsuda-webgpu-demo.vercel.app` → HTTP 200 | `CLOUD_BLOCKED` mit Befehl/Output |
| G-RELEASE | `gh release view v15.0.0`, `prerelease:false`, Assets + SHA256SUMS | Blocker |
| G-HONESTY | A1/A2/A3/B-007/B-006, keine Trainings-/Modell-/Abliteration-Fake-Claims in README/Releases/Status | `HONESTY_VIOLATION` → Fix vor Tag |

**Reihenfolge:** V6 lokal → V2/V3 visuell → V1/V4 Docs → Final Review → V8 Tag/Push → V7 Cloud + HTTP-Beweis → README/Status/Proofs → Report.

---

## 9. Definition of Done

- [ ] Loop-Dateien vorhanden und aktuell; `PROGRESS.md` enthält jeden Gate mit Befehl/Exit/UTC.
- [ ] Kein kaputter interner Link/Anchor; README länger, strukturiert, ehrlich, SEO-tauglich.
- [ ] Screenshots skriptgeneriert, mit alt-Text, Aria-Snapshots, Manifest und Drift-Status.
- [ ] Logo/Favicon/Social Preview embedded und dokumentiert; kein CDN-Asset.
- [ ] Version 15.0.0 in allen Quellen; Release + Cloud + README synchron.
- [ ] Vercel-Alias zeigt auf den Release-Commit **und** liefert HTTP 200.
- [ ] MSVC-Builds und lokale Gates grün; offene Punkte präzise dokumentiert.

---

## 10. Non-Goals / Owner-Gates

Kein echtes Modell-Training, keine Modell-Downloads ohne Freigabe, keine abliterated Modelle, kein Signing ohne Zertifikat, keine Clean-VM/physische Hardware-QA ohne Owner, kein CUDA-13 auf Pascal, kein bf16/FP8-Claim, kein Fake-Visual-Proof.

---

*Made with love by HCSMedia & timfromhcs.*
