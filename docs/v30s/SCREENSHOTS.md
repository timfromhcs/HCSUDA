# V30S Screenshots — fresh 2026-12-14

Capture: local `hcsbridge-rest.exe --port 18765` (loopback, embedded token) +
owner Chrome via Browse (Edge window, device pixels as-is) and Android AVD
`hcsuda_v26` via `adb screencap`. Hashes are SHA-256 prefixes of the committed files.

| File | SHA-256 (16) | What it proves |
|---|---|---|
| `studio-getstarted-final.png` | `03929D0FBABEEED9` | Get Started panel after clicking "Check my PC" (result text in-page: Ready on Quadro P400, 1.84 GiB planning budget) |
| `studio-mcp-live.png` | `E256C29322912A5B` | MCP tab with live `tools/list` table (header "MCP Tool (live)", 12 tools) |
| `studio-getstarted-checked.png` | `E1C4697120BE2217` | Earlier same-session capture (pre-final binary) — kept as provenance |
| `studio-modelhub-dqwen-treefail.png` | (see hash in git) | QA finding: GGUF-tree 502 dead-end for the safetensors-only dQwen repo — fixed afterwards to direct download with confirm dialog (dialog text verified in browser, download dismissed) |
| `shwty-avd-main.png` | `CE2B175FD8C3227D` | SHWTY Mobile in AVD: header with Modelle button, ONNX engine loaded ("Local model ready · ort=1.18.0 vocab=49152"), restored transcript incl. shell `ls` exit 0 |
| `shwty-avd-models.png` | `69D01B8BCDCC6B12` | Modelle dialog in AVD: consent text, curated dQwen button (1.5 GB, Apache-2.0, pinned), HF search field |

Not claimed: physical-phone QA (A3), clean-VM installer run (A2), dialog-perfect
installer screenshot (PARTIAL, see `docs/v32/FINAL_GATES.md` G12).
