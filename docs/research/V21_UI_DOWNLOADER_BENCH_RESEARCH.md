# Research Mirror — V21 UI/UX, HF-Downloader, Hardware-Configs, Benchmarks

Stand: 2026-12-07. Alle Quellen mit URL, Abrufdatum, Lizenz und Ableitung.
Regel: Algorithmen/Ideen/Muster übernehmen, keinen Code kopieren (Clean-Room).

## 1. HF-Model-Downloader / Quant-Auswahl (V21-002)

| Referenz | Was wir replizieren | Was wir bewusst nicht tun | Lizenz | Abruf |
|---|---|---|---|---|
| **whichquant** (ngo-binh0108/whichquant, Python-stdlib-only) | GGUF-Header über HTTP-Range-Requests lesen (Metadaten + Tensor-Tabelle, wenige MB statt ganze Datei); exakte Layer-Größen inkl. MoE-Experts; KV-Cache nach llama.cpp-Regeln (GQA, Sliding-Window, MLA, Mamba-State, MTP-Skip); Placement-Kommando (ngl/--n-cpu-moe); largest-quant-that-fits; `--json`-Ausgabe | nvidia-smi-Only-Hardwareerkennung (wir nutzen hcsdoctor/HCS-Vulkan-Querys); GPU-Erzwingsung via CLI | GPL (prüfen vor Übernahme von Code; wir replizieren nur das Verfahren, kein Code) | 2026-12-07, https://github.com/ngo-binh0108/whichquant |
| **hffit** (alexperezortuno/hffit) | Kompatibilitäts-Scoring fp16→q2 mit VRAM-Schätzung (Weights+KV+Overhead); "Best quantization + ready-to-run commands" als UX-Pattern | nvidia-smi-Only; Score als Zahl (wir nutzen diskrete Fit-Klassen) | MIT | 2026-12-07, https://github.com/alexperezortuno/hffit |
| **gguf-autopilot** (ChathuraQuantizedQuality) | Hardware-Profile: Apple ~67/75% RAM, NVIDIA VRAM via nvidia-smi, CPU ~65% RAM; größter Quant der voll passt; `--prefer speed|balanced|quality`; GPU+CPU-Split bei ≤Q4_K_M; Disk-Space-Check vor Download; `.part`-Resume; sha256 gegen HF-LFS-Hash; Multi-Part-Gruppierung; curl-Downloader mit 16-Connection-Ranged-Fallback | macOS-Metal-Pfad; Ollama-Library-Katalog | nicht explizit lizenziert → nur Muster, kein Code | 2026-12-07, https://github.com/chathuraquantizedquality/gguf-autopilot |
| **LLMFit** (YoannDL/LLMFit) | `check/find/get/run`-Kaskade; Filter out embeddings/rerankers/mmproj; konservative Fit-Heuristik mit ehrlichen Grenzen | Ollama-Matching | MIT | 2026-12-07, https://github.com/YoannDL/LLMFit |
| **rust-hf-downloader** (JohannesBertens) | Selektor-Semantik: Ambiguität nie raten — strukturierter File-List-Fehler mit Auswahl-Selektoren (`--quant`, `--file`, `--all`); Quant-Erkennung über den ganzen Repo-Baum inkl. Unterordner; `mmproj`-Gruppierung; `OTHER`-Bucket statt Verschweigen | Rust-Implementierung (wir binden C++/Python) | MIT/Apache (prüfen) | 2026-12-07, https://github.com/johannesBertens/rust-hf-downloader |
| **HF Skills: huggingface-local-models** | `apps=llama.cpp`-Suche; `?local-app=llama.cpp`-Seite als Empfehlungsquelle; Q4_K_M-Default; mmproj ≠ Hauptcheckpoint | — | Apache-2.0 | 2026-12-07, https://github.com/huggingface/skills/blob/main/skills/huggingface-local-models/SKILL.md |
| **unsloth Studio GGUF-Download-Card** | Fit-Badge-Taxonomie als UI-Pattern: fits / marginal / partial / ram / oom mit Tooltip je Klasse | React-Code selbst | — | 2026-12-07, https://github.com/unslothai/unsloth/blob/.../gguf-download-card.tsx |

