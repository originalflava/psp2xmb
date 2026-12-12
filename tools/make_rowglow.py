#!/usr/bin/env python3
"""Writes assets/rco_src/row_glow.png (tools/ps3_icons.py turns it into the rco gxt): the PS3 soft white glow behind the
selected row of the Triangle / settings lists (64x16, stretched to 360x44).
A rounded bar with a gaussian falloff, white, straight alpha. Stdlib only."""
import math, os, struct, zlib
W, H = 64, 16
rows = []
for y in range(H):
    r = b"\0"
    for x in range(W):
        # distance outside an inner bar (x 10..54, y 7..9), soft edge sigma ~3.5 px
        dx = max(10 - (x + .5), 0, (x + .5) - 54)
        dy = max(7 - (y + .5), 0, (y + .5) - 9)
        a = math.exp(-(dx * dx + dy * dy) / (2 * 3.5 * 3.5))
        r += bytes((255, 255, 255, int(round(a * 255))))
    rows.append(r)
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b"")
out = os.path.join(os.path.dirname(__file__), "..", "assets", "rco_src", "row_glow.png")
open(out, "wb").write(png)
print(out, len(png), "bytes")
