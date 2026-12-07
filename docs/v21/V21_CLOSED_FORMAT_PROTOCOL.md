# V21-008: Closed-format intake protocol (gate document)

> **Status:** Active gate. No closed-format work is permitted without completing this protocol.
> **Legal frame:** websearch round 3 (2026-12-07) — DMCA §1201(f) interoperability carve-out
> (narrow, purpose-bound), EU Software Directive Art. 6 (decompilation for interoperability is
> non-waivable), Sega/ConnectU fair use for functional elements, three-wall clean-room standard.

## What is already allowed (no protocol needed)

Openly documented formats consumed today or planned: GGUF (ggml spec), SafeTensors, ONNX,
PTX text subset, CycloneDX, OpenAPI. Their specs are published; we implement from the spec.

## The protocol (three walls) for any UNDOCUMENTED or access-controlled format

1. **Wall 1 — Analysis (spec extraction only).** An isolated analysis pass inspects the format
   with lawful copies only and writes a **functional specification**: structure tables, field
   layouts, state machines, checksum algorithms. No verbatim code, no pseudocode derived 1:1 from
   disassembly, no decompiler output may enter the spec.
2. **Wall 2 — Audit.** A second reviewer verifies the spec contains zero proprietary expression
   and records: lawful acquisition of the sample, necessity for interoperability, and that the
   information is not already readily available (the §1201(f) prerequisites).
3. **Wall 3 — Implementation.** The implementing engineer(s) work from the audited spec alone and
   certify they never saw the binary/decompilation. Implementation lands behind a Tier-A
   experimental flag with an honest `experimental` label and a claims-ledger entry.

## Hard refusals (never bypassed)

- DRM or license-check circumvention (§1201(a)) — out of scope always.
- Formats whose spec extraction requires defeating encryption or signature checks.
- Contract-bound formats where the owner's own license forbids interoperability analysis and no
  EU/§1201(f) ground applies to the deployment context.

## Owner sign-off record (required per format)

| Format | Requested by | Wall-1 date | Auditor | Spec location | Sign-off |
|---|---|---|---|---|---|
| (none yet) | — | — | — | — | — |

Until a row exists here, V21-008 is complete as a gate: nothing to implement.