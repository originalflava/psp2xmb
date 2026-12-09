#!/usr/bin/env python3
"""Writes the XMB Settings > Wave colour swatches (PS3 'Colour' panel):
  swatch.png      32x32 white square, 1px border rgba(0,0,0,.5); tinted by SetColor
  swatch_sel.png  48x48 frame drawn over the selected swatch: 1px white inner
                  border + box-shadow 0 0 8px rgba(255,255,255,.4) outside it
Straight alpha, standard library only."""
import math, os, struct, zlib

def png(path, w, h, px):
    raw = b"".join(b"\0" + b"".join(bytes(px(x, y)) for x in range(w)) for y in range(h))
    def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + \
           chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    open(path, "wb").write(data)
    print(path, len(data), "bytes")

out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture")

def swatch(x, y):
    edge = x == 0 or y == 0 or x == 31 or y == 31
    return (0, 0, 0, 128) if edge else (255, 255, 255, 255)
png(os.path.join(out, "swatch.png"), 32, 32, swatch)

def sel(x, y):
    # the swatch occupies 8..39; its own dark border is at 8 and 39
    cx, cy = x + 0.5, y + 0.5
    inside = 8 <= x <= 39 and 8 <= y <= 39
    if inside:
        ring = x in (9, 38) and 9 <= y <= 38 or y in (9, 38) and 9 <= x <= 38
        return (255, 255, 255, 255) if ring else (0, 0, 0, 0)
    dx = max(8 - cx, 0, cx - 40); dy = max(8 - cy, 0, cy - 40)
    d = math.hypot(dx, dy)  # distance outside the square
    a = 0.4 * math.exp(-(d * d) / (2 * 4.0 * 4.0))  # 8px blur = sigma 4
    return (255, 255, 255, int(round(a * 255)))
png(os.path.join(out, "swatch_sel.png"), 48, 48, sel)
