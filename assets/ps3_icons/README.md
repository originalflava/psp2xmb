PS3 XMB icons, built by `python tools/ps3_icons.py` from the user's extracted set
(`assets/ps3_icons/src/`, not in git; pass another folder as the first argument).

The source holds pairs: `nN.png` (N even) is the icon (white, shape in alpha, 127 = empty) and `nN-1.png` its glow.
Each `nN.png` here is the pair composited: glow at 35% white behind, icon on top, 128 px.

Categories (64 px in `shell/rco/texture/cat_*.png`, 96 px for the selected one in `shell/icons/`):
Settings n46 (wrench), Photo n6, Music n8, Video n10, Game n12, Network n14, Utilities n58, Emulators n56.
The XMB Settings row itself: n48 (`shell/icons/cat_xmbsettings.png`).

System apps (`shell/icons/sys_*.png`, 128 px, deployed to `ur0:data/psp2xmb/icons/`):
Settings n46, Friends n16, Remote Play n70, Store n2, Messages n68.
