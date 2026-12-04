#!/usr/bin/env python3
"""Prints the video mode table of an ESPectrum family firmware image (ESPectrum, CPCESP, MSPX).

The driver keeps one row of 16-bit values per mode: horizontal front porch, sync, back porch and
visible pixels, the same for lines, a line divider, sync polarities (0 = positive) and the APLL
settings (sdm0, sdm1, sdm2, o_div; a second pair for other chip revisions). Rows of 17 values
(ESPectrum, MSPX) and 18 values (CPCESP) are recognised.

Usage: video_modes.py FILE_OR_FOLDER [...]     folders are searched recursively for .bin and .zip files
Example: python video_modes.py E:\\emu > modes.txt
"""
import hashlib
import os
import struct
import sys
import zipfile

WIDTHS = {256, 272, 288, 320, 336, 352, 360, 384, 400, 512, 640, 704, 720, 768}


def row(d, off):
    v = struct.unpack_from("<15H", d, off)
    hf, hs, hb, hr, vf, vs, vb, vr, div, hp, vp = v[:11]
    ok = (hr in WIDTHS and 150 <= vr <= 900 and 0 < hs < 128 and hf < 128 and hb < 200 and vf < 80
          and 0 < vs < 20 and vb < 128 and div in (1, 2, 3, 4) and hp < 2 and vp < 2 and v[14] < 64)
    return v if ok else None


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


def table(path, d):
    print("=== %s  (%d bytes, sha256 %s)" % (path, len(d), hashlib.sha256(d).hexdigest()))
    found = False
    seen = set()
    for stride in (34, 36):
        off = 0
        while off < len(d) - stride * 3:
            if row(d, off) and row(d, off + stride) and row(d, off + 2 * stride):
                n = 0
                while row(d, off + n * stride):
                    v = row(d, off + n * stride)
                    seen.add(v)
                    hf, hs, hb, hr, vf, vs, vb, vr, div, hp, vp, s0, s1, s2, od = v
                    px = 40e6 * (4 + s2 + s1 / 256 + s0 / 65536) / (2 * (od + 2)) / 2
                    ht, vt = hf + hs + hb + hr, vf + vs + vb + vr
                    print("%#08x %2d  %3dx%-3d  %8.4f MHz  %6.0f Hz  %5.2f Hz  sync %s%s  h %d %d %d %d  v %d %d %d %d /%d"
                          % (off + n * stride, n, hr, vr // div, px / 1e6, px / ht, px / ht / vt,
                             "+-"[hp], "+-"[vp], hr, hf, hs, hb, vr, vf, vs, vb, div))
                    n += 1
                print()
                found = True
                off += n * stride
            else:
                off += 2
    # single rows with 720p-like timing (about 750 lines, 37-45 kHz), e.g. HDMI modes
    singles = []
    for off in range(0, len(d) - 36, 2):
        v = struct.unpack_from("<15H", d, off)
        hf, hs, hb, hr, vf, vs, vb, vr, div, hp, vp, s0, s1, s2, od = v
        if not (200 <= hr <= 1280 and hr % 8 == 0 and 690 <= vr <= 760 and hs and vs and div in (1, 2, 3, 4)
                and hp < 2 and vp < 2 and hf + hs + hb < 800 and vf + vs + vb < 80 and 4 <= s2 <= 12 and od < 32):
            continue
        if v in seen:
            continue
        seen.add(v)
        px = 40e6 * (4 + s2 + s1 / 256 + s0 / 65536) / (2 * (od + 2)) / 2
        ht, vt = hf + hs + hb + hr, vf + vs + vb + vr
        if 30000 < px / ht < 50000 and 45 < px / ht / vt < 65:
            singles.append("%#08x     %3dx%-3d  %8.4f MHz  %6.0f Hz  %5.2f Hz  sync %s%s  h %d %d %d %d  v %d %d %d %d /%d"
                           % (off, hr, vr // div, px / 1e6, px / ht, px / ht / vt, "+-"[hp], "+-"[vp],
                              hr, hf, hs, hb, vr, vf, vs, vb, div))
    if singles:
        print("possible 720p rows (single):")
        print("\n".join(singles) + "\n")
        found = True
    if not found:
        print("no video mode table found\n")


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
    for f in sorted(files, key=str.lower):
        for name, data in images(f):
            table(name, data)


if __name__ == "__main__":
    main(sys.argv[1:])
