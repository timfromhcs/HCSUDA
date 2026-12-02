# HCSUDA V10 — Duo Subagent Task Assignment (RC2 Hardening)

- **Branch:** `feat/v10-rc2-hardening` (from `main` `fffbded`)
- **Role:** Duo Engineer (`duo_engineer`)
- **Mode:** Exclusive file ownership; coordinate via `docs/v10/DUO_EXCHANGE.md`

---

## Exclusive File Ownership (RC2)

### Duo Engineer OWNS (may edit/create):
1. `scripts/hcs_vlm_sorter.py`
2. `scripts/hcs_sdturbo_distill.py`
3. `tests/scripts/test_pipeline_scripts.py` (new unit test covering path resolution, env overrides, and fail-closed `--use-vlm` handling)
4. `tests/reliability/check_crash_recovery.py` (new crash-recovery harness checking abrupt process kill + corrupt `.tmp` settings recovery + clean restart + zero orphan processes)
5. `docs/v10/DUO_EXCHANGE.md` (append ONLY under `## Phase 3 / RC2` sections for Duo)

### Lead Agent OWNS (Duo MUST NOT touch):
- `src/api/rest/rest_server.h`, `src/api/rest/rest_server.cpp`
- `src/api/rest/studio/index.html`, `src/api/rest/studio/app.js`, `src/api/rest/studio_ui_embedded.cpp`
- `tests/unit/test_rest.cpp`, `tests/unit/test_api.cpp`, `tests/api/test_rest_framing.py`, `tests/ui/check_e2e_workflows.py`
- `docs/api/openapi.json`, `CMakeLists.txt`, `include/hcsuda/hcsuda_version.h`, `python/*`, `docs/v9/*`, `docs/v10/V10_MASTERPLAN.md`, `README.md`, `docs/release/*`

---

## RC2 Tasks for Duo Engineer

### Task R1 — Fix stale paths & silent VLM pass-through in pipeline scripts
1. Inspect `scripts/hcs_vlm_sorter.py` and `scripts/hcs_sdturbo_distill.py`.
2. Replace hardcoded missing `D:/AI/bin/llama-prism-vulkan/llama-mtmd-cli.exe` and `D:/LocalAIBACKEND/bin/sd/sd-cli.exe` defaults with an explicit ordered resolver (`HCS_MTMD_CLI` / `HCS_SD_CLI` env override -> repo `D:/HCSScratch/bin-llama-vk/llama-mtmd-cli.exe` / `D:/HCSScratch/bin-sd-vk/sd-cli.exe` -> `shutil.which(...)`) returning `(resolved_path, found_bool)` cleanly.
3. In `scripts/hcs_vlm_sorter.py`: eliminate silent `return True, "vlm_binary_not_present_signal_only"` when the caller explicitly enables `--use-vlm` (fail closed / return explicit error or `(False, "vlm_unavailable:<reason>")` with clear message, and make `--allow-vlm-skip` opt-in if signal-only fallback is desired, or return structured unavailability without claiming VLM verified it). Keep signal-only default working when `--use-vlm` is not set.
4. Create `tests/scripts/test_pipeline_scripts.py` (using `unittest`, synthetic temp dirs/dummy files, no heavy model execution needed) verifying:
   - Default path resolution finds `D:/HCSScratch/...` or env var overrides (`HCS_MTMD_CLI`, `HCS_SD_CLI`).
   - `query_local_vlm` fails closed (`ok == False` and explicit `"vlm_unavailable:"` / missing-binary reason) when binary/model files are missing instead of silently returning `True`.
   - `hcs_sdturbo_distill` rejects missing `sd-cli.exe` cleanly when invoked.

### Task R2 — Abrupt crash & corrupt-temp-settings recovery test (`tests/reliability/check_crash_recovery.py`)
1. Write `tests/reliability/check_crash_recovery.py` CLI (`--server <path-to-hcsbridge-rest.exe>`) using only Python stdlib (`subprocess`, `tempfile`, `urllib.request`, `json`, `pathlib`, `socket`, `time`).
2. Test sequence:
   - Allocate an isolated temp dir for `HCSUDA_DATA_DIR` / working state (`settings.json` + `.tmp` corrupt file test). Check how `hcsbridge-rest.exe` stores settings first (`src/service/` or `rest_server.cpp` `--help` / read-only search) so the test uses the real settings path/env var (`HCS_SETTINGS_PATH` or `APPDATA`/`LOCALAPPDATA`/`HCSUDA_DATA_DIR`).
   - Write valid `settings.json`, also drop a truncated/corrupt `settings.json.tmp` next to it, start `hcsbridge-rest.exe` on a free ephemeral port (`127.0.0.1`), verify `GET /api/v1/health` returns `200`.
   - Trigger a translation/bench or job request, abruptly terminate the server with `proc.kill()` (`TerminateProcess`) simulating a crash.
   - Restart `hcsbridge-rest.exe` on a fresh port with the same state dir, verify:
     - `GET /api/v1/health` returns `200`,
     - `GET /api/v1/settings` still returns valid JSON (corrupt `.tmp` did not overwrite/corrupt persisted settings),
     - A new REST request (e.g. `POST /api/v1/settings` or `GET /api/v1/devices`) succeeds,
     - Clean shutdown leaves zero orphan `hcsbridge-rest` processes spawned by the test.
   - Print a clear summary line `CRASH_RECOVERY_PASS` and exit `0` (or non-zero with diagnostic stderr on failure).

### Workflow
1. First send a brief **Plan Review** in `docs/v10/DUO_EXCHANGE.md` confirming exact checks and how `hcsbridge-rest.exe` settings path is configured.
2. Implement R1 and R2 cleanly.
3. Run `python -m unittest tests/scripts/test_pipeline_scripts.py` and `python tests/reliability/check_crash_recovery.py --server build/windows-tests/bin/Release/hcsbridge-rest.exe`.
4. Append your **Implementation Summary** + exact commands/results to `docs/v10/DUO_EXCHANGE.md` and report back to Lead.
