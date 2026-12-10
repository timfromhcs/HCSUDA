# V27 Evidence index — commands, exit codes, UTC

> Verbatim commands; no invented counts/hashes. Entries are added as packages complete.

| # | UTC | Command | Result |
|---|---|---|---|
| E-00 | 19:15Z | websearch (4 queries) | cudarc 0.19.10, NVIDIA cuda-rust, GitHub SEO 2026, Playwright visual, gh release |
| E-01 | 19:18Z | three explore agents | Rust-CUDA gaps, visual/SEO gaps, version/release/cloud state |
| E-02 | 19:15Z | `git rev-parse HEAD origin/main main` | `567b06b…`, `567b06b…`, `120d10e…` |
| E-03 | 19:15Z | `gh auth status` | logged in as timfromhcs (GH_TOKEN, repo scope) |
| E-04 | 19:15Z | `gh api repos/timfromhcs/HCSUDA --jq '{description,homepage,topics}'` | description present, homepage `webgpu-demo-eta.vercel.app`, topics `[]` |
| E-05 | 19:15Z | `gh release list` / tags | latest v14.0.0, no v15 tag |
| E-06 | 19:15Z | `vercel_get_alias hcsuda-webgpu-demo.vercel.app` | `dpl_8PuJc9vC3QtDwUr3gJ4k1bcjvZk5`, project `prj_sj7sURiAN6jSKyagjjWOIor9eBV9` |
| E-07 | 19:17Z | `Get-Command cargo,rustc` / candidate paths | not found |
| E-08 | 19:17Z | `node --version` / `gh --version` | v26.15.0 / 2.106.1 |
| E-09 | 19:25Z | `winget install --id Rustlang.Rustup --exact …` | EXIT=0; `C:\Users\t666m\.cargo\bin\cargo.exe` exists |
| E-10 | 19:26Z | `rustup toolchain install stable-x86_64-pc-windows-gnu --profile minimal` + component add rustfmt,clippy | EXIT=0; rustc/cargo 1.100.1 |
| E-11 | 19:32Z | `RUSTUP_TOOLCHAIN=stable-x86_64-pc-windows-gnu; HCSUDA_SHIM_PATH=…libhcsuda_shim.dll; RUSTFLAGS=…-L native=D:\HCSUDA\build\mingw-cpu; cargo test --workspace` | EXIT=0; ptx 11 tests incl. `sm61_target_is_allowed_but_sm60_is_not`, ffi_smoke asserts api_version_string=15.0.0 / API 1 |
| E-12 | 19:32Z | `cargo fmt -- --check`, `cargo clippy --workspace --all-targets -- -D warnings` | EXIT=0 / EXIT=0 (2 manifest warnings on unused dependency, not denied) |
| E-13 | 19:34Z | `cmake --build build\mingw-cpu --parallel 4`; `ctest --test-dir build\mingw-cpu --output-on-failure` | EXIT=0; 15/15 tests passed |
| E-14 | 19:42Z | Playwright captures per `VISUAL_SHOTLIST.json` (6 PNGs) + 3 accessibility snapshots + social preview | 6 PNGs 91,058–216,048 B; 3 ARIA YAML 49,400–49,505 B; social 145,855 B |
| E-15 | 19:45Z | `ctest --test-dir build\mingw-cpu --output-on-failure` after `SKIP_REGULAR_EXPRESSION` | EXIT=0; 12 passed, 3 explicitly Skipped (keyboard/routes/e2e) |
| E-16 | 19:45Z | `powershell -File tests\ui\check_a11y.ps1 -ServerExe build\mingw-cpu\hcsbridge-rest.exe` | `PASS: served Studio a11y contract (22 checks) on port 50086`, EXIT=0 |
| E-17 | 19:50Z | `hcsbench --json --device {0,1} --reps 30 --warmup 5` | P400 24/24 verified, Xeon 18/24 verified, 30 samples each; UTF-8 no BOM |
| E-18 | 19:55Z | `gh api -X PATCH repos/timfromhcs/HCSUDA …` + `gh api -X PUT …/topics --input -` | description 111 chars, homepage alias, topics length 20; EXIT=0 |
| E-19 | 19:59Z | full repo gate sweep | all EXIT=0; see GATES.md |
| E-20 | 20:50Z | final `cmake --build build\mingw-cpu` + `ctest --test-dir build\mingw-cpu` | BUILD EXIT=0; CTEST EXIT=0, 12 passed + 3 explicit Skips |
| E-21 | 20:52Z | `pip wheel python/ -w <temp>` + `Get-FileHash SHA256` | wheel 5,492 B `040461f3…`; installer 7,910,814 B `916d00d5…`; SHA256SUMS-v15.0.0.txt |
