#!/usr/bin/env python3
"""Writes the zip files of the PC tests (tests/run.sh) into a folder.

Usage: make_zips.py FOLDER

The files: two images (image.bin, other.bin), a stored zip, a deflated zip with two images, a zip
whose end record is not in the last 1 KB, a zip with the "encrypted" flag set and a file that is not
a zip.
"""

from __future__ import annotations  # type hints of Python 3.10 in the Python 3.8 of ESP-IDF 4.4

import random
import sys
import zipfile
from pathlib import Path

IMAGE_SIZE = 300000  # longer than the 32 KB window of deflate
SEED = 7  # the same files on every run


def image_data(rnd: random.Random) -> bytes:
    """Data that compresses, but not to nothing: mostly text of the emulators, some random bytes."""
    return bytes(
        rnd.choice(b"ESPectrum CPCESP MSPX \x00\xff") if i % 5 else rnd.randrange(256)
        for i in range(IMAGE_SIZE)
    )


def set_encrypted_flag(zip_bytes: bytes) -> bytes:
    """Returns a copy of a one-file zip with the "encrypted" flag set in its local and central headers."""
    raw = bytearray(zip_bytes)
    for signature, flag_offset in ((b"PK\x03\x04", 6), (b"PK\x01\x02", 8)):
        raw[raw.find(signature) + flag_offset] |= 1
    return bytes(raw)


def main() -> None:
    """Writes the files into the folder given on the command line."""
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    rnd = random.Random(SEED)
    data = image_data(rnd)
    other = data[::-1]
    (out / "image.bin").write_bytes(data)
    (out / "other.bin").write_bytes(other)

    with zipfile.ZipFile(out / "stored.zip", "w", zipfile.ZIP_STORED) as z:
        z.writestr("image.bin", data)
    with zipfile.ZipFile(out / "deflated.zip", "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("notes.txt", "not an image")
        z.writestr("1.0/MSPX.0.30.alpha.bin", data)
        z.writestr("MSPX.0.31.alpha.bin", other)
        z.comment = b"a comment at the end"
    with zipfile.ZipFile(out / "comment.zip", "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("a/MSPX.0.40.alpha.bin", other)
        z.comment = bytes(rnd.randrange(32, 127) for _ in range(3000))  # end record before the last 1 KB
    (out / "encrypted.zip").write_bytes(set_encrypted_flag((out / "stored.zip").read_bytes()))
    (out / "broken.zip").write_bytes(b"this is not a zip file" * 10)


if __name__ == "__main__":
    main()
