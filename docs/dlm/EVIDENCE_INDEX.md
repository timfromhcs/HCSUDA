# DLM EVIDENCE INDEX

## Local commands executed (2026-12-09)

```text
git status --short --branch            # main, dirty tests/unit/test_ir_vulkan.cpp, ?? newplans/
git log -8 --oneline --decorate        # HEAD b64deb0
git rev-parse HEAD                     # b64deb0ceb365ec0c4f34d5db2835c39e9875057
git remote -v                          # origin https://github.com/timfromhcs/HCSUDA.git
git submodule status                   # empty
ctest --preset windows-tests --output-on-failure     # 8/8 passed, 63.90 s
cargo --version                        # 1.96.0 (30a34c682 2026-05-25)
cargo test --workspace                 # passed
cargo fmt --all -- --check             # exit 0
cargo clippy --workspace --all-targets -- -D warnings # exit 0
& artifacts\package\hcsdoctor.exe --json             # Radeon 680M Vulkan 1.4.315
CIM/Win32 RAM+CPU+OS+PhysicalDisk+Volume probe       # 19.79 GB RAM, D: USB 500 GB / 79.84 GB free
git checkout -b feat/v24-model-factory-dlm-diffusion
python scripts/hcs_hf_download.py self-test          # HF_DOWNLOAD_SELFTEST_PASS
python scripts/hcs_hf_download.py download ...       # superseded model, STOPPED at 2,375,024,640 B
git clone --depth 1 --branch b13099 https://github.com/ggml-org/llama.cpp.git external\llama.cpp-b13099
git -C external\llama.cpp-b13099 rev-parse HEAD      # 6668410446f992b372f645730ba25ec98c2439ea
cmake -S external\llama.cpp-b13099 -B build\llama-cpp-windows-cpu -G "Visual Studio 17 2022" -A x64 -DGGML_VULKAN=OFF -DLLAMA_BUILD_SERVER=ON -DLLAMA_BUILD_EXAMPLES=ON -DLLAMA_BUILD_TESTS=OFF -DLLAMA_CURL=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build\llama-cpp-windows-cpu --config Release --parallel 4   # DONE, bin/Release
& build\llama-cpp-windows-cpu\bin\Release\llama-server.exe --help          # flags verified:
   --load-mode, --lazy-mode, --mmproj, --spec-type draft-mtp, --ctx-size, --threads
cmake -S external\llama.cpp-b13099 -B build\llama-cpp-windows-vulkan ... -DGGML_VULKAN=ON ...
cmake --build build\llama-cpp-windows-vulkan --config Release --parallel 4  # DONE: llama-server.exe + ggml-vulkan.dll (43,608,576 B)
git clone https://github.com/lamm-mit/DiffusionLLM.git external\DiffusionLLM
git -C external\DiffusionLLM checkout f66371d0587f8764d89b34e13ea3536c06388c19  # HEAD detached at f66371d
$env:PYTHONPATH="D:\HCSUDA\external\DiffusionLLM\src"; python -m pytest tests -q --disable-warnings
  # 81 passed / 1 failed: test_slurm_launcher_has_valid_bash_syntax (WSL path, B-006)
python -m pytest tests -q --disable-warnings -k "not slurm_launcher_has_valid_bash_syntax"
  # 81 passed
python scripts/hcs_hf_download.py download --url <Qwen/Qwen3.5-0.8B-Base @ dc7cdfe2.../model.safetensors...>
  --output models\Qwen3.5-0.8B-Base\model.safetensors-00001-of-00001.safetensors
  --sha256 c2b1e5a17d9c1e27685d92ed9b382911ebb99955ecd89052d1721241adfbab6c
  --max-bytes 1746942600                      # completed, exact size
(Get-FileHash ...).Hash                       # c2b1e5a1... = expected
$env:HF_HUB_OFFLINE=1; $env:TRANSFORMERS_OFFLINE=1; python -c "<AutoConfig/AutoTokenizer load>"
  # Qwen3_5Config qwen3_5, Qwen2Tokenizer len 248077, special IDs 248045/248046/248053/248056
python -c "<AutoModelForImageTextToText bf16 CPU forward>"
  # Qwen3_5ForConditionalGeneration, 852,985,920 params, logits (1,3,248320), all finite
  # warning: flash-linear-attention/causal-conv1d absent -> torch fallback (recorded, not a failure)
python scripts/hcs_dlm_inventory.py safetensors models\Qwen3.5-0.8B-Base\...safetensors --summary
  # 488 tensors, 162 linear_attention tensors, 42 full-attention tensors, SHA verified
python scripts/hcs_dlm_inventory.py gguf models\SmolLM2-135M-Q4_K_M.gguf --summary
  # 272 tensors, version [3], vision 0, mtp 0 (script smoke test)
cmake --preset windows-tests; cmake --build --preset windows-tests --parallel 4
ctest --preset windows-tests --output-on-failure     # 9/9 passed, 56.74 s
& build\windows-tests\RelWithDebInfo\hcsdlm.exe verify   # {"ok":true} exit 0
& build\windows-tests\RelWithDebInfo\hcsdlm.exe infer    # {"ok":true} exit 0
& build\windows-tests\RelWithDebInfo\hcsdlm.exe train    # {"ok":true} exit 0
powershell -File scripts\check-shader-coverage.ps1      # SHADER_COVERAGE_PASS shaders=39 build_list=39
git diff --check                                        # exit 0
python scripts/hcs_dlm_inventory.py gguf models\Qwen3.5-9B-abliterated-Q4_K_M.gguf
  --out docs\dlm\evidence\teacher_gguf_tensors.json     # 427 tensors, vision 0, MTP 0, SHA dba64d0e...
python scripts/hcs_dlm_inventory.py safetensors models\Qwen3.5-0.8B-Base\...safetensors
  --out docs\dlm\evidence\student_safetensors_tensors.json  # 488 tensors
& build\llama-cpp-windows-cpu\bin\Release\llama-cli.exe -m <teacher gguf> -p "The capital of France is" -n 8 -t 4 --single-turn
  # exit 0, prompt 13.8 t/s, generation 5.8 t/s
& build\llama-cpp-windows-vulkan\bin\Release\llama-cli.exe ... -ngl 99 --single-turn
  # INTERRUPTED: machine OOM-protect crash (B-007). NO RETRY.
python scripts/hcs_dlm_reference.py selftest             # {"ok":true} exit 0
$env:HF_HUB_OFFLINE=1; python scripts/hcs_dlm_lora_micro.py micro-step
  # {"ok":true}: mask id 248200 unused; 12 target modules, 319,488 trainable params;
  # 24 finite grad tensors; loss 12.8207 -> 11.6116 post-step;
  # checkpoint SHA 581e5462...; reload max logits delta 0.0
$env:HF_HUB_OFFLINE=1; python scripts/hcs_dlm_posttrain.py posttrain
  # {"ok":true}: 4 steps, seq 32, 12 masked positions, 319,488 trainable params;
  # train fingerprints 43fcc80c.../03316df6...; heldout NLL 11.2208 -> 10.4045;
  # reload NLL 10.4045; checkpoint SHA 57f4431e...; all gradients finite
  # first seq64/12-step attempt killed by 600s tool timeout (B-008); no partial artifact used
python scripts/hcs_dlm_trajectory_cache.py selftest
  # {"ok":true}: 5 + 1 appends, 6 records, 6 unique IDs, SHA bf73c3f8..., teacher_logits_available false
python scripts/hcs_dlm_adapter.py selftest             # {"ok":true}: bounded steps, cancellation step 0, MEMORY_BUDGET error
python scripts/hcs_dlm_tool_fixtures.py selftest        # {"ok":true}: 7 cases, executed_tools 0
cmake --build --preset windows-tests --target hcsuda --parallel 4  # hcsuda.exe rebuilt
& build\windows-tests\RelWithDebInfo\hcsuda.exe dlm --help       # 9 packages listed
& ...\hcsuda.exe dlm fixtures / dlm adapter                      # exit 0 / 0
python scripts/hcs_ui_keyless_check.py check             # {"ok":true}: 17 cases (Studio + Mobile + REST)
cmake --preset windows-tests; cmake --build --preset windows-tests --parallel 4
powershell -File tests\installer\test_local_install_bat.ps1  # LOCAL_INSTALL_BAT_PASS desktop_shortcuts=4 apk_digest_match=true
powershell -File scripts\check-doc-consistency.ps1           # DOC_CONSISTENCY_PASS version=10.2.0-rc.3 tests=256
powershell -File scripts\check-shader-coverage.ps1           # SHADER_COVERAGE_PASS shaders=39
ctest --preset windows-tests --output-on-failure             # serial rerun 15/15 passed, 32.94 s (B-011 contention on parallel run)
cmake --preset windows-cpu-only; cmake --build --preset windows-cpu-only --parallel 4  # BUILD=0, no hcsdlm.exe
ctest --test-dir build\windows-cpu-only -C Release           # 14/14 passed
wsl -e bash -lc 'cd /mnt/d/HCSUDA && cmake --preset linux-cpu && cmake --build --preset linux-cpu --parallel 4'  # 143/143, exit 0
wsl -e bash -lc 'cd /mnt/d/HCSUDA && ctest --preset linux-cpu --output-on-failure && ./build/linux-cpu/hcsuda dlm fixtures'  # 9/9, CLI_DLM_OK
Test-Path D:\Android\Sdk                                  # False (superseded: real SDK is %LOCALAPPDATA%\Android\Sdk)
powershell -File scripts\build_android_apk.ps1             # APK_BUILD_PASS bytes=157689052 sha256=69d8e7dd...
Get-Content artifacts\SHWTY-Mobile-v10.2.0-rc.3.apk.sha256 # 69d8e7dd...  SHWTY-Mobile-v10.2.0-rc.3.apk
python scripts/hcs_dlm_teacher_logits.py capture --count 4
  # {"ok":true}: 4 records, top tokens Paris/ / this/ , digests df5e3f82...; CPU server loopback, -ngl 0
python scripts/hcs_dlm_distill.py baseline
  # {"ok":true}: KL 1.3396 -> 1.2777; token lengths [5,5,8,5] match teacher;
  # 4 finite step losses; checkpoint SHA 8e7d4725...
cargo test -p hcsuda-dlm                                 # 5 passed, 0 failed
cargo fmt --all -- --check                               # exit 0
cargo clippy --workspace --all-targets -- -D warnings    # exit 0
cmake --preset windows-tests; ctest --preset windows-tests --output-on-failure  # 13/13 passed, 33.99 s
cmake --preset windows-tests; ctest --preset windows-tests --output-on-failure  # 10/10 passed, 53.29 s
```

