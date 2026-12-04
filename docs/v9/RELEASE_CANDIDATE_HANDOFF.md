# HCSUDA V9 Release Candidate Handoff

**Status:** `v9.0.0-rc.1` (release candidate, **not** stable v9.0.0).
**Branch:** `feat/v9-hardening`. **Baseline / HEAD:** `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`.
**Working tree:** all reviewed changes are staged; **no commit and no PR were created** — the owner
must explicitly authorize commit/PR publication. `git diff --cached --check` is clean.

## 1. Release identity and CI

- Version manifest: `VERSION_MANIFEST_PASS base=9.0.0 label=9.0.0-rc.1 pyproject=9.0.0rc1`.
- Doc gate: `DOC_CONSISTENCY_PASS version=9.0.0-rc.1 tag=v9.0.0-rc.1 tests=230/233`.
- Prior Cloud CI result for this baseline was recorded as 9/9 green in `docs/v9/STATUS.md`; no new
  hosted CI run was started in this session, and no hosted run counts as physical GPU qualification.
- Ownership/attribution stays HCSMedia & `timfromhcs`; NVIDIA non-affiliation notice retained.

## 2. Test matrix (verified in this session)

| Profile | Result |
|---|---|
| `windows-tests` (Radeon 680M, Vulkan 1.4.315) | CTest 3/3; `230 passed, 3 skipped, 0 failed (233 selected)` |
| `windows-validation` (`VK_LAYER_KHRONOS_validation`) | CTest 3/3; 230/233, zero new validation errors |
| `windows-release` | CTest 3/3; 230/233 |
| `windows-analyze` | build exit 0, zero warnings; `ctest -C Debug` 3/3 |
| `windows-cpu-only` | CTest 3/3; `199 passed, 29 skipped, 0 failed (228 selected)` |
| `linux-cpu` in Ubuntu WSL (CMake 4.2.3, GCC 15.2.0) | CTest 1/1; `202 passed, 26 skipped, 0 failed (228 selected)` |
| Clean staged-index export | configure/build exit 0, 3/3, 230/233 (MSB8029 only because export is under TEMP) |

Skips are explicit: two Windows symlink cases plus one filesystem-dependent symlink fixture. No
failure was hidden or converted into a pass.

## 3. Physical hardware evidence

- Verified: AMD Ryzen 7 7735HS + Radeon 680M (RDNA 2, UMA), Vulkan 1.4.315, Windows 11 x64;
  CPU-only Windows and Linux/WSL.
- Unverified / externally blocked: AMD discrete, Intel Arc/Iris, NVIDIA GeForce/RTX (A3). No
  virtual GPU, software ICD or stale log was substituted.
- Capability gating remains the rule; "Vulkan-based" is not a universal vendor compatibility claim.

## 4. Evidence and artifacts

Index: `docs/v9/EVIDENCE_INDEX.md`. Commit-linked local artifacts live under `artifacts/v9/d4aae3e/`
(tests, benchmarks references, screenshots, API conformance, soak/cancel, supply chain, installer,
wheel and doc gates). **`artifacts/` is ignored by Git**; these files are local evidence and must be
published deliberately as CI artifacts or release assets rather than silently assumed to be in a
commit.

- Benchmarks: `benchmarks/baselines/radeon680m-2026-12-01-v9.json` and
  `ryzen7735hs-cpu-2026-12-01-v9.json`; timing is `wall_clock_submit_and_wait`, **not** device-time.
- UI: versioned desktop 1440x900 / 1280x800 and 500px screenshots plus metadata; sub-500 widths
  are unverified because headless Chrome enforces a 500px minimum. No full keyboard/screen-reader
  or 200%-zoom audit was performed (G7/G13 partial).
- REST/MCP: OpenAPI 21 paths; loopback HTTP framing and header-conformant local MCP client PASS;
  official SDK 1.27.2 PASS on stdio; official SDK over experimental HTTP is `SKIP` (custom
  `2026-07-28` header protocol), not a PASS.
- AI: toy models, record-level split and `HCSQ8V1` are labelled as demos/custom format; no general
  LLM, image generator or native HCSUDA inference engine is claimed.
- Reliability: bounded 20 REST lifecycles + 10 MCP stdio sessions with 0% working-set growth;
  job cancel 202 → `cancelled`, 0 orphan processes; crash/device-loss recovery still open.
- Security/supply chain: secret scan 311 tracked files, artifact SHA-256 + forbidden-import scan,
  CycloneDX SBOM 5 components, notices present, no tracked model weights after `V9-045`.

## 5. Packaging

- Installer: `artifacts/HCSUDA-Setup-x64.exe`, SHA-256 `39c66a1845106072…`, **unsigned** (A1).
  Per-user sandbox install/reinstall/uninstall preserved fake vault data and left `vulkan-1.dll`
  hash unchanged; clean disposable VM (A2) is still open.
- Wheel: `hcsuda-9.0.0rc1-py3-none-any.whl` built from the clean export, isolated import/version/
  platform/Q8_0 smoke PASS with `native_loaded=False`; METADATA honestly says pure-Python fallback.
  No native Vulkan/CPU kernel dispatch is claimed from the wheel.

## 6. External blockers (owner decisions)

| ID | Blocker | Required owner action |
|---|---|---|
| A1 | No Authenticode certificate; installer unsigned | Provide authorized OV/EV certificate; regenerate EXE + checksum + SBOM; verify signature |
| A2 | No clean disposable Windows 11 VM | Run install/upgrade/uninstall and `hcsdoctor --json` / `hcsbench --device 0` on a clean VM |
| A3 | No physical Intel/NVIDIA Vulkan hardware | Run the portable correctness suite and benchmarks on qualified devices |

These prevent a stable `v9.0.0` label. A release candidate may be published with them visible.

## 7. V8 → V9 changelog (verified scope)

V9 contract and historical V1 archive; version/manifest and claims reconciliation; C ABI/lifecycle
and Vulkan validation hardening; CUDA source fail-closed translation; reproducible benchmark
metadata; honest toy-AI/Q8 labels; Studio branding, responsive CSS and scoped accessibility checks;
REST/MCP versioned contracts and real clients; bounded reliability evidence; kernel contract
manifests for three kernels; supply-chain gate and removal of tracked toy-model weights; clean
export/installer/wheel/doc gates.

## 8. Exact reproduction commands

```powershell
git status --short --branch
git rev-parse HEAD
cmake --preset windows-tests --fresh
cmake --build --preset windows-tests --parallel 4
ctest --preset windows-tests --output-on-failure
cmake --preset windows-validation; cmake --build --preset windows-validation --parallel 4; ctest --preset windows-validation --output-on-failure
cmake --preset windows-cpu-only; cmake --build --preset windows-cpu-only --parallel 4; ctest --preset windows-cpu-only --output-on-failure
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/check-doc-consistency.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/check-version-manifest.ps1
python scripts/check_supply_chain.py
python tests/api/test_rest_framing.py build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe --with-sdk
powershell -NoProfile -ExecutionPolicy Bypass -File tests/installer/test_per_user_sandbox.ps1
git diff --cached --check
```

Linux CPU: `wsl -d Ubuntu -- bash -lc 'cd /mnt/d/HCSUDA && cmake --preset linux-cpu && cmake --build --preset linux-cpu --parallel 4 && ctest --preset linux-cpu --output-on-failure'`.

## 9. Pending owner action

Approve or reject a focused commit of the staged work and a PR for review. No commit, tag, push or
release publication was performed in this session. Do not tag stable `v9.0.0` until A1–A3 are
closed or an explicit documented exception is recorded in `docs/v9/RELEASE_GATES.md`.
