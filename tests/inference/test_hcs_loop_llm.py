import sys
import unittest
from pathlib import Path

import torch
from transformers import Qwen2Config, Qwen2ForCausalLM

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "scripts"))

from hcs_loop_llm import HCSLoopedLM, LoopLMError, MAX_PARAMS_4B, _format_example  # noqa: E402


def _tiny_qwen(*, sliding=False) -> Qwen2ForCausalLM:
    cfg = Qwen2Config(
        vocab_size=64,
        hidden_size=32,
        intermediate_size=64,
        num_hidden_layers=6,
        num_attention_heads=4,
        num_key_value_heads=2,
        max_position_embeddings=64,
        use_sliding_window=sliding,
        sliding_window=3 if sliding else None,
        max_window_layers=2,
    )
    return Qwen2ForCausalLM(cfg)


class TestHcsLoopLlm(unittest.TestCase):
    def test_base_parity_and_loopcd_causal_prefix(self):
        torch.manual_seed(17)
        ids = torch.tensor([[1, 5, 9, 12]], dtype=torch.long)
        extended = torch.tensor([[1, 5, 9, 12, 39, 43]], dtype=torch.long)
        for backend, sliding in (("eager", False), ("sdpa", False), ("eager", True)):
            with self.subTest(backend=backend, sliding=sliding), torch.inference_mode():
                model = _tiny_qwen(sliding=sliding).eval()
                model.set_attn_implementation(backend)
                looped = HCSLoopedLM(model, num_loops=3).eval()
                base_logits = model(ids, use_cache=False).logits
                single_pass = looped.forward_with_loop_states(ids, loops_override=1)["logits"]
                torch.testing.assert_close(single_pass, base_logits, atol=1e-6, rtol=1e-5)
                looped.loop_alpha.fill_(1)
                prefix = looped.forward_with_loop_states(ids, loopcd_omega=0.5)["logits"]
                suffix = looped.forward_with_loop_states(extended, loopcd_omega=0.5)["logits"][:, :ids.shape[1]]
                torch.testing.assert_close(prefix, suffix, atol=1e-6, rtol=1e-5)

    def test_message_examples_use_user_prompt_instead_of_system(self):
        from types import SimpleNamespace

        calls = []

        def tokenizer(text, **kwargs):
            calls.append(text)
            return SimpleNamespace(input_ids=torch.tensor([[ord(char) for char in text]]))

        prompt, full = _format_example(tokenizer, {"messages": [
            {"role": "system", "content": "system-marker"},
            {"role": "user", "content": "user-marker"},
            {"role": "assistant", "content": "answer-marker"},
        ]})
        self.assertIn("<|im_start|>user\nuser-marker", calls[0])
        self.assertNotIn("<|im_start|>user\nsystem-marker", calls[0])
        torch.testing.assert_close(full[:prompt.numel()], prompt)
        self.assertEqual(full[prompt.numel():].tolist(), [ord(char) for char in "answer-marker<|im_end|>"])
    def test_looped_lm_exposes_loop_states_and_omega_zero_identity(self):
        model = _tiny_qwen()
        model.eval()
        looped = HCSLoopedLM(model, num_loops=3)
        self.assertLessEqual(looped.total_params, MAX_PARAMS_4B)
        ids = torch.tensor([[1, 5, 9, 12]], dtype=torch.long)
        with torch.no_grad():
            r0 = looped.forward_with_loop_states(ids, loopcd_omega=0.0)
            # With loop_alpha == 0.0, gate == 0.0 -> h_final == h_first.
            self.assertTrue(torch.allclose(r0["h_first"], r0["h_final"], atol=1e-6))
            # After changing loop_alpha != 0.0, omega > 0 extrapolates h_readout away from h_first.
            looped.loop_alpha.data.fill_(1.0)
            r_unguided = looped.forward_with_loop_states(ids, loopcd_omega=0.0)
            r_loopcd = looped.forward_with_loop_states(ids, loopcd_omega=0.5)
            self.assertFalse(torch.allclose(r_unguided["h_readout"], r_loopcd["h_readout"], atol=1e-5))
            self.assertFalse(torch.allclose(r_unguided["logits"], r_loopcd["logits"], atol=1e-5))

    def test_fail_closed_invalid_loop_params(self):
        model = _tiny_qwen()
        with self.assertRaises(LoopLMError):
            HCSLoopedLM(model, num_loops=1)
        looped = HCSLoopedLM(model, num_loops=3)
        ids = torch.tensor([[1, 2, 3]], dtype=torch.long)
        with self.assertRaises(LoopLMError):
            looped.forward_with_loop_states(ids, loopcd_omega=-0.1)
        with self.assertRaises(LoopLMError):
            looped.forward_with_loop_states(ids, loopcd_omega=0.5, loops_override=1)


if __name__ == "__main__":
    unittest.main()
