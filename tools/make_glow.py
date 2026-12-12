#!/usr/bin/env python3
"""Writes assets/rco_src/focus_glow.png (tools/ps3_icons.py turns it into the rco gxt): 64x64 soft white glow (straight
alpha) drawn behind the selected item's icon. Standard library only."""
import os, struct, zlib

N = 64
def alpha(x, y):
    dx, dy = (x + 0.5 - N / 2) / (N / 2), (y + 0.5 - N / 2) / (N / 2)
    d = (dx * dx + dy * dy) ** 0.5
    return 0 if d >= 1 else int(round(230 * (1 - d) ** 2.2))

raw = b"".join(b"\0" + b"".join(bytes((255, 255, 255, alpha(x, y))) for x in range(N)) for y in range(N))
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
out = os.path.join(os.path.dirname(__file__), "..", "assets", "rco_src", "focus_glow.png")
open(out, "wb").write(png)
print(out, len(png), "bytes")