## Preserved artifacts

| Path | Content |
|---|---|
| `docs/v24/evidence/baseline_2026-12-09.md` | exact git baseline, preset list, per-test CTest results, Rust results |
| `docs/v24/evidence/hardware_profile_redacted.json` | redacted hardware/volume profile |
| `docs/dlm/MODEL_TO_DIFFUSION_ORIGINAL.md` | verbatim 43,801 B copy of owner's DLM addendum |
| `docs/dlm/MODEL_CONTRACT.md` | verified revisions, file bytes, LFS SHA-256 digests, pins |
| `docs/dlm/DECISIONS.md` | ADR-DLM-000..005 |
| `docs/dlm/ADR-DLM-006-VULKAN.md` | owner Vulkan inference/training extension + additive gates |
| `docs/dlm/ADR-DLM-007-EFFICIENT-GGUF-TEACHER.md` | efficient abliterated Q4_K_M teacher decision; BF16 canonical deferred |
| `docs/dlm/ADR-DLM-008-DESIGN-A.md` | hybrid block-diffusion design selection with layer indices and fallback protocol |
| `scripts/hcs_dlm_reference.py` | hand-checked corruption/CE/denoise fixtures (`selftest`) |
| `scripts/hcs_dlm_lora_micro.py` | CPU LoRA micro-step + atomic checkpoint/reload |
| `scripts/hcs_dlm_posttrain.py` | bounded CPU diffusion post-training with held-out fixture split |
| `scripts/hcs_dlm_trajectory_cache.py` | local resumable trajectory cache with dedupe and provenance |
| `scripts/hcs_dlm_adapter.py` | bounded CPU reference sampler with cancellation and memory error |
| `docs/dlm/MODEL_CARD.md` | evidence-only model card with explicit non-claims |
| `docs/dlm/PACKAGING_EVIDENCE.md` | Studio/CLI/APK artifacts, installer alignment, debug/release boundary |
| `scripts/hcs_dlm_tool_fixtures.py` | tool-call schema/validation fixtures without execution |
| `scripts/hcs_dlm_teacher_logits.py` | bounded CPU teacher top-20 logit capture with provenance |
| `scripts/hcs_dlm_distill.py` | top-k distillation baseline with tokenizer alignment check |
| `crates/hcsuda-dlm/src/lib.rs` | Rust DLM math parity with 5 fixture tests |
| `docs/dlm/VULKAN_OPERATOR_PARITY.md` | per-operator CPU oracle / Vulkan parity ledger and B-007 halt rule |
| `scripts/hcs_dlm_inventory.py` | GGUF/Safetensors tensor inventories |
| `docs/dlm/ARCHITECTURE_INVENTORY.md` | config-level 24-layer 3:1 GDN/full-attention map, vocab 248320, MTP=1 |
| `tools/hcsdlm/main.cpp` | CPU oracles + Vulkan SPIR-V dispatch; `verify`, `infer`, `train` lanes |
| `shaders/hksl/dlm_{corrupt,masked_ce,denoise,sgd}.comp` | four DLM compute kernels (GLSL 450, std430, push constants) |

