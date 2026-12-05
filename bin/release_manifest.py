#!/usr/bin/env python3
"""Build deterministic release metadata from pull request descriptions."""

import re

PLAYER_HEADING = re.compile(r"^#\s+Change note\s*$", re.IGNORECASE)
HEADING = re.compile(r"^#\s+")


def player_section(body):
    """Return the optional player section, rejecting ambiguous or empty sections."""
    sections = []
    current = None
    fence = None
    for line in (body or "").splitlines():
        stripped = line.lstrip()
        marker = re.match(r"^(`{3,}|~{3,})", stripped)
        if marker:
            token = marker.group(1)
            if fence is None:
                fence = token
            elif token[0] == fence[0] and len(token) >= len(fence):
                fence = None
            if current is not None:
                current.append(line)
            continue
        if fence is None and PLAYER_HEADING.fullmatch(line):
            current = []
            sections.append(current)
        elif fence is None and HEADING.match(line):
            current = None
        elif current is not None:
            current.append(line)
    if len(sections) > 1:
        raise ValueError("PR description contains more than one Change note section")
    if not sections:
        return None
    text = "\n".join(sections[0]).strip()
    if not text:
        raise ValueError("PR description contains an empty Change note section")
    return text


def make_manifest(tag, commit, previous_tag, pull_requests):
    """Snapshot player text in the supplied release order."""
    if not tag or not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ValueError("A release tag and full lowercase commit SHA are required")
    seen = set()
    entries = []
    for pr in pull_requests:
        number = pr["number"]
        if not isinstance(number, int) or isinstance(number, bool) or number <= 0:
            raise ValueError("Invalid pull request number")
        if number in seen:
            raise ValueError(f"Duplicate pull request #{number}")
        seen.add(number)
        player = player_section(pr.get("body"))
        if player is not None:
            entries.append({"number": number, "player": player})
    return {"schema": 1, "tag": tag, "commit": commit,
            "previous_tag": previous_tag, "changes": entries}


def main():
    """Validate the player section of a GitHub pull request event."""
    import json
    import os
    import sys

    try:
        with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as event_file:
            event = json.load(event_file)
        player_section(event["pull_request"].get("body"))
    except (KeyError, OSError, ValueError) as exc:
        print(f"Invalid player section: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
