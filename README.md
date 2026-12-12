<h1 align="center">
  <img src="docs/logo.png" width="80%" alt="psp2xmb">
</h1>

**The PS3 XrossMediaBar, living inside your PS Vita's home screen.**

psp2xmb is a taiHEN plugin that turns the LiveArea home screen into a full PS3-style XMB: categories across, your games and apps down, the wave rolling behind it all. It runs inside SceShell itself, so it's always there when you press PS, and Sony's system still runs everything under it.

<p align="center">
  <img src="docs/screenshots/xmb_settings.png" width="49%" alt="psp2xmb: the Settings category with XMB Settings">
  <img src="docs/screenshots/xmb_utilities.png" width="49%" alt="psp2xmb: the Utilities category">
</p>

> Tested on **PS Vita 2000 (Slim), firmware 3.65 with Enso**.
>
> On my Vita (46 apps), the XMB is ready about 1.7 s after the home screen appears at boot, and reading the apps takes about 0.6 s. After that it's always there behind the PS button. These are my readings; yours will vary with how many apps you have.

---

## Features

**The XMB**
- PS3 layout and motion: the category bar, an item list that scrolls up and down, the focus glow, and the label animations.
- PS3 icons for the categories, folders and Sony's own apps (Store, Settings, Browser, Friends and more), stored as GPU-ready DXT5 textures.
- Two icon styles (XMB Settings > Display > Icon style): **PS3 Style** shows each game's LiveArea image as a card; **Vita Style** shows the round bubble icons.
- Eight categories: **Settings, Photo, Music, Video, Game, Network, Utilities, Emulators**. Your apps are sorted into them automatically.
- **Custom categories**: make your own, rename them, reorder them, and delete one with Triangle.
- **Folders**: group apps inside a category. Opening a folder slides it aside, PS3-style.
- **Arrange mode**: pick up a category and carry it to a new spot.
- **Wallpaper (test)**: put a PNG named `wallpaper.png` in `ux0:data/psp2xmb/` or next to the rco in `ur0:data/psp2xmb/` (480 x 272 or 512 x 256 works best). It is turned into a 64 KB DXT1 texture once and shown behind the XMB instead of the wave. Delete the file to get the wave back.
- **Your own names**: put `TITLEID=Name` lines in `ux0:data/psp2xmb/names.txt` (for example `PSPEMU007=Policenauts`) to rename any game or app.
- A clock, date and battery readout, top right.

**Your apps**
- Every app in `ux0:app` and the system apps in `vs0:app`.
- Sort by most recently played, or alphabetically.
- Triangle menu on any app: **Start, Information, Move to, Move to Folder, Hide, Rename, Delete**.
- Hidden apps can be brought back in XMB Settings.
- Press X on a LiveArea to start the app, just like tapping its Start gate.

**ROMs and emulators** **[WIP]**
- Optional: ROMs in `ux0:roms/<console>/` appear in the Emulators category.
- They start straight into RetroArch with the right core.
- You can choose an emulator per console.

**Theme**
- **Live wave colours**: presets plus a custom colour editor. They apply instantly, and nothing on flash is touched.
- Optional custom category icons from a theme folder.

**Built to stay out of the way**
- Small memory footprint. It never holds LiveArea textures, and all file I/O runs off the UI thread.
- The quick menu, app switcher, LiveAreas and every Sony app keep working.
- **Boot guard**: if a boot ever fails, psp2xmb turns itself off for the next boot, so your Vita always comes back. Hold **L** while booting to skip plugins entirely.

---

## Install

1. Download the latest release zip.
2. Copy `psp2xmb.suprx` to `ur0:tai/`.
3. Copy the `psp2xmb` folder (it holds `psp2xmb.rco` and `icons/`) to `ur0:data/`. You should end up with:
   ```
   ur0:data/psp2xmb/psp2xmb.rco
   ur0:data/psp2xmb/icons/*.gxt
   ```
   When updating, replace the whole `icons` folder: the icons are `.gxt` files now, and older `.png` icons there are no longer used.
4. Add the plugin under `*main` in `ur0:tai/config.txt`:
   ```
   *main
   ur0:tai/psp2xmb.suprx
   ```
5. Reboot.

**Tip:** psp2xmb works nicely with NoLockScreen (`ur0:tai/nolockscreen.suprx`): wake the Vita and you land straight on the XMB.

### Uninstall
Remove the `ur0:tai/psp2xmb.suprx` line from `config.txt` and reboot. Your settings stay in `ux0:data/psp2xmb/` in case you come back.

---

## Controls

| Button | On the XMB |
|---|---|
| D-pad / left stick | Move through categories and items |
| X | Start / open |
| O | Back |
| Triangle | Options for the selected item or category |
| PS | SceShell's app switcher, as usual |

All XMB settings are in **Settings → XMB Settings**.

---

## Troubleshooting & Bug Reports

If you encounter an issue, please turn on **Debug log** in the psp2xmb settings (**Settings → XMB Settings → Display → Debug log**), reproduce the bug, and attach your `ur0:data/psp2xmb/psp2xmb.log` file to a GitHub issue.

- With Debug log off, psp2xmb still writes boot information and every error, so there's always something to go on.
- If the Vita crashed and rebooted, the log of that session is kept as `ur0:data/psp2xmb/psp2xmb.old.log`. Attach that one too.

**Issues are open for business.** Bug reports, feature ideas, and screenshots of your setup are all welcome.

---

## Building

You need Docker. The build runs in the `vitasdk/vitasdk` image; `tools/setup_paf.sh` installs the ScePaf headers and the RCO compiler.

```
bash scripts/build.sh
```

The output goes to `build/shell/`: `psp2xmb.suprx`, `psp2xmb.rco`, and `icons/`. CI builds the same thing on every push.

The icon textures are already in the repo. To remake them (`tools/ps3_icons.py`), you also need `psp2gxt.exe` from Sony's SDK, which isn't included.

## Credits

- Wave parameter layout from [psp2wpp](https://github.com/Princess-of-Sleeping/psp2wpp) by Princess-of-Sleeping (MIT).
- Built with [VitaSDK](https://vitasdk.org) and taiHEN.
