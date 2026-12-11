#!/usr/bin/env python3
"""Keeps the firmware fingerprint database of the loader.

Usage:
  make_db.py                                writes main/firmware_db.inc from tools/firmware.db
  make_db.py add [--origin ORIGIN] PATH...  adds images to tools/firmware.db
  make_db.py needs PATH...                  reads what the images of the list need, from their files
  make_db.py revision                       raises the revision of the list (after editing it by hand)

tools/firmware.db is a text file: its first line says its format and revision ("# esp32-emu-loader
firmware.db format 1 revision 2026121101"), then a line for each image. It is built into the loader
(main/firmware_db.inc, with its revision) and published with the web installer, where the WiFi mode
gets it when its revision is newer (tools/pages_site.py, docs/en/technical.md). add and needs raise
the revision when they change the list; CI checks that a list that changed has a newer one.

add: the images found (.bin, .upg, also inside .zip; folders searched) go to the list as "known". The
emulator is the name of a folder of the path (espectrum, cpcesp, mspx) and the version comes from the
file name. For a whole flash image (.bin) of ESPectrum 1.2 or later (the only emulator that publishes
.upg), its app is added too: the .upg of that version, the same bytes as the .bin from the app on.
An app of an image already in the list takes its version, source and origin. Mark an entry "official"
only after comparing it with the official download; then run make_db.py again and rebuild.

needs: the images found (the same way as add, and the apps of the whole images) get the columns needs
and layout of their line, read in them as the loader would (main/fingerprint.cpp, main/catalog.cpp).
With them the loader knows what an image needs from its fingerprint, without opening it again; a
line without them is read by the loader itself.

Columns of each line: sha256, emulator, version, source (official, known), origin (github, patreon,
web, private or empty), stage (alpha, beta, prerelease, rc, release or empty: read from the name), date
(when it was published, yyyymmdd, or empty), needs (names of NEEDS joined by "+", "none", or empty:
not read), layout (ok, spiffs: its partition table has a SPIFFS partition, or empty: not read; ok for
an app alone).
"""

import argparse
import hashlib
import re
import struct
import sys
import zipfile
from collections.abc import Iterator
from dataclasses import astuple, dataclass, replace
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
LIST = TOOLS / "firmware.db"
INC = TOOLS.parent / "main" / "firmware_db.inc"
FORMAT = 1  # DB_FORMAT of main/fingerprint.h: what a loader can read
HEADER = re.compile(r"^# esp32-emu-loader firmware\.db format (\d+) revision (\d{10})$")
EMULATORS = ("espectrum", "cpcesp", "mspx")
ORIGINS = ("", "github", "patreon", "web", "private")  # order of enum Origin, fingerprint.h
STAGES = ("alpha", "beta", "prerelease", "rc", "release")  # order of enum Stage, catalog.h
STAGE_TAGS = (("alpha", "alpha"), ("beta", "beta"), ("pr", "prerelease"), ("rc", "rc"))
PARTITION_TABLE = 0x8000
PARTITION_MAGIC = b"\xaa\x50"
APP_MAGIC = 0xE9
EXTENSIONS = (".bin", ".upg", ".zip")
# What an image needs or has, by the texts in it: the names of the list, the FEATURE_* of the loader
# (main/catalog.h) and the texts of MARKS (main/fingerprint.cpp). Keep the three alike.
NEEDS = (
    ("psram", 1, b"Failed to init external RAM!"),
    # ESP-IDF stops with this one too, where the image keeps variables in PSRAM
    # (CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY): ESPectrum 1.5 pr4 and later, MSPX, CPCESP 0.90 and later
    ("psram", 1, b"needed for external .bss segment"),
    ("zxplus", 2, b"MCP23017"),
    ("bluetooth", 4, b"Bluepad32"),
    ("btslots", 8, b"btGP1MAC"),
    ("spiffs", 16, b"spiffs partition could not be found"),
    ("db9", 32, b"Kbd / DB9 adapter"),
    ("rstbutton", 64, b"rst_button"),
    ("btscanboot", 128, b"btScanBoot"),
)
LAYOUTS = ("spiffs", "ok")  # values of COMPAT_SPIFFS, COMPAT_OK (main/catalog.h)


