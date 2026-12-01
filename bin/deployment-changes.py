#!/usr/bin/env python3
"""Prepare player-facing changelog entries between deployed Git revisions."""

import argparse
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
ENTRY = re.compile(r"^\* `([0-9a-f]{7,40})`\s*[—-]\s*.+$")
PLAYER_ENTRY = re.compile(r"^  \* Player:\s*(\S.*)$")
MAX_TEXT_BYTES = 3500


def git(*args):
    return subprocess.run(
        ["git", "-C", str(ROOT), *args], check=True, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
    ).stdout.strip()


def generate(previous, target, changelog):
    previous_commit = git("rev-parse", "--verify", previous + "^{commit}")
    target_commit = git("rev-parse", "--verify", target + "^{commit}")
    if previous_commit == target_commit:
        return ""
    ancestry = subprocess.run(
        ["git", "-C", str(ROOT), "merge-base", "--is-ancestor", previous_commit, target_commit],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
    )
    if ancestry.returncode == 1:
        rollback = subprocess.run(
            ["git", "-C", str(ROOT), "merge-base", "--is-ancestor", target_commit, previous_commit],
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
        )
        if rollback.returncode == 0:
            if target_commit not in git("rev-list", "--first-parent", previous_commit).splitlines():
                raise ValueError("The rollback target is not in first-parent history")
            return ""
        raise ValueError("The deployed and target versions do not share a linear history")
    if ancestry.returncode != 0:
        raise ValueError("Could not compare deployment versions")
    if previous_commit not in git("rev-list", "--first-parent", target_commit).splitlines():
        raise ValueError("The previously deployed version is not in first-parent history")
    revisions = git("rev-list", "--first-parent", "--reverse", previous_commit + ".." + target_commit).splitlines()
    entries = {}
    current = None
    player_entry = None
    for line in changelog.splitlines():
        match = ENTRY.match(line)
        if match:
            revision = match.group(1)
            matches = [commit for commit in revisions if commit.startswith(revision)]
            if len(matches) > 1:
                raise ValueError(f"Ambiguous changelog version: {revision}")
            current = matches[0] if matches else None
            player_entry = None
            continue
        if not line.strip():
            player_entry = None
            continue
        if not line[0].isspace():
            current = None
            player_entry = None
            continue
        match = PLAYER_ENTRY.match(line)
        if current and match:
            entries.setdefault(current, []).append(match.group(1))
            player_entry = entries[current]
        elif current and player_entry and line.startswith("    ") and line.strip():
            player_entry[-1] += "\n  " + line.strip()
        else:
            player_entry = None
    lines = [f"- {description}" for revision in revisions for description in entries.get(revision, [])]
    if not lines:
        return ""
    text = "\n".join(lines).replace("~", "-") + "\n"
    if len(text.encode("utf-8")) > MAX_TEXT_BYTES or len(text.encode("utf-8")) + text.count("\n") >= 4608:
        raise ValueError("Deployment changes exceed the note size limit; split or shorten the changelog entries")
    return target_commit[:7] + "\n" + text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("previous")
    parser.add_argument("target")
    parser.add_argument("--changelog", type=Path, default=ROOT / "CHANGELOG.md")
    args = parser.parse_args()
    try:
        sys.stdout.write(generate(args.previous, args.target, args.changelog.read_text()))
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        detail = exc.stderr.strip() if isinstance(exc, subprocess.CalledProcessError) and exc.stderr else str(exc)
        print(f"Could not prepare deployment changes: {detail}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
