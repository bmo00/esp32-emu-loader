#!/usr/bin/env python3
"""Checks the sizes of the loader after a build against tools/size_budget.json.

It writes a table (also to the job summary in GitHub Actions) with the binary, the static RAM (in all,
in the menu and without Bluetooth) and the IRAM, compared with the limits, with the sizes of main
(--baseline, a file written by --save) and with the binary of the latest release on GitHub. It fails
when a limit is passed and warns when the binary grew more than 2 % since the release.

Usage: check_sizes.py [--build DIR] [--label TEXT] [--no-limits] [--baseline FILE] [--save FILE]
                      [--report FILE]
  (from the repository, after idf.py build, with ESP-IDF in the environment)
  --build DIR       build folder (default build; build-nopsram for tools/build_nopsram.sh)
  --label TEXT      which build this is, for the title of the table
  --no-limits       only the table: a test build is not held to the limits
  --baseline FILE   sizes to compare with (what --save wrote for main)
  --save FILE       writes the sizes as JSON
  --report FILE     writes the table as Markdown too (for the comment on a pull request)
"""

from __future__ import annotations  # type hints of Python 3.10 in the Python 3.8 of ESP-IDF 4.4

import argparse
import json
import os
import re
import subprocess
import sys
import urllib.request
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUDGET = ROOT / "tools" / "size_budget.json"
DEFAULT_REPO = "bmo00/esp32-emu-loader"
GROWTH_WARNING = 1.02  # a binary 2 % bigger than in the latest release


@dataclass
class App:
    """An app built by the project, and how its asset is named in the releases."""

    name: str
    map_file: Path
    bin_file: Path
    asset_prefix: str  # followed by the version: loader-1.0.0.bin


def apps(build: Path) -> list[App]:
    """Returns the apps of a build folder."""
    return [App("loader", build / "esp32-emu-loader.map", build / "esp32-emu-loader.bin", "loader-")]


def memory(map_file: Path) -> tuple[int, int]:
    """Returns the static RAM and the IRAM used, in bytes (idf_size.py of ESP-IDF)."""
    idf_size = Path(os.environ["IDF_PATH"], "tools", "idf_size.py")
    out = subprocess.run(
        [sys.executable, str(idf_size), "--json", str(map_file)], capture_output=True, text=True, check=True
    )
    sizes = json.loads(out.stdout)
    return sizes["used_dram"], sizes["used_iram"]


def given_back(map_file: Path) -> tuple[int, int]:
    """Returns the static RAM the menu gives to the heap: the WiFi code, and the Bluetooth libraries.

    The WiFi code is grouped by main/linker.lf (main/netmem.cpp); the libraries of the Bluetooth
    controller and host are given back where Bluetooth does not start.
    """
    text = map_file.read_text()
    symbols = {
        name: int(address, 16)
        for address, name in re.findall(
            r"(0x[0-9a-f]+)\s+_(loader_\w+|loaderbt_\w+|bt_\w+?) = ABSOLUTE", text
        )
    }

    def total(prefix: str) -> int:
        areas = {
            name[: -len("_start")] for name in symbols if name.startswith(prefix) and name.endswith("_start")
        }
        return sum(symbols[a + "_end"] - symbols[a + "_start"] for a in areas if a + "_end" in symbols)

    return total("loader_"), total("bt_") + total("loaderbt_")


def latest_release() -> tuple[str, dict[str, int]]:
    """Returns the tag and the asset sizes of the latest release; ("", {}) if it cannot be read."""
    repo = os.environ.get("GITHUB_REPOSITORY", DEFAULT_REPO)
    try:
        with urllib.request.urlopen(f"https://api.github.com/repos/{repo}/releases/latest", timeout=20) as r:
            data = json.load(r)
    except (OSError, ValueError) as e:  # no network, or not the expected answer
        print(f"latest release not read: {e}", file=sys.stderr)
        return "", {}
    return data.get("tag_name", ""), {a["name"]: a["size"] for a in data.get("assets", [])}


def released_size(app: App, assets: dict[str, int]) -> int | None:
    """Returns the size of the app in the latest release: the asset <prefix><version>.bin."""
    prefix = app.asset_prefix
    return next(
        (
            size
            for name, size in assets.items()
            if name.startswith(prefix)
            and name[len(prefix) : len(prefix) + 1].isdigit()
            and name.endswith(".bin")
        ),
        None,
    )


