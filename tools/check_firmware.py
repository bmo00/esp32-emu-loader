#!/usr/bin/env python3
"""Reports whether firmware images can be used by the loader.

Usage: python check_firmware.py FILE_OR_FOLDER [...]      (.bin and .zip; no dependencies)
"""
import os
import struct
import sys
import zipfile

SLOT = 0x1E0000  # size of the emulator slot (esp0)
NVS = (0x9000, 0x35000)


def image_length(data, off):
    """Length of the ESP32 app image starting at off, or None if there is none."""
    if off + 24 > len(data) or data[off] != 0xE9:
        return None
    pos = off + 24
    for _ in range(data[off + 1]):
        if pos + 8 > len(data):
            return None
        pos += 8 + struct.unpack_from("<I", data, pos + 4)[0]
    length = ((pos - off) // 16 + 1) * 16 + (32 if data[off + 23] else 0)
    return length if off + length <= len(data) else None


def partitions(data):
    table, pos = [], 0x8000
    while data[pos:pos + 2] == b"\xaa\x50":
        _, ptype, sub, off, size, name, _ = struct.unpack_from("<2sBBII16sI", data, pos)
        table.append((name.rstrip(b"\0").decode("ascii", "replace"), ptype, sub, off, size))
        pos += 32
    return table


def images(path):
    """(name, bytes) of a .bin, or of each .bin inside a .zip."""
    if path.lower().endswith(".zip"):
        with zipfile.ZipFile(path) as z:
            for info in z.infolist():
                if info.filename.lower().endswith(".bin"):
                    yield "%s : %s" % (path, info.filename), z.read(info)
    else:
        with open(path, "rb") as f:
            yield path, f.read()


def check(data):
    table = partitions(data)
    notes = []
    if table:
        apps = [p for p in table if p[1] == 0]
        if not apps:
            return "NO", "merged image without app partition"
        off = apps[0][3]
        kind = "merged, app at %#x" % off
        if any(p[1] == 1 and p[2] == 0x82 for p in table):
            notes.append("needs a SPIFFS partition")
        nvs = [(p[3], p[4]) for p in table if p[1] == 1 and p[2] == 0x02]
        if nvs and nvs[0] != NVS:
            notes.append("different NVS %#x/%#x" % nvs[0])
    else:
        off, kind = 0, "bare app"
    length = image_length(data, off)
    if length is None:
        return "NO", kind + ", no valid app image"
    kind += ", app %d KB" % (length // 1024)
    if length > SLOT:
        notes.append("too big for the %d KB slot" % (SLOT // 1024))
        return "NO", ", ".join([kind] + notes)
    return ("CHECK" if notes else "OK"), ", ".join([kind] + notes)


def main(args):
    files = []
    for a in args:
        if os.path.isdir(a):
            for root, _, names in os.walk(a):
                files += [os.path.join(root, n) for n in names if n.lower().endswith((".bin", ".zip"))]
        else:
            files.append(a)
    if not files:
        print(__doc__)
    for f in sorted(files):
        for name, data in images(f):
            result, notes = check(data)
            print("%-6s %-46s %s" % (result, os.path.basename(name), notes))


if __name__ == "__main__":
    main(sys.argv[1:])