**Ableitung V21-002:** Downloader-Kern = Python/C++ mit Range-Request-Header-Reader,
Fit-Klassen `FULL_GPU / MARGINAL / PARTIAL / RAM / OOM / UNKNOWN` (UNKNOWN niemals FITS),
Hardware-Profil-DB mit Referenz-Maschinen (680M-UMA 16GB / CPU-only / dediz. 8-12GB VRAM
als Konfigurationsprofile), Resume via `.part`, SHA-256 vs. HF-LFS-Metadaten, explizite
User-Bestätigung vor jedem Download (HCSUDA-Regel: Downloads sind explizite User-Aktion).

## 2. UI/UX-Modernisierung Studio (V21-001)

| Referenz | Was wir replizieren | Was wir bewusst nicht tun | Abruf |
|---|---|---|---|
| **Better-Design-Skill-Vertrag** | get-design-system-kit + Review-Loop vor jedem UI-Edit; Tokens nicht erfinden | Framework-Wechsel ohne ADR | 2026-12-07 |
| **LM Studio Local-Server-UX** | Server-Status sichtbar (Port, Bind, Token-Zustand) ohne Debug-Navigation | LM-Studio-Branding/Assets | 2026-12-07, https://lmstudio.ai/docs/developer/core/server |
| **Fluent 2 Accessibility** | Fokus-Sichtbarkeit, 44px-Ziele, Kontrast ≥4.5:1, `prefers-reduced-motion` | Fluent-Design-Assets | 2026-12-07, https://fluent2.microsoft.design/accessibility |
| **WCAG 2.2** | Normative AA-Kriterien als Testkriterien in `check_a11y.ps1` | — | 2026-12-07, https://www.w3.org/TR/WCAG22/ |

**Ableitung V21-001:** Studio bleibt Vanilla JS/CSS (kein Framework-ADR nötig — vorhandene
app.js/studio.css-Struktur), aber: Design-Tokens in `:root`-CSS-Variablen zentralisieren;
Tab-Bar → Gruppen-Navigation; jede neue Fläche (Downloader, Setup-Wizard, Benchmark-UI)
bekommt leere/ladende/Fehler-Zustände + E2E-Test + Screenshot.

**Zusätzliche Quellen 2026-12-07:**

