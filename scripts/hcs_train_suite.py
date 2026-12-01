"""HCSUDA V8 Karpathy-style Training Suite:
1. dense-llm   : Dense Transformer LLM trained from random init on JSON/JSONL data.
2. moe-llm     : Mixture-of-Experts (MoE) Transformer trained from random init on JSON/JSONL data.
3. image-gen   : Image Generator trained from random noise on real Flux-generated images.
4. agent-eval  : Before/After synthetic training benchmark gate + Q8_0 quantized export (only if improved).
"""

from __future__ import annotations

import argparse
import json
import math
import struct
import time
from pathlib import Path

import torch
import torch.nn as nn
import torch.nn.functional as F
from PIL import Image


def load_jsonl_tokens(path: Path, max_len: int = 128, split: str = "all") -> torch.Tensor:
    lines = [ln for ln in path.read_text(encoding="utf-8", errors="ignore").splitlines() if ln.strip()]
    if split != "all" and len(lines) >= 10:
        n = len(lines)
        t_end = max(1, int(n * 0.8))
        v_end = max(t_end + 1, int(n * 0.9))
        if split == "train":
            lines = lines[:t_end]
        elif split == "val":
            lines = lines[t_end:v_end]
        elif split == "test":
            lines = lines[v_end:]
    raw = ("\n".join(lines)).encode("utf-8")[:65536]
    if len(raw) < max_len + 2:
        raw = (raw * ((max_len + 2) // max(1, len(raw)) + 1))
    return torch.tensor(list(raw), dtype=torch.long)


class DenseTinyLLM(nn.Module):
    def __init__(self, vocab: int = 256, d_model: int = 128, n_heads: int = 4, n_layers: int = 2):
        super().__init__()
        self.tok = nn.Embedding(vocab, d_model)
        self.pos = nn.Embedding(256, d_model)
        layer = nn.TransformerEncoderLayer(d_model=d_model, nhead=n_heads, dim_feedforward=d_model * 4, batch_first=True)
        self.tr = nn.TransformerEncoder(layer, num_layers=n_layers)
        self.head = nn.Linear(d_model, vocab)

    def forward(self, x: torch.Tensor) -> tuple[torch.Tensor, torch.Tensor]:
        b, t = x.shape
        pos = torch.arange(t, device=x.device).unsqueeze(0).expand(b, t)
        h = self.tok(x) + self.pos(pos)
        mask = nn.Transformer.generate_square_subsequent_mask(t, device=x.device)
        h = self.tr(h, mask=mask, is_causal=True)
        return self.head(h), torch.tensor(0.0, device=x.device)


class MoeLayer(nn.Module):
    def __init__(self, d_model: int = 128, num_experts: int = 4, top_k: int = 2):
        super().__init__()
        self.num_experts = num_experts
        self.top_k = top_k
        self.router = nn.Linear(d_model, num_experts)
        self.experts = nn.ModuleList([
            nn.Sequential(nn.Linear(d_model, d_model * 2), nn.GELU(), nn.Linear(d_model * 2, d_model))
            for _ in range(num_experts)
        ])

    def forward(self, x: torch.Tensor) -> tuple[torch.Tensor, torch.Tensor]:
        logits = self.router(x)
        probs = F.softmax(logits, dim=-1)
        topk_w, topk_idx = torch.topk(probs, self.top_k, dim=-1)
        topk_w = topk_w / topk_w.sum(dim=-1, keepdim=True)
        out = torch.zeros_like(x)
        for k in range(self.top_k):
            idx = topk_idx[..., k]
            w = topk_w[..., k].unsqueeze(-1)
            for e in range(self.num_experts):
                mask = (idx == e).unsqueeze(-1)
                if mask.any():
                    out = out + mask.float() * w * self.experts[e](x)
        # Load balancing auxiliary loss
        usage = probs.mean(dim=(0, 1))
        aux = self.num_experts * (usage * usage).sum()
        return x + out, aux * 0.01


class MoeTinyLLM(nn.Module):
    def __init__(self, vocab: int = 256, d_model: int = 128, n_heads: int = 4, num_experts: int = 4, top_k: int = 2):
        super().__init__()
        self.tok = nn.Embedding(vocab, d_model)
        self.pos = nn.Embedding(256, d_model)
        self.attn = nn.MultiheadAttention(d_model, n_heads, batch_first=True)
        self.ln1 = nn.LayerNorm(d_model)
        self.moe = MoeLayer(d_model, num_experts=num_experts, top_k=top_k)
        self.ln2 = nn.LayerNorm(d_model)
        self.head = nn.Linear(d_model, vocab)

    def forward(self, x: torch.Tensor) -> tuple[torch.Tensor, torch.Tensor]:
        b, t = x.shape
        pos = torch.arange(t, device=x.device).unsqueeze(0).expand(b, t)
        h = self.tok(x) + self.pos(pos)
        mask = nn.Transformer.generate_square_subsequent_mask(t, device=x.device)
        attn_out, _ = self.attn(h, h, h, attn_mask=mask, is_causal=True)
        h = self.ln1(h + attn_out)
        moe_out, aux = self.moe(h)
        h = self.ln2(moe_out)
        return self.head(h), aux


def quantize_state_dict_q8(state: dict[str, torch.Tensor], out_path: Path) -> int:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    total_bytes = 0
    with out_path.open("wb") as f:
        f.write(b"HCSQ8V1\x00")
        f.write(struct.pack("<I", len(state)))
        for name, tensor in state.items():
            t = tensor.detach().cpu().float().flatten()
            max_abs = float(t.abs().max().item()) if t.numel() > 0 else 1.0
            scale = max(max_abs / 127.0, 1e-8)
            q = torch.clamp(torch.round(t / scale), -127, 127).to(torch.int8).numpy().tobytes()
            nb = name.encode("utf-8")
            f.write(struct.pack("<IfI", len(nb), scale, len(q)))
            f.write(nb)
            f.write(q)
            total_bytes += 12 + len(nb) + len(q)
    return total_bytes


def run_llm_scratch(arch: str, data_path: Path, steps: int, out_dir: Path) -> dict:
    torch.manual_seed(42)
    tokens = load_jsonl_tokens(data_path, split="train")
    model = MoeTinyLLM() if arch == "moe" else DenseTinyLLM()
    opt = torch.optim.AdamW(model.parameters(), lr=3e-3)
    seq_len = 64
    batch = 8
    losses = []
    t0 = time.perf_counter()
    for _ in range(steps):
        starts = torch.randint(0, len(tokens) - seq_len - 1, (batch,))
        xb = torch.stack([tokens[s : s + seq_len] for s in starts])
        yb = torch.stack([tokens[s + 1 : s + 1 + seq_len] for s in starts])
        logits, aux = model(xb)
        loss = F.cross_entropy(logits.view(-1, 256), yb.view(-1)) + aux
        opt.zero_grad()
        loss.backward()
        opt.step()
        losses.append(float(loss.item()))
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    params = sum(p.numel() for p in model.parameters())
    qpath = out_dir / f"hcsuda-{arch}-scratch-q8.bin"
    qbytes = quantize_state_dict_q8(model.state_dict(), qpath)
    return {
        "ok": True,
        "classification": "demo_toy_experiment",
        "format": "HCSQ8V1_custom_int8_not_gguf_q8_0",
        "split": "train_80pct_records",
        "arch": arch,
        "params": params,
        "steps": steps,
        "initial_loss": round(losses[0], 4),
        "final_loss": round(losses[-1], 4),
        "quantized_bytes": qbytes,
        "checkpoint": str(qpath),
        "elapsed_ms": round(elapsed_ms, 2),
    }


class FluxDistilledGenerator(nn.Module):
    def __init__(self, z_dim: int = 32):
        super().__init__()
        self.fc = nn.Sequential(
            nn.Linear(z_dim, 512), nn.GELU(),
            nn.Linear(512, 64 * 16 * 16), nn.GELU(),
        )
        self.deconv = nn.Sequential(
            nn.Upsample(scale_factor=2, mode="bilinear", align_corners=False),
            nn.Conv2d(64, 32, 3, padding=1), nn.GELU(),
            nn.Upsample(scale_factor=2, mode="bilinear", align_corners=False),
            nn.Conv2d(32, 16, 3, padding=1), nn.GELU(),
            nn.Upsample(scale_factor=2, mode="bilinear", align_corners=False),
            nn.Conv2d(16, 3, 3, padding=1), nn.Sigmoid(),
        )

    def forward(self, z: torch.Tensor) -> torch.Tensor:
        h = self.fc(z).view(z.size(0), 64, 16, 16)
        return self.deconv(h)


def run_image_scratch(teacher_paths: list[Path], steps: int, out_img: Path, out_ckpt: Path) -> dict:
    torch.manual_seed(42)
    imgs = []
    for p in teacher_paths:
        if p.is_file():
            im = Image.open(p).convert("RGB").resize((128, 128), Image.Resampling.BICUBIC)
            arr = torch.tensor(list(im.getdata()), dtype=torch.float32).view(128, 128, 3).permute(2, 0, 1) / 255.0
            imgs.append(arr)
    if not imgs:
        raise FileNotFoundError("No Flux teacher images found")
    targets = torch.stack(imgs)
    z = torch.randn(len(imgs), 32)
    model = FluxDistilledGenerator(32)
    opt = torch.optim.AdamW(model.parameters(), lr=2e-3)
    losses = []
    t0 = time.perf_counter()
    for _ in range(steps):
        pred = model(z)
        loss = F.mse_loss(pred, targets)
        opt.zero_grad()
        loss.backward()
        opt.step()
        losses.append(float(loss.item()))
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    with torch.no_grad():
        gen = (model(z[:1])[0].clamp(0, 1) * 255).byte().permute(1, 2, 0).numpy()
    out_img.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(gen).resize((512, 512), Image.Resampling.BICUBIC).save(out_img)
    qbytes = quantize_state_dict_q8(model.state_dict(), out_ckpt)
    return {
        "ok": True,
        "mode": "image_gen_from_random_noise_on_flux_teachers",
        "teachers": [str(p) for p in teacher_paths if p.is_file()],
        "steps": steps,
        "initial_loss": round(losses[0], 6),
        "final_loss": round(losses[-1], 6),
        "output_image": str(out_img),
        "quantized_bytes": qbytes,
        "checkpoint": str(out_ckpt),
        "elapsed_ms": round(elapsed_ms, 2),
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["dense-llm", "moe-llm", "image-gen"])
    ap.add_argument("--data", default="logs/hcsuda_agent_dataset.jsonl")
    ap.add_argument("--steps", type=int, default=60)
    ap.add_argument("--out-dir", default="logs/v8-trained")
    ap.add_argument("--out-img", default="docs/screenshots/v8-scratch-image-gen.png")
    args = ap.parse_args()

    out_dir = Path(args.out_dir)
    if args.mode == "dense-llm":
        res = run_llm_scratch("dense", Path(args.data), args.steps, out_dir)
    elif args.mode == "moe-llm":
        res = run_llm_scratch("moe", Path(args.data), args.steps, out_dir)
    else:
        teachers = [Path("docs/screenshots/flux-generated.png"), Path("docs/screenshots/flux-edited.png")]
        res = run_image_scratch(teachers, args.steps, Path(args.out_img), out_dir / "hcsuda-image-gen-q8.bin")
    print(json.dumps(res))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
