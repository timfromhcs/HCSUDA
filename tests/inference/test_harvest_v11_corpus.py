import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "scripts"))

from harvest_v11_corpus import harvest_corpus  # noqa: E402


class HarvestV11CorpusTests(unittest.TestCase):
    def test_disjoint_split_and_manifest(self):
        with tempfile.TemporaryDirectory() as tmp:
            manifest = harvest_corpus(Path(tmp), Path(tmp), include_real_jobs=False)
            self.assertTrue(manifest["ok"])
            self.assertGreaterEqual(manifest["total_records"], 15)
            self.assertEqual(manifest["shared_families"]["train_val"], [])
            self.assertEqual(manifest["shared_families"]["train_test"], [])
            self.assertEqual(manifest["shared_families"]["val_test"], [])
            for split_name in ("train", "val", "test"):
                p = Path(manifest["files"][split_name])
                self.assertTrue(p.is_file())
                lines = [json.loads(line) for line in p.read_text(encoding="utf-8").splitlines() if line.strip()]
                self.assertEqual(len(lines), manifest["counts"][split_name])
                for row in lines:
                    self.assertIn("prompt_family", row)
                    self.assertIn("privileged", row)


if __name__ == "__main__":
    unittest.main()
