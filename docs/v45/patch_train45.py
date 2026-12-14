import pathlib

src = pathlib.Path("scripts/hcs_v37_train.py").read_text(encoding="utf-8")
src = src.replace(
    "V37-001: teacher-fixture + born-again generation-2 training on the consented dQwen slice.",
    "V45-001: long slice run with cosine LR decay + periodic held-out eval (2000 iters).",
)
src = src.replace(
    "    opt = torch.optim.SGD([delta], lr=args.lr)",
    "    opt = torch.optim.SGD([delta], lr=args.lr)\n"
    "    sched = torch.optim.lr_scheduler.CosineAnnealingLR(opt, T_max=args.iterations, eta_min=0.02)\n"
    "    curve = []",
)
src = src.replace(
    "        loss.backward()\n        opt.step()",
    "        loss.backward()\n        opt.step()\n        sched.step()\n"
    "        if (it + 1) % 250 == 0:\n"
    "            hl = heldout_nll(base_slice + delta.detach(), args.steps, args.seed)\n"
    "            curve.append({\"iter\": it + 1, \"heldout_nll\": round(hl, 6), \"lr\": round(float(sched.get_last_lr()[0]), 5)})\n"
    "            print(f\"iter {it+1} heldout {hl:.6f} lr {sched.get_last_lr()[0]:.5f}\", flush=True)",
)
src = src.replace('"result": "V37_TRAIN_MEASURED"', '"result": "V45_TRAIN_MEASURED"')
src = src.replace(r'"D:\HCSUDA\artifacts\v37"', r'"D:\HCSUDA\artifacts\v45"')
src = src.replace(
    'f"v37-s{args.seed}-i{args.iterations}-tw{args.teacher_weight}"',
    'f"v45cos-s{args.seed}-i{args.iterations}-tw{args.teacher_weight}"',
)
src = src.replace(
    '"device": "cpu (bounded slice)",',
    '"curve": curve, "schedule": "cosine 0.4->0.02", "device": "cpu (bounded slice)",',
)
pathlib.Path("scripts/hcs_v45_train.py").write_text(src, encoding="utf-8")
print("written")
