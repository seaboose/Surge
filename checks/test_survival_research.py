"""Public, standard-library checks for the Survival research snapshot."""
import csv
import importlib.util
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "survival/9.3.4"
STUDY = ROOT / "docs/survive-research"


def load(path):
    spec = importlib.util.spec_from_file_location(path.stem, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class Survival(unittest.TestCase):
    def test_frozen_mode(self):
        rules = []
        for level in ("easy", "medium", "hard", "inhumane"):
            profile = json.loads((GAME / f"profiles/spillway-{level}-v9.json").read_bytes())
            self.assertEqual(profile.pop("difficulty"), level)
            self.assertEqual(profile.pop("id"), f"spillway-{level}-v9")
            self.assertEqual(profile["revision"], "survival-9.3")
            self.assertEqual(profile["presentation"]["revision"], "9.3.4")
            self.assertEqual((profile["seconds"], profile["lives"]), (60, 3))
            rules.append(profile)
        self.assertTrue(all(profile == rules[0] for profile in rules))

    def test_capture_can_fail_after_normal_exit(self):
        play = load(GAME / "play.py")
        with TemporaryDirectory() as root:
            folder = Path(root)
            for log in ("", "Async capture incomplete. overflow=1", "capture_failed=1"):
                (folder / "engine.log").write_text(log, encoding="ascii")
                with self.assertRaises(RuntimeError):
                    play.check_capture(folder, True)

    def test_paired_conditions(self):
        module = load(STUDY / "recheck.py")
        means = json.loads((STUDY / "means.json").read_bytes())
        with (STUDY / "rounds.csv").open(encoding="utf-8", newline="") as src:
            rows = list(csv.DictReader(src))
        results = list(module.summarize(rows, means))
        self.assertEqual(len(results), 5)
        self.assertEqual(results[0][:3], ("baseline", 0, 0))
        for invalid in (rows[:-1], rows[:-1] + [rows[0]]):
            with self.assertRaises(ValueError):
                list(module.summarize(invalid, means))

    def test_invalid_summary(self):
        module = load(STUDY / "recheck.py")
        row = dict.fromkeys(module.FIELDS, 0.)
        means = {"human": [float("nan")] * 4, "policy": [1.] * 4}
        with self.assertRaises(ValueError):
            module.classify(row, means)
        row.update(ticks=420, damage=10, bolt_hits=1, bolts=1, blocks=1, shields=2)
        module.validate(row)
        for changed in (dict(shields=0), dict(bolt_hits=2), dict(ticks=419), dict(damage=-1)):
            with self.assertRaises(ValueError):
                module.validate({**row, **changed})

    def test_fixed_distance_rule_and_tie(self):
        module = load(STUDY / "recheck.py")
        row = dict.fromkeys(module.FIELDS, .25)
        means = {"human": [0.] * 4, "policy": [1.] * 4}
        self.assertEqual(module.classify(row, means), "human")
        self.assertEqual(module.classify(dict.fromkeys(module.FIELDS, .5), means), "abstain")
        self.assertEqual(module.classify(dict.fromkeys(module.FIELDS, 1.), means), "policy")
        with self.assertRaises(ValueError):
            module.classify(dict.fromkeys(module.FIELDS, float("nan")), means)
