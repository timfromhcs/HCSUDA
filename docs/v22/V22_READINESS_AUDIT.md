# V22-005: readiness audit (2026-12-08, reference machine)

> Scope: V22 additions on `main` after `15b04e3`, prior release `v10.2.0-rc.3` (`167f00f`).

## Gate snapshot (delta vs. V21 audit `docs/v21/V21_READINESS_AUDIT.md`)

| Gate | Status | Delta evidence |
|---|---|---|
| G0 Repository truth | **Green** | V22 masterplan + disproven-premise record (`193c4e2`); DOC_CONSISTENCY_PASS rc.3 |
| G1 Build reproducibility | **Green** | hcsdoctor rebuild clean; CI success streak 20 commits (`7fb38f4`→`15b04e3`) incl. wheels |
| G2 Runtime correctness | **Green** | 269 unit tests 0 failed; program-path tests for dequant+gemv added |
| G3 Vulkan correctness | **Green** | validation lane green; live `pure_compute` probe: 680M Vulkan 1.4 `ready:true` |
| G5 Benchmark validity | **Green** | 4-kernel measured matrix (gemv/dequant Q8_0+F16), all verified, submit+wait labelled |
| G7 UI/UX | **Green (local)** | Studio kernel-registry table + live screenshot evidence |
| G8 REST/MCP | **Green** | `OPENAPI_PASS (46 paths)`; live 46/46; pythonic surface `LIVE_KERNELS_PASS` |
| G10 Supply chain | **Green (non-signature)** | `SECRET_SCAN_PASS (551 files)`; chipStar pinned-but-deferred, no bundling |

## V22 wave summary

1. **V22-001** — diffusion.gguf seed premise honestly disproven (MIT, loads standard GGUF);
   reader coverage already proven by V21.
2. **V22-002** — dropped with reasoning (no new container format exists).
3. **V22-003** — `hcsuda.kernels` Pythonic surface: static snapshot + live bridge path;
   wheel + live-bridge proof.
4. **V22-004** — `hcsdoctor pure_compute` diagnostic (JSON-valid, queried data only);
   680M ready:true / CPU honest false.
5. **V22-005** — this audit.

## Stable-tag position

Unchanged: A1 (signing), A2 (clean VM), A3 (Intel/NVIDIA), physical Android remain owner-blocked.
No stable self-declaration. Recommended path: owner approval → `v10.2.0` stable with A1–A3
resolution or documented exception.