| Quelle | Repliziertes Muster | Abruf |
|---|---|---|
| Pithyx Desktop `tokens.css` (https://pithyx.org/docs/developers/desktop/theming/) | EINE Token-Datei als CSS-Custom-Properties; Palette/Color/Shell/State/Accent/Type/Spacing/Radius/Motion/Z-Layer/Sizes/Density-Gruppen; `prefers-reduced-motion` → 1ms-Durations; `light-dark()`-Pairs; **Kontrast-Test, der tokens.css parst und 4.5:1 erzwingt** — genau unser `check_a11y`-Ansatz | 2026-12-07 |
| Cortex Design System (https://coding-os.dev/docs/engineering/design-system) | 3-Layer-Token-Architektur (Primitives → Semantic → Component); Semantic-Layer = einzige, die Components lesen; Dark+Light mit gleichen Keys; Legacy-Var-Aliases für Migration ohne Rewrites; Graphite-Neutrals + ein Akzent-Familien-Restrikt | 2026-12-07 |
| Nib UI Design System (https://docs.nib.am/spec/04-ux/07-ui-design-system) | Semantic-Token-Namensschema `--color-bg-primary/-secondary/-tertiary/-inset`, `--color-text-primary/-secondary/-muted`, `--color-border-default/-subtle`, `--color-accent/-hover/-soft`, `--color-success/-warning/-error/-info`; "Clarity over decoration", Keyboard-first, Motion-as-feedback | 2026-12-07 |
| Triamorph SaaS-Dashboard-Guide (https://www.triamorphsystems.com/insights/ui-ux-design-saas-dashboards-data-visualization) | Inverted-Pyramid-Hierarchie (3-5 KPI-Karten → 1-2 Charts → dichte Tabellen); `font-variant-numeric: tabular-nums` + rechtsbündige Zahlen; Muted Gridlines 4-7% Opacity; 12-col CSS-Grid + `@container`-Queries; Density-Toggle über einen `--density-scale`-Token; Skeletons in echter Card-Geometrie (CLS-Vermeidung); niemals Farbe allein für Status (immer ↑/↓ + Zeichen) | 2026-12-07 |
| Solo IDE Buildathon-Artikel (https://www.sachinadlakha.us/blog/winning-best-ux-buildathon-solo-ide) | Shadows-over-Borders für Elevation; GPU-only-Animationen (transform/opacity, <200ms, interruptibel); Dark-first-Design | 2026-12-07 |

**V21-001 Design-Entscheidung (konkret):**
- Token-Layer in `studio.css`: Primitives (`--hcs-canvas-0/1/2`, `--hcs-cyan-*`) → Semantic
  (`--hcs-surface-canvas/panel/raised/inset`, `--hcs-text-primary/secondary/muted`,
  `--hcs-border-subtle/default/strong`, `--hcs-status-ok/warn/err/info`) → bestehende
  Klassennamen bleiben (Aliases), kein HTML-Rewrite nötig.
- Dark-first bleibt (HCS-Identität), aber alle Werte über Tokens; kein Inline-Hex mehr.
- Neue Flächen (Downloader/Setup/Bench-UI) nutzen Semantic-Tokens; Fit-Badges nach
  unsloth-Taxonomie mit Icon+Text (nie Farbe allein).
- Density-Toggle `data-density="compact|comfortable"` über `--hcs-density-row`-Token.
- `tabular-nums` für alle Benchmark/Memory-Zahlen; `prefers-reduced-motion`-Block.

## 3. Benchmarks: SWE-Bench-fähige lokale Evaluation (V21-004/005)

| Referenz | Was wir replizieren | Was wir bewusst nicht tun | Abruf |
|---|---|---|---|
| **SWE-Bench** (princeton-nlp) | Idee: Issue→Patch→Test-Gate als Evaluationsschema; Docker-Isolation des Runs | Docker-Abhängigkeit (lokal light: subprocess + tempfile-Worktree); Original-Datensätze bei Lizenzunklarheit nur referenzieren | 2026-12-07, https://www.swebench.com/ |
| **mini-swe-agent** | 100-Zeilen-Kern, subprocess-only, lineare History — genau unsere REA-Basis | Approval-UI | MIT, 2026-12-07 |
| **Aider benchmark-pattern** | Edit→lint→test→repair-Reflexionszyklus als Benchmarks-Case | Repo-Map-Heuristik | Apache-2.0, 2026-12-07 |
| **AgentStepper** (arXiv:2602.06593) | Strukturierte Agent-Trajektorien, breakpoints, inspizierbare Repo-Änderungen → Event-Trail-Format aus V20-002 weiterverwenden | — | 2026-12-07 |
| **"TDD approaches to SE with LLMs"** (arXiv:2609.12012) | Execution-guided refinement vs. reines Test-Passing; unabhängige Orakel | — | 2026-12-07 |

**Ableitung V21-004/005:** Wir haben bereits REA-Loop + Event-Sourcing (V20). Der nächste
Schritt ist ein **lokaler Code-Benchmark-Harness**: `hcsbench-agent` führt definierte
Repo-Fixtures (eigene, synthetische + öffentliche CC-BY-Subsets mit Lizenz-Vermerk) durch
den REA-Loop, sammelt patch/tests/events, bewertet mit klaren Pass-Kriterien. NIEMALS als
"SWE-bench-score" labeln — Label: `hcs-agent-bench local v1`, Add-on-Kategorie.

## 4. Teacher/Student-Training aus Logs (V21-006)

| Referenz | Was wir replizieren | Abruf |
|---|---|---|
| **Distillation-Muster (klassisch Hinton et al. 2015)** | Teacher-Logits→Student-Softtargets; aber lokal-First: nur eigenen Chat-Verlauf als Korpus | 2026-12-07 |
| **V8/V9.5 LoRA-Pipeline** (bestehend) | train_shwty_lora.py + merge + held-out-Metriken — wiederverwenden statt neu bauen | 2026-12-07 |
| **OpenHands Condenser** | Event-Trail-Kompression fürs Training (bereits in V20 repliziert) | 2026-12-07 |

**Ableitung V21-006:** Chat-Logs + Agent-Event-Trails (nach Opt-in-Redaktion) → JSONL-Train
Split → LoRA auf SmolLM2/Qwen2.5-0.5B-Klasse → SLERP/TIES-Merge → held-out-Eval. Alle
Kettenglieder existieren bereits im Repo. Neu: automatischer Log→JSONL-Exporter mit
PII-Redaktion + Split-Integrität (keine Familien-Überlappung).
