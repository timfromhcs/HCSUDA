# HCSUDA V14 — Theme contrast matrix

WCAG 2.2 AA targets: **≥ 4.5:1** for normal text, **≥ 3:1** for large text and UI/graphic
boundaries. Ratios computed with the WCAG relative-luminance formula (same method as
`tests/ui/check_a11y.ps1`). Light theme is `:root[data-theme="light"]` in
`src/api/rest/studio/studio.css`.

## Dark theme (pinned by the a11y contract)

| Pair | Foreground | Background | Ratio | Verdict |
|---|---|---|---|---|
| text / page | `#eef5ff` | `#060911` | high | OK |
| muted / panel | `#8fa9c7` | `#0f1624` | 7.0+ | OK |
| blue / panel | `#38bdf8` | `#0f1624` | 8.9 | OK |
| accent / panel | `#14e6d0` | `#0f1624` | 12.0 | OK |
| ok / panel | `#34d399` | `#0f1624` | 9.6 | OK |
| warn / panel | `#fbbf24` | `#0f1624` | 10.8 | OK |
| ink / blue (button) | `#04121a` | `#38bdf8` | 9.7 | OK |

## Light theme

| Pair | Foreground | Background | Ratio | Verdict |
|---|---|---|---|---|
| text / panel | `#0b1220` | `#ffffff` | 18.72 | OK |
| muted / panel | `#4b5b73` | `#ffffff` | 6.90 | OK |
| muted / page | `#4b5b73` | `#eef2f8` | 6.14 | OK |
| blue / panel | `#0369a1` | `#ffffff` | 5.93 | OK |
| accent / panel | `#0f766e` | `#ffffff` | **5.47** | OK (was `#0d9488` = 3.74, fixed) |
| ok / panel | `#047857` | `#ffffff` | 5.48 | OK |
| warn / panel | `#b45309` | `#ffffff` | 5.02 | OK |
| err / panel | `#be123c` | `#ffffff` | 6.29 | OK |
| ink / blue (button) | `#eafaf7` | `#0369a1` | 5.51 | OK |

**Change made:** the light-theme accent was darkened from `#0d9488` (3.74:1, below AA for text) to
`#0f766e` (5.47:1). The dark theme is unchanged and still pinned by the contract test.

Reproduce: the `python` snippet in the V14 log computes each ratio from the hex tokens; re-run it
after any token change.
