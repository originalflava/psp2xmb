<h1 align="center">
  <img src="docs/logo.png" width="80%" alt="psp2xmb">
</h1>

<p align="center"><b>The PS3 XrossMediaBar, living inside your PS Vita's home screen.</b></p>

<p align="center">
  <a href="https://github.com/originalflava/psp2xmb/releases/latest">Download</a> ·
  <a href="#install">Install</a> ·
  <a href="#features">Features</a> ·
  <a href="#custom-icons">Custom icons</a> ·
  <a href="#troubleshooting--bug-reports">Bug reports</a>
</p>

psp2xmb is a taiHEN plugin that turns the LiveArea home screen into a PS3-style XMB: categories across, your games and apps down, the wave rolling behind it all. It runs inside SceShell itself, so it's there every time you press PS, and Sony's system keeps running everything underneath: the quick menu, the app switcher, LiveAreas, notifications and every Sony app.

<p align="center">
  <img src="docs/screenshots/xmb_game.png" width="49%" alt="psp2xmb: the Game category on the PS3 Black wave">
  <img src="docs/screenshots/xmb_sunset.png" width="49%" alt="psp2xmb: the Game category on a custom orange wave">
</p>

> Tested on **PS Vita 2000 (Slim), firmware 3.65 with Enso**.
>
> On my Vita (46 apps), the XMB is ready about 1.7 s after the home screen appears at boot, and reading the apps takes about 0.6 s. These are my readings; yours will vary with how many apps you have.

---

## Features

### The XMB
- **PS3 layout and motion**: the category bar across, the item list up and down, the focus glow, the label animations, and the folder slide.
- **PS3 icons** for every category, folders and Sony's own apps (Store, Settings, Browser, Friends and more), stored as GPU-ready DXT5 textures.
- **Two icon styles** (Display > Icon style):
  - **PS3 Style**: each game's LiveArea image as a wide card. The selected row gets a sharp, full-size copy.
  - **Vita Style**: the round bubble icons.
- **Clock, date and battery** top right, PS3-style, with a charging bolt.
- **Wi-Fi icon** left of the date while connected, 1 to 3 bars. Hide it with Display > Wi-Fi icon.
- **Game info line**: last played or version under the selected item, or hidden.
- **Sounds**: PS3 XMB sounds on every step, with three volume levels.
- **Idle dim**: the screen dims after 30 seconds to 10 minutes, or never.
- **OLED care**: the clock drifts a few pixels, gets softer and fades after 15 seconds.
- **Switcher shortcuts**: the PS Store row at the bottom of the PS button's app switcher is hidden by default. Set it to Shown if you use QLInstaller's shortcuts there.
- **Menu size**: Normal, Large (x1.15) or PSP (x1.25). Icons, titles, spacing and the clock grow together, for a look closer to the PSP. Text is drawn at the bigger size, so it stays sharp.

### Navigation
- **PS3 key repeat**: one step on the press, the next after 300 ms, then one every 50 ms. Reversing direction starts over. Same in the XMB, the Triangle menu and the keyboard.
- **Scroll animation**: Normal, Quick (half the time) or Instant.
- **Bluetooth keyboard**: pair it in Settings > Devices > Bluetooth Devices. Arrows move, Enter = X, Esc or Backspace = O, Tab = Triangle, Space = Square, Page Up / Page Down = L / R, F1 = Start, F2 = Select (Enter and Esc follow the X/O swap). Naming a folder or category, just type; Enter is Done, Esc cancels. Turning the keyboard off and on is fine.
- **Soft bounce** at the end of a list: a small tap, not a spring.
- **Start in**: the category the XMB opens on, or the last one you used.
- **X button**: starts the game straight away (no LiveArea), or opens its LiveArea first. With X set to start, Triangle > **Open LiveArea** still gets you there.

