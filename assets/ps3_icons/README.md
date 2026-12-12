PS3 XMB icons: the user's set, `icon_NN.png` (01..70, 128 px, white, shape in alpha).
Built by `python tools/ps3_icons.py <source folder> <psp2gxt.exe>` (psp2gxt is Sony's SDK tool, never in git).

Resident icons are DXT5 `.gxt` (a quarter of a PNG's image memory):
- Categories (`shell/rco/texture/cat_*.gxt`, 64 px, 4 KB each): Settings 23 (wrench), Photo 03, Music 04, Video 05, Game 06, Network 07, Utilities 29, Emulators 28.
- Folders (`shell/rco/texture/folder*.gxt`, 128 px, 16 KB each): folder 63, Game folder 64, Emulators folder 67.
- Selected category (`shell/icons/cat_*.gxt`, 128 px, 16 KB; `cat_*.png` 96 px is the fallback).

List icons as 64 px DXT5 gxt (4 KB, both styles, no circle, no card): XMB Settings row 24 (`cat_xmbsettings.gxt`), Sony apps (`sys_*.gxt`):
Store 01, Settings 02 (toolbox), Photos 03, Music 04, Videos 05, Browser 07, Friends 08, Calendar 27, Email 34, Messages 34,
Remote Play / PS4 Link 35, Trophies 40, Welcome Park 45, Near 59, Party 60, Content Manager 62.
Game icons and their cards stay PNG, from the games' own files.
