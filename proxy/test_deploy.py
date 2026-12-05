import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class DeployScriptTest(unittest.TestCase):
    def run_deploy(self, fail_save=False, timeout=None, bootstrap=False, locked=False,
                   version="v1", previous=None, pending=False, fail_rollout=False, supported=None,
                   fail_generation=False, fail_stage=False, empty_generation=False):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            stub = root / "kubectl"
            log = root / "calls"
            stub.write_text('''#!/usr/bin/env python3
import json, os, sys
args = sys.argv[1:]
with open(os.environ["CALL_LOG"], "a") as fp:
    fp.write(json.dumps(args) + "\\n")
last = args[-1]
if last == "status": print("running")
elif last == "pause": print("paused")
elif last == "resume": print("resumed")
elif last == "cancel": print("cancelled")
elif last == "MHS_HANDOFF_DIR": print("/data/handoff")
elif last == "BUILD_VERSION": print(os.environ.get("PREVIOUS", ""))
elif last == "cat /data/handoff/deployed-version":
    print(os.environ.get("PREVIOUS", ""))
elif last == "cat /data/handoff/deployment-notes-supported":
    print(os.environ.get("SUPPORTED", "abcdef1"))
elif last == "test -f /data/handoff/deployment-note":
    sys.exit(0 if os.environ.get("PENDING") else 1)
elif "deployment-note.tmp" in last:
    with open(os.environ["CALL_LOG"], "a") as fp:
        fp.write(json.dumps(["STAGED_CONTENT", sys.stdin.read()]) + "\\n")
    if os.environ.get("FAIL_STAGE"):
        sys.exit(1)
elif "deployed-version.tmp" in last:
    with open(os.environ["CALL_LOG"], "a") as fp:
        fp.write(json.dumps(["RECORDED_VERSION", sys.stdin.read()]) + "\\n")
elif "deployed-release.tmp" in last:
    with open(os.environ["CALL_LOG"], "a") as fp:
        fp.write(json.dumps(["RECORDED_RELEASE", sys.stdin.read()]) + "\\n")
elif "rollout" in args and os.environ.get("FAIL_ROLLOUT"):
    sys.exit(1)
elif last == "mkdir /data/handoff/deploy.lock" and os.environ.get("LOCKED"):
    sys.exit(1)
elif last == "test -f /data/handoff/sessions" and os.environ.get("FAIL_SAVE"):
    sys.exit(1)
''')
            stub.chmod(0o755)
            python_stub = root / "python3"
            python_stub.write_text(f'''#!{sys.executable}
import os, sys
if len(sys.argv) > 1 and sys.argv[1].endswith("deployment-changes.py"):
    if os.environ.get("FAIL_GENERATION"):
        sys.exit(1)
    if not os.environ.get("EMPTY_GENERATION"):
        print("abcdef1\\n- Documented change")
else:
    os.execv({sys.executable!r}, [{sys.executable!r}, *sys.argv[1:]])
''')
            python_stub.chmod(0o755)
            env = os.environ.copy()
            env["PATH"] = str(root) + os.pathsep + env["PATH"]
            env["CALL_LOG"] = str(log)
            if fail_save:
                env["FAIL_SAVE"] = "1"
            if timeout is not None:
                env["MHS_HANDOFF_TIMEOUT"] = timeout
            if locked:
                env["LOCKED"] = "1"
            if previous:
                env["PREVIOUS"] = previous
            if pending:
                env["PENDING"] = "1"
            if fail_rollout:
                env["FAIL_ROLLOUT"] = "1"
            if supported is not None:
                env["SUPPORTED"] = supported
            if fail_generation:
                env["FAIL_GENERATION"] = "1"
            if fail_stage:
                env["FAIL_STAGE"] = "1"
            if empty_generation:
                env["EMPTY_GENERATION"] = "1"
            script = Path(__file__).resolve().parent.parent / "bin" / ("bootstrap-proxy.sh" if bootstrap else "deploy.sh")
            result = subprocess.run([str(script), version], env=env, text=True,
                                    stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            calls = [json.loads(line) for line in log.read_text().splitlines()] if log.exists() else []
            return result, calls

    def test_success_waits_for_save_before_rollout_and_resume(self):
        result, calls = self.run_deploy()
        self.assertEqual(result.returncode, 0, result.stderr)
        args = [" ".join(call) for call in calls]
        pause = next(i for i, value in enumerate(args) if value.endswith("proxy.py pause"))
        save = next(i for i, value in enumerate(args) if "test -f /data/handoff/sessions" in value)
        patch = next(i for i, value in enumerate(args) if " patch deployment moosehead " in value)
        rollout = next(i for i, value in enumerate(args) if " rollout status " in value)
        resume = next(i for i, value in enumerate(args) if value.endswith("proxy.py resume"))
        self.assertTrue(pause < save < patch < rollout < resume)

    def test_successful_rollout_stages_note_before_resuming(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567")
        self.assertEqual(result.returncode, 0, result.stderr)
        args = [" ".join(call) for call in calls]
        rollout = next(i for i, value in enumerate(args) if " rollout status " in value)
        stage = next(i for i, value in enumerate(args) if "deployment-note.tmp" in value)
        resume = next(i for i, value in enumerate(args) if value.endswith("proxy.py resume"))
        self.assertTrue(rollout < stage < resume)

    def test_staged_note_contains_generated_changes(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(["STAGED_CONTENT", "abcdef1\n- Documented change\n"], calls)

    def test_staging_command_writes_importable_payload(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567")
        self.assertEqual(result.returncode, 0, result.stderr)
        command = next(call[-1] for call in calls if "deployment-note.tmp" in call[-1])
        with tempfile.TemporaryDirectory() as directory:
            command = command.replace("/data/handoff", directory)
            staged = subprocess.run(["sh", "-c", command], input="abcdef1\n- Documented change\n",
                                    text=True, capture_output=True)
            self.assertEqual(staged.returncode, 0, staged.stderr)
            self.assertRegex((Path(directory) / "deployment-note").read_text(),
                             r"^abcdef1 [0-9]+\n- Documented change\n$")

    def test_missing_history_does_not_prevent_deployment(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567", fail_generation=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(any("deployed-version.tmp" in " ".join(call) for call in calls))

    def test_staging_failure_keeps_previous_baseline(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567", fail_stage=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(any("deployed-version.tmp" in " ".join(call) for call in calls))

    def test_internal_only_deployment_does_not_stage_a_note(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567", empty_generation=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(any("deployment-note.tmp" in " ".join(call) for call in calls))

    def test_internal_only_deployment_advances_the_baseline(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567", empty_generation=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(["RECORDED_VERSION", "abcdef1\n"], calls)

    def test_failed_rollout_does_not_stage_note(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567", fail_rollout=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(any("deployment-note.tmp" in " ".join(call) for call in calls))

    def test_older_image_is_not_given_an_unreadable_note(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567", supported="old")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(any("deployment-note.tmp" in " ".join(call) for call in calls))

    def test_successful_release_deployment_records_release_tag(self):
        result, calls = self.run_deploy(version="v1.2.3", previous="1234567")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(["RECORDED_RELEASE", "v1.2.3\n"], calls)

    def test_release_deployment_retains_sha_note_baseline(self):
        result, calls = self.run_deploy(version="v1.2.3", previous="1234567")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(any(call[-1] == "rm -f /data/handoff/deployed-version" for call in calls))

    def test_failed_release_rollout_does_not_record_release(self):
        result, calls = self.run_deploy(version="v1.2.3", fail_rollout=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(any(call[0] == "RECORDED_RELEASE" for call in calls))

    def test_successful_non_sha_deployment_clears_old_baseline(self):
        result, calls = self.run_deploy(version="local")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertTrue(any(call[-1] == "rm -f /data/handoff/deployed-version" for call in calls))

    def test_pending_note_also_blocks_non_sha_deployments(self):
        result, calls = self.run_deploy(version="local", pending=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(any(value.endswith("proxy.py pause") for value in map(" ".join, calls)))

    def test_pending_note_prevents_replacement(self):
        result, calls = self.run_deploy(version="abcdef1", previous="1234567", pending=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(any(value.endswith("proxy.py pause") for value in map(" ".join, calls)))

    def test_failed_save_cancels_without_updating_image(self):
        result, calls = self.run_deploy(fail_save=True)
        self.assertNotEqual(result.returncode, 0)
        args = [" ".join(call) for call in calls]
        self.assertTrue(any(value.endswith("proxy.py cancel") for value in args))
        self.assertFalse(any(" patch deployment " in value for value in args))

    def test_invalid_timeout_does_not_pause_connections(self):
        result, calls = self.run_deploy(timeout="bad")
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(calls, [])

    def test_bootstrap_switches_traffic_after_game_is_ready(self):
        result, calls = self.run_deploy(bootstrap=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        args = [" ".join(call) for call in calls]
        ready = next(i for i, value in enumerate(args) if " rollout status deployment/moosehead " in value)
        switch = next(i for i, value in enumerate(args) if " patch service moosehead-game " in value)
        self.assertLess(ready, switch)

    def test_concurrent_deployment_is_rejected_before_pausing(self):
        result, calls = self.run_deploy(locked=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(any("proxy.py pause" in " ".join(call) for call in calls))
