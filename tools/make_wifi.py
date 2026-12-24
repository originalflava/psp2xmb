#!/usr/bin/env python3
"""Writes shell/rco/texture/wifi_1.png .. wifi_3.png: the small white Wi-Fi
fan shown left of the date while connected (1 to 3 bars; bars above the
signal stay faint). 20x16, drawn 1:1, with bolt.png's soft dark shadow so it
reads over any wave. 8x8 supersampled, straight alpha, stdlib only."""
import math, os, struct, zlib
W, H, SS = 20, 16, 8
CX, CY = 10.0, 13.0                             # the fan's point (texture px)
BARS = [(0.0, 3.4), (5.3, 7.5), (9.4, 11.6)]    # inner / outer radius, inside out
HALF = math.radians(45)
OFF = 0.28                                      # a bar above the signal

def cover(bar, dx=0.0, dy=0.0):
    r0, r1 = bar
    out = []
    for y in range(H):
        row = []
        for x in range(W):
            s = 0
            for j in range(SS):
                for i in range(SS):
                    px, py = x + (i + .5) / SS - dx - CX, CY - (y + (j + .5) / SS - dy)
                    s += r0 <= math.hypot(px, py) <= r1 and py > 0 and abs(math.atan2(px, py)) <= HALF
            row.append(s / (SS * SS))
        out.append(row)
    return out

def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)

for lit in (1, 2, 3):
    gain = [1.0 if k < lit else OFF for k in range(3)]
    parts, sparts = [cover(b) for b in BARS], [cover(b, 0.6, 0.6) for b in BARS]
    mix = lambda p: [[min(1.0, sum(p[k][y][x] * gain[k] for k in range(3))) for x in range(W)] for y in range(H)]
    fan, shadow = mix(parts), mix(sparts)
    raw = b""
    for y in range(H):
        raw += b"\0"
        for x in range(W):
            near = [shadow[yy][xx] for yy in range(max(0, y - 1), min(H, y + 2)) for xx in range(max(0, x - 1), min(W, x + 2))]
            b, s = fan[y][x], sum(near) / 9 * 0.3
            a = b + s * (1 - b)
            v = int(255 * (b / a) + 0.5) if a > 0 else 0
            raw += bytes((v, v, v, int(a * 255 + 0.5)))
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)) + \
          chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "wifi_%d.png" % lit)
    open(out, "wb").write(png)
    print(out, len(png), "bytes")
