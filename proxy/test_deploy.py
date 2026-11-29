import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class DeployScriptTest(unittest.TestCase):
    def run_deploy(self, fail_save=False, timeout=None, bootstrap=False, locked=False):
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
elif last == "mkdir /data/handoff/deploy.lock" and os.environ.get("LOCKED"):
    sys.exit(1)
elif last == "test -f /data/handoff/sessions" and os.environ.get("FAIL_SAVE"):
    sys.exit(1)
''')
            stub.chmod(0o755)
            env = os.environ.copy()
            env["PATH"] = str(root) + os.pathsep + env["PATH"]
            env["CALL_LOG"] = str(log)
            if fail_save:
                env["FAIL_SAVE"] = "1"
            if timeout is not None:
                env["MHS_HANDOFF_TIMEOUT"] = timeout
            if locked:
                env["LOCKED"] = "1"
            script = Path(__file__).resolve().parent.parent / "bin" / ("bootstrap-proxy.sh" if bootstrap else "deploy.sh")
            result = subprocess.run([str(script), "v1"], env=env, text=True,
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
