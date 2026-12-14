# V32 ADR index

- **ADR-017** State-bound typed revisions and the six-part loop `L=⟨T,K,A,V,S,W⟩` — implemented by `RECEIPTS.md` and plan §5; basis S-04/S-05/S-06.
- **ADR-018** Step-sweep selection rule and pre-registered 5% tolerance — `artifacts/v32/sweep.json`, rule SHA `dd9ffc4e…`, selected 8 steps; basis S-08.
- **ADR-019** Canonical JSON-Schema tool-call envelope and allowlisted runner — `hcs_v32_tool_call.py`, 1 valid / 6 rejected, no raw shell; basis S-07/S-11/S-12.
- **ADR-020** Bilingual EN/DE output contract — measured in `benchmark.json`; at selected step 8 EN/DE adherence 0.0, so G8 FAIL and no bilingual quality claim; basis S-13.
- **ADR-021** HF publish scope, card metadata and digest read-back — repo `timfromhcs/hcsuda-dqwen3.5-0.8B-dlm` with card/metrics/benchmark; binary checkpoint not uploaded (MCP base64 rejected, CLI unauthenticated).
- **ADR-022** Installer GUI disclosure and silent path — `MessageBoxW` with components/footprint/destination/backend/driver prerequisites, `/q` preserves silent test; basis S-09.

Full rationale is in `AGENTS_HCSUDA_V32.md` §5, §13, §15 and §16 plus the evidence entries.
