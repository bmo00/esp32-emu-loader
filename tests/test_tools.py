"""Tests of the tools the workflows depend on (run by tests/run.sh; only the standard library).

What is checked: the release notes and their date, the plan of CI (which parts a change asks for and
what it does to the releases), the size table and its limits, and that the files generated from
others (the fingerprint table, the default loader.ini) are the ones the tools write now.
"""

import hashlib
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import check_sizes  # noqa: E402  (tools/ is not a package)
import ci_plan  # noqa: E402
import make_db  # noqa: E402
import make_ini  # noqa: E402
import pages_site  # noqa: E402
import release_notes  # noqa: E402

CHANGELOG = """# Changelog

## [1.2.0] - Unreleased

### Added

- Something new.

## [1.1.0] - 2026-12-11

Less memory.

## 1.0.0 - 2026-12-01

First.
"""

MAP = """
                0x3ffb1000                _loader_net_bss_start = ABSOLUTE (.)
                0x3ffb5000                _loader_net_bss_end = ABSOLUTE (.)
                0x3ffb6000                _bt_bss_start = ABSOLUTE (.)
                0x3ffb6800                _bt_bss_end = ABSOLUTE (.)
                0x3ffb7000                _loaderbt_data_start = ABSOLUTE (.)
                0x3ffb7100                _loaderbt_data_end = ABSOLUTE (.)
"""


class ReleaseNotes(unittest.TestCase):
    """The section of a version in the changelog, and the date of its heading."""

    def test_section(self) -> None:
        """A section ends where the next one starts, with or without brackets in its heading."""
        self.assertEqual(release_notes.section(CHANGELOG, "1.1.0"), "Less memory.")
        self.assertEqual(release_notes.section(CHANGELOG, "1.0.0"), "First.")
        self.assertIn("Something new", release_notes.section(CHANGELOG, "1.2.0"))
        self.assertEqual(release_notes.section(CHANGELOG, "1.3.0"), "")
        self.assertEqual(release_notes.section(CHANGELOG, "1.1"), "")

    def test_date(self) -> None:
        """Unreleased is not a date."""
        self.assertEqual(release_notes.date(CHANGELOG, "1.1.0"), "2026-12-11")
        self.assertEqual(release_notes.date(CHANGELOG, "1.0.0"), "2026-12-01")
        self.assertEqual(release_notes.date(CHANGELOG, "1.2.0"), "")

    def test_this_version(self) -> None:
        """The changelog of the repository has a section for version.txt."""
        version = (ROOT / "version.txt").read_text().strip()
        text = release_notes.CHANGELOG.read_text(encoding="utf-8")
        self.assertTrue(
            release_notes.section(text, version) or release_notes.section(text, version.split("-")[0])
        )


