# Failure ledger

## FAIL-20261201-001 — release documentation count check accepted drift

- Baseline: `592fe65655d537fb8c626ee48156524d96ee9d68`.
- Reproduction: copy the checker and required documents into a fixture tree, replace the README's Vulkan count with `211/212` while keeping the matrix at `212/212`, and run the fixture's `scripts/check-doc-consistency.ps1` with Windows PowerShell.
- Before: exit 0. The pattern missed the Markdown and the German label. The loop separately read a stale PowerShell match variable.
- After: exit 1 for the inconsistent fixture, 0 for the RC documents and a synthetic stable-version fixture. The stable-version test exercises document parsing. Release approval still requires the separate gates.
- A second issue in the readiness instructions would have overwritten a signed EXE by rebuilding it to refresh the hash. The corrected step hashes the signed file directly.

## FAIL-20261201-002 — invalid SPIR-V layout accepted at program intake

- Baseline reproduction: `hcs_tests --filter hcsir_program_rejects_malformed_spirv_layout` returned 1 after the test was added. The library accepted malformed header fields or instruction lengths during intake. The fixture never dispatched the malformed module.
- The runtime now checks the header and instruction word boundaries. `hcs_tests --filter hcsir_program` passed 4 selected tests on the Radeon 680M.

## FAIL-20261201-003 — Vulkan dispatch accepted a storage range above the device limit

- Reproduction: `hcs_tests --filter vulkan_dispatch_rejects_out_of_range_storage_binding`. The test uses three small real buffers and simulates excessive range in one buffer descriptor without allocating that range.
- Before: the backend accepted the dispatch. After: the backend rejects invalid storage ranges, workgroup axis counts and misaligned push constant sizes before recording. The range regression and existing compute tests passed in `windows-tests` and `windows-validation`.

## FAIL-20261201-004 — Vulkan budget did not account for released allocations

- Reproduction: `hcs_tests --filter vulkan_memory_cap_reclaims_destroyed_buffers`, eight sequential create/destroy operations of 1 MiB under a 4 MiB cap. Before the fix the test returned `HCS_E_OUT_OF_MEMORY` even though the previous buffer was destroyed.
- The backend now releases the charged Vulkan allocation size when the memory is freed.

## FAIL-20261201-005 — flow synchronization reset event submission numbers

- Reproduction: `hcs_tests --filter flow_cpu_backend_completes_immediately` after adding a wait on the same recorded event following synchronization. Before the fix the previously satisfied marker produced a timeout.
- Cumulative submission numbers now remain monotonic. The Vulkan flow regression records a second batch on the same flow and verifies the marker advances.

## FAIL-20261201-006 — upgrade test refusal reached the preexisting installations' uninstaller

- Reproduced in a redirected local profile with a harmless fake uninstaller. Before the fix, the refusal wrote its cleanup marker. After moving the guard before the cleanup block, the same refusal left the existing fixture untouched.
- A normal upgrade from the verified published V3 asset also completed and preserved the user-data sentinel.

## FAIL-20261201-007 — MCP parsed field names outside their scope and accepted malformed JSON

- The MCP regression suite reproduced wrong-field selection, false depth rejection for quoted braces, and a response to a malformed object with a missing comma.
- Exact params/arguments views, quote-aware depth checks, UTF-8/grammar validation, and opaque string IDs now cover those cases. The native stdio fixture verifies the input size limit and recovery.

## FAIL-20261201-008 — MSVC executable retained stale static-library code

- Both output timestamps advanced but the MCP executable still omitted the newly added modern cache metadata. The archive contained the new string and the executable did not. A forced full link made the actual SDK fixture pass.
- `a071e62` applies `/INCREMENTAL:NO` to consumers of `hcsuda_core` under MSVC. A two-build TTL change and restoration proved both links picked up the current core object.