## External sources re-fetched live (2026-12-09)

| Source | Retrieved | Use |
|---|---|---|
| `https://huggingface.co/api/models/lukey03/Qwen3.5-9B-abliterated` | 14:29Z | teacher revision `6242e344…`, `qwen3_5_text`, `Qwen3_5ForCausalLM`, Apache-2.0 |
| `https://huggingface.co/api/models/lukey03/Qwen3.5-9B-abliterated/tree/main?recursive=true&expand=false` | 14:32Z | Safetensors 17,907,663,008 B, LFS `d739afed…`; tokenizer 19,989,343 B |
| `https://huggingface.co/api/models/lukey03/Qwen3.5-9B-abliterated-GGUF` + `/tree/...` | 14:29/14:31Z | GGUF revision `dac35c63…`, qwen35, ctx 262144; three file sizes + LFS digests |
| `https://huggingface.co/api/models/Qwen/Qwen3.5-0.8B-Base` + `/tree/...` | 14:29/14:31Z | student revision `dc7cdfe2…`, Safetensors 1,746,942,600 B, LFS `c2b1e5a1…` |
| `https://api.github.com/repos/lamm-mit/DiffusionLLM/commits?per_page=2` | 14:31Z | pin `f66371d0587f8764d89b34e13ea3536c06388c19` (2026-08-08) |
| `https://raw.githubusercontent.com/lamm-mit/DiffusionLLM/main/README.md` | 14:31Z | supported layouts, objectives, optional upload warning |
| `https://api.github.com/repos/ggml-org/llama.cpp/releases?per_page=6` + `/git/ref/tags/b13099` | 14:15Z | b13099 → `6668410446f992b372f645730ba25ec98c2439ea` |
| `https://raw.githubusercontent.com/ggml-org/llama.cpp/6668410.../src/models/qwen35.cpp` | 14:16Z | qwen35 + GDN/MTP layer handling at pin |
| `https://proceedings.mlr.press/v306/fu26q.html` | 14:13Z | Efficient-DLM block attention / position-dependent masking |
| `https://huggingface.co/docs/peft/main/en/developer_guides/model_merging` | 14:13Z | TIES/DARE semantics for later merge work |

## Not yet produced (do not invent)

- Local SHA-256 of downloaded artifacts; GGUF tensor inventory (`hcsgguf --tensors`); `architecture_report.json`.
- Hand-computed DLM math fixtures beyond the current parity vectors; LoRA checkpoint; full sampler equivalence on a real DLM; evaluation metrics; screenshots; RC evidence.
