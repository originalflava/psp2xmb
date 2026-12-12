"""PS3 XMB icons from the user's set (white, shape in alpha, 128 px PNGs).

    python tools/ps3_icons.py <source folder> <psp2gxt.exe>

Source: icon_NN_128x128.png (NN = 01..70). psp2gxt (Sony SDK, never in git)
turns DXT5 .dds into swizzled .gxt: a quarter of a PNG's image memory
(64 px: 4 KB, not 16; 128 px: 16 KB, not 64). Writes:
  assets/ps3_icons/icon_NN.png           the 70 source icons (reference)
  shell/rco/texture/cat_*.gxt            64 px category icons (RCO, resident)
  shell/rco/texture/folder*.gxt          128 px folder icons (RCO, resident)
  shell/rco/texture/*_glow.gxt           the focus and row glows (from assets/rco_src)
  shell/icons/cat_*.gxt                  128 px, the selected category (16 KB)
  shell/icons/cat_*.png                  96 px fallback if paf refuses a .gxt file
  shell/icons/cat_xmbsettings.gxt        64 px, the XMB Settings row (4 KB)
  shell/icons/sys_*.gxt                  64 px Sony app icons (4 KB, copied to the cache as they are)
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC, GXT = sys.argv[1], sys.argv[2]

CATS = {  # user: Settings category = wrench, the Settings app = toolbox
    "settings": 23, "photo": 3, "music": 4, "video": 5, "game": 6,
    "network": 7, "utilities": 29, "emulators": 28,
}
FOLDERS = {"folder": 63, "folder_game": 64, "folder_emu": 67}  # user: Games / Emulators folders
GLOWS = ("focus_glow", "row_glow")  # 64x64 16 KB -> 4 KB, 64x16 4 KB -> 1 KB
XMBSET = 24  # the XMB Settings row
SYS = {  # Sony apps (shell/main.cpp k_sys_ps3), user's picks
    "store": 1, "settings": 2, "photos": 3, "music": 4, "videos": 5, "browser": 7,
    "friends": 8, "calendar": 27, "email": 34, "messages": 34, "remoteplay": 35,
    "trophies": 40, "welcomepark": 45, "near": 59, "party": 60, "contentmanager": 62,
}


def icon(n):
    # the user's source PNGs are stored upside down (user, on the Vita): turned upright here
    return Image.open(os.path.join(SRC, "icon_%02d_128x128.png" % n)).convert("RGBA").transpose(Image.FLIP_TOP_BOTTOM)


def scaled(im, px):
    # all colour is white: scaling the alpha alone is premultiplied-correct
    a = im.getchannel("A").resize((px, px), Image.LANCZOS)
    return Image.merge("RGBA", (*Image.new("RGB", (px, px), (255, 255, 255)).split(), a))


def gxt(im, px, out):
    with tempfile.TemporaryDirectory() as t:
        dds = os.path.join(t, "i.dds")
        (im if px is None else scaled(im, px)).save(dds, pixel_format="DXT5")
        subprocess.run([GXT, "-i", dds, "-o", out], check=True, stdout=subprocess.DEVNULL)
    with open(out, "rb") as f:
        h = f.read(64)
    assert h[:4] == b"GXT\0" and h[52:56] == b"\0\0\0\x87", out  # UBC3 (DXT5)


def main():
    ref = os.path.join(ROOT, "assets", "ps3_icons")
    tex = os.path.join(ROOT, "shell", "rco", "texture")
    hd = os.path.join(ROOT, "shell", "icons")
    for f in os.listdir(ref):
        if f.endswith(".png"):
            os.remove(os.path.join(ref, f))
    for n in range(1, 71):
        p = os.path.join(SRC, "icon_%02d_128x128.png" % n)
        if os.path.exists(p):
            icon(n).save(os.path.join(ref, "icon_%02d.png" % n))  # upright
    for f in os.listdir(hd):
        if f.startswith(("cat_", "sys_")) and f.endswith((".png", ".gxt")):
            os.remove(os.path.join(hd, f))
    for name, n in CATS.items():
        im = icon(n)
        gxt(im, 64, os.path.join(tex, "cat_%s.gxt" % name))
        gxt(im, 128, os.path.join(hd, "cat_%s.gxt" % name))
        scaled(im, 96).save(os.path.join(hd, "cat_%s.png" % name))
    for name in GLOWS:  # white glows, kept as their own size (assets/rco_src/*.png)
        gxt(Image.open(os.path.join(ROOT, "assets", "rco_src", name + ".png")).convert("RGBA"), None, os.path.join(tex, name + ".gxt"))
    for name, n in FOLDERS.items():
        gxt(icon(n), 128, os.path.join(tex, "%s.gxt" % name))
    gxt(icon(XMBSET), 64, os.path.join(hd, "cat_xmbsettings.gxt"))
    for name, n in SYS.items():
        gxt(icon(n), 64, os.path.join(hd, "sys_%s.gxt" % name))
    print("ok:", SRC)


main()
