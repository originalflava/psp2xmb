# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09 (untested on hw), after the 8bbc0e2 log:
1. Wave: slate palette on every colour field (wave.cpp preset_ps3_black).
   Registered at plugin start AND at theme done: the 8bbc0e2 log showed the
   plugin-start registration alone was overwritten (stock blue wave on screen).
2. Boot bubble flash: hide_bubbles() runs in the PageOpen hook too; if the
   bubble group isn't built yet, home gets SetMetaAlpha(0) until it is (max 3 s).
   Log: `bubbles hidden at page open|in frame`, `home veil off after N ms`.
3. Icons: PS3 box 97/41 px; quad sized per icon aspect (PNG IHDR of the cache
   file, s_icon_ar/s_row_ar); transparent border trimmed at conversion (_fit64).
4. Layout: cat icons 76/53, BAR_Y PS3_Y(300), ITEM_SEL_Y PS3_Y(560).
- Font: user says keep the base font (Step 6 dropped). New Rodin can't ship (licence).
- PS switcher (8bbc0e2) works per log: toggles on PS, off on leaving home.

## Since then
- Wave colorways (wave.cpp k_tints: silver default, pearl, gold, crimson,
  emerald, violet, ocean, stock-after-restart). XMB Settings row 1 "Wave" cycles
  them live (1.5 s blend). Old "wave ps3black" in settings.txt -> default silver.
- Icon perf (user ask: raw cache, async): log shows steady state 0 frames over
  8 ms; the jank was cache rebuilds. RULE: don't rename the icon cache again.

## Next
- Log check: wave line twice (plugin start + theme done), veil timing, icon trim count.
- If the wave still shows stock at boot until theme done: hook SceShell's
  ScePafMisc_B9FB9BD6 (waveparam.bin load) — format unknown, research first.
- Then: Level-2 menus (7), coldboot (8).
