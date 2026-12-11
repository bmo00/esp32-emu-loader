#!/usr/bin/env python3
"""Decides what a run of CI has to do, from the files that changed and from version.txt.

The jobs of .github/workflows/ci.yml read the answers (firmware, tests, web: true or false), so a
change of the docs alone does not build the firmware, and one of the web installer alone does not run
the PC tests. A change of the workflows, or a run started by hand, runs everything.

It also says what merging does to the releases: a version.txt that differs from the one on main is
published as a release when it reaches main (.github/workflows/release.yml), so its section of
CHANGELOG.md has to be there, with its date before a pull request to main can be merged.

Usage: ci_plan.py [--base REF] [--all] [--skip REASON] [--to-main]
  --base REF      what the changes are compared with (default origin/main); "A..B" for a push to main
  --all           run everything, whatever changed
  --skip REASON   run nothing (a push already checked by its pull request)
  --to-main       the changes are going to main (a pull request to it): a release without a date in
                  the changelog is an error instead of a warning
Writes the answers to $GITHUB_OUTPUT and a table to $GITHUB_STEP_SUMMARY when they are set.
"""

import argparse
import fnmatch
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import release_notes  # noqa: E402  (tools/ is not a package)

# what each part of CI depends on; ** also matches the folders below
EVERYTHING = [".github/**"]
PARTS = {
    "firmware": [
        "main/**",
        "bootloader_components/**",
        "compat/**",
        "patches/**",
        "CMakeLists.txt",
        "sdkconfig.defaults",
        "partitions.csv",
        "version.txt",
        "tools/get_components.sh",
        "tools/make_assets.js",
        "tools/check_sizes.py",
        "tools/size_budget.json",
        "tools/package_release.sh",
        "tools/build_nopsram.sh",
        "tools/test_nopsram.c",
        "tools/loader.ini.example",
    ],
    "tests": [
        "main/**",
        "tests/**",
        "tools/*.py",
        "tools/firmware.db",
        "tools/loader.ini.example",
        "tools/size_budget.json",
        "CHANGELOG.md",
        "version.txt",
    ],
    "web": [
        "main/net/page.html",
        "web/**",
        "tools/web_preview.js",
        "tools/installer_preview.js",
        "tools/package.json",
        "version.txt",
    ],
}


def git(*args: str) -> str:
    """Returns the output of a git command run in the repository."""
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, check=True).stdout


def changed_files(base: str) -> list[str]:
    """Returns the files that differ from `base`: since the branch left it, or between A..B."""
    span = base if ".." in base else f"{base}...HEAD"
    return [line for line in git("diff", "--name-only", span).splitlines() if line]


def matches(file: str, patterns: list[str]) -> bool:
    """Tells if a file is one of the patterns (fnmatch: * also crosses folders)."""
    return any(fnmatch.fnmatch(file, p.replace("/**", "/*")) for p in patterns)


def plan(files: list[str]) -> dict[str, bool]:
    """Returns which parts of CI the changed files ask for."""
    everything = any(matches(f, EVERYTHING) for f in files)
    return {part: everything or any(matches(f, patterns) for f in files) for part, patterns in PARTS.items()}


def version_at(ref: str) -> str:
    """Returns version.txt as it is at a git reference; empty if it cannot be read."""
    try:
        return git("show", f"{ref}:version.txt").strip()
    except subprocess.CalledProcessError:
        return ""


def tag_exists(tag: str) -> bool:
    """Tells if the repository this was cloned from has that tag."""
    try:
        return bool(git("ls-remote", "--tags", "origin", f"refs/tags/{tag}").strip())
    except subprocess.CalledProcessError:
        return False


