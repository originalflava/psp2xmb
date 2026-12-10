PS3 XMB icons, rendered from the PS3's own icon textures (icontex: normal map + glow per icon, lit with its `diff` texture), 128x128.
The 8 category icons are i4 Settings, i6 Photo, i8 Music, i10 Video, i12 Game, i14 Network, i58 Utilities (external drive), i56 Emulators: 64 px in `shell/rco/texture/cat_*.png` (all resident), 96 px in `shell/icons/` (only the selected category, loaded from ur0:data/xmbshell/icons/).
The renders are upright: the extracted normal maps are stored rotated 180 degrees, so they are rotated (normals too) before lighting.
i8 (Music) is mirrored left-right (user).
