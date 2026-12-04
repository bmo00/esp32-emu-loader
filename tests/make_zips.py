#!/usr/bin/env python3
"""Zip files for the tests: stored, deflated with two images, encrypted (flag only) and not a zip."""
import os
import random
import sys
import zipfile

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
rnd = random.Random(7)
# compressible but varied, longer than the 32 KB window of deflate
data = bytes(rnd.choice(b"ESPectrum CPCESP MSPX \x00\xff") if i % 5 else rnd.randrange(256) for i in range(300000))
other = data[::-1]
open(os.path.join(out, "image.bin"), "wb").write(data)
open(os.path.join(out, "other.bin"), "wb").write(other)

with zipfile.ZipFile(os.path.join(out, "stored.zip"), "w", zipfile.ZIP_STORED) as z:
    z.writestr("image.bin", data)
with zipfile.ZipFile(os.path.join(out, "deflated.zip"), "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("notes.txt", "not an image")
    z.writestr("1.0/MSPX.0.30.alpha.bin", data)
    z.writestr("MSPX.0.31.alpha.bin", other)
    z.comment = b"a comment at the end"
# long comment: the end record is not in the last 1 KB piece read
with zipfile.ZipFile(os.path.join(out, "comment.zip"), "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("a/MSPX.0.40.alpha.bin", other)
    z.comment = bytes(rnd.randrange(32, 127) for _ in range(3000))
# same as stored.zip with the "encrypted" flag set in both headers
raw = bytearray(open(os.path.join(out, "stored.zip"), "rb").read())
for sig in (b"PK\x03\x04", b"PK\x01\x02"):
    i = raw.find(sig)
    flag = i + (6 if sig == b"PK\x03\x04" else 8)
    raw[flag] |= 1
open(os.path.join(out, "encrypted.zip"), "wb").write(raw)
open(os.path.join(out, "broken.zip"), "wb").write(b"this is not a zip file" * 10)
