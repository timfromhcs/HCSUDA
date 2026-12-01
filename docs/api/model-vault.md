# ModelVault — implemented storage behaviour (Wave 8, first slice)

The catalog in `src/model_store/` indexes local files as `stored_only` (`runnable = false`).
The separate experimental `hcsinfer` CLI can use a configured external inference adapter.

## What it does

* Creates a user-selected model directory and a bounded JSON-lines catalog (`catalog.jsonl`).
* Imports a local file after resolving its canonical path with `std::filesystem::weakly_canonical`.
* Rejects paths outside the configured directory (HDD paths are supported as long as they are
  the configured directory), `..` in filenames, missing files, empty files and files above
  64 GiB.
* Computes SHA-256 with an in-tree FIPS 180-4 implementation (no external crypto dependency),
  streaming in 64 KiB chunks.
* Detects GGUF by magic and version 2/3, and classifies `.onnx`, `.safetensors`, `.pt/.pth/.bin`
  by extension. Other files are `unknown`.
* Records a quantization hint from the filename (`q4_k_m`, `q8_0`, `f16`, ...). The hint is
  metadata only and is never treated as proof of a supported precision.
* Persists the catalog atomically (temporary file + rename) and reloads it on the next
  `initialize()`. Maximum 512 models.
* `scan()` rechecks file existence and size; if a file changed it recomputes the checksum and
  updates the entry with an explicit note.

## What it deliberately does not do

* No downloads, no update checks, no network calls, no telemetry.
* No mapping of model bytes into GPU memory and no claim that HDD is execution memory.
* The vault performs storage and integrity checks. Model execution belongs to the external adapter.
* No Blender/PyTorch pickle parsing; `.pt/.pth/.bin` are catalogued as stored-only.
* No global install paths: the caller chooses the directory, and all paths are validated against
  it.

## API surface (internal C++)

```cpp
hcs::models::ModelVault vault(userChosenDirectory);
vault.initialize();
hcs::models::ModelEntry entry;
vault.add(modelPath, &entry);      // hashes + validates + persists
std::vector<hcs::models::ModelEntry> models;
vault.list(&models);
vault.scan();                      // integrity recheck
vault.remove(entry.id);
```

The stable C ABI does not expose the vault. Authenticated REST and read-only MCP tools expose
safe catalog metadata.

## Evidence

`tests/unit/test_model_vault.cpp`: SHA-256 vectors (empty, "abc", split updates), GGUF import
and catalog persistence, path-traversal/corrupt-file rejection, and change detection on rescan.
The current profile results are in [the test matrix](../TEST_MATRIX.md).

## Experimental model manifests

The [v1 schema](../models/model-manifest.schema.json) records publisher, revision,
license, file hashes, engine version and tested profiles. The first
[Qwen GGUF manifest](../models/qwen2.5-1.5b-instruct-q4_k_m.manifest.json) references
a publisher revision with a verified local copy. Verify it against a selected model root
with `python scripts/verify_model_manifest.py <manifest.json> --model-root <directory>`.

Pass the recorded digest to `hcsinfer llm --expect-sha256 <hex>` to verify the selected
model before launching the external adapter. Existing catalog entries retain their
catalogued status until corresponding manifests and execution evidence are available.
External adapter output is capped at 2 MiB. The child process has a 30-minute default
deadline. Set `hcsinfer llm --timeout-seconds N` to choose a shorter or longer LLM deadline
between 1 and 86400 seconds.