@dataclass(frozen=True)
class Entry:
    """A line of the list."""

    sha256: str
    emulator: str
    version: str
    source: str
    origin: str
    stage: str
    date: str = ""  # when it was published, yyyymmdd; empty if not known
    needs: str = ""  # names of NEEDS joined by "+", "none", or empty: not read
    layout: str = ""  # ok, spiffs, or empty: not read

    def c_line(self) -> str:
        """The entry as a line of the C table of firmware_db.inc."""
        digest = ",".join("0x" + self.sha256[i : i + 2] for i in range(0, 64, 2))
        official = "true" if self.source == "official" else "false"
        version = self.version.replace('"', "")
        origin, stage = ORIGINS.index(self.origin), STAGES.index(self.stage)
        needs = needs_bits(self.needs)
        layout = LAYOUTS.index(self.layout) if self.layout else -1
        return (
            f'  {{ {{ {digest} }}, "{self.emulator}", "{version}", {official}, {origin}, {stage}, '
            f"{self.date or 0}, {needs}, {layout} }},"
        )


def needs_bits(needs: str) -> int:
    """Returns the FEATURE_* bits of a needs column, or -1 when it was not read."""
    if not needs:
        return -1
    bits = {name: bit for name, bit, _ in NEEDS}
    return sum(bits[name] for name in needs.split("+") if name != "none")


def needs_of(data: bytes, emulator: str) -> str:
    """Returns the needs column of an image: the texts found in it.

    CPCESP needs PSRAM, every version up to 1.0 as its author says, but goes on without it instead of
    stopping with the text the others print. MSPX has the text of the ESPectrum+ keyboard but does not
    read it (nor the membrane of the ESPectrum): PS/2 or Bluetooth keyboards only, up to now.
    """
    names = list(dict.fromkeys(name for name, _, text in NEEDS if text in data))
    if emulator == "cpcesp" and "psram" not in names:
        names.insert(0, "psram")
    if emulator == "mspx" and "zxplus" in names:
        names.remove("zxplus")
    return "+".join(names) or "none"


def layout_of(data: bytes) -> str:
    """Returns the layout column of an image: whether its partition table has a SPIFFS partition."""
    for offset in range(PARTITION_TABLE, len(data) - 31, 32):
        entry = data[offset : offset + 32]
        if entry[:2] != PARTITION_MAGIC:
            break
        if entry[2] == 0x01 and entry[3] == 0x82:
            return "spiffs"
    return "ok"


def stage_of(version: str) -> str:
    """Returns the stage the loader reads in a version (versions.cpp): the first tag in the text, else release.

    "1.0rc2.pr1", a prerelease of a release candidate, is a prerelease (versionKind).
    """
    lower = version.lower()
    found = [(lower.find(tag), stage, tag) for tag, stage in STAGE_TAGS if tag in lower]
    if not found:
        return "release"
    at, stage, tag = min(found)
    if stage != "prerelease" and "pr" in lower[at + len(tag) :]:
        return "prerelease"
    return stage


def header(text: str) -> tuple[int, int]:
    """Returns the format and the revision in the first line of a list; fails without them."""
    match = HEADER.match(text.split("\n", 1)[0].strip())
    if not match:
        sys.exit(
            f"{LIST.name}: the first line must be '# esp32-emu-loader firmware.db format N revision YYYYMMDDNN'"
        )
    return int(match.group(1)), int(match.group(2))


def next_revision(revision: int, today: str | None = None) -> int:
    """Returns the revision after `revision`: today with 01, or the next number of the same day."""
    today = today or date_today()
    first = int(today + "01")
    return revision + 1 if revision >= first else first


def date_today() -> str:
    """Returns today as yyyymmdd."""
    import datetime  # noqa: PLC0415  (only here)

    return datetime.datetime.now(datetime.UTC).strftime("%Y%m%d")


def write_list(lines: list[str], revision: int) -> None:
    """Writes tools/firmware.db with its header: lines without the first one."""
    head = f"# esp32-emu-loader firmware.db format {FORMAT} revision {revision}"
    LIST.write_text("\n".join([head, *lines]) + "\n", encoding="utf-8")


def bump(old_text: str, new_lines: list[str]) -> None:
    """Writes the list with new lines, and a new revision if they changed."""
    _, revision = header(old_text)
    if new_lines != old_text.rstrip("\n").split("\n")[1:]:
        revision = next_revision(revision)
        print(f"{LIST.name}: revision {revision}")
    write_list(new_lines, revision)


