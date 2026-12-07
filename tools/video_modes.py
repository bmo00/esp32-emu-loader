#!/usr/bin/env python3
"""Prints the video mode table of an ESPectrum family firmware image (ESPectrum, CPCESP, MSPX).

The VGA driver of these emulators keeps one row of 16-bit values per mode: horizontal front porch,
sync, back porch and visible pixels, the same for lines, a line divider, the sync polarities
(0 = positive) and the APLL settings (sdm0, sdm1, sdm2, o_div; a second pair for other chip
revisions). Rows of 17 values (ESPectrum, MSPX) and 18 values (CPCESP) are recognised.

Usage: video_modes.py FILE_OR_FOLDER [...]   (folders are searched for .bin and .zip files)
Example: video_modes.py /media/sd/.loader/firmwares > modes.txt
"""

import argparse
import hashlib
import struct
import sys
import zipfile
from collections.abc import Iterator
from pathlib import Path
from typing import NamedTuple

VISIBLE_WIDTHS = {256, 272, 288, 320, 336, 352, 360, 384, 400, 512, 640, 704, 720, 768}
ROW_STRIDES = (34, 36)  # bytes per row: 17 values (ESPectrum, MSPX) or 18 (CPCESP)
CRYSTAL_HZ = 40e6
FORMAT = "%3dx%-3d  %8.4f MHz  %6.0f Hz  %5.2f Hz  sync %s%s  h %d %d %d %d  v %d %d %d %d /%d"


class Mode(NamedTuple):
    """The first 15 values of a row of the table."""

    h_front: int
    h_sync: int
    h_back: int
    width: int
    v_front: int
    v_sync: int
    v_back: int
    lines: int
    divider: int
    h_negative: int
    v_negative: int
    sdm0: int
    sdm1: int
    sdm2: int
    o_div: int

    @classmethod
    def read(cls, data: bytes, offset: int) -> "Mode":
        """Reads the values at `offset`, whatever they are."""
        return cls(*struct.unpack_from("<15H", data, offset))

    def looks_like_vga(self) -> bool:
        """True for the values of a mode of the table (the usual widths, porches and dividers)."""
        return (
            self.width in VISIBLE_WIDTHS
            and 150 <= self.lines <= 900
            and 0 < self.h_sync < 128
            and self.h_front < 128
            and self.h_back < 200
            and self.v_front < 80
            and 0 < self.v_sync < 20
            and self.v_back < 128
            and self.divider in (1, 2, 3, 4)
            and self.h_negative < 2
            and self.v_negative < 2
            and self.o_div < 64
        )

    def looks_like_720p(self) -> bool:
        """True for a single row with 720p-like timing (about 750 lines), as the HDMI modes."""
        return (
            200 <= self.width <= 1280
            and self.width % 8 == 0
            and 690 <= self.lines <= 760
            and self.h_sync != 0
            and self.v_sync != 0
            and self.divider in (1, 2, 3, 4)
            and self.h_negative < 2
            and self.v_negative < 2
            and self.h_front + self.h_sync + self.h_back < 800
            and self.v_front + self.v_sync + self.v_back < 80
            and 4 <= self.sdm2 <= 12
            and self.o_div < 32
        )

    def pixel_clock(self) -> float:
        """The pixel clock in Hz, from the APLL settings."""
        apll = CRYSTAL_HZ * (4 + self.sdm2 + self.sdm1 / 256 + self.sdm0 / 65536) / (2 * (self.o_div + 2))
        return apll / 2

    def line_rate(self) -> float:
        """Lines per second."""
        return self.pixel_clock() / (self.h_front + self.h_sync + self.h_back + self.width)

    def frame_rate(self) -> float:
        """Frames per second."""
        return self.line_rate() / (self.v_front + self.v_sync + self.v_back + self.lines)

    def describe(self) -> str:
        """One line: resolution, clock, rates, sync polarities and the timing values."""
        return FORMAT % (
            self.width,
            self.lines // self.divider,
            self.pixel_clock() / 1e6,
            self.line_rate(),
            self.frame_rate(),
            "+-"[self.h_negative],
            "+-"[self.v_negative],
            self.width,
            self.h_front,
            self.h_sync,
            self.h_back,
            self.lines,
            self.v_front,
            self.v_sync,
            self.v_back,
            self.divider,
        )


def images(path: Path) -> Iterator[tuple[str, bytes]]:
    """Yields the name and data of a .bin, or of each .bin inside a .zip."""
    if path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as z:
            for info in z.infolist():
                if info.filename.lower().endswith(".bin"):
                    yield f"{path} : {info.filename}", z.read(info)
    else:
        yield str(path), path.read_bytes()


def vga_mode(data: bytes, offset: int) -> Mode | None:
    """Returns the mode at `offset` if it looks like one of the table, otherwise None."""
    mode = Mode.read(data, offset)
    return mode if mode.looks_like_vga() else None


def print_tables(data: bytes, seen: set[Mode]) -> bool:
    """Prints every table of three or more rows in a row; returns True if one was found."""
    found = False
    for stride in ROW_STRIDES:
        offset = 0
        while offset < len(data) - stride * 3:
            if not all(vga_mode(data, offset + i * stride) for i in range(3)):
                offset += 2
                continue
            index = 0
            while mode := vga_mode(data, offset + index * stride):
                seen.add(mode)
                print("%#08x %2d  %s" % (offset + index * stride, index, mode.describe()))
                index += 1
            print()
            found = True
            offset += index * stride
    return found


def print_720p_rows(data: bytes, seen: set[Mode]) -> bool:
    """Prints the single rows with 720p-like timing not in a table; returns True if any."""
    rows = []
    for offset in range(0, len(data) - 36, 2):
        mode = Mode.read(data, offset)
        if not mode.looks_like_720p() or mode in seen:
            continue
        seen.add(mode)
        if 30000 < mode.line_rate() < 50000 and 45 < mode.frame_rate() < 65:
            rows.append("%#08x     %s" % (offset, mode.describe()))
    if rows:
        print("possible 720p rows (single):")
        print("\n".join(rows) + "\n")
    return bool(rows)


def print_image(name: str, data: bytes) -> None:
    """Prints the video modes found in an image."""
    print("=== %s  (%d bytes, sha256 %s)" % (name, len(data), hashlib.sha256(data).hexdigest()))
    seen: set[Mode] = set()
    found = print_tables(data, seen)
    found = print_720p_rows(data, seen) or found
    if not found:
        print("no video mode table found\n")


def firmware_files(arguments: list[str]) -> list[Path]:
    """Returns the files named, and the .bin and .zip files found in the folders named."""
    files = []
    for argument in arguments:
        path = Path(argument)
        if path.is_dir():
            files += [p for p in path.rglob("*") if p.is_file() and p.suffix.lower() in (".bin", ".zip")]
        else:
            files.append(path)
    return sorted(files, key=lambda p: str(p).lower())


def main() -> None:
    """Prints the video modes of the files and folders given on the command line."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("paths", nargs="+", help="images (.bin, .zip) or folders")
    files = firmware_files(parser.parse_args().paths)
    if not files:
        sys.exit("no images found")
    for file in files:
        for name, data in images(file):
            print_image(name, data)


if __name__ == "__main__":
    main()
