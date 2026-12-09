# V24 Model Contract — Qwen3.5-9B agentic abliterated (amended 2026-12-09)

## Verified source (live Hugging Face API + model cards, retrieved 2026-12-09T14:10Z)

```json
{
  "schema": "hcsuda.model-manifest.v2",
  "repo_id": "mradermacher/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic-GGUF",
  "revision": "a713868aa6cd2df2225dee8f77d1b8b07414d742",
  "architecture": "qwen35",
  "model_family": "DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic (Heretic ARA)",
  "license": "Apache-2.0",
  "lineage": [
    "Qwen/Qwen3.5-9B (revision c202236235762e1c871ad0ccb60c8ee5ba337b9a)",
    "Jackrong/DeepSeek-V4-Pro-Qwen3.5-9B (SFT/RL-GSPO reasoning + tool-use distill)",
    "xtools-at/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic (Heretic v2.0.0.dev0 ARA)",
    "mradermacher/...-GGUF (static quant conversion)"
  ],
  "quant": "Q4_K_M",
  "main_file": "DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic.Q4_K_M.gguf",
  "mmproj_file": "DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic.mmproj-f16.gguf",
  "upstream_claims": {
    "mtps": "tagged sft/rl/gspo/mtp; base card says MTP evaluated — NOT verified by HCSUDA",
    "vision": "matching mmproj-f16 published in same repository revision",
    "abliteration": "ARA start_layer 9, end_layer 24, preserve 0.8264, steer 0.0003, overcorrect 0.9645, neighbors 12; refusals 3/100, KL 0.0422 (upstream-reported)"
  },
  "files": [
    {
      "role": "main",
      "path": "DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic.Q4_K_M.gguf",
      "bytes": 5780092768,
      "lfs_sha256": "b4363b5710a29a03cab49bc10df92ca688f891eba1a63cae912e4d96f3fd7a65",
      "local_sha256": null,
      "verified": false
    },
    {
      "role": "mmproj",
      "path": "DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic.mmproj-f16.gguf",
      "bytes": 918166368,
      "lfs_sha256": "c516d999c4f0bba2e33a3695b4f18663a25bad7524417185c5c309f1d2cfe5de",
      "local_sha256": null,
      "verified": false
    },
    {
      "role": "compact_fallback",
      "path": "DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic.IQ4_XS.gguf",
      "bytes": 5357877088,
      "lfs_sha256": "4a6f3ad847692397fd9852f1b6799b75597c29e9a2205cbe292b97770404f00c",
      "selected": false
    }
  ],
  "verification": {
    "header_valid": false,
    "tensor_table_valid": false,
    "payload_hash_valid": false,
    "llama_cpp_load_valid": false,
    "vision_valid": false,
    "mtp_valid": false
  }
}
```

Zero/false placeholders are intentionally unresolved: nothing is downloaded or loaded yet.

## Disk preflight (measured 2026-12-09, not assumed)

- D: = `IB-1232CL-U3`, **USB bus**, 500,105,736,192 B NTFS, **79,844,532,224 B free**.
- Requirement with conservative 1.2x + reserve: main 5,780,092,768 + mmproj 918,166,368 + `.part` 5,780,092,768 + 10 GiB margin ≈ **24.3 GB**; free capacity passes.
- D: is USB-attached with `MediaType: Unspecified`; treat as slow random I/O until measured. Do not claim mmap makes it fast.

## Download consent state

- **PENDING** — no download started. Per plan §1.16 and §29.3 the owner must see repo, files, sizes, license and digests above before transfer. Consent and exact job command are recorded in `EVIDENCE_INDEX.md` once granted.

## Integrity rules

- Use existing `scripts/hcs_hf_catalog.py` / `scripts/hcs_hf_download.py`; no parallel downloader.
- Range resume, `.part`, atomic rename, exact size, local SHA-256 compared with the LFS SHA-256 above; GGUF header + full tensor table after download.
- Weights, `.part`, manifests with private paths stay outside Git.