def read_list() -> list[Entry]:
    """Returns the entries of the list, checking their origin and stage."""
    entries = []
    header(LIST.read_text(encoding="utf-8"))
    for raw in LIST.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        fields = [*line.split(","), "", "", "", "", ""][:9]
        sha, emulator, version, source, origin, stage, date, needs, layout = fields
        stage = stage or stage_of(version)
        if origin not in ORIGINS:
            sys.exit(f"unknown origin {origin!r} for {emulator} {version}")
        if stage not in STAGES:
            sys.exit(f"unknown stage {stage!r} for {emulator} {version}")
        if date and not re.fullmatch(r"20\d\d(0[1-9]|1[0-2])(0[1-9]|[12]\d|3[01])", date):
            sys.exit(f"date {date!r} of {emulator} {version} is not yyyymmdd")
        known = {name for name, _, _ in NEEDS} | {"none"}
        if needs and not set(needs.split("+")) <= known:
            sys.exit(f"unknown needs {needs!r} for {emulator} {version}")
        if layout and layout not in LAYOUTS:
            sys.exit(f"unknown layout {layout!r} for {emulator} {version}")
        entries.append(Entry(sha.lower(), emulator, version, source, origin, stage, date, needs, layout))
    return entries


def build() -> None:
    """Writes main/firmware_db.inc, the table built into the loader."""
    entries = read_list()
    _, revision = header(LIST.read_text(encoding="utf-8"))
    lines = [
        "// Generated by tools/make_db.py from tools/firmware.db. Do not edit.",
        f"static constexpr uint32_t DB_REVISION = {revision};",
        "static const DbEntry DB[] = {",
        *[entry.c_line() for entry in entries],
        "};",
    ]
    INC.write_text("\n".join(lines) + "\n")
    print(f"{INC.relative_to(TOOLS.parent)}: {len(entries)} entries")


def images(path: Path) -> Iterator[tuple[str, bytes]]:
    """Yields the name and data of a .bin or .upg, or of each one inside a .zip."""
    if path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as z:
            for info in z.infolist():
                if info.filename.lower().endswith((".bin", ".upg")):
                    yield info.filename, z.read(info)
    else:
        yield str(path), path.read_bytes()