def measure(app: App) -> dict[str, int]:
    """Returns the sizes of a built app, in bytes."""
    dram, iram = memory(app.map_file)
    net, bluetooth = given_back(app.map_file)
    return {
        "bin": app.bin_file.stat().st_size,
        "dram": dram,
        "menu": dram - net,
        "no_bt": dram - net - bluetooth,
        "iram": iram,
        "net_given_back": net,
    }


def problems(
    app: App, sizes: dict[str, int], limits: dict[str, int], tag: str, before: int | None
) -> tuple[list[str], list[str]]:
    """Returns the errors (a limit passed) and the warnings (growth since the release) of an app."""
    errors, warnings = [], []
    if sizes["net_given_back"] < limits["net_given_back"]:
        errors.append(
            f"{app.name}: the menu gives {sizes['net_given_back']} bytes of the WiFi code back, "
            f"expected {limits['net_given_back']} (main/linker.lf)"
        )
    for key, what in (("bin", "binary"), ("dram", "static RAM"), ("iram", "IRAM")):
        if sizes[key] > limits[key]:
            errors.append(f"{app.name}: {what} {sizes[key]} bytes, limit {limits[key]}")
    if before and sizes["bin"] > before * GROWTH_WARNING:
        warnings.append(f"{app.name}: binary grew {sizes['bin'] - before} bytes since {tag}")
    return errors, warnings


def table(
    sizes: dict[str, int], limits: dict[str, int] | None, main: dict[str, int], tag: str, before: int | None
) -> list[str]:
    """Returns the Markdown table of the sizes of an app: one row for each size."""

    def change(now: int, then: int | None) -> str:
        if not then:
            return "-"
        return "=" if now == then else f"{now - then:+,d}"

    def row(name: str, key: str, released: int | None = None) -> str:
        limit = limits.get(key) if limits else None
        used = f"{limit:,d} ({100 * sizes[key] / limit:.0f} %)" if limit else "-"
        return f"| {name} | {sizes[key]:,d} | {used} | {change(sizes[key], main.get(key))} | {change(sizes[key], released)} |"

    return [
        f"| bytes | now | limit (used) | since main | since {tag or 'the release'} |",
        "|---|--:|--:|--:|--:|",
        row("binary", "bin", before),
        row("static RAM", "dram"),
        row("static RAM in the menu", "menu"),
        row("... and without Bluetooth", "no_bt"),
        row("IRAM", "iram"),
    ]


def main() -> int:
    """Prints the table; returns 1 if a limit is passed."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("--build", default="build", help="build folder (default: build)")
    parser.add_argument("--label", default="", help="which build this is")
    parser.add_argument("--no-limits", action="store_true", help="do not check the limits")
    parser.add_argument("--baseline", help="JSON file with the sizes to compare with")
    parser.add_argument("--save", help="write the sizes to this JSON file")
    parser.add_argument("--report", help="write the table to this Markdown file too")
    args = parser.parse_args()

    budget = json.loads(BUDGET.read_text())
    baseline = {}
    if args.baseline and Path(args.baseline).is_file():
        baseline = json.loads(Path(args.baseline).read_text())
    tag, assets = latest_release()
    lines, errors, warnings, saved = (
        [f"### Sizes{' (' + args.label + ')' if args.label else ''}", ""],
        [],
        [],
        {},
    )
    for app in apps(ROOT / args.build):
        sizes = measure(app)
        saved[app.name] = sizes
        before = released_size(app, assets)
        limits = None if args.no_limits else budget[app.name]
        if limits:
            app_errors, app_warnings = problems(app, sizes, limits, tag, before)
            errors += app_errors
            warnings += app_warnings
        lines += [*table(sizes, limits, baseline.get(app.name, {}), tag, before), ""]
    if not baseline:
        lines += ["No sizes of main to compare with yet.", ""]
    lines += [f"- error: {e}" for e in errors] + [f"- warning: {w}" for w in warnings]
    report = "\n".join(lines)
    print(report)
    for file in (os.environ.get("GITHUB_STEP_SUMMARY"), args.report):
        if file:
            with Path(file).open("a") as f:
                f.write(report + "\n")
    if args.save:
        Path(args.save).write_text(json.dumps(saved, indent=1) + "\n")
    for warning in warnings:
        print(f"::warning::{warning}")
    for error in errors:
        print(f"::error::{error}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
