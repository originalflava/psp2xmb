"""PS3 XMB icons from the user's extracted set (user: "100% correct" source).

    python tools/ps3_icons.py [source folder, default assets/ps3_icons/src]

Only needed to regenerate the icons: the build uses the PNGs already in git.

The folder holds pairs: nN.png (N even) is the icon - white, shape in alpha,
alpha 127 = empty, 255 = full - and nN-1.png (odd, greyscale) is its blurred
glow. The PS3 draws the glow behind the icon ("they meld together"); here the
glow goes in at 35% white, then the icon on top. Writes:
  assets/ps3_icons/nN.png       the composited 128 px icons (all pairs)
  shell/rco/texture/cat_*.png   64 px category icons (in the RCO, resident)
  shell/icons/cat_*.png         96 px, only the selected category loads one
  shell/icons/sys_*.png         128 px system app icons (cache-converted to 64)
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "assets", "ps3_icons", "src")

CATS = {  # user's mapping: the Settings category is the wrench, Utilities the card (n58)
    "settings": 46, "photo": 6, "music": 8, "video": 10, "game": 12,
    "network": 14, "utilities": 58, "emulators": 56,
}
XMBSET = 48  # the XMB Settings row itself (shell/icons/cat_xmbsettings.png, 128 px)
SYS = {  # system apps (shell/main.cpp k_sys_ps3)
    "settings": 46, "friends": 16, "remoteplay": 70, "store": 2, "messages": 68,
}
GLOW = 0.35


def icon(n):
    ic = Image.open(os.path.join(SRC, "n%d.png" % n)).convert("RGBA")
    a = ic.getchannel("A").point(lambda v: max(0, v - 127) * 255 // 128)
    out = Image.new("RGBA", ic.size, (255, 255, 255, 0))
    gp = os.path.join(SRC, "n%d.png" % (n - 1))
    if os.path.exists(gp):
        g = Image.open(gp).convert("L").point(lambda v: int(v * GLOW))
        out = Image.merge("RGBA", (*Image.new("RGB", ic.size, (255, 255, 255)).split(), g))
    top = Image.merge("RGBA", (*Image.new("RGB", ic.size, (255, 255, 255)).split(), a))
    return Image.alpha_composite(out, top)


def scaled(im, px):
    # all colour is white: scaling the alpha alone is premultiplied-correct
    a = im.getchannel("A").resize((px, px), Image.LANCZOS)
    return Image.merge("RGBA", (*Image.new("RGB", (px, px), (255, 255, 255)).split(), a))


def main():
    out = os.path.join(ROOT, "assets", "ps3_icons")
    os.makedirs(out, exist_ok=True)
    for f in os.listdir(out):
        if f.endswith(".png"):
            os.remove(os.path.join(out, f))
    for n in range(2, 71, 2):
        if os.path.exists(os.path.join(SRC, "n%d.png" % n)):
            icon(n).save(os.path.join(out, "n%d.png" % n))
    tex = os.path.join(ROOT, "shell", "rco", "texture")
    hd = os.path.join(ROOT, "shell", "icons")
    os.makedirs(hd, exist_ok=True)
    for name, n in CATS.items():
        im = icon(n)
        scaled(im, 64).save(os.path.join(tex, "cat_%s.png" % name))
        scaled(im, 96).save(os.path.join(hd, "cat_%s.png" % name))
    icon(XMBSET).save(os.path.join(hd, "cat_xmbsettings.png"))
    for name, n in SYS.items():
        icon(n).save(os.path.join(hd, "sys_%s.png" % name))
    print("ok:", SRC)


main()
