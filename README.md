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

1. Copy `xmbprobe.suprx` to `ur0:tai/`.
2. Add it under `*main` in config.txt:
   ```ini
   *main
   ur0:tai/xmbprobe.suprx
   ```
3. Reboot. Wait on the home screen for 2 minutes. Swipe between bubble pages,
   open and close a LiveArea, press PS, open the Quick Menu.
4. Remove the line again (it logs a lot), reboot, and send
   `ux0:data/xmbprobe.log`.

If anything goes wrong, hold **L** while booting to skip all plugins.

Widget layout offsets and ScePaf NIDs come from the ScePaf-RE project.
