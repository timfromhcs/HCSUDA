#!/usr/bin/env python3
"""Experimental Qwen2 recurrent wrapper with LoRA SFT and LoopCD-Hidden evaluation."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import time
from pathlib import Path
from typing import Any

import torch
import torch.nn as nn
import torch.nn.functional as F
from transformers.masking_utils import create_causal_mask, create_sliding_window_causal_mask

MAX_PARAMS_4B = 4_000_000_000


class LoopLMError(ValueError):
    """Fail-closed error for invalid model size, loop config, or inputs."""


class HCSLoopedLM(nn.Module):
    """Wraps a causal transformer so its middle layer stack executes R recurrent loops and exposes h_1..h_R."""

    def __init__(
        self,
        base_model: nn.Module,
        num_loops: int = 3,
        loop_start: int | None = None,
        loop_end: int | None = None,
    ) -> None:
        super().__init__()
        if num_loops < 2 or num_loops > 8:
            raise LoopLMError(f"num_loops must be in [2, 8], got {num_loops}")
        total_params = sum(p.numel() for p in base_model.parameters())
        if total_params > MAX_PARAMS_4B:
            raise LoopLMError(f"model has {total_params} params, exceeding <=4B limit ({MAX_PARAMS_4B})")

        core = base_model
        for _ in range(4):
            if hasattr(core, "layers") and hasattr(core, "embed_tokens"):
                break
            if hasattr(core, "model") and core.model is not core:
                core = core.model
            elif hasattr(core, "base_model") and core.base_model is not core:
                core = core.base_model
            else:
                break
        if not hasattr(core, "layers") or not hasattr(core, "embed_tokens"):
            raise LoopLMError("base_model must expose model.layers and model.embed_tokens")
        if core.config.model_type != "qwen2":
            raise LoopLMError("the loop wrapper supports Qwen2 decoder layers")

        n_layers = len(core.layers)
        if n_layers < 3:
            raise LoopLMError(f"need >= 3 layers to define prelude/loop/coda, got {n_layers}")
        s = n_layers // 3 if loop_start is None else loop_start
        e = (2 * n_layers) // 3 if loop_end is None else loop_end
        if s < 0 or e <= s or e > n_layers:
            raise LoopLMError(f"invalid loop slice [{s}, {e}) for {n_layers} layers")

        self.base_model = base_model
        self.core = core
        self.total_params = total_params
        self.num_loops = num_loops
        self.loop_start = s
        self.loop_end = e
        # Starts at 0.0 -> gate = 0.0 so base behavior is preserved at step 0, then learns residual depth refinement.
        self.loop_alpha = nn.Parameter(torch.tensor(0.0, dtype=torch.float32))

    def _run_layer(
        self, index: int, hidden: torch.Tensor, position_ids: torch.Tensor,
        pos_emb: Any, masks: dict[str, torch.Tensor | None],
    ) -> torch.Tensor:
        out = self.core.layers[index](
            hidden,
            attention_mask=masks[self.core.config.layer_types[index]],
            position_ids=position_ids,
            position_embeddings=pos_emb,
            use_cache=False,
        )
        return out[0] if isinstance(out, tuple) else out

    def forward_with_loop_states(
        self,
        input_ids: torch.Tensor,
        loopcd_omega: float = 0.0,
        loops_override: int | None = None,
    ) -> dict[str, torch.Tensor]:
        if loopcd_omega < 0.0 or not math.isfinite(loopcd_omega):
            raise LoopLMError(f"loopcd_omega must be finite and >= 0, got {loopcd_omega}")
        loops = self.num_loops if loops_override is None else loops_override
        if type(loops) is not int or not 1 <= loops <= 8:
            raise LoopLMError(f"loops_override must be an integer in [1, 8], got {loops}")
        if loops == 1 and loopcd_omega > 0.0:
            raise LoopLMError("LoopCD guidance requires at least two passes")
        if input_ids.ndim != 2 or not input_ids.numel():
            raise LoopLMError("input_ids must be a nonempty batch of token sequences")

        bsz, seqlen = input_ids.shape
        device = input_ids.device
        position_ids = torch.arange(seqlen, device=device, dtype=torch.long).unsqueeze(0).expand(bsz, -1)

        hidden = self.core.embed_tokens(input_ids)
        mask_kwargs = {
            "config": self.core.config,
            "inputs_embeds": hidden,
            "attention_mask": None,
            "past_key_values": None,
            "position_ids": position_ids,
        }
        masks = {"full_attention": create_causal_mask(**mask_kwargs)}
        if "sliding_attention" in self.core.config.layer_types:
            masks["sliding_attention"] = create_sliding_window_causal_mask(**mask_kwargs)
        pos_emb = self.core.rotary_emb(hidden, position_ids)

        for idx in range(0, self.loop_start):
            hidden = self._run_layer(idx, hidden, position_ids, pos_emb, masks)

        gate = torch.tanh(self.loop_alpha).to(hidden.dtype) * 0.5
        h_first = None
        h_curr = hidden
        for r in range(loops):
            h_block = h_curr
            for idx in range(self.loop_start, self.loop_end):
                h_block = self._run_layer(idx, h_block, position_ids, pos_emb, masks)
            if r == 0:
                h_curr = h_block
                h_first = h_curr
            else:
                h_curr = h_curr + gate * (h_block - h_curr)

        h_final = h_curr
        assert h_first is not None
        if loopcd_omega > 0.0:
            h_readout = h_final + float(loopcd_omega) * (h_final - h_first)
        else:
            h_readout = h_final

        h_out = h_readout
        for idx in range(self.loop_end, len(self.core.layers)):
            h_out = self._run_layer(idx, h_out, position_ids, pos_emb, masks)
        h_out = self.core.norm(h_out)
        lm_head = getattr(self.base_model, "lm_head", None)
        if lm_head is None and hasattr(self.base_model, "get_output_embeddings"):
            lm_head = self.base_model.get_output_embeddings()
        if lm_head is None:
            raise LoopLMError("could not locate lm_head")
        logits = lm_head(h_out)
        return {
            "logits": logits,
            "h_first": h_first,
            "h_final": h_final,
            "h_readout": h_readout,
        }


def _load_jsonl(path: Path) -> list[dict[str, Any]]:
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]


def _format_example(tok: Any, row: dict[str, Any], privileged: bool = False) -> tuple[torch.Tensor, torch.Tensor]:
    messages = row.get("messages", [])
    prompt = row.get("prompt") or next((m["content"] for m in messages if m["role"] == "user"), None)
    answer = row.get("response") or next(
        (m["content"] for m in reversed(messages) if m["role"] == "assistant"), None
    )
    if not isinstance(prompt, str) or not prompt.strip() or not isinstance(answer, str) or not answer.strip():
        raise LoopLMError("each example requires a nonempty user prompt and assistant response")
    sys_prefix = f"{row['privileged']}\n" if privileged and row.get("privileged") else ""
    user_text = f"<|im_start|>system\n{sys_prefix}You are HCSUDA V11 local agent.<|im_end|>\n<|im_start|>user\n{prompt}<|im_end|>\n<|im_start|>assistant\n"
    prompt_ids = tok(user_text, return_tensors="pt", add_special_tokens=False).input_ids[0]
    if prompt_ids.numel() > 160:
        raise LoopLMError("formatted prompt exceeds the 160-token experiment budget")
    answer_ids = tok(
        f"{answer}<|im_end|>", return_tensors="pt", add_special_tokens=False,
        truncation=True, max_length=192 - prompt_ids.numel(),
    ).input_ids[0]
    full_ids = torch.cat((prompt_ids, answer_ids))
    return prompt_ids, full_ids


def _evaluate_split(
    model: HCSLoopedLM,
    tok: Any,
    rows: list[dict[str, Any]],
    *,
    omega: float,
    loops: int,
) -> dict[str, Any]:
    model.eval()
    total_loss = 0.0
    total_tokens = 0
    correct_tokens = 0
    t0 = time.perf_counter()
    with torch.no_grad():
        for row in rows:
            p_ids, f_ids = _format_example(tok, row, privileged=False)
            if f_ids.numel() <= p_ids.numel():
                continue
            out = model.forward_with_loop_states(f_ids.unsqueeze(0), loopcd_omega=omega, loops_override=loops)
            logits = out["logits"][0]
            start = max(0, p_ids.numel() - 1)
            shift_logits = logits[start:-1]
            shift_labels = f_ids[start + 1:]
            loss = F.cross_entropy(shift_logits, shift_labels, reduction="sum")
            total_loss += float(loss.item())
            total_tokens += int(shift_labels.numel())
            correct_tokens += int((shift_logits.argmax(dim=-1) == shift_labels).sum().item())
    elapsed = time.perf_counter() - t0
    if not total_tokens:
        raise LoopLMError("evaluation split contains no assistant tokens")
    avg_loss = total_loss / total_tokens
    return {
        "loss": round(avg_loss, 5),
        "perplexity": round(math.exp(min(avg_loss, 20.0)), 4),
        "token_accuracy": round(correct_tokens / total_tokens, 4),
        "tokens": total_tokens,
        "elapsed_sec": round(elapsed, 3),
        "ms_per_token": round((elapsed * 1000.0) / total_tokens, 2),
    }


def run_loopcd_train_and_eval(
    base_model_dir: Path,
    corpus_dir: Path,
    ckpt_out: Path,
    report_out: Path,
    steps: int = 8,
    omega: float = 0.35,
    num_loops: int = 3,
    lr: float = 8e-4,
) -> dict[str, Any]:
    from peft import LoraConfig, get_peft_model
    from transformers import AutoModelForCausalLM, AutoTokenizer

    train_rows = _load_jsonl(corpus_dir / "train.jsonl")
    val_rows = _load_jsonl(corpus_dir / "val.jsonl")
    test_rows = _load_jsonl(corpus_dir / "test.jsonl")

    tok = AutoTokenizer.from_pretrained(str(base_model_dir), local_files_only=True)
    base = AutoModelForCausalLM.from_pretrained(str(base_model_dir), dtype=torch.float32, local_files_only=True)
    raw_params = sum(p.numel() for p in base.parameters())
    if raw_params > MAX_PARAMS_4B:
        raise LoopLMError(f"base model exceeds 4B param cap: {raw_params}")

    # Evaluate unguided R=1 baseline on held-out test split before LoRA + loop tuning.
    base_loop = HCSLoopedLM(base, num_loops=num_loops)
    baseline_eval = _evaluate_split(base_loop, tok, test_rows, omega=0.0, loops=1)

    lora_cfg = LoraConfig(r=4, lora_alpha=8, target_modules=["q_proj", "v_proj"], lora_dropout=0.0, bias="none")
    peft_model = get_peft_model(base, lora_cfg)
    student = HCSLoopedLM(peft_model, num_loops=num_loops)

    trainable = [p for p in student.parameters() if p.requires_grad]
    opt = torch.optim.AdamW(trainable, lr=lr, weight_decay=1e-4)

    val_before = _evaluate_split(student, tok, val_rows, omega=0.0, loops=num_loops)
    student.train()
    train_losses: list[float] = []
    t_train0 = time.perf_counter()
    for step in range(steps):
        row = train_rows[step % len(train_rows)]
        p_ids, f_ids = _format_example(tok, row, privileged=False)
        if f_ids.numel() <= p_ids.numel():
            continue
        opt.zero_grad(set_to_none=True)
        out = student.forward_with_loop_states(f_ids.unsqueeze(0), loopcd_omega=0.0)
        logits = out["logits"][0]
        start = max(0, p_ids.numel() - 1)
        shift_logits = logits[start:-1]
        shift_labels = f_ids[start + 1:]
        loss = F.cross_entropy(shift_logits, shift_labels)
        loss.backward()
        torch.nn.utils.clip_grad_norm_(trainable, 1.0)
        opt.step()
        train_losses.append(round(float(loss.item()), 5))
    train_sec = round(time.perf_counter() - t_train0, 2)

    val_after = _evaluate_split(student, tok, val_rows, omega=0.0, loops=num_loops)
    eval_r3_unguided = _evaluate_split(student, tok, test_rows, omega=0.0, loops=num_loops)
    eval_r3_loopcd = _evaluate_split(student, tok, test_rows, omega=omega, loops=num_loops)

    ckpt_out.mkdir(parents=True, exist_ok=True)
    peft_model.save_pretrained(str(ckpt_out))
    tok.save_pretrained(str(ckpt_out))
    loop_meta = {
        "base_model": str(base_model_dir),
        "total_params": raw_params,
        "num_loops": num_loops,
        "loop_start": student.loop_start,
        "loop_end": student.loop_end,
        "loop_alpha": float(student.loop_alpha.detach().item()),
        "omega": omega,
    }
    (ckpt_out / "loop_config.json").write_text(json.dumps(loop_meta, indent=2) + "\n", encoding="utf-8")

    adapter_file = ckpt_out / "adapter_model.safetensors"
    ckpt_sha = hashlib.sha256(adapter_file.read_bytes()).hexdigest() if adapter_file.is_file() else ""
    report = {
        "ok": True,
        "tier": "B-python-looped-hf",
        "scope": "experimental_<=4B_looped_student_heldout_eval",
        "base_model": str(base_model_dir),
        "total_params": raw_params,
        "within_4b_cap": raw_params <= MAX_PARAMS_4B,
        "num_loops": num_loops,
        "loop_slice": [student.loop_start, student.loop_end],
        "learned_loop_alpha": round(float(student.loop_alpha.detach().item()), 6),
        "train_steps": steps,
        "train_elapsed_sec": train_sec,
        "train_losses": train_losses,
        "val_before": val_before,
        "val_after": val_after,
        "heldout_test": {
            "base_r1_unguided": baseline_eval,
            "looped_r3_unguided": eval_r3_unguided,
            "looped_r3_loopcd_hidden": eval_r3_loopcd,
            "omega": omega,
        },
        "checkpoint_dir": str(ckpt_out),
        "adapter_sha256": ckpt_sha,
    }
    report_out.parent.mkdir(parents=True, exist_ok=True)
    report_out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return report


def main() -> int:
    ap = argparse.ArgumentParser(description="Train and evaluate <=4B HCSLoopedLM with LoopCD-Hidden")
    ap.add_argument("--base-model", default="D:/HCSModels/train/Qwen2.5-0.5B-Instruct")
    ap.add_argument("--corpus-dir", default="D:/HCSModels/train/v11_corpus")
    ap.add_argument("--ckpt-out", default="D:/HCSModels/train/v11-loopcd-student")
    ap.add_argument("--report", default="artifacts/v11/benchmarks/loopcd-llm-eval.json")
    ap.add_argument("--steps", type=int, default=8)
    ap.add_argument("--omega", type=float, default=0.35)
    ap.add_argument("--loops", type=int, default=3)
    args = ap.parse_args()

    report = run_loopcd_train_and_eval(
        Path(args.base_model),
        Path(args.corpus_dir),
        Path(args.ckpt_out),
        Path(args.report),
        steps=args.steps,
        omega=args.omega,
        num_loops=args.loops,
    )
    print(json.dumps(report, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
