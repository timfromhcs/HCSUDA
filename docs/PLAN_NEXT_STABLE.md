# Plan to the next stable version (`v4.0.0`)

Current criterion-by-criterion evidence: `docs/release/STABLE_GATE_STATUS.md`.
**Authoritative masterplan:** `docs/MASTERPLAN_V4_STABLE.md`. This file is the compatibility
shim for the older plan name and points to the current target/identity.

Updated 2026-11-30 from the verified `v4.0.0-rc.2` state. It does **not** declare `v4.0.0`
stable early. Older text in this repository that names `v1.0.0-rc.30/rc.31` as current is
historical; the current product version is `4.0.0` and the published candidate is `v4.0.0-rc.2`.

## 0. Starting state (measured 2026-11-30)

| Item | Current evidence |
|---|---|
| Release | `v4.0.0-rc.2` on GitHub: EXE + SHA-256 + SBOM, unsigned |
| Tests | 212/212 Vulkan, 208/208 CPU-only, 212/212 validation, `ctest` 2/2 everywhere |
| CI | hosted runs `46526542600` (CI, 9/9) and `46526542620` (wheels, 3/3) on `0137462`: `success` |
| Gates | secret scan (243 files), OpenAPI (12 paths), doc consistency (`tests=212/212`), artifact scan, WASM (21 kernels) |
| Cloud | `https://hcsuda-webgpu-demo.vercel.app` (standalone demo, READY) |
| Git | `main` tracks the rc.2 commit plus verified local work; no fabricated tag |

## 1. Stable-version definition

`v4.0.0` may be claimed only when **all** of the following are true and evidenced:

1. Every criterion in `docs/release/STABLE_GATE_STATUS.md` is green or explicitly scoped out with
   a written reason.
2. The three external actions A1 (signing), A2 (clean VM) and A3 (cross-vendor GPU) are completed
   with real evidence.
3. A signed installer exists and its checksum/SBOM are regenerated for the **exact** signed binary.
4. A final GitHub Release `v4.0.0` is published with matching README, notes and compatibility copy.
5. No P0/P1 bug and no known critical/high security issue remains.

No feature expansion is a precondition for stability. Experimental items (`hcsinfer`,
`agent-bench`, PTX subset, Python wheel, cloud studio) stay labelled as such.

## 2. Phases A–B (owner / agent split)

* **A — external gates (owner):** A1 signing, A2 clean VM, A3 cross-vendor hardware.
  Exact commands and refusal rules: `docs/release/EXTERNAL_BLOCKERS.md`.
* **B — internal hardening (agent):** re-run all gates after each change; fuzz/stress; static
  analysis; SBOM integrity; documentation consistency; cloud parity for the standalone demo.
  Full work breakdown with exit criteria: `docs/MASTERPLAN_V4_STABLE.md` §3 (M0–M3, M5).

While any of A1–A3 is open, release copy says **release candidate** — no stable claim in README,
UI, release notes or installer text.

## 3. Optional roadmap (NOT v4.0.0 preconditions)

Stable GGUF inference adapter, generic PTX coverage, native Qt/WebView2 shell, Streamable HTTP MCP,
GPU timestamp queries, allocator pooling, IR integer/bitwise opcodes, multi-GPU and V5 multi-modal
studio. Each needs its own tests before any claim; see `docs/PLAN_V5_MULTIMODAL.md`.

## 4. Exit

When §1 is fully satisfied, create annotated tag `v4.0.0`, publish the GitHub Release with the
signed EXE, checksum, SBOM and notes, update README to stable, and record final evidence in
`docs/TEST_MATRIX.md` and `docs/release/RELEASE_CHECKLIST.md`. Until then: `v4.0.0-rc.2` is the
honest current release.

*Made with love by HCSMedia & timfromhcs.*
