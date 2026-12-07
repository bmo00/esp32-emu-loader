#!/usr/bin/env python3
"""Checks the sizes of the loader after a build against tools/size_budget.json.

It writes a table (also to the job summary in GitHub Actions) with the binary, the static RAM (in all,
in the menu and without Bluetooth) and the IRAM, compared with the limits and with the binary of the
latest release on GitHub. It fails when a limit is passed and warns when the binary grew more than
2 % since the release.

Usage: check_sizes.py   (from the repository, after idf.py build, with ESP-IDF in the environment)
"""

from __future__ import annotations  # type hints of Python 3.10 in the Python 3.8 of ESP-IDF 4.4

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


APPS = [App("loader", ROOT / "build/esp32-emu-loader.map", ROOT / "build/esp32-emu-loader.bin", "loader-")]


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


def check(app: App, limits: dict[str, int], tag: str, before: int | None) -> tuple[str, list[str], list[str]]:
    """Returns the row of the table for an app, and the errors and warnings found."""
    size = app.bin_file.stat().st_size
    dram, iram = memory(app.map_file)
    net, bluetooth = given_back(app.map_file)
    change = f"{size - before:+d}" if before else "-"
    row = (
        f"| {app.name} | {size} | {limits['bin']} | {change} | {dram} | {limits['dram']} | {dram - net} "
        f"| {dram - net - bluetooth} | {iram} | {limits['iram']} |"
    )
    errors, warnings = [], []
    if net < limits["net_given_back"]:
        errors.append(
            f"{app.name}: the menu gives {net} bytes of the WiFi code back, "
            f"expected {limits['net_given_back']} (main/linker.lf)"
        )
    if size > limits["bin"]:
        errors.append(f"{app.name}: binary {size} bytes, limit {limits['bin']}")
    if dram > limits["dram"]:
        errors.append(f"{app.name}: static RAM {dram} bytes, limit {limits['dram']}")
    if iram > limits["iram"]:
        errors.append(f"{app.name}: IRAM {iram} bytes, limit {limits['iram']}")
    if before and size > before * GROWTH_WARNING:
        warnings.append(f"{app.name}: binary grew {size - before} bytes since {tag}")
    return row, errors, warnings


def main() -> int:
    """Prints the table; returns 1 if a limit is passed."""
    budget = json.loads(BUDGET.read_text())
    tag, assets = latest_release()
    rows, errors, warnings = [], [], []
    for app in APPS:
        row, app_errors, app_warnings = check(app, budget[app.name], tag, released_size(app, assets))
        rows.append(row)
        errors += app_errors
        warnings += app_warnings
    header = (
        f"| app | binary | limit | since {tag or 'release'} | static RAM | limit | in the menu "
        "| without Bluetooth | IRAM | limit |"
    )
    lines = ["### Sizes", "", header, "|---|---|---|---|---|---|---|---|---|---|", *rows, ""]
    lines += [f"- error: {e}" for e in errors] + [f"- warning: {w}" for w in warnings]
    report = "\n".join(lines)
    print(report)
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with Path(summary).open("a") as f:
            f.write(report + "\n")
    for warning in warnings:
        print(f"::warning::{warning}")
    for error in errors:
        print(f"::error::{error}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
