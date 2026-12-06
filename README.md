# xmbshell

Turning the PS Vita home screen into an XMB, from inside SceShell.

## Step 1: probe

`xmbprobe.suprx` maps SceShell's UI. It changes nothing on screen: it hooks
ScePaf, the UI framework SceShell is built with, and writes what it sees to
`ux0:data/xmbprobe.log`:

- every PAF plugin SceShell loads, and every plugin name it looks up
- every page SceShell opens or closes, with its full widget tree
  (class, name, hash, position, size, children)
- 30 s and 90 s after boot: the trees of all pages still open

### Use

1. Copy `xmbprobe.skprx` and `xmbprobe.suprx` to `ur0:tai/`.
2. Add both to config.txt, into your existing sections:
   ```ini
   *KERNEL
   ur0:tai/xmbprobe.skprx

   *main
   ur0:tai/xmbprobe.suprx
   ```
3. Reboot. Wait on the home screen for 2 minutes. Swipe between bubble pages,
   open and close a LiveArea, press PS, open the Quick Menu.
4. Remove both lines again (it logs a lot), reboot, and send
   `ux0:data/xmbprobe.log`.

Safety: every read of SceShell's memory goes through the kernel helper, which
returns an error for a bad address instead of crashing SceShell. If a boot
still crashes, the next boot starts with the probe switched off
(`ux0:data/xmbprobe.boot` marks a boot in progress). Holding **L** while
booting skips all plugins.

Widget layout offsets and ScePaf NIDs come from the ScePaf-RE project.

## xmbshell (in progress)

`xmbshell.suprx` (under `*main`) with its resources at
`ur0:data/xmbshell/xmbshell.rco`: hides SceShell's bubbles and draws the XMB
in their place, inside SceShell. Log: `ux0:data/xmbshell.log`.

### Your own PSP theme icons

xmbshell ships only its own simple icons. If you have the textures of a PSP
theme (your own copy), put them in `ux0:data/xmbshell/theme/` with their
original names and xmbshell uses them instead:

| Category | File |
|---|---|
| Settings | `tex_system.32bit.png` |
| Photo | `tex_photo.32bit.png` |
| Music | `tex_music.32bit.png` |
| Video | `tex_video.32bit.png` |
| Game | `tex_game.32bit.png` |
| Network | `tex_network.32bit.png` |

(`tex_*.png` without `.32bit` works too.) These files are never part of this
repository or its downloads.
