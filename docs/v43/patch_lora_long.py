import pathlib

src = pathlib.Path("scripts/hcs_v36_lora.py").read_text(encoding="utf-8")
src = src.replace(
    "V36-003 bounded LoRA attempt on the consented dQwen backbone (CPU).",
    "V43-002 LoRA long run with periodic held-out eval + plateau stop (max 300 steps).",
)
src = src.replace('ap.add_argument("--steps", type=int, default=3)',
                  'ap.add_argument("--steps", type=int, default=300)')
src = src.replace('ap.add_argument("--out", default=r"D:\\HCSUDA\\artifacts\\v36\\lora")',
                  'ap.add_argument("--out", default=r"D:\\HCSUDA\\artifacts\\v43\\lora_long")')
# periodic eval inside training loop: inject after losses.append
src = src.replace(
    """        losses.append(round(float(loss_obj.item()), 6))
        print(f"step {i} loss {losses[-1]} elapsed {round(time.perf_counter()-step_t0,1)}s", flush=True)""",
    """        losses.append(round(float(loss_obj.item()), 6))
        if (i + 1) % 25 == 0 or i == 0:
            hl = pattern_loss(heldout)
            curve.append({"step": i + 1, "train_loss": losses[-1], "heldout_loss": hl})
            print(f"step {i+1} train {losses[-1]} heldout {hl} elapsed {round(time.perf_counter()-step_t0,1)}s", flush=True)
            if len(curve) >= 3:
                prev, cur = curve[-3]["heldout_loss"], hl
                if prev > 0 and (prev - cur) / prev < 0.01:
                    print("PLATEAU_STOP")
                    break""",
)
src = src.replace("    losses = []\n", "    losses = []\n    curve = []\n")
src = src.replace('"device": "cpu fp32 (bounded)",',
                  '"curve": curve, "device": "cpu fp32 (bounded)",')
src = src.replace('"result": "V36_LORA_ATTEMPT"', '"result": "V43_LORA_LONG"')
pathlib.Path("scripts/hcs_v43_lora_long.py").write_text(src, encoding="utf-8")
print("written")
