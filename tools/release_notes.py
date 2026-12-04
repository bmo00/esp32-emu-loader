#!/usr/bin/env python3
"""Prints the section of CHANGELOG.md for a version: the description of its release.

Usage: release_notes.py VERSION   (fails if CHANGELOG.md has no section for it)
A version with a suffix (1.2.0-beta1) uses the section of its base version (1.2.0) if it has none.
"""
import os
import re
import sys

version = sys.argv[1]
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
text = open(os.path.join(root, "CHANGELOG.md"), encoding="utf-8").read()
def section(v):
    return re.search(r"^## \[?" + re.escape(v) + r"\]?[^\n]*\n(.*?)(?=^## |\Z)", text, re.M | re.S)

match = section(version) or section(version.split("-")[0])
if not match or not match.group(1).strip():
    sys.exit(f"CHANGELOG.md has no section for {version}")
print(match.group(1).strip())
