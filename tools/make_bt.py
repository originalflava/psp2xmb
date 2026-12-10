"""Bluetooth rune for the top-left status line (16x24, white, straight alpha).
Drawn 8x larger with round line caps, then box-filtered down."""
import os
from PIL import Image, ImageDraw

W, H, S = 16, 24, 8
big = Image.new("L", (W * S, H * S), 0)
d = ImageDraw.Draw(big)
x0, x1, xm = 3.5 * S, 12.5 * S, 8 * S
top, bot, mid = 2 * S, 22 * S, 12 * S
q1, q3 = 7 * S, 17 * S
lw = int(2.0 * S)
pts = [(x0, q1), (x1, q3), (xm, bot), (xm, top), (x1, q1), (x0, q3)]
d.line(pts, fill=255, width=lw, joint="curve")
for p in pts:
    d.ellipse([p[0] - lw / 2, p[1] - lw / 2, p[0] + lw / 2, p[1] + lw / 2], fill=255)
a = big.resize((W, H), Image.BOX)
im = Image.merge("RGBA", (*Image.new("RGB", (W, H), (255, 255, 255)).split(), a))
out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "bt.png")
im.save(out)
print(out)