def app_of(data: bytes) -> bytes | None:
    """Returns the app of a whole flash image (what its .upg holds), or None.

    The partition table at 0x8000 says where the app is; its length comes from its segment headers.
    """
    start = None
    for offset in range(PARTITION_TABLE, min(len(data), PARTITION_TABLE + 0x1000), 32):
        entry = data[offset : offset + 32]
        if entry[:2] != PARTITION_MAGIC:
            break
        if entry[2] == 0x00:  # type app
            start = struct.unpack_from("<I", entry, 4)[0]
            break
    if start is None or start >= len(data) or data[start] != APP_MAGIC:
        return None
    pos = start + 24
    for _ in range(data[start + 1]):  # segments: 8 byte header and their data
        pos += 8 + struct.unpack_from("<I", data, pos + 4)[0]
    end = start + ((pos - start) // 16 + 1) * 16 + (32 if data[start + 23] else 0)
    return data[start:end] if end <= len(data) else None


def version_of_name(stem: str, emulator: str) -> str:
    """Returns the version a file name gives, as the loader reads it (catalog.cpp).

    "ESPectrum.1.4.15" gives 1.4.15; an update file named after the jump it makes,
    "firmware-1.4pr2-1.4pr3", gives the version it installs, 1.4pr3.
    """
    jump = re.fullmatch(r"[A-Za-z]+[-_ ][^-_ ]*\d[^-_ ]*[-_ ]([^-_ ]*\d[^-_ ]*)", stem)
    if jump:
        return jump.group(1)
    return re.sub(r"^" + emulator + r"[-_. ]?", "", stem, flags=re.IGNORECASE) or stem


def has_upg(entry: Entry) -> bool:
    """True for the versions that publish a .upg: ESPectrum from 1.2 (older ones need SPIFFS)."""
    numbers = [int(n) for n in re.findall(r"\d+", entry.version)[:2]]
    return entry.emulator == "espectrum" and numbers >= [1, 2]


def firmware_files(paths: list[str]) -> list[Path]:
    """Returns the files named, and the images found in the folders named."""
    files = []
    for name in paths:
        path = Path(name)
        if path.is_dir():
            files += [p for p in path.rglob("*") if p.is_file() and p.suffix.lower() in EXTENSIONS]
        else:
            files.append(path)
    return sorted(files)


def add(paths: list[str], origin: str) -> None:
    """Adds the images of `paths` that the list does not have, as "known"."""
    known = {entry.sha256: entry for entry in read_list()}
    new = []
    for file in firmware_files(paths):
        folders = [part.lower() for part in file.parts[:-1]]
        emulator = next((e for e in EMULATORS if e in folders), None)
        if not emulator:
            print("skipped, not in an emulator folder:", file)
            continue
        for name, data in images(file):
            sha = hashlib.sha256(data).hexdigest()
            if sha not in known:
                version = version_of_name(Path(name).name[:-4], emulator)
                known[sha] = Entry(
                    sha,
                    emulator,
                    version,
                    "known",
                    origin,
                    stage_of(version),
                    "",
                    needs_of(data, emulator),
                    layout_of(data),
                )
                new.append(known[sha])
            app = app_of(data) if has_upg(known[sha]) else None
            if app:
                app_sha = hashlib.sha256(app).hexdigest()
                if app_sha not in known:
                    known[app_sha] = replace(
                        known[sha], sha256=app_sha, needs=needs_of(app, emulator), layout="ok"
                    )
                    new.append(known[app_sha])
    old = LIST.read_text(encoding="utf-8")
    bump(old, [*old.rstrip("\n").split("\n")[1:], *(",".join(astuple(entry)) for entry in new)])
    print(f"{len(new)} new entries added to {LIST.name}")


def needs(paths: list[str]) -> None:
    """Fills the columns needs and layout of the lines of the list whose image is found in `paths`."""
    entries = {entry.sha256: entry for entry in read_list()}
    read: dict[str, tuple[str, str]] = {}
    for file in firmware_files(paths):
        try:
            found = list(images(file))
        except (OSError, zipfile.BadZipFile) as error:
            print("skipped:", file, error)
            continue
        for _, data in found:
            for image, whole in ((data, True), (app_of(data), False)):
                sha = hashlib.sha256(image).hexdigest() if image else ""
                if sha in entries and sha not in read:
                    # an app alone has no table: ok, as the loader takes it (Version::app)
                    table = whole and image[PARTITION_TABLE : PARTITION_TABLE + 2] == PARTITION_MAGIC
                    read[sha] = (needs_of(image, entries[sha].emulator), layout_of(image) if table else "ok")
    old = LIST.read_text(encoding="utf-8")
    lines = []
    for raw in old.rstrip("\n").split("\n")[1:]:
        sha = raw.split(",", 1)[0].strip().lower()
        if raw.startswith("#") or sha not in read:
            lines.append(raw)
            continue
        fields = [*raw.strip().split(","), "", "", "", "", ""][:9]
        fields[7], fields[8] = read[sha]
        lines.append(",".join(fields))
    bump(old, lines)
    missing = [entry for sha, entry in entries.items() if sha not in read and not entry.needs]
    print(f"{len(read)} lines read; {len(missing)} without their image:")
    for entry in missing:
        print(f"  {entry.emulator} {entry.version} ({entry.origin or 'no origin'})")


def main() -> None:
    """Builds the table, or adds images with the subcommand add."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    commands = parser.add_subparsers(dest="command")
    adding = commands.add_parser("add", help="add images to tools/firmware.db")
    adding.add_argument(
        "--origin", default="", choices=[o for o in ORIGINS if o], help="where they are published"
    )
    adding.add_argument("paths", nargs="+", help="images (.bin, .upg, .zip) or folders")
    reading = commands.add_parser("needs", help="read what the images of the list need")
    reading.add_argument("paths", nargs="+", help="images (.bin, .upg, .zip) or folders")
    commands.add_parser("revision", help="raise the revision of the list")
    args = parser.parse_args()
    if args.command == "add":
        add(args.paths, args.origin)
    elif args.command == "needs":
        needs(args.paths)
    elif args.command == "revision":
        text = LIST.read_text(encoding="utf-8")
        _, revision = header(text)
        write_list(text.rstrip("\n").split("\n")[1:], next_revision(revision))
        print(f"{LIST.name}: revision {header(LIST.read_text(encoding='utf-8'))[1]}")
    else:
        build()


if __name__ == "__main__":
    main()
