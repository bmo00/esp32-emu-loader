#!/usr/bin/env python3
"""Reports whether firmware images can be used by the loader.

For each image it also says what the fingerprint database (firmware_db.csv) knows of it: its version
and where it is published. Handy for update files (.upg), whose names may not say their version.

Usage: check_firmware.py FILE_OR_FOLDER [...]   (.bin, .upg and .zip; no dependencies)
"""

import argparse
import hashlib
import struct
import sys
import zipfile
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path

DATABASE = Path(__file__).resolve().parent / "firmware_db.csv"
SLOT_SIZE = 0x1E0000  # the emulator slot of the loader (esp0)
LOADER_NVS = (0x9000, 0x35000)  # offset and size of the NVS partition of the loader
PARTITION_TABLE = 0x8000
PARTITION_MAGIC = b"\xaa\x50"
APP_MAGIC = 0xE9
TYPE_APP, TYPE_DATA = 0, 1
SUBTYPE_NVS, SUBTYPE_SPIFFS = 0x02, 0x82
EXTENSIONS = (".bin", ".upg", ".zip")


@dataclass
class Partition:
    """An entry of the partition table of a merged image."""

    name: str
    type: int
    subtype: int
    offset: int
    size: int


def image_length(data: bytes, offset: int) -> int | None:
    """Returns the length of the ESP32 app image at `offset`, or None if there is no whole one."""
    if offset + 24 > len(data) or data[offset] != APP_MAGIC:
        return None
    pos = offset + 24
    for _ in range(data[offset + 1]):  # segments: 8 byte header and their data
        if pos + 8 > len(data):
            return None
        pos += 8 + struct.unpack_from("<I", data, pos + 4)[0]
    has_hash = data[offset + 23] != 0
    length = ((pos - offset) // 16 + 1) * 16 + (32 if has_hash else 0)  # checksum padding, SHA-256
    return length if offset + length <= len(data) else None


def partitions(data: bytes) -> list[Partition]:
    """Returns the partition table of a merged image (empty for a bare app)."""
    table = []
    pos = PARTITION_TABLE
    while data[pos : pos + 2] == PARTITION_MAGIC:
        _, ptype, subtype, offset, size, name, _ = struct.unpack_from("<2sBBII16sI", data, pos)
        table.append(Partition(name.rstrip(b"\0").decode("ascii", "replace"), ptype, subtype, offset, size))
        pos += 32
    return table


def load_database() -> dict[str, str]:
    """Returns "emulator version (origin)" for each SHA-256 of firmware_db.csv."""
    known = {}
    for line in DATABASE.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        sha, emulator, version, _, origin = ([*line.strip().split(",", 4), ""])[:5]
        known[sha] = f"{emulator} {version}" + (f" ({origin})" if origin else "")
    return known


def images(path: Path) -> Iterator[tuple[str, bytes]]:
    """Yields the name and data of a .bin or .upg, or of each one inside a .zip."""
    if path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as z:
            for info in z.infolist():
                if info.filename.lower().endswith((".bin", ".upg")):
                    yield f"{path} : {info.filename}", z.read(info)
    else:
        yield str(path), path.read_bytes()


def check(data: bytes) -> tuple[str, str]:
    """Returns the verdict on an image (OK, CHECK or NO) and what was found in it."""
    table = partitions(data)
    notes = []
    if table:
        apps = [p for p in table if p.type == TYPE_APP]
        if not apps:
            return "NO", "merged image without app partition"
        offset = apps[0].offset
        kind = f"merged, app at {offset:#x}"
        has_spiffs = any(p.type == TYPE_DATA and p.subtype == SUBTYPE_SPIFFS for p in table)
        uses_spiffs = b"spiffs partition could not be found" in data
        if has_spiffs and uses_spiffs:
            notes.append("needs a SPIFFS partition")
        elif has_spiffs:
            kind += ", SPIFFS in its table but not used"
        nvs = [(p.offset, p.size) for p in table if p.type == TYPE_DATA and p.subtype == SUBTYPE_NVS]
        if nvs and nvs[0] != LOADER_NVS and uses_spiffs:
            notes.append(f"different NVS {nvs[0][0]:#x}/{nvs[0][1]:#x}")
    else:
        offset, kind = 0, "bare app"
    length = image_length(data, offset)
    if length is None:
        return "NO", kind + ", no valid app image"
    kind += f", app {length // 1024} KB"
    if length > SLOT_SIZE:
        notes.append(f"too big for the {SLOT_SIZE // 1024} KB slot")
        return "NO", ", ".join([kind, *notes])
    return ("CHECK" if notes else "OK"), ", ".join([kind, *notes])


def firmware_files(arguments: list[str]) -> list[Path]:
    """Returns the files named, and the images found in the folders named."""
    files = []
    for argument in arguments:
        path = Path(argument)
        if path.is_dir():
            files += [p for p in path.rglob("*") if p.is_file() and p.suffix.lower() in EXTENSIONS]
        else:
            files.append(path)
    return sorted(files)


def main() -> None:
    """Prints one line per image of the files and folders given on the command line."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("paths", nargs="+", help="images (.bin, .upg, .zip) or folders")
    files = firmware_files(parser.parse_args().paths)
    if not files:
        sys.exit("no images found")
    known = load_database()
    for file in files:
        try:
            for name, data in images(file):
                verdict, notes = check(data)
                fingerprint = known.get(hashlib.sha256(data).hexdigest(), "not in the database")
                print("%-6s %-46s %s; %s" % (verdict, name.rsplit("/", 1)[-1], notes, fingerprint))
        except zipfile.BadZipFile:
            print("%-6s %-46s not a valid zip" % ("NO", file.name))


if __name__ == "__main__":
    main()
