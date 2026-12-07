#!/usr/bin/env python3
"""Shows the settings in an NVS partition of the ESP32, or the differences between two of them.

The source is a copy of a partition (the nvs.bin the loader saves for each version, in
/.loader/settings/<emulator>/<version>/) or a whole flash image (a backup of the web installer):
then every NVS partition of its partition table is read, or the one named with --partition.

The values of blobs (Bluetooth pairings among them, whose keys are secret) are not shown: only their
size and the start of their SHA-256, enough to tell whether two of them are the same.

Usage:
  nvs_dump.py SOURCE [--partition NAME]          the settings, by namespace
  nvs_dump.py SOURCE OTHER [--partition NAME]    only what differs between two sources
"""

from __future__ import annotations

import argparse
import hashlib
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

PAGE_SIZE = 4096
ENTRY_SIZE = 32
ENTRIES_PER_PAGE = 126
FIRST_ENTRY = 64  # page header (32 bytes) and the bitmap of entry states (32 bytes)
PAGE_UNUSED = 0xFFFFFFFF
ENTRY_WRITTEN = 2  # 2 bits per entry in the bitmap: 3 empty, 2 written, 0 erased
FLASH_SIZE = 0x400000
PARTITION_TABLE = 0x8000
PARTITION_MAGIC = b"\xaa\x50"
TYPE_DATA, SUBTYPE_NVS = 1, 0x02

INTEGERS = {0x01: "<B", 0x11: "<b", 0x02: "<H", 0x12: "<h", 0x04: "<I", 0x14: "<i", 0x08: "<Q", 0x18: "<q"}
TYPE_NAMES = {
    0x01: "u8",
    0x11: "i8",
    0x02: "u16",
    0x12: "i16",
    0x04: "u32",
    0x14: "i32",
    0x08: "u64",
    0x18: "i64",
    0x21: "str",
    0x41: "blob",
    0x42: "blob",
    0x48: "blob index",
}
TYPE_STRING, TYPE_BLOB_DATA, TYPE_BLOB_INDEX = 0x21, 0x42, 0x48


@dataclass
class Setting:
    """A key of a namespace, with its type and value as text."""

    namespace: str
    key: str
    type: str
    value: str


def read_entries(data: bytes) -> list[Setting]:
    """Returns the settings written in an NVS partition (blobs joined, their value hidden)."""
    namespaces: dict[int, str] = {}
    raw: list[tuple[int, str, int, bytes, int]] = []  # namespace index, key, type, data, chunk
    for page_start in range(0, len(data) - PAGE_SIZE + 1, PAGE_SIZE):
        page = data[page_start : page_start + PAGE_SIZE]
        if struct.unpack_from("<I", page, 0)[0] == PAGE_UNUSED:
            continue
        bitmap = page[32:64]
        index = 0
        while index < ENTRIES_PER_PAGE:
            state = (bitmap[index // 4] >> ((index % 4) * 2)) & 3
            offset = FIRST_ENTRY + index * ENTRY_SIZE
            entry = page[offset : offset + ENTRY_SIZE]
            span = entry[2] or 1
            if state != ENTRY_WRITTEN:
                index += 1
                continue
            namespace, kind, chunk = entry[0], entry[1], entry[3]
            key = entry[8:24].split(b"\0")[0].decode("latin-1")
            payload = entry[24:32]
            if namespace == 0 and kind == 0x01:  # a namespace: its index is the value
                namespaces[payload[0]] = key
            elif kind in (TYPE_STRING, TYPE_BLOB_DATA):
                size = struct.unpack_from("<H", payload)[0]
                body = page[offset + ENTRY_SIZE : offset + ENTRY_SIZE + size]
                raw.append((namespace, key, kind, body, chunk))
            else:
                raw.append((namespace, key, kind, payload, chunk))
            index += span

    settings, blobs = [], {}
    for namespace, key, kind, body, chunk in raw:
        name = namespaces.get(namespace, str(namespace))
        if kind in INTEGERS:
            value = str(struct.unpack_from(INTEGERS[kind], body)[0])
        elif kind == TYPE_STRING:
            value = repr(body.split(b"\0")[0].decode("latin-1"))
        elif kind == TYPE_BLOB_DATA:
            blobs.setdefault((name, key), []).append((chunk, body))
            continue
        elif kind == TYPE_BLOB_INDEX:
            continue
        else:
            value = body.hex()
        settings.append(Setting(name, key, TYPE_NAMES.get(kind, hex(kind)), value))
    for (name, key), chunks in blobs.items():
        blob = b"".join(body for _, body in sorted(chunks))
        settings.append(
            Setting(name, key, "blob", f"{len(blob)} bytes, sha256 {hashlib.sha256(blob).hexdigest()[:12]}")
        )
    return sorted(settings, key=lambda s: (s.namespace, s.key))


def nvs_partitions(image: bytes) -> dict[str, bytes]:
    """Returns the NVS partitions of a whole flash image, by name."""
    found = {}
    for pos in range(PARTITION_TABLE, PARTITION_TABLE + 0x1000, 32):
        if image[pos : pos + 2] != PARTITION_MAGIC:
            break
        _, ptype, subtype, offset, size, label, _ = struct.unpack_from("<2sBBII16sI", image, pos)
        if ptype == TYPE_DATA and subtype == SUBTYPE_NVS:
            found[label.rstrip(b"\0").decode("ascii", "replace")] = image[offset : offset + size]
    return found


def load(path: Path, partition: str | None) -> dict[str, list[Setting]]:
    """Returns the settings of each NVS partition of a source (one for a copy of a partition)."""
    data = path.read_bytes()
    if len(data) == FLASH_SIZE:
        parts = nvs_partitions(data)
        if partition:
            parts = {partition: parts[partition]} if partition in parts else {}
        return {name: read_entries(part) for name, part in parts.items()}
    return {path.name: read_entries(data)}


def print_settings(groups: dict[str, list[Setting]]) -> None:
    """Prints the settings, by partition and namespace."""
    for partition, settings in groups.items():
        print(f"=== {partition}")
        namespace = None
        for s in settings:
            if s.namespace != namespace:
                namespace = s.namespace
                print(f"  [{namespace}]")
            print(f"    {s.key:16} {s.type:5} {s.value}")


def print_differences(first: list[Setting], second: list[Setting], names: tuple[str, str]) -> None:
    """Prints the keys that are only in one source or have different values."""
    a = {(s.namespace, s.key): s for s in first}
    b = {(s.namespace, s.key): s for s in second}
    print(f"--- {names[0]}\n+++ {names[1]}")
    for key in sorted(a.keys() | b.keys()):
        left, right = a.get(key), b.get(key)
        label = f"[{key[0]}] {key[1]}"
        if left and not right:
            print(f"- {label:32} {left.value}")
        elif right and not left:
            print(f"+ {label:32} {right.value}")
        elif left and right and left.value != right.value:
            print(f"~ {label:32} {left.value}  ->  {right.value}")


def main() -> None:
    """Shows one source, or compares two."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("source", type=Path, help="nvs.bin, or a whole flash image (4 MB)")
    parser.add_argument("other", type=Path, nargs="?", help="a second source, to compare")
    parser.add_argument("--partition", help="NVS partition of a flash image (default: all)")
    args = parser.parse_args()
    groups = load(args.source, args.partition)
    if not args.other:
        print_settings(groups)
        return
    others = load(args.other, args.partition)
    first = next(iter(groups.values()), [])
    second = next(iter(others.values()), [])
    print_differences(first, second, (str(args.source), str(args.other)))


if __name__ == "__main__":
    sys.exit(main())
