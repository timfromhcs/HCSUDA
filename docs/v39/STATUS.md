# V39 Status — execution ledger (plan: AGENTS_HCSUDA_V39.md)

```text
UTC: 2026-12-14
published: v17.0.0 (tag 2e22fae); V39 code rides on feat/v38-open-items
```

| Package | Status | Evidence |
|---|---|---|
| V39-001 Full-model sampling | DONE (from V38, carried) | see `docs/v38/SAMPLING_RESULT.md` |
| V39-002 Docker GPU P4 | BLOCKED (driver) | elevated `nvidia-smi -g 0 -dm 0` → "Unable to set driver model … Not Supported"; Current/Pending remain TCC; docker `--gpus all` still NVML error pre/post. Quadro untouched. `docs/v38/DOCKER_GPU.md` updated by finding |
| V39-003 Agent terminal | DONE | allowlist +df/date/uname; AVD proof: `/shell df` → `{"ok":true,"command":"df","exit":0}`; screenshot `shwty-avd-shell-df.png` SHA `751E8E99…`; no user-terminal UI added |
| V39-004a Slice Gen3 | DONE (not better) | combined fixtures 960 it.: held-out 3.462565 → 1.452603 (< V34 1.52357, **> V36 best 1.128787** → not uploaded) |
| V39-004b LoRA-30 | DONE — better | pattern training: train 7.843→4.664, held-out 11.036→**8.751**; adapter SHA `6dd858fc…` uploaded to HF `v39/lora30/` (commit `4c52e3c0…`, read-back 1,281,104 B) |
| Signing infra | DONE (local self-signed) | `scripts/sign_release.ps1`; cert CN=HCSUDA Self-Built in CurrentUser\My (key never in repo); signed installer Authenticode Status=UnknownError (untrusted chain, honest); silent install test `SETUP_EXE_PASS variant=signed-selfbuilt` |
| V39-005 Benchmarks | DONE | `docs/v39/BENCHMARKS.md` |
| V39-006/007 Gates+merge | IN PROGRESS | this PR; signed v17.0.1 asset after merge |

Research: 5 project (P1–P5) + 5 web (W1–W5) rounds. Halts unchanged: B-007, A2, A3, R-03.
