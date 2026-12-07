#!/usr/bin/env python3
"""Prints the section of CHANGELOG.md for a version: the description of its release.

Usage: release_notes.py VERSION

A version with a suffix (1.2.0-beta1) uses the section of its base version (1.2.0) when it has none
of its own. Fails when CHANGELOG.md has no section for it.
"""

import argparse
import re
import sys
from pathlib import Path

CHANGELOG = Path(__file__).resolve().parent.parent / "CHANGELOG.md"


def section(text: str, version: str) -> str:
    """Returns the body of the section "## [version]" of a changelog, or an empty text."""
    pattern = r"^## \[?" + re.escape(version) + r"\]?[^\n]*\n(.*?)(?=^## |\Z)"
    match = re.search(pattern, text, re.MULTILINE | re.DOTALL)
    return match.group(1).strip() if match else ""


def main() -> None:
    """Prints the notes of the version given on the command line."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("version", help="version, such as 1.0.0 or 1.1.0-beta1")
    version = parser.parse_args().version
    text = CHANGELOG.read_text(encoding="utf-8")
    notes = section(text, version) or section(text, version.split("-")[0])
    if not notes:
        sys.exit(f"CHANGELOG.md has no section for {version}")
    print(notes)


if __name__ == "__main__":
    main()
