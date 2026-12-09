# V24 FAILURES / BLOCKERS

No engineering failure has been recorded yet in V24. Templates and known state below.

## Failure record schema

```text
ID | Class | UTC | Reproduction | Exact evidence | Root-cause hypothesis |
Attempts (max 3, each materially different + new evidence) | Resolution or precise blocker |
```

Classes: `HCSUDA_REGRESSION`, `UPSTREAM_LLAMA_CPP`, `DRIVER_OR_HARDWARE`,
`MODEL_ARTIFACT_OR_METADATA`, `HDD_OR_FILESYSTEM`, `MEMORY_BUDGET`,
`PERFORMANCE_LIMIT`, `LICENSE_OR_DISTRIBUTION`, `OWNER_ACCESS_REQUIRED`,
`TEST_INFRASTRUCTURE`, `UNRESOLVED`.

## Current entries

- **B-001 — OWNER_ACCESS_REQUIRED (open):** V24-002 model download cannot start without explicit
  consent showing repo, files, sizes, license and digests (`MODEL_CONTRACT.md` has the full
  disclosure). No bytes have been transferred.
- **B-002 — OWNER_ACCESS_REQUIRED (open):** no llama.cpp commit pinned yet; V24-003 build cannot
  start until an exact SHA with `qwen35` + mmproj + (claimed) MTP is selected and pinned.
- **B-003 — TEST_INFRASTRUCTURE (not a failure, recorded for traceability):** pre-existing
  uncommitted modification to `tests/unit/test_ir_vulkan.cpp` (+71/-2) belongs to the owner and is
  out of scope. It was not reverted, staged, compiled or tested.
- **B-004 — SUPERSEDED:** all 35B-specific plan claims (PLE, `qwen4exp`, 7-matrix oblique edit,
  33.6 GiB download) are void for this session per ADR-V24-000. They are retained verbatim only in
  `AGENTS_V24_ORIGINAL.md` and remain upstream claims, not HCSUDA results.

No failure may be relabelled as a skip to obtain a green gate.