class Plan(unittest.TestCase):
    """What a change makes CI do."""

    def test_parts(self) -> None:
        """Each part runs for its files; the workflows run them all; the docs run none."""
        self.assertEqual(
            ci_plan.plan(["README.md", "docs/en/menu.md", "docs/images/menu.png"]),
            {"firmware": False, "tests": False, "web": False},
        )
        self.assertEqual(ci_plan.plan(["web/app.js"]), {"firmware": False, "tests": False, "web": True})
        self.assertEqual(ci_plan.plan(["main/net/wifi.cpp"]), {"firmware": True, "tests": True, "web": False})
        self.assertEqual(ci_plan.plan(["main/net/page.html"]), {"firmware": True, "tests": True, "web": True})
        self.assertEqual(ci_plan.plan(["tools/make_db.py"]), {"firmware": False, "tests": True, "web": False})
        self.assertEqual(ci_plan.plan(["patches/fabgl-x.patch"])["firmware"], True)
        self.assertEqual(set(ci_plan.plan([".github/workflows/ci.yml"]).values()), {True})
        self.assertEqual(set(ci_plan.plan([]).values()), {False})

    def release(self, version: str, before: str, to_main: bool = True, released: bool = False) -> tuple:
        """Runs the release check against the changelog of these tests."""
        with mock.patch.object(release_notes.CHANGELOG.__class__, "read_text", return_value=CHANGELOG):
            return ci_plan.release_check(version, before, to_main, released)

    def test_release(self) -> None:
        """A new version.txt announces a release, and needs its dated section before main."""
        note, errors, warnings = self.release("1.1.0", "1.1.0")
        self.assertIn("No release", note)
        self.assertEqual((errors, warnings), ([], []))

        note, errors, warnings = self.release("1.1.0", "1.0.0")
        self.assertIn("Release v1.1.0", note)
        self.assertEqual((errors, warnings), ([], []))

        _, errors, warnings = self.release("1.2.0", "1.1.0")
        self.assertEqual(len(errors), 1)
        self.assertIn("no date", errors[0])
        _, errors, warnings = self.release("1.2.0", "1.1.0", to_main=False)
        self.assertEqual((len(errors), len(warnings)), (0, 1))

        # a test version takes the section of its base version, dated or not
        _, errors, warnings = self.release("1.2.0-beta1", "1.1.0")
        self.assertEqual((errors, warnings), ([], []))

        _, errors, _ = self.release("1.3.0", "1.1.0")
        self.assertIn("no section", errors[0])
        _, errors, _ = self.release("1.1.0", "1.0.0", released=True)
        self.assertIn("already released", errors[0])
        _, errors, _ = self.release("1.1", "1.0.0")
        self.assertIn("x.y.z", errors[0])


class KnownImages(unittest.TestCase):
    """The list of known images: its header, its revision, and what is published with it."""

    HEAD = "# esp32-emu-loader firmware.db format 1 revision {}\n# columns\n"
    LINE = "{},espectrum,1.4.15,official,github,release,20260301,db9+rstbutton,ok\n".format("a" * 64)

    def test_header(self) -> None:
        """The first line of the list of the repository says its format and revision."""
        form, revision = make_db.header(make_db.LIST.read_text(encoding="utf-8"))
        self.assertEqual(form, make_db.FORMAT)
        self.assertRegex(str(revision), r"^20\d{8}$")

    def test_next_revision(self) -> None:
        """Today with 01, or the next one of the same day."""
        self.assertEqual(make_db.next_revision(2026121101, "20261212"), 2026121201)
        self.assertEqual(make_db.next_revision(2026121201, "20261212"), 2026121202)
        self.assertEqual(make_db.next_revision(2026121309, "20261212"), 2026121310)

    def test_revision_checked(self) -> None:
        """CI: a list that changed needs a newer revision; the same lines, or a first list, need nothing."""
        old = self.HEAD.format(2026121101) + self.LINE
        self.assertEqual(ci_plan.list_check("", old), [])
        self.assertEqual(ci_plan.list_check(old, old), [])
        self.assertEqual(ci_plan.list_check(old, self.HEAD.format(2026121102) + self.LINE), [])
        changed = self.LINE.replace("db9+", "psram+db9+")
        self.assertEqual(len(ci_plan.list_check(old, self.HEAD.format(2026121101) + changed)), 1)
        self.assertEqual(ci_plan.list_check(old, self.HEAD.format(2026121102) + changed), [])
        self.assertEqual(len(ci_plan.list_check(old, changed)), 1)

    def test_published(self) -> None:
        """pages_site.py publishes the list with firmware.json: what the loader checks before using it."""
        with tempfile.TemporaryDirectory() as folder:
            info = pages_site.publish_list(Path(folder))
            data = (Path(folder) / "firmware.db").read_bytes()
            self.assertEqual(json.loads((Path(folder) / "firmware.json").read_text()), info)
            self.assertEqual(info["size"], len(data))
            self.assertEqual(info["sha256"], hashlib.sha256(data).hexdigest())
            self.assertEqual(info["lines"], len(make_db.read_list()))
            self.assertEqual(info["revision"], make_db.header(data.decode())[1])


