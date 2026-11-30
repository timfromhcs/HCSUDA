# GitHub publication

Performed 2026-11-26 after explicit owner confirmation of the target repository.

* Repository: <https://github.com/timfromhcs/HCSUDA> (public, default branch `main`).
* The `HCSMedia` organization does not exist; `HCSMedia/HCSUDA` could not be resolved. The
  repository was therefore created under the authenticated account `timfromhcs`, not invented
  under a foreign namespace.
* Remote: `origin https://github.com/timfromhcs/HCSUDA.git`.
* Publication command used: `gh repo create timfromhcs/HCSUDA --public --source=. --remote=origin --push`.
* Pushed commit at initial publication time: `02f6cfd`. CI workflow `CI` triggers on push.

## Releases

* Historical annotated tags: `v0.1.0-rc.1`–`rc.5`, `v1.0.0-rc.1`–`rc.31`, `v2.0.0`,
  `v3.0.0-rc.1`–`rc.2`, `v4.0.0-rc.1` (all still available).
* Latest GitHub Release: <https://github.com/timfromhcs/HCSUDA/releases/tag/v4.0.0-rc.2>
  — product version `4.0.0`, ImageStudio Auto-Fit/2× Lightroom proof, Vercel tab 6, CUDA trace
  reports, real README captures/benchmarks.
* Assets verified: `HCSUDA-Setup-x64.exe`, `HCSUDA-Setup-x64.exe.sha256`, `sbom.json`.
  Current EXE SHA-256:
  `21000B45AF3BA0FBA601AD8369B5D09D5058802D8A627DEE76A2175E24476592`
  (1,718,784 bytes, unsigned).
* Cloud release: <https://hcsuda-webgpu-demo.vercel.app> (production alias, public, standalone demo).
* Notes: `docs/release/RELEASE_NOTES.md`; path to stable: `docs/MASTERPLAN_V4_STABLE.md`.

Commands used for the current released candidate (history — do **not** re-run for a stable tag
until A1–A3 are closed):

```powershell
git tag -a v4.0.0-rc.2 -m "HCSUDA 4.0.0 release candidate 2"
git push origin v4.0.0-rc.2
gh release create v4.0.0-rc.2 artifacts\HCSUDA-Setup-x64.exe artifacts\HCSUDA-Setup-x64.exe.sha256 docs\release\sbom.json --title "HCSUDA v4.0.0-rc.2" --notes-file docs\release\RELEASE_NOTES.md
```

Commands prepared for the future stable tag (NOT executed):

```powershell
git tag -a v4.0.0 -m "HCSUDA 4.0.0 stable"
git push origin v4.0.0
gh release create v4.0.0 artifacts\HCSUDA-Setup-x64.exe artifacts\HCSUDA-Setup-x64.exe.sha256 docs\release\sbom.json --title "HCSUDA v4.0.0" --notes-file docs\release\RELEASE_NOTES.md
```

## Still not performed

* No signed tag and no code signing certificate; the EXE is honestly unsigned with a published SHA-256 (A1).
* No clean-VM or cross-vendor hardware verification (A2/A3); see `docs/release/EXTERNAL_BLOCKERS.md`.
* No stable `v4.0.0` tag: the release-candidate label is deliberate while A1–A3 remain open.
