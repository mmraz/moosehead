import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
import unittest

SCRIPT = Path(__file__).resolve().parent.parent / "bin" / "release_manifest.py"
spec = importlib.util.spec_from_file_location("release_manifest", SCRIPT)
manifest = importlib.util.module_from_spec(spec)
spec.loader.exec_module(manifest)


class PlayerSectionTest(unittest.TestCase):
    def test_absent_section_is_not_a_player_change(self):
        self.assertIsNone(manifest.player_section("## Summary\nInternal change"))

    def test_extracts_multiline_section_until_next_heading(self):
        body = "# Change note\nFirst line\n\n- More detail\n\n# Testing\nPassed"
        self.assertEqual(manifest.player_section(body), "First line\n\n- More detail")

    def test_subheadings_are_part_of_change_note(self):
        body = "# Change note\nSummary\n## Details\nMore detail\n# Testing\nDone"
        self.assertEqual(manifest.player_section(body), "Summary\n## Details\nMore detail")

    def test_headings_inside_code_fences_are_content(self):
        body = "# Change note\n```\n## Example\n```\n# Testing\nDone"
        self.assertEqual(manifest.player_section(body), "```\n## Example\n```")

    def test_heading_inside_code_fence_does_not_create_section(self):
        self.assertIsNone(manifest.player_section("```\n# Change note\nexample\n```"))

    def test_empty_section_is_rejected(self):
        with self.assertRaises(ValueError):
            manifest.player_section("# Change note\n\n# Testing\nDone")

    def test_duplicate_section_is_rejected(self):
        with self.assertRaises(ValueError):
            manifest.player_section("# Change note\nFirst\n# Change note\nSecond")

    def run_validator(self, body):
        with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8") as event:
            json.dump({"pull_request": {"body": body}}, event)
            event.flush()
            env = dict(os.environ, GITHUB_EVENT_PATH=event.name)
            return subprocess.run([sys.executable, str(SCRIPT)], env=env,
                                  capture_output=True, text=True)

    def test_workflow_validator_accepts_optional_player_section(self):
        result = self.run_validator("# Change note\nVisible change")
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_workflow_validator_rejects_empty_player_section(self):
        result = self.run_validator("# Change note\n")
        self.assertNotEqual(result.returncode, 0)

    def test_manifest_snapshots_only_player_changes_in_order(self):
        result = manifest.make_manifest("v1", "a" * 40, "v0", [
            {"number": 1, "body": "Internal"},
            {"number": 2, "body": "# Change note\nVisible"},
            {"number": 3, "body": "# Change note\nAlso visible"},
        ])
        self.assertEqual(result["changes"], [
            {"number": 2, "player": "Visible"},
            {"number": 3, "player": "Also visible"},
        ])

    def test_manifest_rejects_duplicate_pull_requests(self):
        with self.assertRaises(ValueError):
            manifest.make_manifest("v1", "a" * 40, None, [
                {"number": 1}, {"number": 1},
            ])
