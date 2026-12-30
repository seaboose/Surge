"""These controls change copies of saved observations, never the DLL."""

import json
from pathlib import Path
import unittest

from ghidra.compare_lab import compare

EXAMPLE = Path(__file__).parent / "ghidra"


class LabComparison(unittest.TestCase):
    def setUp(self):
        self.static = (EXAMPLE / "teaching-ranges.txt").read_text().splitlines()
        self.samples = json.loads((EXAMPLE / "teaching-samples.json").read_bytes())

    def test_distinguish_shared_results_from_missing_coverage(self):
        result = compare(self.static, self.samples)
        self.assertEqual([r["matching_samples"] for r in result["ranges"]], [5, 5, 0])
        self.assertEqual(result["ranges"][2]["coverage"], "not sampled")

    def test_other_build_or_shifted_range_cannot_pass_on_a_hash_alone(self):
        for field, value in [("module_sha256", "a" * 64), ("range_rva", 0),
                             ("range_size", 1), ("observed_sha256", "b" * 64),
                             ("memory_status", "unknown"), ("baseline_approved", False)]:
            changed = [dict(self.samples[0], **{field: value}), *self.samples[1:]]
            with self.subTest(field=field), self.assertRaises(ValueError):
                compare(self.static, changed)

    def test_missing_or_duplicate_observations_are_not_matches(self):
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            compare(self.static, self.samples[:-1])
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            compare(self.static, self.samples[:-1] + [self.samples[0]])
        with self.assertRaises(ValueError):
            compare(self.static[:-1], self.samples)
