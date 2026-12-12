"""Protect the boundary between a checkout, a source export and a local profile."""

from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from scripts.check_release import compare_inventory, inspect_source
from scripts.release_files import MANIFEST, source_files


class SourceScopeTests(unittest.TestCase):
    def test_a_tracked_file_outside_the_export_is_visible_on_github(self):
        issues = list(compare_inventory({"main.py"}, {"main.py", "experimental.py"}))
        self.assertEqual(len(issues), 1)
        self.assertIn("experimental.py", issues[0])

    def test_a_local_file_cannot_be_silently_added_to_the_source_zip(self):
        issues = list(compare_inventory({"main.py", "personal.json"}, {"main.py"}))
        self.assertEqual(len(issues), 1)
        self.assertIn("personal.json", issues[0])

    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.manifest = self.root / MANIFEST
        self.manifest.parent.mkdir()
        self.manifest.write_text(MANIFEST + "\n", encoding="utf-8")

    def test_extracted_source_checks_only_the_reviewed_paths_without_git(self):
        for folder in ("desktop", "checks"):
            (self.root / folder).mkdir()
            package = self.root / folder / "package.json"
            package.write_text("{}", encoding="utf-8")
        self.manifest.write_text(
            f"{MANIFEST}\ndesktop/package.json\nchecks/package.json\n", encoding="utf-8"
        )
        private = self.root / "recording.jsonl"
        private.write_text("private", encoding="utf-8")
        paths = list(source_files(self.root))
        self.assertNotIn(private, paths)
        self.assertEqual(list(inspect_source(self.root, paths)), [])

    def test_an_export_cannot_escape_the_source_directory(self):
        self.manifest.write_text(f"{MANIFEST}\n../recording.jsonl\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "Invalid source-package path"):
            source_files(self.root)

    def test_windows_case_aliases_cannot_duplicate_an_entry(self):
        self.manifest.write_text(f"{MANIFEST}\n{MANIFEST.upper()}\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            source_files(self.root)
