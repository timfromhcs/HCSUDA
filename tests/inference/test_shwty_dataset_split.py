"""Regression checks that train/val/test splits keep prompt families disjoint (V9.5-F-002)."""

import importlib.util
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
GENERATOR = ROOT / "scripts" / "generate_shwty_dataset.py"
SPEC = importlib.util.spec_from_file_location("generate_shwty_dataset", GENERATOR)
gen = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(gen)


def families(rows: list[dict]) -> set[str]:
    return {gen.prompt_family(row) for row in rows}


class SplitDisjointnessTests(unittest.TestCase):
    def test_no_prompt_family_crosses_splits(self):
        rows = gen.build_agent_records() + gen.build_prompter_records()
        for seed in (9501, 1, 7, 424242):
            with self.subTest(seed=seed):
                train, val, test = gen.split_disjoint(rows, seed)
                tr, va, te = families(train), families(val), families(test)
                self.assertEqual(tr & va, set())
                self.assertEqual(tr & te, set())
                self.assertEqual(va & te, set())

    def test_every_record_lands_in_exactly_one_split(self):
        rows = gen.build_agent_records() + gen.build_prompter_records()
        train, val, test = gen.split_disjoint(rows, 9501)
        ids = [row["id"] for row in train + val + test]
        self.assertEqual(len(ids), len(rows))
        self.assertEqual(len(set(ids)), len(ids))

    def test_all_splits_and_domains_are_covered(self):
        rows = gen.build_agent_records() + gen.build_prompter_records()
        train, val, test = gen.split_disjoint(rows, 9501)
        self.assertTrue(train and val and test)
        self.assertEqual({row["domain"] for row in train}, {row["domain"] for row in rows})
        self.assertTrue({row["domain"] for row in val})
        self.assertTrue({row["domain"] for row in test})

    def test_written_files_are_disjoint_and_fingerprinted(self):
        with tempfile.TemporaryDirectory() as tmp:
            argv = sys.argv
            sys.argv = ["generate_shwty_dataset.py", "--out-dir", tmp, "--seed", "9501"]
            try:
                self.assertEqual(gen.main(), 0)
            finally:
                sys.argv = argv

            manifest = json.loads((Path(tmp) / "split-manifest.json").read_text(encoding="utf-8"))
            self.assertTrue(manifest["ok"])
            self.assertEqual(manifest["shared_families"], {"train_val": 0, "train_test": 0, "val_test": 0})

            # Fingerprints must identify the exact bytes the trainer will consume.
            for name, digest in manifest["sha256"].items():
                self.assertEqual(gen.sha256_file(Path(tmp) / name), digest)

            splits = {
                name: [json.loads(line) for line in (Path(tmp) / f"{name}.jsonl").read_text(encoding="utf-8").splitlines()]
                for name in ("train", "val", "test")
            }
            self.assertEqual(families(splits["train"]) & families(splits["val"]), set())
            self.assertEqual(families(splits["train"]) & families(splits["test"]), set())
            self.assertEqual(families(splits["val"]) & families(splits["test"]), set())


if __name__ == "__main__":
    unittest.main()
