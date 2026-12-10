# v13.1 — consent-gated auto-install and design audit (2026-12-10)

## Auto-installer (`tools/hcsinstall/auto.py`)

- `DownloadSpec` validates URL (no `token=`/`api_key=`/`authorization`/`bearer`), SHA-256 (64 lowercase hex), positive size and destination inside the install root (no `..`).
- `plan()` returns `ALLOW`/`CONFIRM_REQUIRED`/`REJECT`: files > 1 GiB need explicit consent; `dry_run` never performs network or writes target files.
- `resume_offset()` reads a `.part` file, rejects `part > expected`, returns the offset for resume. `verify()` hashes the finished file with SHA-256. `cancel()` writes a `.cancelled` marker and never deletes the user's partial file.
- Selftest: **11/11 PASS**, fully offline (`python tools/hcsinstall/auto.py --selftest`).
- No real download or network call was made; this is a contract implementation, not a claim of "everything installed".

## Studio/Mobile design audit (`scripts/hcs_design_audit.py`)

- Checks `docs/v13/DESIGN.md` for 10 tokens and all 31 embedded icon names, `studio/index.html` for ≥6 `aria-live` and ≥3 `aria-label` plus the same-origin `/ui/canvas` link, `studio.css` for reduced motion and tabular numbers, and no external `http(s)` UI assets.
- Result: **9/9 PASS**. Added the missing `--radius` token line to `DESIGN.md` after the first audit found it (self-healing repair 1).
- The audit is static; it does not claim a rebuilt Studio EXE, deep link, tray or signed auto-update.

## Still open (unchanged, precise)

Real downloads/installs require owner-approved URLs, sizes, licenses and revisions; production signing requires SignPath approval (A1); mobile APK rebuild and device QA (A3); Studio C++ deep-link/tray wiring. See `docs/v13/FAILURES.md` and `docs/STATUS_CURRENT.md`.

*Made with love by HCSMedia & timfromhcs.*
