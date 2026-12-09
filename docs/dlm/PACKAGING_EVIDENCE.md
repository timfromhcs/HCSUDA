# DLM Packaging Evidence (DLM-022, 2026-12-09)

## Built artifacts (measured)

| Artifact | Path | Size / digest | Note |
|---|---|---|---|
| Unified CLI | `build/windows-tests/RelWithDebInfo/hcsuda.exe` | built from `tools/hcsuda/main.cpp` | `hcsuda dlm --help`, `dlm fixtures`, `dlm adapter` exit 0 |
| DLM kernel tool | `build/windows-tests/RelWithDebInfo/hcsdlm.exe` | built with 4 embedded DLM SPIR-V shaders | `verify`, `infer`, `train` all `ok:true`, exit 0 |
| Studio package | `artifacts/package/{hcsbridge-rest.exe,hcsbridge-mcp.exe,hcsdoctor.exe,...}` | existing package tree | Studio UI embedded: 16 files, 8,458,232 bytes after install-button change |
| SHWTY Mobile APK | `artifacts/SHWTY-Mobile-v10.2.0-rc.3.apk` | 157,689,052 B, SHA-256 `69d8e7dd52f73ef244d7555cd6fb0171269767cd918c646d6d8b86370d05ea00` | debug-signed by `scripts/build_android_apk.ps1` (7/7 steps), **not release-signed** |
| APK sidecar | `artifacts/SHWTY-Mobile-v10.2.0-rc.3.apk.sha256` | `69d8e7dd…  SHWTY-Mobile-v10.2.0-rc.3.apk` | label bug (old v10.0.0 text) fixed, build rerun |
| Local installer test | `tests/installer/test_local_install_bat.ps1` | `LOCAL_INSTALL_BAT_PASS desktop_shortcuts=4 apk_digest_match=true` | sandbox target, no real Desktop writes |

## Install-button / downloader alignment

- Studio (`src/api/rest/studio/index.html`, `app.js`): Model Hub → **Install recommended model** button with explicit confirmation showing repo, file, size, license and SHA-256; optional password field is empty by default, sent only with the confirmed job and never stored or displayed.
- REST (`src/api/rest/rest_server.cpp`): `POST /api/v1/models/hf/download` requires `confirm:true`, parses optional `token`, never echoes it; existing `GET`/`DELETE /api/v1/models/hf/download/{id}` job polling/cancellation unchanged.
- Service (`src/service/download_jobs.{h,cpp}`): per-job token stored only in the private queue entry, used for the downloader argv, cleared with the job; global `HF_TOKEN` env remains an optional fallback. No token is logged.
- SHWTY Mobile (`android/.../MainActivity.java`): **Install** chip → dialog with the same disclosure, keyless default, optional password field, HTTPS download into the app model directory, `.part` + exact size + SHA-256 gate + atomic rename. Failure text is explicit; no silent fallback. The bundled chat engine still uses its local ONNX model — the downloaded GGUF does not silently change the engine.
- Static gate `scripts/hcs_ui_keyless_check.py check`: 17/17 cases green across Studio, REST, service and Mobile source.

## Installer/README alignment

Before this package, three different APK names existed: README referenced `v10.2.0-rc.3.apk`, `install.bat` used `v10.0.0.apk`, and the build script produced `v10.1.0.apk`. Aligned all three to the newest `v10.2.0-rc.3`:
- `install.bat` source/desktop copy/echo → `SHWTY-Mobile-v10.2.0-rc.3.apk`
- `tests/installer/test_local_install_bat.ps1` source/desktop names → `SHWTY-Mobile-v10.2.0-rc.3.apk`
- `README.md` "all-in-one local setup" line → `SHWTY-Mobile-v10.2.0-rc.3.apk`

`LOCAL_INSTALL_BAT_PASS` confirms four user-scoped shortcuts and matching APK digest in the sandbox. No real desktop/user install was performed.

## Debug vs release boundary

- APK is **debug-signed** with the local debug keystore; no release key, no Play signing, no stable tag.
- HCSUDA binaries are `RelWithDebInfo` from the `windows-tests` preset; no release-signed installer rebuild is claimed.
- `hcsuda dlm teacher` requires a separately started CPU-only llama-server; it is not bundled into the installer.
- No CI run, no uploaded artifact and no cloud build is claimed.

## Gates

```text
powershell -File scripts/build_android_apk.ps1
  APK_BUILD_PASS bytes=157689052 sha256=69d8e7dd...
python scripts/hcs_ui_keyless_check.py check          # {"ok":true}, 17 cases
powershell -File tests/installer/test_local_install_bat.ps1
  LOCAL_INSTALL_BAT_PASS desktop_shortcuts=4 apk_digest_match=true
cmake --preset windows-tests; cmake --build --preset windows-tests --parallel 4
ctest --preset windows-tests --output-on-failure      # 15/15 passed
cargo test -p hcsuda-dlm; cargo fmt --all -- --check; cargo clippy --workspace --all-targets -- -D warnings
git diff --check                                      # 0
```

Owner-controlled: stable signing, release tag, CI publication and any Vulkan full-model run (B-007) remain unexecuted.
