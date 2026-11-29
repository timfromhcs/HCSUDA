# GitHub publication

Performed 2026-11-26 after explicit owner confirmation of the target repository.

* Repository: <https://github.com/timfromhcs/HCSUDA> (public, default branch `main`).
* The `HCSMedia` organization does not exist; `HCSMedia/HCSUDA` could not be resolved. The
  repository was therefore created under the authenticated account `timfromhcs`, not invented
  under a foreign namespace.
* Remote: `origin https://github.com/timfromhcs/HCSUDA.git`.
* Publication command used: `gh repo create timfromhcs/HCSUDA --public --source=. --remote=origin --push`.
* Secret scan before push: `scripts/check-secrets.ps1` → PASS (104 tracked files).
* Pushed commit at publication time: `02f6cfd`.
* CI workflow `CI` was triggered automatically by the push.

## Releases

* Earlier annotated tags: `v0.1.0-rc.1` through `v0.1.0-rc.5` plus `v1.0.0-rc.1` through `rc.20` (all still
  available).
* Latest GitHub Release: <https://github.com/timfromhcs/HCSUDA/releases/tag/v1.0.0-rc.21>
  — five CUDA source shapes, native matsub/matscale, binary inspector, product version `1.0.0`.
* Assets verified: `HCSUDA-Setup-x64.exe`, `HCSUDA-Setup-x64.exe.sha256`, `sbom.json`.
  Latest EXE SHA-256:
  `AC9352E54506653B7923670E7789EA13F00283EEC9FBF8CEB71D512D6EDCB81F`.
* Cloud release: `https://hcsuda-webgpu-demo.vercel.app` (production alias, public, READY).
* Notes: `docs/release/RELEASE_NOTES.md`.

Commands used for the current release:

```powershell
git tag -a v1.0.0-rc.21 -m "HCSUDA 1.0.0 release candidate 21"
git push origin v1.0.0-rc.21
gh release create v1.0.0-rc.21 artifacts\HCSUDA-Setup-x64.exe artifacts\HCSUDA-Setup-x64.exe.sha256 docs\release\sbom.json --title "HCSUDA v1.0.0-rc.21" --notes-file docs\release\RELEASE_NOTES.md
```

## Still not performed

* No signed tag and no code signing certificate; the EXE is honestly unsigned with a published SHA-256.
* No clean-VM or cross-vendor hardware verification; see `docs/release/EXTERNAL_BLOCKERS.md`.
* No stable `v1.0.0` tag: the release-candidate label is deliberate while A1–A3 remain open.
