import pathlib

src = pathlib.Path("scripts/hcs_v43_lora_long.py").read_text(encoding="utf-8")
src = src.replace(
    "V43-002 LoRA long run with periodic held-out eval + plateau stop (max 300 steps).",
    "V45-002 LoRA resume: continue the published V43 adapter at half LR (100 steps).",
)
src = src.replace(
    'ap.add_argument("--out", default=r"D:\\HCSUDA\\artifacts\\v43\\lora_long")',
    'ap.add_argument("--out", default=r"D:\\HCSUDA\\artifacts\\v45\\lora_resume")\n'
    '    ap.add_argument("--init-adapter", default=r"D:\\HCSUDA\\artifacts\\v43\\lora_long")\n'
    '    ap.add_argument("--lr", type=float, default=5e-4)',
)
old_block = """    cfg = LoraConfig(r=8, lora_alpha=16, lora_dropout=0.0, bias="none",
                     task_type="CAUSAL_LM", target_modules=suffixes)
    model = get_peft_model(model, cfg)"""
new_block = """    from peft import PeftModel

    model = PeftModel.from_pretrained(model, args.init_adapter, is_trainable=True)"""
assert old_block in src
src = src.replace(old_block, new_block)
src = src.replace(
    "opt = torch.optim.SGD([p for p in model.parameters() if p.requires_grad], lr=1e-3)",
    "opt = torch.optim.SGD([p for p in model.parameters() if p.requires_grad], lr=args.lr)",
)
src = src.replace('"result": "V43_LORA_LONG"', '"result": "V45_LORA_RESUME"')
pathlib.Path("scripts/hcs_v45_lora_resume.py").write_text(src, encoding="utf-8")
print("written")