class Sizes(unittest.TestCase):
    """The size table and what stops a build."""

    SIZES = {
        "bin": 1500000,
        "dram": 50000,
        "menu": 34000,
        "no_bt": 24000,
        "iram": 100000,
        "net_given_back": 16000,
    }  # noqa: RUF012
    LIMITS = {"bin": 1600000, "dram": 57000, "iram": 108500, "net_given_back": 15000}  # noqa: RUF012
    APP = check_sizes.apps(Path("build"))[0]

    def test_given_back(self) -> None:
        """The areas of the map file the menu gives to the heap."""
        with mock.patch.object(Path, "read_text", return_value=MAP):
            self.assertEqual(check_sizes.given_back(Path("x.map")), (0x4000, 0x800 + 0x100))

    def test_released_size(self) -> None:
        """The loader of a release is loader-<version>.bin, not the full image or another file."""
        assets = {"loader-full-1.1.0.bin": 4194304, "loader-1.1.0.bin": 1558416, "bootloader.bin": 20000}
        self.assertEqual(check_sizes.released_size(self.APP, assets), 1558416)
        self.assertIsNone(check_sizes.released_size(self.APP, {"loader-debug-1.1.0.zip": 5}))

    def test_limits(self) -> None:
        """Each limit passed is an error; growth since the release, a warning."""
        self.assertEqual(check_sizes.problems(self.APP, self.SIZES, self.LIMITS, "v1", 1499000), ([], []))
        for key in ("bin", "dram", "iram"):
            errors, _ = check_sizes.problems(
                self.APP, {**self.SIZES, key: self.LIMITS[key] + 1}, self.LIMITS, "", None
            )
            self.assertEqual(len(errors), 1, key)
        errors, _ = check_sizes.problems(
            self.APP, {**self.SIZES, "net_given_back": 14999}, self.LIMITS, "", None
        )
        self.assertEqual(len(errors), 1)
        _, warnings = check_sizes.problems(self.APP, self.SIZES, self.LIMITS, "v1", 1400000)
        self.assertEqual(len(warnings), 1)

    def test_table(self) -> None:
        """One row for each size, with what changed since main and since the release."""
        rows = check_sizes.table(self.SIZES, self.LIMITS, {"bin": 1499000, "dram": 50000}, "v1.1.0", 1500100)
        self.assertEqual(len(rows), 7)
        self.assertEqual(rows[2], "| binary | 1,500,000 | 1,600,000 (94 %) | +1,000 | -100 |")
        self.assertEqual(rows[3], "| static RAM | 50,000 | 57,000 (88 %) | = | - |")
        self.assertIn("| - | - | - |", check_sizes.table(self.SIZES, None, {}, "", None)[6])

    def test_budget(self) -> None:
        """The limits of the repository are the ones the check reads."""
        budget = json.loads(check_sizes.BUDGET.read_text())
        self.assertEqual(set(self.LIMITS), set(budget["loader"]))


class Generated(unittest.TestCase):
    """Files written by a tool from another file are the ones the tool writes now."""

    def unchanged(self, target: Path, build: object) -> None:
        """Runs a tool that writes `target` and checks it wrote what was there."""
        before = target.read_bytes()
        try:
            with mock.patch("builtins.print"):
                build()
            self.assertEqual(target.read_bytes(), before, f"{target.name} is not up to date: run its tool")
        finally:
            target.write_bytes(before)

    def test_fingerprints(self) -> None:
        """main/firmware_db.inc comes from tools/firmware.db (tools/make_db.py)."""
        self.unchanged(make_db.INC, make_db.build)

    def test_fingerprint_lines(self) -> None:
        """Every image of the list says what it needs and its layout, and no file is there twice."""
        entries = make_db.read_list()
        self.assertGreater(len(entries), 100)
        self.assertEqual(len({e.c_line().split("}")[0] for e in entries}), len(entries))

    def test_loader_ini(self) -> None:
        """main/loader_ini.inc comes from tools/loader.ini.example (tools/make_ini.py)."""
        self.unchanged(make_ini.TARGET, make_ini.main)


if __name__ == "__main__":
    unittest.main()
