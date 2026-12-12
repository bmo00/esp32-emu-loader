#!/usr/bin/env python3
"""Prints the section of CHANGELOG.md for a version: the description of its release.

Usage: release_notes.py VERSION [--dated]

A version with a suffix (1.2.0-beta1) uses the section of its base version (1.2.0) when it has none
of its own. Fails when CHANGELOG.md has no section for it and, with --dated, when the heading of the
section of a version without a suffix has no date ("## [1.2.0] - 2026-01-31"; not "Unreleased").
"""

import argparse
import re
import sys
from pathlib import Path

CHANGELOG = Path(__file__).resolve().parent.parent / "CHANGELOG.md"


def section(text: str, version: str) -> str:
    """Returns the body of the section "## [version]" of a changelog, or an empty text."""
    # the version whole: 1.1 is not the start of 1.1.0, nor 1.1.1 of 1.1.10
    pattern = r"^## \[?" + re.escape(version) + r"\]?(?![\w.-])[^\n]*\n(.*?)(?=^## |\Z)"
    match = re.search(pattern, text, re.MULTILINE | re.DOTALL)
    return match.group(1).strip() if match else ""


def date(text: str, version: str) -> str:
    """Returns the date in the heading of the section of a version (YYYY-MM-DD), or an empty text."""
    pattern = r"^## \[?" + re.escape(version) + r"\]? - (\d{4}-\d{2}-\d{2})\s*$"
    match = re.search(pattern, text, re.MULTILINE)
    return match.group(1) if match else ""


def main() -> None:
    """Prints the notes of the version given on the command line."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("version", help="version, such as 1.0.0 or 1.1.0-beta1")
    parser.add_argument("--dated", action="store_true", help="fail if the section has no date")
    args = parser.parse_args()
    version = args.version
    text = CHANGELOG.read_text(encoding="utf-8")
    notes = section(text, version) or section(text, version.split("-")[0])
    if not notes:
        sys.exit(f"CHANGELOG.md has no section for {version}")
    if args.dated and "-" not in version and not date(text, version):
        sys.exit(f"the section of {version} in CHANGELOG.md has no date (## [{version}] - YYYY-MM-DD)")
    print(notes)


if __name__ == "__main__":
    main()