def release_check(
    version: str, before: str, to_main: bool, released: bool
) -> tuple[str, list[str], list[str]]:
    """Returns what merging does to the releases, with the errors and warnings about it."""
    errors, warnings = [], []
    if not re.fullmatch(r"\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?", version):
        return "", [f"version.txt must hold x.y.z or x.y.z-suffix, not '{version}'"], []
    if version == before:
        return f"No release: version.txt stays at {version}.", errors, warnings
    if released:
        errors.append(f"version.txt holds {version}, which is already released (tag v{version})")
    text = release_notes.CHANGELOG.read_text(encoding="utf-8")
    base_version = version.split("-", maxsplit=1)[0]
    if not (release_notes.section(text, version) or release_notes.section(text, base_version)):
        errors.append(f"CHANGELOG.md has no section for {version}")
    elif "-" not in version and not release_notes.date(text, version):
        message = f"the section of {version} in CHANGELOG.md has no date yet (## [{version}] - YYYY-MM-DD)"
        (errors if to_main else warnings).append(message)
    note = f"**Release v{version}** is published when this reaches `main` (version.txt: {before or 'none'} -> {version})."
    return note, errors, warnings


def list_check(before: str, now: str) -> list[str]:
    """Returns the errors of a list of known images that changed: its revision must be newer.

    The WiFi mode of the loader only takes a list whose revision is newer than the one it has
    (tools/make_db.py raises it when it changes the list; make_db.py revision after an edit by hand).
    """
    if not before or before == now:
        return []

    def split(text: str) -> tuple[int, list[str]]:
        match = re.match(r"# esp32-emu-loader firmware\.db format \d+ revision (\d+)", text)
        return (int(match.group(1)) if match else 0), text.rstrip("\n").split("\n")[1:]

    old_revision, old_lines = split(before)
    new_revision, new_lines = split(now)
    if new_revision == 0:
        return ["tools/firmware.db has no header with its revision"]
    if old_lines != new_lines and new_revision <= old_revision:
        return [
            f"tools/firmware.db changed but its revision did not go up ({new_revision}): make_db.py revision"
        ]
    return []


def main() -> int:
    """Writes the plan; returns 1 when the release it announces could not be made."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("--base", default="origin/main", help="reference the changes are compared with")
    parser.add_argument("--all", action="store_true", help="run everything")
    parser.add_argument("--skip", default="", metavar="REASON", help="run nothing, and why")
    parser.add_argument("--to-main", action="store_true", help="the changes are going to main")
    args = parser.parse_args()

    files = changed_files(args.base)
    parts = plan(files)
    if args.all:
        parts = dict.fromkeys(parts, True)
    if args.skip:
        parts = dict.fromkeys(parts, False)
    version = (ROOT / "version.txt").read_text().strip()
    before = version_at(args.base.split("..")[0])
    note, errors, warnings = release_check(version, before, args.to_main, tag_exists(f"v{version}"))
    if "tools/firmware.db" in files:
        try:
            old_list = git("show", f"{args.base.split('..')[0]}:tools/firmware.db")
        except subprocess.CalledProcessError:
            old_list = ""
        errors += list_check(old_list, (ROOT / "tools" / "firmware.db").read_text(encoding="utf-8"))
    if args.skip:
        errors, warnings = [], []

    lines = ["### Plan", ""]
    if args.skip:
        lines += [f"Nothing to do here: {args.skip}.", ""]
    else:
        lines += ["| part | runs |", "|---|---|"]
        lines += [
            f"| {part} | {'yes' if wanted else 'no, nothing of it changed'} |"
            for part, wanted in parts.items()
        ]
        lines += ["", f"{len(files)} files changed against `{args.base}`.", "", note]
        lines += [f"- error: {e}" for e in errors] + [f"- warning: {w}" for w in warnings]
    report = "\n".join(lines)
    print(report)
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with Path(os.environ["GITHUB_STEP_SUMMARY"]).open("a") as f:
            f.write(report + "\n")
    if os.environ.get("GITHUB_OUTPUT"):
        with Path(os.environ["GITHUB_OUTPUT"]).open("a") as f:
            f.writelines(f"{part}={'true' if wanted else 'false'}\n" for part, wanted in parts.items())
            f.write(f"version={version}\n")
            f.write(f"release={'true' if version != before and not errors else 'false'}\n")
            f.write(f"note={note}\n")
    for warning in warnings:
        print(f"::warning::{warning}")
    for error in errors:
        print(f"::error::{error}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
