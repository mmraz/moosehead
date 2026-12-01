import importlib.util
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch


SCRIPT = Path(__file__).resolve().parent.parent / "bin" / "deployment-changes.py"
spec = importlib.util.spec_from_file_location("deployment_changes", SCRIPT)
changes = importlib.util.module_from_spec(spec)
spec.loader.exec_module(changes)


class DeploymentChangesTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.env = dict(os.environ, GIT_AUTHOR_NAME="Test", GIT_AUTHOR_EMAIL="test@example.com",
                        GIT_COMMITTER_NAME="Test", GIT_COMMITTER_EMAIL="test@example.com")
        subprocess.run(["git", "init", "-q", str(self.root)], check=True, env=self.env)
        self.root_patch = patch.object(changes, "ROOT", self.root)
        self.root_patch.start()
        self.addCleanup(self.root_patch.stop)
        self.first = self.commit("src/game.c", "one")
        self.middle = self.commit("src/game.c", "two")
        self.last = self.commit("src/game.c", "three")

    def commit(self, path, content):
        file = self.root / path
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(content)
        subprocess.run(["git", "-C", str(self.root), "add", path], check=True, env=self.env)
        subprocess.run(["git", "-C", str(self.root), "commit", "-qm", content], check=True, env=self.env)
        return subprocess.check_output(["git", "-C", str(self.root), "rev-parse", "HEAD"], text=True).strip()

    def test_includes_player_entries_from_intermediate_versions_in_order(self):
        changelog = (f"* `{self.last[:7]}` — Internal last change\n"
                     "  * Player: Last player change\n"
                     f"* `{self.middle[:7]}` — Internal middle change\n"
                     "  * Player: Middle player change\n"
                     f"* `{self.first[:7]}` — Already deployed\n"
                     "  * Player: Old player change\n")
        self.assertEqual(changes.generate(self.first, self.last, changelog),
                         f"{self.last[:7]}\n- Middle player change\n- Last player change\n")

    def test_multiple_player_entries_from_one_version_are_included(self):
        changelog = (f"* `{self.last[:7]}` — Developer summary\n"
                     "  * Player: First change\n"
                     "  * Player: Second change\n")
        self.assertEqual(changes.generate(self.middle, self.last, changelog),
                         f"{self.last[:7]}\n- First change\n- Second change\n")

    def test_player_entry_after_blank_line_is_included(self):
        changelog = (f"* `{self.last[:7]}` — Developer summary\n\n"
                     "  * Player: Visible change\n")
        self.assertEqual(changes.generate(self.middle, self.last, changelog),
                         f"{self.last[:7]}\n- Visible change\n")

    def test_pending_entry_is_not_attributed_to_previous_version(self):
        changelog = (f"* `{self.last[:7]}` — Developer summary\n"
                     "* Version pending — Unreleased change\n"
                     "  * Player: Not yet released\n")
        self.assertEqual(changes.generate(self.middle, self.last, changelog), "")

    def test_internal_only_versions_produce_no_note(self):
        changelog = (f"* `{self.middle[:7]}` — Internal change\n"
                     f"* `{self.last[:7]}` — Another internal change\n")
        self.assertEqual(changes.generate(self.first, self.last, changelog), "")

    def test_missing_changelog_entry_produces_no_note(self):
        self.assertEqual(changes.generate(self.middle, self.last, ""), "")

    def test_same_version_does_not_create_a_note(self):
        self.assertEqual(changes.generate(self.last, self.last, ""), "")

    def test_rollback_does_not_invent_a_player_note(self):
        self.assertEqual(changes.generate(self.last, self.first, ""), "")

    def test_multiline_player_entries_are_preserved(self):
        changelog = (f"* `{self.last[:7]}` — Developer summary\n"
                     "  * Player: Main change\n"
                     "    Additional detail\n")
        self.assertEqual(changes.generate(self.middle, self.last, changelog),
                         f"{self.last[:7]}\n- Main change\n  Additional detail\n")

    def test_indented_developer_details_are_not_player_notes(self):
        changelog = (f"* `{self.last[:7]}` — Developer summary\n"
                     "  Additional developer detail\n"
                     "  * Internal: Another detail\n")
        self.assertEqual(changes.generate(self.middle, self.last, changelog), "")

    def test_note_delimiters_are_sanitized(self):
        changelog = (f"* `{self.last[:7]}` — Developer summary\n"
                     "  * Player: Before ~ after\n")
        self.assertEqual(changes.generate(self.middle, self.last, changelog),
                         f"{self.last[:7]}\n- Before - after\n")

    def test_side_branch_baseline_is_not_treated_as_first_parent(self):
        branch = subprocess.check_output(
            ["git", "-C", str(self.root), "branch", "--show-current"], text=True
        ).strip()
        subprocess.run(["git", "-C", str(self.root), "checkout", "-qb", "side", self.first],
                       check=True, env=self.env)
        side = self.commit("src/side.c", "side")
        subprocess.run(["git", "-C", str(self.root), "checkout", "-q", branch],
                       check=True, env=self.env)
        subprocess.run(["git", "-C", str(self.root), "merge", "--no-ff", "-qm", "merge", "side"],
                       check=True, env=self.env)
        merged = subprocess.check_output(
            ["git", "-C", str(self.root), "rev-parse", "HEAD"], text=True
        ).strip()
        with self.assertRaises(ValueError):
            changes.generate(side, merged, "")

    def test_oversized_note_is_rejected(self):
        changelog = f"* `{self.last[:7]}` — Developer summary\n  * Player: " + "x" * 4000 + "\n"
        with self.assertRaises(ValueError):
            changes.generate(self.middle, self.last, changelog)


if __name__ == "__main__":
    unittest.main()
