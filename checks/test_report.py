"""Exercise the release's example and report store without launching the game."""

from html.parser import HTMLParser
import html
import json
import re
import shutil
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from survive_capture import CaptureManager
from survive_investigations import InvestigationManager


class ExportAudit(HTMLParser):
    def __init__(self):
        super().__init__()
        self.tags = set()
        self.links = []
        self.policy = ""

    def handle_starttag(self, tag, attrs):
        self.tags.add(tag)
        for key, value in attrs:
            if key in {"src", "href", "action"} or key.startswith("on"):
                self.links.append((key, value))
        if dict(attrs).get("http-equiv") == "Content-Security-Policy":
            self.policy = dict(attrs)["content"]


class ReportTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.capture = CaptureManager(root / "sources", root / "recordings")
        self.addCleanup(self.capture.close)
        example = self.capture.open_example()
        self.recording = example["capture"]["recording_id"]
        self.reports = InvestigationManager(self.capture, root / "reports")
        draft = self.reports.create("When did the attack fire?", "test")
        self.report = draft["document"]["investigation_id"]

    def attach(self, revision, seq):
        self.reports.attach(self.report, revision, self.recording, seq, None,
                            "test", f"Pin record {seq}")

    def exported(self):
        return json.loads(self.reports.export(self.report)["json"])

    def test_unsupported_recording_is_listed_but_never_reinterpreted(self):
        # The standard example itself is excluded from the saved recording list.
        recording = "a" * 32
        path = self.capture.recording_root / recording
        shutil.copytree(self.capture.recording_root / self.recording, path)
        manifest = path / "manifest.json"
        data = json.loads(manifest.read_bytes())
        data["capture"].update(recording_id=recording, profile_id="unknown")
        manifest.write_text(json.dumps(data), encoding="utf-8")
        before = manifest.read_bytes()
        self.assertIs(self.capture.sessions()[0]["profile_supported"], False)
        with self.assertRaises(ValueError):
            self.capture.open(recording)
        self.assertEqual(manifest.read_bytes(), before)

    def test_empty_draft_makes_no_verification_claim(self):
        self.assertEqual(self.exported()["verification"]["state"], "empty")

    def test_same_tick_events_survive_round_trip(self):
        for revision, seq in enumerate((15, 24, 25), start=1):
            self.attach(revision, seq)
        with self.assertRaisesRegex(ValueError, "already attached"):
            self.attach(4, 24)

        export = self.exported()
        self.assertEqual(export["verification"]["counts"]["verified"], 3)
        cards = export["document"]["evidence"]
        rows = [card["raw_record"] for card in cards]
        self.assertEqual([r["seq"] for r in rows], [15, 24, 25])
        self.assertEqual([r["event"] for r in rows],
                         ["threat_warning", "threat_fire", "threat_hit"])
        self.assertEqual(rows[1]["server_tick"], rows[2]["server_tick"])
        for card in cards:
            target = self.reports.resolve(self.report, card["evidence_id"], 4)
            self.assertEqual(target["raw_record"], card["raw_record"])

    def test_export_treats_notes_as_text_and_preserves_embedded_data(self):
        self.attach(1, 24)
        note = 'Lab <b>sample</b> & "control" [E1]'
        sections = self.reports.open(self.report)["document"]["sections"]
        self.save(dict(sections, observations=note))
        export = self.reports.export(self.report)
        audit = ExportAudit()
        audit.feed(export["html"])
        self.assertFalse({"b", "script", "iframe", "img", "object"} & audit.tags)
        self.assertEqual(audit.links, [("href", "#E1")])
        self.assertIn("default-src 'none'", audit.policy)
        self.assertIn("form-action 'none'", audit.policy)
        self.assertIn("&lt;b&gt;sample&lt;/b&gt;", export["html"])
        raw = re.search(r'<pre id="surge-investigation-json">(.*?)</pre>', export["html"], re.S)
        self.assertIsNotNone(raw)
        embedded = json.loads(html.unescape(raw[1]))
        self.assertEqual(embedded, json.loads(export["json"]))
        self.assertEqual(embedded["document"]["sections"]["observations"], note)

    def test_stale_writer_cannot_overwrite_another_revision(self):
        self.attach(1, 24)
        sections = self.reports.open(self.report)["document"]["sections"]
        self.save(dict(sections, observations="Fire [E1]."))
        with self.assertRaisesRegex(ValueError, "changed in another window"):
            self.save(dict(sections, observations="Conflicting edit"))
        self.assertEqual(self.exported()["document"]["sections"]["observations"], "Fire [E1].")

    def test_changed_source_blocks_navigation_but_retains_the_pin(self):
        self.attach(1, 24)
        source = self.capture.recording_root / self.recording / "source.jsonl"
        source.write_bytes(source.read_bytes() + b"\n")
        export = self.exported()
        self.assertEqual(export["verification"]["state"], "attention")
        self.assertEqual(export["document"]["evidence"][0]["seq"], 24)
        with self.assertRaisesRegex(ValueError, "navigation is unavailable"):
            self.reports.resolve(self.report, "E1")

    def test_valid_citation_cannot_certify_the_sentence(self):
        self.attach(1, 24)
        draft = self.reports.open(self.report)["document"]
        sections = draft["sections"]
        for reference in ("[E9]", "[E1]"):
            # Deliberately unsupported. The event is a simulated attack.
            sections["conclusion"] = f"A person reacted in 750 ms {reference}."
            if reference == "[E9]":
                with self.assertRaisesRegex(ValueError, "Unresolved evidence"):
                    self.save(sections)
            else:
                self.save(sections)
        export = self.exported()
        self.assertEqual(export["verification"]["state"], "verified")
        self.assertFalse(export["verification"]["review_valid"])
        self.assertEqual(export["document"]["evidence"][0]["raw_record"]["event"],
                         "threat_fire")

    def save(self, sections):
        self.reports.save(self.report, 2, "Timing", "test", "Negative control",
                          "draft", sections)
