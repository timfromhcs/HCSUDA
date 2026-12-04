"""Tests for RSI 2.0 privileged-teacher alignment (V11-2-4)."""

import importlib.util
from pathlib import Path
import sys
import unittest

import torch


SCRIPTS = Path(__file__).resolve().parents[2] / "scripts"
sys.path.insert(0, str(SCRIPTS))
MODULE = SCRIPTS / "hcs_rsi_loop.py"
SPEC = importlib.util.spec_from_file_location("hcs_rsi_loop", MODULE)
rsi_loop = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rsi_loop)


class RsiLoopAlignmentTests(unittest.TestCase):
    def test_privileged_messages_only_touch_system(self):
        row = {"messages": [
            {"role": "system", "content": "Agent"},
            {"role": "user", "content": "How to fix cfg?"},
            {"role": "assistant", "content": "cfg_scale=1.0"},
        ]}
        out = rsi_loop.privileged_messages(row)
        self.assertIn("[privileged] Verified fix: cfg_scale=1.0", out[0]["content"])
        self.assertEqual(out[1], row["messages"][1])
        self.assertEqual(out[2], row["messages"][2])
        self.assertEqual(row["messages"][0]["content"], "Agent")

    def test_distill_positions_uses_shared_suffix(self):
        student = torch.tensor([[2, 3, 7, 8, 9]])
        teacher = torch.tensor([[4, 5, 6, 7, 8, 9]])
        positions = rsi_loop.distill_positions(student, teacher)
        self.assertEqual(positions.tolist(), [2, 3, 4])

    def test_distill_positions_fails_closed_without_suffix(self):
        student = torch.tensor([[1, 2, 3]])
        teacher = torch.tensor([[4, 5, 6]])
        with self.assertRaises(ValueError):
            rsi_loop.distill_positions(student, teacher)

    def test_distill_positions_min_tokens(self):
        student = torch.tensor([[1, 3]])
        teacher = torch.tensor([[2, 3]])
        self.assertEqual(rsi_loop.distill_positions(student, teacher, min_tokens=1).tolist(), [1])
        with self.assertRaises(ValueError):
            rsi_loop.distill_positions(student, teacher, min_tokens=2)


if __name__ == "__main__":
    unittest.main()
