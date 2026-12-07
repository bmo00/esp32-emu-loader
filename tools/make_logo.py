#!/usr/bin/env python3
"""Makes the logo of an emulator for its card in the menu, as the web page of the WiFi mode does.

The image loses its transparent margins, is fitted in 92x28 points of the 64 colours of the menu and
is saved in the format of the loader: "IMG2", width and height (16 bits each), then (count, value)
pairs with a value per point (2 bits of red, green, blue and alpha).

Usage: make_logo.py IMAGE.png FOLDER [SD_ROOT]

Writes SD_ROOT/.loader/logos/FOLDER.img (SD_ROOT: the current folder by default); FOLDER is the
folder of the emulator in /.loader/firmwares. The menu shows it the next time it starts. Only the
Python standard library: PNG images of 8 bits per channel, any colour type, not interlaced.
"""

import argparse
import struct
import sys
import zlib
from dataclasses import dataclass
from pathlib import Path

LOGO_WIDTH, LOGO_HEIGHT = 92, 28
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}  # PNG colour type: grey, RGB, palette, grey+alpha, RGBA
OPAQUE_ALPHA = 100  # points more opaque than this count as the image (margins are cut to them)
MIN_ALPHA = 0.4  # points more transparent than this are left out of the logo
MAX_RUN = 255

Pixel = tuple[int, int, int, int]  # red, green, blue, alpha


@dataclass
class Image:
    """An image as rows of RGBA points."""

    width: int
    height: int
    pixels: list[Pixel]  # row after row

    def at(self, x: int, y: int) -> Pixel:
        """The point at (x, y)."""
        return self.pixels[y * self.width + x]


def paeth(left: int, up: int, up_left: int) -> int:
    """The Paeth predictor of PNG: the neighbour closest to left + up - up_left."""
    estimate = left + up - up_left
    distance_left, distance_up, distance_up_left = (
        abs(estimate - left),
        abs(estimate - up),
        abs(estimate - up_left),
    )
    if distance_left <= distance_up and distance_left <= distance_up_left:
        return left
    return up if distance_up <= distance_up_left else up_left


def unfilter(raw: bytes, height: int, stride: int, channels: int) -> list[bytearray]:
    """Returns the rows of a PNG image with the filter of each row undone."""
    rows = []
    previous = bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        method, line = raw[start], bytearray(raw[start + 1 : start + 1 + stride])
        for i in range(stride):
            left = line[i - channels] if i >= channels else 0
            up, up_left = previous[i], previous[i - channels] if i >= channels else 0
            if method == 1:
                line[i] = (line[i] + left) & 255
            elif method == 2:
                line[i] = (line[i] + up) & 255
            elif method == 3:
                line[i] = (line[i] + (left + up) // 2) & 255
            elif method == 4:
                line[i] = (line[i] + paeth(left, up, up_left)) & 255
        rows.append(line)
        previous = line
    return rows


def read_png(path: Path) -> Image:
    """Reads a PNG image of 8 bits per channel."""
    data = path.read_bytes()
    if data[:8] != PNG_SIGNATURE:
        raise ValueError("not a PNG image")
    pos, compressed, palette, transparency = 8, b"", [], b""
    width = height = depth = colour_type = interlace = 0
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos : pos + 8])
        body = data[pos + 8 : pos + 8 + length]
        pos += 12 + length  # length, type, body and CRC
        if kind == b"IHDR":
            width, height, depth, colour_type, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE":
            palette = [tuple(body[i : i + 3]) for i in range(0, len(body), 3)]
        elif kind == b"tRNS":
            transparency = body
        elif kind == b"IDAT":
            compressed += body
    if depth != 8 or interlace:
        raise ValueError("only PNG images of 8 bits per channel, not interlaced")
    channels = CHANNELS[colour_type]
    rows = unfilter(zlib.decompress(compressed), height, width * channels, channels)

    pixels: list[Pixel] = []
    for line in rows:
        for x in range(width):
            p = line[x * channels : (x + 1) * channels]
            if colour_type == 0:
                pixels.append((p[0], p[0], p[0], 255))
            elif colour_type == 2:
                pixels.append((p[0], p[1], p[2], 255))
            elif colour_type == 3:
                alpha = transparency[p[0]] if p[0] < len(transparency) else 255
                pixels.append((*palette[p[0]], alpha))
            elif colour_type == 4:
                pixels.append((p[0], p[0], p[0], p[1]))
            else:
                pixels.append((p[0], p[1], p[2], p[3]))
    return Image(width, height, pixels)


def opaque_box(image: Image) -> tuple[int, int, int, int]:
    """Returns the left, top, width and height of the image without its transparent margins."""
    xs = [i % image.width for i, p in enumerate(image.pixels) if p[3] > OPAQUE_ALPHA]
    ys = [i // image.width for i, p in enumerate(image.pixels) if p[3] > OPAQUE_ALPHA]
    if not xs:
        raise ValueError("the image is empty")
    return min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1


def logo_point(image: Image, x0: float, x1: float, y0: float, y1: float) -> int:
    """Returns the value of a point of the logo: the average of the image under it (premultiplied by alpha)."""
    red = green = blue = alpha = 0.0
    count = 0
    for y in range(int(y0), max(int(y0) + 1, int(-(-y1 // 1)))):
        for x in range(int(x0), max(int(x0) + 1, int(-(-x1 // 1)))):
            r, g, b, a = image.at(x, y)
            red, green, blue, alpha = red + r * a, green + g * a, blue + b * a, alpha + a
            count += 1
    if alpha / count / 255 < MIN_ALPHA:
        return 0
    r, g, b = (round(c / count / 255 / 85) for c in (red, green, blue))  # colour times alpha, 0 to 3
    return r | g << 2 | b << 4 | 0xC0


def run_length(values: list[int]) -> bytes:
    """Returns the values as (count, value) pairs."""
    out = bytearray()
    i = 0
    while i < len(values):
        run = 1
        while i + run < len(values) and run < MAX_RUN and values[i + run] == values[i]:
            run += 1
        out += bytes((run, values[i]))
        i += run
    return bytes(out)


def make_logo(image: Image) -> tuple[bytes, int, int]:
    """Returns the logo file of an image, and its width and height."""
    left, top, width, height = opaque_box(image)
    scale = min(LOGO_WIDTH / width, LOGO_HEIGHT / height)
    logo_width, logo_height = max(1, round(width * scale)), max(1, round(height * scale))
    step_x, step_y = width / logo_width, height / logo_height
    values = [
        logo_point(
            image, left + x * step_x, left + (x + 1) * step_x, top + y * step_y, top + (y + 1) * step_y
        )
        for y in range(logo_height)
        for x in range(logo_width)
    ]
    header = b"IMG2" + struct.pack("<HH", logo_width, logo_height)
    return header + run_length(values), logo_width, logo_height


def main() -> None:
    """Writes the logo of the image given on the command line."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("image", type=Path, help="PNG image")
    parser.add_argument("folder", help="folder of the emulator in /.loader/firmwares")
    parser.add_argument("root", nargs="?", type=Path, default=Path(), help="root of the SD card (default: .)")
    args = parser.parse_args()
    image, folder, root = args.image, args.folder, args.root
    if not folder or not all(c.isalnum() or c in "-_" for c in folder):
        sys.exit("the folder of the emulator: letters, digits, - and _")
    data, width, height = make_logo(read_png(image))
    out = root / ".loader" / "logos" / (folder.lower() + ".img")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(data)
    print(f"{out}: {width}x{height}, {len(data)} bytes")


if __name__ == "__main__":
    main()
