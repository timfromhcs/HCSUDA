# V24 EVIDENCE INDEX

## Local evidence (committed, redacted)

| Artifact | Content |
|---|---|
| `evidence/baseline_2026-12-09.md` | git state, HEAD `b64deb0`, preset names, CTest 8/8 with per-test times, Rust test/fmt/clippy results, contract preservation checksums |
| `evidence/hardware_profile_redacted.json` | Ryzen 7735HS, 19.79 GB RAM, Radeon 680M Vulkan 1.4.315 budget 9,533,003,568 B, D: USB 500 GB 79,844,532,224 B free |
| `MODEL_CONTRACT.md` | verified HF revision, exact byte sizes, LFS SHA-256 digests, license, lineage, unresolved verification flags |
| `DECISIONS.md` | ADR-V24-000..005 with owner instruction and rejected alternatives |

## Exact commands executed 2026-12-09 (all exit 0 unless noted)

```text
git status --short --branch
git log -8 --oneline --decorate
git rev-parse HEAD
git remote -v
git submodule status
ctest --preset windows-tests --output-on-failure
cargo --version
cargo test --workspace
cargo fmt --all -- --check
cargo clippy --workspace --all-targets -- -D warnings
& D:\HCSUDA\artifacts\package\hcsdoctor.exe --json
Get-CimInstance Win32_OperatingSystem / Win32_ComputerSystem / Win32_Processor
Get-PhysicalDisk / Get-Volume / Get-Partition -DriveLetter D
git checkout -b feat/v24-model-factory-dlm-diffusion
```

## External sources re-fetched live (2026-12-09)

| Source | Retrieval | Used for |
|---|---|---|
| `https://huggingface.co/api/models?search=Qwen3.5-9B%20abliterated` | 2026-12-09T14:10Z | candidate discovery, immutable SHAs |
| `https://huggingface.co/api/models?search=Qwen3.5-9B%20agentic` | 2026-12-09T14:10Z | agentic finetune candidates |
| `https://huggingface.co/api/models/mradermacher/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic-GGUF/tree/main?recursive=true&expand=false` | 2026-12-09T14:10Z | exact byte sizes + LFS SHA-256 |
| `https://huggingface.co/mradermacher/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic-GGUF/raw/main/README.md` | 2026-12-09T14:10Z | quant table, Apache-2.0, multimodal files |
| `https://huggingface.co/xtools-at/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic/raw/main/README.md` | 2026-12-09T14:10Z | Heretic ARA parameters, refusals/KL, lineage |
| `https://raw.githubusercontent.com/ggml-org/llama.cpp/master/tools/server/README.md` | 2026-12-09T14:09Z | server flags (floating master — not a pin) |
| `https://proceedings.mlr.press/v306/fu26q.html` | 2026-12-09T14:13Z | Efficient-DLM recipe (PMLR 306) |
| `https://proceedings.iclr.cc/.../0fa81c3f...` | 2026-12-09T14:13Z | DiffuLLaMA/DiffuGPT (ICLR 2025) |
| `https://huggingface.co/docs/peft/main/en/developer_guides/model_merging` | 2026-12-09T14:13Z | TIES/DARE semantics |
| `https://docs.axolotl.ai/docs/models/qwen4.html` | 2026-12-09T14:13Z | 35B QLoRA memory warning (not a 9B claim) |
| `https://api.github.com/repos/ggml-org/llama.cpp/releases?per_page=6` | 2026-12-09T14:15Z | latest release `b13099` (published 2026-12-09T14:05:30Z) |
| `https://api.github.com/repos/ggml-org/llama.cpp/git/ref/tags/b13099` | 2026-12-09T14:15Z | immutable commit `6668410446f992b372f645730ba25ec98c2439ea` |
| `https://raw.githubusercontent.com/ggml-org/llama.cpp/6668410446f992b372f645730ba25ec98c2439ea/src/models/qwen35.cpp` | 2026-12-09T14:16Z | `qwen35` model class present with Gated DeltaNet + dense MTP layers |
| `https://raw.githubusercontent.com/ggml-org/llama.cpp/6668410446f992b372f645730ba25ec98c2439ea/tools/cli/README.md` | 2026-12-09T14:16Z | CLI flags at pinned commit |
| local clone | 2026-12-09T14:17Z | `git clone --depth 1 --branch b13099`; `git rev-parse HEAD` = `6668410446f992b372f645730ba25ec98c2439ea`; `LICENSE` = MIT |

## V24-002 download job (owner consent 2026-12-09T14:14Z)

```text
python scripts/hcs_hf_download.py self-test
  -> {"ok": true, "result": "HF_DOWNLOAD_SELFTEST_PASS"}
python scripts/hcs_hf_download.py download --url <resolve/a713868.../...Q4_K_M.gguf>
  --output D:\HCSUDA\models\DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic\...Q4_K_M.gguf
  --dest D:\HCSUDA\models\DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic
  --sha256 b4363b5710a29a03cab49bc10df92ca688f891eba1a63cae912e4d96f3fd7a65
  --max-bytes 5780092768
```

Exact consent disclosure is in `MODEL_CONTRACT.md` (repo, both files, sizes, Apache-2.0, LFS digests, D: free space).

## Not yet produced (do not invent)

- llama.cpp pinned commit, build manifest, hashes, startup smoke log — V24-003.
- Model download log, local SHA-256, GGUF tensor inventory, manifest — V24-002/005.
- Benchmark JSON, screenshots, CI run URLs — V24-018/019.