### Categories
- **Eight built in**: Settings, Photo, Music, Video, Game, Network, Utilities, Emulators. Your apps are filed into them automatically.
- **Show / Hide Categories**: turn off the ones you don't use.
- **Arrange categories**: pick up a category and carry it to a new spot. You can also set Select to open it.
- **Custom categories** (up to 4): create, rename, reorder and delete them, give each its own icon, and pick which apps go in.

### Your apps and games
- Everything in `ux0:app` and `ur0:app` (apps such as VitaDeploy installed to internal storage), the game in the game card slot, plus Sony's system apps from `vs0:app`.
- Installing something, or putting in, taking out or swapping a game card, updates the list when you come back to the home screen.
- **Sort**: Recently played, A-Z or Manual. Change it in XMB Settings, or straight from the Triangle menu on any item.
- **Move** (Square, or Triangle > **Move to...**): pick up an app or folder. Left/Right carries it to another category; Up/Down puts it where you want. Sort: Manual keeps that order.
- **Folders** (up to 48): Triangle > **Move to Folder...** creates one or adds to one. Rename, delete or sort them from their own Triangle menu.
- **Hide**: hidden apps come back from XMB Settings > Hidden apps.
- **Rename**: put `TITLEID=Name` lines in `ux0:data/psp2xmb/names.txt` (for example `PSPEMU007=Policenauts`).
- **Delete**: the app and its data, after pressing it a second time to confirm.
- **Information**: title, title ID, version and location.
- **Your own icon** per game or app: see [Custom icons](#custom-icons).

### The Triangle menu
- **PS3 proportions**: the line, text and title where the PS3 puts them, with rows close together.
- **Slides in and fades** from the right, 150 ms each way. The XMB behind it stays visible, slightly dimmed.
- **Light panel**: 30% dark, so the wave shows through.
- **Long lines scroll like a ticker**.
- **What's in it**:
  - On a game or app: **Start, Information, Move to..., Move to Folder..., Hide, Sort, Change Icon..., Delete**, plus **Open LiveArea** when X starts games directly.
  - Inside a folder: the same, plus **Remove from Folder**.
  - On a folder: **Open, Rename, Create Folder, Delete Folder, Sort**.

### Emulators and ROMs
ROMs in `ux0:roms/<console>/` show up in the Emulators category, one folder per console. X starts them straight into the emulator.

- **34 consoles**: NES, SNES, Game Boy, Game Boy Advance, Mega Drive, PlayStation, PC Engine, Neo Geo Pocket, WonderSwan, Atari 2600, Arcade, Nintendo 64, Dreamcast, Nintendo DS, Master System, Game Gear, Sega CD, 32X, Atari Lynx, Atari 7800, Atari 5200, MSX, ColecoVision, Commodore 64, Amiga, ZX Spectrum, DOS, Vectrex, Neo Geo, Nintendo 3DS, ScummVM, PICO-8, RPG Maker, Flash.
- **Folder names are flexible**: `snes`, `sfc` and `Super Nintendo` all land in SNES. ROMs loose in `ux0:roms/` are sorted by their file extension.
- **Pick an emulator per console** (XMB Settings > ROMs & Emulators). Only what you have installed is offered:
  - **RetroArch**, with the right core for each console.
  - **Emu4Vita++**.
  - **Standalone emulators**: DaedalusX64 (N64), Flycast (Dreamcast), DSVita (DS), Azahar (3DS), VitAdhoc (GB/GBA), ScummVM, FAKE-08 (PICO-8), EasyRPG (RPG Maker) and RuffleVita (Flash).
- **ScummVM and RPG Maker games are folders**: put each game's folder inside `ux0:roms/ScummVM/` or `ux0:roms/RPG Maker/`.
- **Move ROMs** like apps: out of a console folder, into another folder, or into another category. They stay where you put them.
- **Your own icons** per ROM and per console folder: see [Custom icons](#custom-icons).
- Up to 1000 ROMs are listed, shared fairly between console folders.
- Turn the whole thing off with **ROMs (ux0:roms): Hidden**.

### Theme
- **Wave colours**: PS3 Black, the twelve PS3 monthly colours, Sony's original, and three **Custom** slots.
- **Custom wave editor**: sky, horizon and ribbon colours with sliders, plus shine, glow, height and speed. It previews live and nothing on flash is touched.
- **Icons: Theme folder**: replace any built-in category icon with your own.

### XMB Settings
Everything is in **Settings → XMB Settings**, in PS3-style submenus:

| Group | What's in it |
|---|---|
| **Theme** | Wave colour, Icons (PS3 / Theme folder) |
| **Categories** | Start in, Arrange categories, Show / Hide Categories, Custom categories |
| **Display** | Sort, Scroll animation, Menu size, Game info line, Battery %, Wi-Fi icon, Idle dim, X button, Icon style, OLED care, Switcher shortcuts, Debug log |
| **Sound** | Sounds, Sound volume |
| **Select button** | Off or Arrange categories |
| **Hidden apps** | bring hidden apps back |
| **ROMs & Emulators** | ROMs on/off, and the emulator for each console |
| **Notifications & Downloads** | opens Sony's notification list; the XMB comes back when the list closes |
| **Storage** | every drive (ux0, ur0, imc0, uma0, ...) with free space and total size |
| **System Information** | battery %, time left, battery health and charge cycles, battery temperature, CPU / bus / GPU clocks |
| **About psp2xmb** | the installed version and the GitHub link |
| **Reset XMB Settings** | every setting back to default (your custom categories, folders, hidden apps and icons stay) |

### Built to stay out of the way
- **Small memory footprint**: psp2xmb measures its own memory and never holds LiveArea textures. File reads and icon conversion run off the UI thread.
- **Icons load as you scroll**, a few at a time, from a small cache in `ux0:data/psp2xmb/cache/` that updates itself.
- **The quick menu, app switcher, LiveAreas and every Sony app keep working.**
- **Boot guard**: if a boot ever fails, psp2xmb turns itself off for the next boot, so your Vita always comes back. Hold **L** while booting to skip plugins entirely.

---

## Install

1. Download `psp2xmb-v<version>.zip` from the [latest release](https://github.com/originalflava/psp2xmb/releases/latest).
2. Copy its `ur0` folder onto your Vita's `ur0:`. You should end up with:
   ```
   ur0:tai/psp2xmb.suprx
   ur0:data/psp2xmb/psp2xmb.rco
   ur0:data/psp2xmb/icons/
   ur0:data/psp2xmb/sounds/
   ```
3. Add the plugin under `*main` in `ur0:tai/config.txt`:
   ```
   *main
   ur0:tai/psp2xmb.suprx
   ```
4. Reboot.

**Updating**: replace `psp2xmb.suprx` and `psp2xmb.rco`. The release notes say when the `icons` folder changed too. Don't delete `ux0:data/psp2xmb/`: your settings, folders and icons live there.

**Tip:** psp2xmb works nicely with NoLockScreen (`ur0:tai/nolockscreen.suprx`): wake the Vita and you land straight on the XMB.

### Uninstall
Remove the `ur0:tai/psp2xmb.suprx` line from `config.txt` and reboot. Your settings stay in `ux0:data/psp2xmb/` in case you come back.

---

## Custom icons

All icons are **PNG**, ideally with a transparent background. For the PS3 look, use a white logo, centred, with a little empty space around it.

| What | Where | Size |
|---|---|---|
| Built-in category | `ux0:data/psp2xmb/theme/tex_<name>.png` | 96 x 96 (max 128 x 128) |
| Custom category | `ux0:data/psp2xmb/custom/category<N>.png` | 96 x 96 (max 128 x 128, 128 KB) |
| Game or app | any PNG in `ux0:data/psp2xmb/custom/` | up to 320 x 320 (or as many pixels) |
| ROM | `<rom name>.png` next to the ROM | max 256 x 256, 256 KB |
| Console folder | `ux0:data/psp2xmb/custom/console/<Console>.png` | max 256 x 256, 256 KB |

### The 8 built-in categories

1. Turn on **XMB Settings > Theme > Icons: Theme folder**.
2. Put your PNGs in `ux0:data/psp2xmb/theme/` (or `ur0:data/psp2xmb/theme/`), named like this:

| Category | File |
|---|---|
| Settings | `tex_system.png` |
| Photo | `tex_photo.png` |
| Music | `tex_music.png` |
| Video | `tex_video.png` |
| Game | `tex_game.png` |
| Network | `tex_network.png` |
| Utilities | `tex_utilities.png` |
| Emulators | `tex_emulators.png` |

- The icon is drawn at 96 px when selected and 66 px otherwise.
- You don't need all 8: a category without a file keeps its PS3 icon.
- Switching back to **Icons: PS3** brings the PS3 icons back after a restart.

### Custom categories

1. Put a PNG at `ux0:data/psp2xmb/custom/category<N>.png`.
2. Press Triangle on the category > **Icon**. The menu shows the file name it wants, for example **Own PNG (category2.png)**, so you know which number is which.

N is the category's own number (1 to 4), given when you create it. It stays the same when you move or rename the category. Anything over the size limit falls back to the Game icon.

### Games and apps

Put PNGs in `ux0:data/psp2xmb/custom/`, then press Triangle on a game or app > **Change Icon...** and pick one. **Default icon** puts its own back.

- A wide PNG (3:2 or wider, e.g. 320 x 176) fills the whole card in PS3 Style; a square one sits on the dark card.
- Sony's apps keep their PS3 icons. Apps and ROMs without an icon of their own show their category's icon.
- Icons load in the background while you scroll, and the background icon work waits while you press buttons.

### ROMs

Put a PNG with the same name next to the ROM: `ux0:roms/SNES/Chrono Trigger (USA).png` for `Chrono Trigger (USA).sfc`. For a ScummVM or RPG Maker game, name it after the game's folder.

- It's shrunk to a 64 px icon in the background, so it shows a few seconds after boot.
- A changed PNG is picked up at the next boot.

### Console folders under Emulators

Put `ux0:data/psp2xmb/custom/console/<Console>.png`, named as the folder shows it (`SNES.png`, `Game Boy Advance.png`, `Mega Drive.png`...).

Without one, RetroArch's own XMB icon is used when RetroArch's assets are installed (`ux0:data/retroarch/assets/xmb/monochrome/png/`), otherwise the folder icon.

---

## Controls

| Button | On the XMB |
|---|---|
| D-pad / left stick | Move through categories and items |
| X | Start / open |
| O | Back |
| Triangle | Options for the selected item or category |
| Square | Move the selected app or folder |
| Select | Arrange categories (when turned on) |
| L / R | Page up / down (they no longer also flip SceShell's pages behind the XMB) |
| PS | SceShell's app switcher, as usual |
| Tap the clock | Sony's notifications; the XMB comes back when the list closes (or press O) |

---

## Troubleshooting & Bug Reports

Turn on **Debug log** (**Settings → XMB Settings → Display → Debug log**), reproduce the bug, and attach `ur0:data/psp2xmb/psp2xmb.log` to a [GitHub issue](https://github.com/originalflava/psp2xmb/issues).

- With Debug log off, psp2xmb still writes boot information and every error, so there's always something to go on.
- If the Vita crashed and rebooted, the log of that session is kept as `ur0:data/psp2xmb/psp2xmb.old.log`. Attach that one too.
- Something wrong after an update? **Reset XMB Settings** puts every setting back without touching your custom categories, folders or icons.
- Vita won't boot? Hold **L** while booting to skip plugins, then remove the line from `config.txt`.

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
