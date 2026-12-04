# V11 Evidence Index (local, commit-linked when committed)

Baseline SHA: `4845b93195d49edbd3d90ef1144153874c1193bf` (`main`, `v10.0.0-rc.2`).
All V11 evidence below was produced locally on 2026-12-03; no CI run, signed artifact or external hardware result is implied.

| ID | Command | Result | Artifact / location |
|---|---|---|---|
| V11-E-001 | `python -B tests/inference/test_hcs_loopcd.py -v` | 10/10 pass | inline test output |
| V11-E-002 | `python -B scripts/hcs_loopcd.py --self-test` | `ok:true`, identity/extrapolation/probe true | stdout JSON |
| V11-E-003 | `python -B tests/inference/test_hcs_inference_adapters.py -v` | 6/6 pass | inline test output |
| V11-E-004 | `python -B scripts/hcs_inference_adapters.py --self-test` | 7 adapters, CLI LoopCD-ineligible, looped capability eligible | stdout JSON |
| V11-E-005 | `python -B tests/inference/test_hcs_rsi2.py -v` | 10/10 pass | inline test output |
| V11-E-006 | `python -B scripts/hcs_rsi2.py --self-test` | `ok:true`, split overlaps 0, gates behave | stdout JSON |
| V11-E-007 | `python -B scripts/hcs_rsi_loop.py --traces <4 synthetic records> --steps 2` | exit 0, 15.4 s, gate refused promotion on entropy collapse | temp report + `docs/v11/STATUS.md` V11-003 |
| V11-E-008 | `python -B -m py_compile scripts/{hcs_loopcd,hcs_inference_adapters,hcs_rsi2,hcs_rsi_loop}.py` | exit 0 | — |
| V11-E-009 | `git diff --check` | clean | — |
| V11-E-010 | `python -B tests/inference/test_hcs_rsi_loop.py -v` | 4/4 pass | inline test output |
| V11-E-011 | `python -B scripts/hcs_rsi_loop.py --traces <4 privileged records> --steps 2 --distill-alpha 0.5` | exit 0, `teacher_views=2`, `kl=[15.15,13.83]`, gate refused promotion | temp report |
| V11-E-012 | `python -B scripts/hcs_distill_student.py --data shwty_data/train.jsonl --steps 2 --alpha 0.5` | exit 0, 94 records, held-out 2.84002→2.63740, claim `same_size_or_smaller_specialized_teacher` | temp checkpoint + `distill-report.json` |
| V11-E-013 | `python -B tests/inference/test_hcs_rsi2.py -v` | 11/11 pass (incl. alignment + honesty helpers) | inline test output |
| V11-E-014 | `python -B tests/inference/test_hcs_image_recycle.py -v` | 5/5 pass | inline test output |
| V11-E-015 | `python -B scripts/hcs_sdturbo_distill.py --recycle --steps 2` | exit 0, 4 teachers selected, 2 bad rejected, PSNR 11.02→12.64 dB | temp checkpoint/report |

Synthetic fixtures are labelled synthetic. No benchmark timings, hardware claims or release assets are inferred from these runs.
