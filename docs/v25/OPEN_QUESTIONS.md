# V25.3 — Open questions and answers

> Companion to `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md` §2.
> Questions were posed before the three additional websearch rounds; answers were derived from the repository and from Round 4–6 (2026-12-10). Unanswered items stay `OPEN` and are owner-gated.

| # | Question | Answer | Source | Status |
|---|---|---|---|---|
| Q-01 | Where did opencode clone HCSUDA? | One clone at `C:\Users\t666m\Documents\Standardprojekt\HCSUDA`; reflog `clone:` → `checkout -b feat/v25-cuda-self-healing-loop`; mirrored to `D:\HCSUDA` on 2026-12-10. | `git reflog`, `git worktree list`, robocopy log | ANSWERED |
| Q-02 | Is there a code diff between the branch and main? | No. `main...HEAD` empty, ahead/behind `0/0`; all opencode work is uncommitted. | `git log main..HEAD`, `git rev-list --left-right` | ANSWERED |
| Q-03 | What is the authoritative plan? | `AGENTS.md` → `MODEL_TO_DIFFUSION.md` → V25.2 → `docs/dlm/STATUS.md`; now extended by V25.3. | repo hierarchy | ANSWERED |
| Q-04 | Is T-001 really pending? | No — `.venv-cuda-pascal` exists with Python 3.11.9. `STATUS.md` is stale and must be reconciled (Q-002). | venv probe, E-011 | ANSWERED (conflict) |
| Q-05 | Is torch/CUDA installed? | No. venv has pip + setuptools only; `nvcc`, `cmake`, `rustc` missing. | `pip list`, E-003 | ANSWERED |
| Q-06 | Is real CUDA allowed here? | Yes, machine-scoped only (D-V25-000). Global "No fake CUDA" stays. | `DECISIONS.md`, Round 1 | ANSWERED |
| Q-07 | Where does the project go long-term? | T→M→C/D→S/V→R→U/G→X→Q→REL, then platform: `hcsdllm` as local inference API, generic denoise viewer, cross-project RSI rules, universal memory preflight. | V25.3 §19 | ANSWERED |
| Q-08 | How should dLLM be visualised? | Live canvas with full snapshots per denoising step, scrub/replay, separate thought channel, `synthetic:true` always visible — vanilla HTML/JS, no framework. | Round 5, V25.3 §12 | ANSWERED |
| Q-09 | Which apps exist / are planned? | Studio, SHWTY Mobile APK, CLI tools, REST/MCP, new `hcsdllm` server façade, cloud WebGPU demo. | repo inventory, V25.3 §19 | ANSWERED |
| Q-10 | What is the release state? | GitHub latest `v10.1.0` (2026-12-04); README/tags claim `v10.2.0-rc.3` → release drift. | GitHub MCP, README, tags | ANSWERED |
| Q-11 | What does "cloud release" mean? | Vercel WebGPU demo + GitHub release assets + wheels workflow. | v10.1.0 release notes, `.github/workflows/wheels.yml` | ANSWERED |
| Q-12 | May I commit/merge/release? | Yes — owner instruction 2026-12-10 explicitly requires "hard gate neues release main merge und cloud release". | owner instruction | ANSWERED |
| Q-13 | How large is the P4 OOM/thermal risk? | 8 GiB, 192 GB/s, TCC; B-007 stays halted. P4 is fanless; ≥ 80 °C ⇒ `THERMAL_GUARD`, no retry. | Round 6, F-V25-000 | ANSWERED |
| Q-14 | Which torch wheel is last for Pascal? | cu126 window 2.6.0–2.14.1; plan pins 2.7.1, documents 2.14.1 as last. | Round 3 + Round 6 | ANSWERED |
| Q-15 | How do we prevent self-hacking of the gate? | Two-plane design: proposer cannot edit evaluator, holdout, safety, gate, budgets, audit. | Round 4, ADR-V25-011 | ANSWERED |
| Q-16 | May tokens appear on the command line? | No; stdin/response-file only. Also: vLLM `--api-key` leaves `/invocations` open → auth on every endpoint. | U-003, Round 5, ADR-V25-018 | ANSWERED |
| Q-17 | Will models be downloaded? | Only with visible consent (repo/file/size/license/revision/digest). No Qwen weights local yet. | AGENTS.md rule 11, E-007 | OPEN (owner gate) |
| Q-18 | Will a 9B model be trained? | No in this plan; DLM-019/020/023 stay BLOCKED with owner requirements verbatim. | AGENTS.md §2, D-007 | OPEN (owner gate) |
| Q-19 | Authenticode certificate? | None; installers stay unsigned, SHA-256 only. | A1, `EXTERNAL_BLOCKERS.md` | OPEN (owner gate) |
| Q-20 | Clean VM / physical NVIDIA / Intel QA? | None; local P4 + P400 + CPU only, no cross-vendor claim. | A2/A3 | OPEN (owner gate) |

*Made with love by HCSMedia & timfromhcs.*