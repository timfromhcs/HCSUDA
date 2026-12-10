# DLM Source Artifact Contract (verified 2026-12-09T14:29Z)

All values come from live Hugging Face API / tree responses and GitHub API. Local verification flags remain false until files are downloaded and hashed.

```json
{
  "schema": "hcsuda.dlm.source-contract.v1",
  "teacher": {
    "role": "frozen_ar_teacher",
    "repo_id": "lukey03/Qwen3.5-9B-abliterated",
    "revision": "6242e3443765b5ebb35b55e7565b4eeb3e278be2",
    "model_type": "qwen3_5_text",
    "architectures": ["Qwen3_5ForCausalLM"],
    "license": "Apache-2.0",
    "canonical_format": "Safetensors/BF16",
    "files": [
      { "path": "model.safetensors", "bytes": 17907663008, "lfs_sha256": "d739afed0f1e4a05d1baec80ffbeee624ab051af857e95cbceb189f20817c554" },
      { "path": "tokenizer.json", "bytes": 19989343, "lfs_sha256": "87a7830d63fcf43bf241c3c5242e96e62dd3fdc29224ca26fed8ea333db72de4" },
      { "path": "config.json", "bytes": 1980, "git_blob_sha1": "cafb9a93eb2b82a7b7e9f3c0eaf3b9f9a1a3b33f" },
      { "path": "abliteration_meta.json", "bytes": 1007 }
    ],
    "local_verification": { "downloaded": false, "sha256_checked": false, "tensor_inventory": false }
  },
  "teacher_gguf": {
    "repo_id": "lukey03/Qwen3.5-9B-abliterated-GGUF",
    "revision": "dac35c6385d79a6a9fe113d7a3b730348791d37f",
    "architecture": "qwen35",
    "context_length": 262144,
    "license": "Apache-2.0",
    "files": [
      { "role": "text_q4_k_m", "path": "Qwen3.5-9B-abliterated-Q4_K_M.gguf", "bytes": 5627044704, "lfs_sha256": "dba64d0e5cce0739e27535ee0a6b75249eb8006ce8b2d6c060e20750035c4695" },
      { "role": "vision_q4_k_m", "path": "Qwen3.5-9B-abliterated-vision-Q4_K_M.gguf", "bytes": 6594462816, "lfs_sha256": "eebf93fe1af74695f4768535489d2af75c862a6bad443fa4b16e1f5a96d04394" },
      { "role": "f16_text", "path": "Qwen3.5-9B-abliterated-F16.gguf", "bytes": 17920697184, "lfs_sha256": "6f1af44a2c8bc8b9dcf68cddee30227d1f17f70bf6360be7fd1d45094042ef6f" }
    ],
    "note": "Vision GGUF described as abliterated text weights + original vision path; verify actual tensor table/metadata before use. No separate mmproj file is published here.",
    "local_verification": { "downloaded": false, "sha256_checked": false, "tensor_inventory": false, "evidence_status": "documented_from_prior_session_files_absent_on_disk" },
    "local_evidence": {
      "text_q4_k_m_sha256": "dba64d0e5cce0739e27535ee0a6b75249eb8006ce8b2d6c060e20750035c4695",
      "tensor_count": 427,
      "vision_tensor_count": 0,
      "mtp_tensor_count": 0,
      "cpu_ar_smoke": "llama-cli @ b13099, 13.8 prefill / 5.8 decode tok/s",
      "vulkan_ar_smoke": "HALTED — OOM protect crash, B-007, no retry"
    }
  },
  "student": {
    "role": "local_pilot_student",
    "repo_id": "Qwen/Qwen3.5-0.8B-Base",
    "revision": "dc7cdfe2ee4154fa7e30f5b51ca41bfa40174e68",
    "model_type": "qwen3_5",
    "architectures": ["Qwen3_5ForConditionalGeneration"],
    "license": "Apache-2.0",
    "files": [
      { "path": "model.safetensors-00001-of-00001.safetensors", "bytes": 1746942600, "lfs_sha256": "c2b1e5a17d9c1e27685d92ed9b382911ebb99955ecd89052d1721241adfbab6c" },
      { "path": "tokenizer.json", "bytes": 12807196, "lfs_sha256": "fe000e3ed39ed12b8d2481d527d44f93c65d37e87645d2dcc80d1bf9d50d2927" },
      { "path": "config.json", "bytes": 2907, "git_blob_sha1": "715f0448b9d38103211f0ad88bbb4d6e4f4be8c9" }
    ],
    "local_verification": { "downloaded": false, "sha256_checked": false, "cpu_forward_checked": false, "evidence_status": "documented_from_prior_session_files_absent_on_disk" },
    "local_evidence": {
      "safetensors_sha256": "c2b1e5a17d9c1e27685d92ed9b382911ebb99955ecd89052d1721241adfbab6c",
      "tokenizer_len": 248077,
      "special_ids": { "im_start": 248045, "im_end": 248046, "vision_start": 248053, "image_pad": 248056 },
      "forward": "Qwen3_5ForConditionalGeneration bf16 CPU, logits (1,3,248320), all finite"
    }
  },
  "reference_code": {
    "repo": "lamm-mit/DiffusionLLM",
    "commit": "f66371d0587f8764d89b34e13ea3536c06388c19",
    "license": "Apache-2.0",
    "retrieved": "2026-12-09T14:31Z",
    "supported": ["Qwen2", "Qwen2.5", "Qwen3", "Llama"],
    "not_supported": ["Qwen3.5"],
    "safety": "disable optional Hub upload/checkpoint upload features"
  },
  "local_llama_cpp": {
    "repo": "ggml-org/llama.cpp",
    "tag": "b13099",
    "commit": "6668410446f992b372f645730ba25ec98c2439ea",
    "license": "MIT",
    "builds": ["CPU-only Release", "Vulkan Release (in progress)"]
  }
}
```

No placeholder hashes are promoted. Non-LFS files need local SHA-256 computed after download. Never train on a partially downloaded or unverified artifact.
**On-disk truth (2026-12-10T22:00Z):** `models/` contains only `dlm_runs/trajectory_cache_selftest.jsonl`; no `.gguf` or `.safetensors` file exists under `D:\HCSUDA`. The `local_evidence` fields above are documented values from a prior session, **not** current local proof. Any real pretrained-model load/train requires an owner-approved download with repo, file, size, licence, revision and digest. The 0.8B student vocabulary is **248320** (`evidence/student_safetensors_tensors.json:70`, `ARCHITECTURE_INVENTORY.md:25`); `250112` in older plan text is historical and not used by tests.
