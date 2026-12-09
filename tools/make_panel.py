#!/usr/bin/env python3
"""Writes shell/rco/texture/opt_panel.png: the Triangle (Options) panel as a
PS3 XMB side panel, from these CSS rules (PAF planes have no gradients or
shadows, so they are baked into a 420x4 strip stretched to 420x544):
  background: linear-gradient(to right, rgba(20,20,25,.65) 0%,
              rgba(5,5,8,.9) 15%, rgba(0,0,0,.95) 100%)   (panel 380 px)
  border-left: 1px solid rgba(255,255,255,.3)
  box-shadow: -15px 0 25px rgba(0,0,0,.85)   (the 40 px left of the panel)
  box-shadow: inset 4px 0 10px rgba(0,0,0,.6)
RGB is stored x4 (s0 = 80,80,100) and the plugin tints it with SetColor:
0.25 grey = exactly the CSS colours (PS3 Black), a colorway's colour tints it.
The slit is opaque white in the texture, so it reads as the tint's brightest.
Straight alpha, standard library only."""
import math, os, struct, zlib

SHADOW, PANEL = 40, 380
W, H = SHADOW + PANEL, 4

def over(top, bot):  # straight-alpha "top over bot"
    ta, ba = top[3], bot[3]
    a = ta + ba * (1 - ta)
    if a <= 0: return (0, 0, 0, 0)
    return tuple((top[i] * ta + bot[i] * ba * (1 - ta)) / a for i in range(3)) + (a,)

def lerp(a, b, t): return tuple(a[i] + (b[i] - a[i]) * t for i in range(4))

def erf_cdf(x, sigma):  # how much of a blurred edge covers x
    return 0.5 * (1 + math.erf(x / (sigma * math.sqrt(2))))

def gradient(p):  # p: 0..1 across the panel
    s0, s1, s2 = (20/255, 20/255, 25/255, .65), (5/255, 5/255, 8/255, .90), (0, 0, 0, .95)
    g = lerp(s0, s1, p / .15) if p < .15 else lerp(s1, s2, (p - .15) / .85)
    return (g[0] * 4, g[1] * 4, g[2] * 4, g[3])

row = []
for x in range(W):
    if x < SHADOW:
        # outer shadow: the panel box moved 15 px left, blurred 25 px (sigma 12.5)
        d = x + 0.5 - (SHADOW - 15)
        px = (0, 0, 0, .85 * erf_cdf(d, 12.5))
    else:
        p = (x - SHADOW + 0.5) / PANEL
        px = gradient(p)
        depth = x - SHADOW + 0.5  # inset: a 4 px offset edge blurred 10 px
        px = over((0, 0, 0, .6 * (1 - erf_cdf(depth - 4, 5))), px)
        if x == SHADOW: px = (1, 1, 1, .9)  # the slit (tinted to the panel's brightest)
    row.append(bytes(int(round(c * 255)) for c in px))

raw = b"".join(b"\0" + b"".join(row) for _ in range(H))
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "opt_panel.png")
open(out, "wb").write(png)
print(out, len(png), "bytes")
