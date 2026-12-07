#!/usr/bin/env python3
"""Draws xmbshell's own category icons (simple white glyphs, transparent).

Original artwork made for xmbshell; not Sony's XMB icons."""
import math, os, sys
from PIL import Image, ImageDraw

S = 4  # supersampling
N = 96

def canvas():
    im = Image.new("RGBA", (N * S, N * S), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)

OUT = 64  # stored size: 16 KB of texture memory each (drawn at up to 84 px)

def save(im, path):
    im.resize((OUT, OUT), Image.LANCZOS).save(path)

W = (255, 255, 255, 255)

def settings(d):  # gear: eight teeth around a ring
    c = N * S / 2
    for k in range(8):
        a = math.radians(k * 45)
        dx, dy = math.cos(a), math.sin(a)
        px, py = -dy, dx
        r0, r1, w = 22 * S, 38 * S, 7 * S
        d.polygon([(c + dx * r0 + px * w, c + dy * r0 + py * w), (c + dx * r1 + px * w * 0.8, c + dy * r1 + py * w * 0.8),
                   (c + dx * r1 - px * w * 0.8, c + dy * r1 - py * w * 0.8), (c + dx * r0 - px * w, c + dy * r0 - py * w)], fill=W)
    d.ellipse([c - 28 * S, c - 28 * S, c + 28 * S, c + 28 * S], fill=W)
    d.ellipse([c - 12 * S, c - 12 * S, c + 12 * S, c + 12 * S], fill=(0, 0, 0, 0))

def photo(d):  # frame with a sun and a hill
    d.rounded_rectangle([12 * S, 20 * S, 84 * S, 76 * S], radius=6 * S, outline=W, width=6 * S)
    d.ellipse([60 * S, 30 * S, 72 * S, 42 * S], fill=W)
    d.polygon([(20 * S, 68 * S), (42 * S, 42 * S), (58 * S, 60 * S), (66 * S, 52 * S), (78 * S, 68 * S)], fill=W)

def music(d):  # beamed notes
    d.line([(38 * S, 22 * S), (38 * S, 70 * S)], fill=W, width=6 * S)
    d.line([(72 * S, 16 * S), (72 * S, 62 * S)], fill=W, width=6 * S)
    d.polygon([(35 * S, 22 * S), (75 * S, 13 * S), (75 * S, 25 * S), (35 * S, 34 * S)], fill=W)
    d.ellipse([20 * S, 62 * S, 41 * S, 78 * S], fill=W)
    d.ellipse([54 * S, 54 * S, 75 * S, 70 * S], fill=W)

def video(d):  # screen with a play triangle
    d.rounded_rectangle([12 * S, 22 * S, 84 * S, 72 * S], radius=8 * S, outline=W, width=6 * S)
    d.polygon([(40 * S, 34 * S), (40 * S, 60 * S), (62 * S, 47 * S)], fill=W)

def game(d):  # controller outline with a d-pad and two buttons
    d.rounded_rectangle([10 * S, 30 * S, 86 * S, 68 * S], radius=18 * S, outline=W, width=6 * S)
    d.rectangle([25 * S, 45 * S, 39 * S, 51 * S], fill=W)
    d.rectangle([29 * S, 41 * S, 35 * S, 55 * S], fill=W)
    d.ellipse([58 * S, 41 * S, 66 * S, 49 * S], fill=W)
    d.ellipse([68 * S, 49 * S, 76 * S, 57 * S], fill=W)

def network(d):  # globe
    c = N * S / 2
    r = 34 * S
    d.ellipse([c - r, c - r, c + r, c + r], outline=W, width=5 * S)
    d.ellipse([c - r * 0.45, c - r, c + r * 0.45, c + r], outline=W, width=4 * S)
    d.line([(c - r, c), (c + r, c)], fill=W, width=4 * S)
    d.line([(c - r * 0.86, c - r * 0.5), (c + r * 0.86, c - r * 0.5)], fill=W, width=3 * S)
    d.line([(c - r * 0.86, c + r * 0.5), (c + r * 0.86, c + r * 0.5)], fill=W, width=3 * S)

def utilities(d):  # toolbox with a handle
    d.rounded_rectangle([34 * S, 16 * S, 62 * S, 34 * S], radius=5 * S, outline=W, width=6 * S)
    d.rounded_rectangle([12 * S, 30 * S, 84 * S, 78 * S], radius=6 * S, fill=W)
    d.rectangle([12 * S, 48 * S, 84 * S, 53 * S], fill=(0, 0, 0, 0))
    d.rounded_rectangle([42 * S, 44 * S, 54 * S, 58 * S], radius=2 * S, fill=W)

def emulators(d):  # game cartridge
    d.rounded_rectangle([20 * S, 12 * S, 76 * S, 84 * S], radius=6 * S, fill=W)
    d.rectangle([28 * S, 22 * S, 68 * S, 50 * S], fill=(0, 0, 0, 0))
    for i in range(5):
        x = 26 + i * 10
        d.rectangle([x * S, 70 * S, (x + 5) * S, 84 * S], fill=(0, 0, 0, 0))
    d.rectangle([20 * S, 60 * S, 76 * S, 64 * S], fill=(0, 0, 0, 0))

out = sys.argv[1] if len(sys.argv) > 1 else "shell/rco/texture"
os.makedirs(out, exist_ok=True)
for name, fn in [("settings", settings), ("photo", photo), ("music", music), ("video", video),
                 ("game", game), ("network", network), ("utilities", utilities), ("emulators", emulators)]:
    im, d = canvas()
    fn(d)
    save(im, os.path.join(out, f"cat_{name}.png"))
print("icons written to", out)
