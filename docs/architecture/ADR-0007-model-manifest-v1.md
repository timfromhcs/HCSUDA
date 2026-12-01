# ADR 0007 — Model manifest v1

Status: accepted for the experimental local adapter, 2026-12-01.

The existing `catalog.jsonl` records discovered files and their integrity state.
The model manifest supplies publisher, immutable upstream revision, license, local
file digests, engine provenance and the declared evidence tier. Existing catalog
entries keep their discovery behavior.

- Use the versioned schema in `docs/models/model-manifest.schema.json`. File paths
  are relative to the selected model root and checksums are SHA-256.
- Separate model metadata from machine-profile evidence. Unmeasured resource
  requirements remain null. Tested context length, scope and output checks remain
  part of the evidence.
- The first manifest describes the Qwen2.5 1.5B Instruct GGUF Q4_K_M file. Its hash
  matches the publisher's immutable revision and the local file.
- `scripts/verify_model_manifest.py` checks bounded files under the selected root.
  `hcsinfer llm --expect-sha256` verifies the selected file immediately before
  starting the external adapter. Neither path downloads a file.
- Manifest-driven download, live memory admission, catalog migration and
  enforcement across all adapters are future integration steps.
