# v13 Design System — Studio EXE + SHWTY Mobile

## Principles

Dense, calm, native-feeling developer instrument — not a marketing page. One accent, semantic color only for state, 4px grid, contrast over shadows, system fonts, `prefers-reduced-motion`, keyboard reachability.

## Tokens (single source)

| Token | Dark | Light | Use |
|---|---|---|---|
| `--background` | `#0e0f13` | `#ffffff` | canvas |
| `--card` | `#16181f` | `#f7f8fa` | panels, tool cards |
| `--popover` | `#1d2029` | `#ffffff` | menus, dialogs, toasts |
| `--primary` | `#6366f1` | `#4f46e5` | one primary action per view, selected route, focus ring |
| `--foreground` | `#e6e8ee` | `#0e0f13` | primary text |
| `--muted-foreground` | `#9aa0ad` | `#6b7280` | hints, mono paths |
| `--border` | `#272a33` | `#e4e6ea` | hairlines |
| `--success` | `#22c55e` | `#16a34a` | enabled/pass |
| `--warning` | `#f59e0b` | `#d97706` | stale/broken |
| `--destructive` | `#ef4444` | `#dc2626` | delete, error |
| `--radius` | `8px` | `8px` | base corner radius (sm 4 / lg 8 / pill 999) |

Radius `4/8/999px`, spacing `4/8/12/16/24px`, text base `13px`, code `ui-monospace`, numbers `tabular-nums`.

## Embedded icon set (no CDN, no external assets)

One typed icon name list, `currentColor`, one library, no raw SVG per component: `home`, `chat`, `code`, `files`, `terminal`, `browser`, `search`, `models`, `train`, `convert`, `agent`, `skills`, `mcp`, `settings`, `shield`, `download`, `cancel`, `check`, `warning`, `chevron`, `play`, `stop`, `send`, `attach`, `theme`, `github`, `huggingface`, `drive`, `termux`, `phone`, `desktop`. Every icon-only button has `aria-label` + tooltip. Stroke tracks adjacent text weight.

## Studio EXE

- Deep link `hcsuda://` (route, model, canvas), system tray, auto-update with signature check (A1 gating), NSIS + MSI targets.
- Views: Chat, Code/Files, Models (search/fit/download/cancel), Train/Convert jobs, Agent goals/checkpoints, Settings/Connectors.
- Denoise canvas is same-origin at `/ui/canvas` (v11.5), opened from Models/Visuals; no token in URL.
- All actions use scoped bearer roles (`read`/`inference`/`admin`) from the shared agent core.

## SHWTY Mobile (overhaul target)

- ChatGPT-like chat + Code tab, streaming answers/reasoning, tool cards with Allow/Ask/Deny, approval sheet, branch/folder/chat search, Stop/regenerate, context compaction/checkpoint/resume.
- Connectors: WebSearch (Exa/Tavily/Brave fallback), Watchable browser (tabs, address bar, take over/hand back), Files/SAF/workspace, GitHub, Hugging Face, Google Drive (OAuth), Termux shell (`RUN_COMMAND`, `allow-external-apps`), MCP (Streamable HTTP + stdio over Termux/SSH), Skills from folder/npm/GitHub, local coding agent.
- Local GGUF catalog with fit rating from `hcs_mem_budget`, resumable SHA-verified downloads, only with visible consent. On-device models stay optional; no telemetry.
- Encrypted key store, no secrets in model prompt, no shell/email/payment actions without approval.
- Foreground service + resume cards for long goals; heat/battery aware.
- Debug-signed APK until A1/A3 owner gates close.

## Verification

`hcs_ui_a11y`, `hcs_ui_keyboard`, `hcs_ui_routes`, `hcs_ui_e2e`, `hcs_ui_keyless_check`, screenshot evidence under `docs/screenshots/v13/`, `DESIGN_AUDIT` result in `docs/v13/PROGRESS.md`.
