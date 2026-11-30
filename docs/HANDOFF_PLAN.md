# HCSUDA handoff plan — next agent / owner

> **Historical document (2026-11-29).** Release identities and test counts below describe that
> earlier cycle (`v1.0.0-rc.31` era). Current truth: `v4.0.0-rc.2`, 211/211 Vulkan tests,
> 207/207 CPU-only — see `docs/AGENT_STATUS.md` and `docs/MASTERPLAN_V4_STABLE.md`.

Created 2026-11-29 after the portability and documentation gap-closure cycle.
Read `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/PLAN_NEXT_STABLE.md` and
`docs/release/EXTERNAL_BLOCKERS.md` before acting. Never mark an unexecuted gate green.

## 1. What was true at handoff

| Item | State |
|---|---|
| Branch | `kilo/cosmic-forge-vzp` created from `main`; no branch diff existed at the start of this cycle |
| Working tree | Contains this cycle's coherent, locally tested changes (portability + docs + CI gate) |
| Release identity | `v1.0.0-rc.31` (rebuilt EXE with published SHA-256) |
| Remote | `https://github.com/timfromhcs/HCSUDA.git` |
| GitHub auth in sandbox | `gh auth status` reports an invalid `GH_TOKEN`, but Git's own credential helper works: the session branch was pushed successfully. No tag or GitHub Release was created. |
| Remote activity | The 2-minute CI loop continued pushing "record latest green CI" commits to `main` during this cycle; this branch was rebased onto `origin/main` (`fa4c3c3`) before the merge. |
| Windows/Vulkan evidence | Previous reference-machine runs: 119/119 native, 100/100 CPU-only, 100/100 validation, 8 hosted jobs green |
| New portable evidence | GCC 14 / Linux: preset build + 117/117 tests green (`docs/TEST_MATRIX.md`, PORT-LX-01) |

## 2. Changes in this cycle (all tested locally)

* `src/backends/cpu/cpu_backend.cpp`: portable 64-byte aligned host allocation; GCC/Clang CPUID,
  brand/vendor and OSXSAVE/AVX2 detection; per-function `target("avx2,fma")` attribute. MSVC path
  is unchanged. `hcsdoctor --json` now reports a real CPU identity on non-MSVC builds.
* `tests/unit/test_cpu.cpp`: regression `cpu_device_reports_queried_identity` with RAII runtime
  lifecycle guard (first run exposed a missing `hcsInit`, fixed and re-run green).
* `CMakeLists.txt`: the winsock REST host, Windows setup EXE and PowerShell UI capture are guarded
  by `WIN32`; non-Windows builds compile the portable core, CPU backend, tools and tests.
* `CMakePresets.json` + `.github/workflows/ci.yml`: new `linux-cpu` preset/job.
* Documentation: literal `\n` escapes removed, stale release identities/tool counts reconciled,
  contradictory MCP tool counts fixed, `docs/BUILD_LOG.md` pulse noise consolidated, stale plan
  files updated, `docs/TEST_MATRIX.md` extended with PORT-LX-01.

## 3. Exact next steps

### 3.1 On a machine with valid GitHub credentials (owner or next agent)

**Merge status:** `main` was fast-forwarded from `fa4c3c3` to `acda97a` and the push was confirmed
with `git ls-remote origin refs/heads/main`. Both migrated commits are now on `main`; the hosted
Windows and `linux-cpu` CI jobs still need to report green on that merge commit.

Because another automation keeps pushing to `main`, future agents must always re-check the remote
tip and rebase before merging:

```powershell
git fetch origin
git ls-remote origin refs/heads/main
git rebase origin/main        # on the session branch
git push --force-with-lease origin HEAD:kilo/cosmic-forge-vzp
```

Open a PR into `main` (preferred, keeps the session history linked) or, with explicit owner
approval for a direct merge:

```powershell
git checkout main
git merge --ff-only kilo/cosmic-forge-vzp
git push origin main
```

Do **not** claim the merge succeeded until `git ls-remote origin main` shows the new commit.

### 3.2 After the merge: run the full gate set on Windows

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

cmake --preset windows-cpu-only
cmake --build --preset windows-cpu-only --parallel
ctest --preset windows-cpu-only --output-on-failure

cmake --preset windows-validation
cmake --build --preset windows-validation --parallel
ctest --preset windows-validation --timeout 180 --output-on-failure

cmake --preset windows-analyze
cmake --build --preset windows-analyze --parallel

powershell -File scripts\check-secrets.ps1
powershell -File scripts\check-openapi.ps1
powershell -File scripts\check-doc-consistency.ps1
powershell -File scripts\check-artifact.ps1
node webgpu-demo\test-wasm.mjs
```

Expected native count is now one higher than the previous 119/119 because of the added CPU
regression test — record the **actual** number from `hcs_tests` output; do not copy 120/120 by
assumption. On Linux the verified number is 117/117 (three Vulkan-only sources are excluded there).

### 3.3 Hosted CI

After pushing, confirm both the existing eight Windows job instances and the new `linux-cpu` job
are green. Record the real run ID in `docs/TEST_MATRIX.md` (CI-01) and the `linux-cpu` result in
PORT-LX-01. If `ubuntu-latest` lacks CMake >= 3.28, the CI step already installs it via apt.

### 3.4 Release decision

Do **not** bump the release tag only for documentation/portability changes unless the owner wants
a new RC artifact. If a new RC is requested: rebuild the EXE on Windows, recompute SHA-256, update
`docs/release/RELEASE_NOTES.md`, `RELEASE_CHECKLIST.md`, `README.md`, `docs/AGENT_STATUS.md`,
`docs/release/STABLE_GATE_STATUS.md` and the checksum gate together, then tag and publish.

## 4. External blockers (owner actions, never fake)

| Gate | Required evidence |
|---|---|
| A1 signing | OV/EV certificate, `signtool sign ... /fd SHA256 /tr <RFC3161>`, `signtool verify /pa`, regenerate checksum/SBOM |
| A2 clean VM | disposable Windows 11 x64 VM without dev tools: checksum, EXE, `hcsdoctor --json`, `hcsbench --device 0`, uninstall; add INS-05 |
| A3 cross-vendor | Intel/NVIDIA Vulkan devices with current drivers; `hcsdoctor --json`, ctest, hcsbench; add VK-07/VK-08 |
| GitHub auth | valid token or local credentials; the sandbox token is invalid |

While A1-A3 are open the release copy must say **release candidate**, never stable `v1.0.0`.

## 5. Deliberately unchanged scope

GGUF inference, PTX importer, native Qt/WebView2 shell, Streamable HTTP MCP, timeline semaphores,
multi-GPU, allocator pooling and CUDA library ABI compatibility remain out of V1 scope with written
reasons in `docs/release/v1-scope.md` and `docs/KNOWN_LIMITATIONS.md`. Do not advertise them as
shipped. The browser demo stays a standalone demo, not the native runtime.

Made with love by HCSMedia & timfromhcs.
