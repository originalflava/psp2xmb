# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09 (untested on hw): PS3 colorways, icons back to circle.
## 2026-12-09 late (untested on hw)
- p27 (untested on hw): waves - PS3 Auto gone, ribbon reflection off (blue test), Custom 1-3 RGB editor;
  PS3 icon frame (NEW RCO). PS3 font SCRAPPED (p38, 9c878cd): the SceLibPvf export hooks crashed Settings and
  Friends (C2-12828-1). Never hook shared modules (SceLibPvf, ScePaf) - only SceShell's own imports.
  LiveArea X is off on Sony (NPXS) apps; tap Start (DoButtonEvent / posted touch tested only with the font hooks on).
- p26 (untested on hw): p25 log ok (custom cats, launch fade, auto-return). Intro wait 5->10 s + no input before it
  (31dd234), old label fades out on category switch (9aa88d3), Select button pick list row 17 (Arrange/Off/app).
  Not done on purpose: ROM scan off boot path (0.7 s, invisible under Sony's spinner; later = visible hitch).
- p25 (untested on hw): custom categories, 4 slots 8..11 (RCO xmb_cat_8..11, NEW RCO NEEDED), XMB Settings row 16
  'Custom categories' -> create/rename/icon/delete. settings.txt read buffer 384->1024 (order line was cut).
- p24 (untested on hw): user wants what the PS3 does for every review item. Pushed: emulator pick list
  (9b39a37, no * marks 92a1ff5), boot flash b8515d8, #11 category fade/slide 590e0b0, #19 launch fade b039dd5,
  #20 return fade 478a594, #10 bar fades out in folders f7b782b, #8 no icon stand-in/fade 4424563,
  #18 intro waits for the wave. Boot log: our boot work 0.75 s (roms 695 ms), not the 47 s spinner.
- p23 (d2574f7, 78a336c, untested on hw): PS3 Black blue = boot apply ran at current wave 32,
  SceShell's stock wave loaded over it; now re-shown once current wave < 32 (log `wave: SceShell's wave N is up`).
  Boot timing line `boot: settings/app+rom scan/state ms`: video boot sat 47 s on Sony's spinner (ROMs on, 160);
  log of that boot also followed a failed promoter delete (OPBA00001, 0x80103A07): DB rebuild suspected.
  User: blue cast (#16) unacceptable; Triangle wave dim stays (xmb_dim plane, no extra memory).
- p22 (aa7822b, untested on hw): auto return to the XMB when a title it started closes
  (watch_arm in launch_app/livearea_press, watch_tick in frame). Log `watch: X started`,
  `running`, `closed, back to the XMB` / `input on the LiveArea` / `back after N ms (restart)`.
- Boot WARNING notice = coldboot_plugin page 9910C239: SetMetaAlpha 0 when seen.
- NPXS apps launch via sceAppMgrLaunchAppByName2ForShell (psgm:open = "temporarily unavailable").
- Keyboard: SceShell has NO text_box (RCO + factory 0x0 on hw). Now OPT_NAME: our own
  on-screen keyboard in the side panel (0291d8a). Log `folder N: keyboard open`/`named`.
- Rescan on home return when ux0:app folder count changes (rescan_if_installed);
  homebrew titles with iptv/video/player/... default to Video, music words to Music.
- Look: title glow REMOVED (user: bloom bar = ugly rectangle; shadow copy invisible).
  Don't retry a title glow without asking. Alphas: cats 50%/.92,
  rows 55% even then fade, icons x0.92. Needs new RCO.
- p21: emulator per console: cfg rows CFG_ROWS..+ROM_CONSOLES(12) when ROMs on; s_emu
  ("" auto / core / #TITLEID), emu_options = installed cores + apps by title words.
- p20: ROM ids R<FNV8> (stable); rom_folders() in load_state files unfiled ROMs into
  console folders (cat 7), removes empty ones when off. Core = first existing .self of
  candidates; URI flags 0xFFFFF, path ux0:/roms/..; suspended RETROVITA destroyed first.
- p19: strip children = content (scroll_view_parent) + 2 arrow plane_buttons (x +-450);
  X now presses the biggest visible button in the content (untested). Delete: promoter
  load/init OK, DeletePkg 0x80103A07 -> state/result polled. ROMs toggle (row 15, `roms`),
  system 3 apps, RETROVITA param/param2. PS3 Black still 'blue black': not wave params
  (all black) - need a screenshot.
- p18: LiveArea strip pages are plane_buttons (EB5C6F62 visible); X on Sony apps =
  DoButtonEvent(CB_BTN_DECIDE) on it (untested). Delete got 0x80103A07: steps now logged.
  Haze not the wave sun/fog: `hp` probe dumps home layers. Arrange categories: s_cat_rank,
  cat_vpos/cat_next by rank, settings `order`, CFG row 14, Select shortcut.
- p17: ForShell from a LiveArea only re-opens it (new app id each time); probe
  `la ...` dumps the LiveArea tree on first X (find the Start gate next). Folder view:
  bar stays at 50%, crumb/chevron on ITEM_SEL_Y. Wave: sun + Fog0 light = zenith (haze).
  Veil 1.5 s, boot lists after 8 frames. App Delete via promoter (weak stubs).
- p16: NPXS LiveArea X -> ForShell only (psgm:play = C2-12570-5 for Email/Calendar);
  result unknown yet. Icon loads held 0.8 s after home return (442 ms read seen).
- p15c: NPXS apps arm s_la_app (Email lands on its LiveArea). Stock wave can't be restored live (no getter): labelled 'after restart'.
  Settings writes debounced (1.5 s / leaving home). Async icons NOT done: paf decode
  from memory crashed and own Surface = ref -1 (both hw); slow loads >25 ms logged.
  Worst frame p15b: 92 ms with 1 icon load.
- p15b fixes: switcher Home-card exit (pick X/O/tap + strip at 0 for 0.7 s clears
  s_ps_switch), glow text copied every pass (settings value overlap), panel_repeat()
  for panel/keyboard, sfx fade-out grain + 60 ms cursor throttle, worst layout frame
  logs icon loads. Spikes 55/305 ms: unattributed until next log.
- p15: keyboard works (user). Title bloom = RCO xmb_item_glow (shadow 12, white) under
  the selected title; unknown if paf shadow 0xC is a centred blur or an offset: check
  photo. PS3 Black sun_color 0. User wants a PS3-vs-ours aesthetic comparison: asked
  for a Vita screenshot of the same view.
- HW p14: sounds work (user), icons back, touch mask on, idle dim fired, Move to had
  no log line -> now logged (`move: ...`). Vita IPTV wanted in Video.
- Icons: raw cache <id>_r64.raw (XR01 + RGBA), new Surface + Copy; ICON_CACHE 8.
- XMB Settings rows 10-12: Sort, Sound volume, Battery %; Start in cycles categories
  (start_cat); Delete Folder needs two presses; suspended app first in its category.
- LiveArea X re-armed 0.5 s after a start that didn't leave.
- PS3 round: Trophies first in Game; end-of-list bounce (anim_kick); icon fade-in
  150 ms; sub line + "There are no items." (RCO xmb_item_sub/xmb_empty, style_sub;
  played.txt 3rd field yyyymmdd); idle dim 30 s on xmb_root meta alpha, wake press swallowed.
- HW: new graph::Surface(pool,64,64,RGBA8888,Linear,1,1,false) -> ref -1, Copy -1: raw
  icons dead end; reverted (db1d356), PNGs rebuilt from .raw. Text box via factory = 0x0.
- Touch: strip/home EV_TOUCH|EV_POINT masked via HandlerMask while owned (5a1ab8f).
- Idle dim row 13 (idle N). SFX play logging + voice-port fallback (49c4ed9).
- Default apps: ForShell returned 0x00050004/0x00070004 (success ids); X failing on
  which app is unknown, ask user.
- User: no FPS counter. Emulator ROM launching (RetroArch + standalone) wanted:
  needs user's ROM folders and emulator per system.
## Wave (shell/wave.cpp)
- Presets: 0 Original (Sony), 1 PS3 Black (default: black sky, muted ribbon),
  2 PS3 Auto (month colour by date, drifts around the 15th; dark-tinted night
  21-05, ramps 05-07/18-21; re-applied every 10 min via wave_clock_tick in
  update_clock), 3..14 months jan..dec.
- Month colours = PS3 lines.qrc rgb-01..12.dds mid row (64x32 BGRA DDS in a
  zlib QRCF). Sky/fog = the colour (zenith x0.42, horizon x0.80); ribbon =
  translucent white with a hint (Inst alpha .55/.8).
- psp2wpp loaded (taiGetModuleInfo "psp2wpp") -> wave_apply returns -7, ours off.
- Old settings keys (silver, pearl...) no longer exist -> default PS3 Black.
- Colour panel scrolls 8 rows (one per swatch plane).
- Blue in PS3 Black: color_index was the slot index (29 = a Sony blue slot);
  psp2wpp: custom waves use 0x1F only -> now 0x1F. preset_ps3_black all R==G==B.
- Triangle panel tinted to the colorway: opt_panel.png RGB x4, SetColor 0.25 grey
  (Black/Original) or the colorway's horizon x0.9 (the previewed one in Colour).
- PS from a LiveArea: s_ps_switch = 2 (hidden, not cleared by "left home"), clears
  only when the strip rests at home 400 ms; on_home_page also returns 0 when strip
  or page 0 scale (m_scale, Widget+0x38, unverified) is a plausible zoom 0.2..0.98.
  Strip log line now prints `scale A%/B%`: check it in the card view.
- Triangle lists: fixed X, unselected .65; RCO xmb_opt_glow (tools/make_rowglow.py)
  behind the selected row, alpha breathes .16-.34 / 1.6 s (opt_glow_pulse per frame).
- Build: -Tdata=0x81100000 (vita-elf-create overlap). Untested on hw: if the plugin
  fails to load, this is the first suspect.
- SFX (shell/sfx.cpp, SceAudio_stub): WAVs from ur0:data/xmbshell/sounds/ (user
  copies; Sony's, never in git). 48 kHz 16-bit. <=16 KB resident (paf heap), rest
  streamed per 256-frame grain; port opened per sound. sfx_play only signals.
  cursor/decide/category are the same sound on the PS3 (user confirmed).
  snd_option.wav absent -> Triangle silent. XMB Settings row 9 "Sounds" (settings `sfx 0/1`).
- Blue PS3 Black: also wrote SceShell's select_wave_color table (psp2wpp,
  data+0x12540 on 3.65), log `wave: SceShell colour table found`.
- PS logic reverted to pre-155bb7c (user).
## Icons
- Circle crop restored (106452b^), cache _round64b (old files reused), one
  square box 97/41, no IHDR reads. ICON_CACHE 10, 1 load/frame, none while
  moving (already in app_icon/s_icon_budget).
## Next
- Log check: `wave: <key> on 32/32`, `cache thread: ... circle-cropped`.
- Not done: raw pre-scaled RGBA cache + async decode (needs Surface create+Copy
  from raw; do only if scroll still hitches).
- Battery %: done (user-approved ScePower_stub), "  85%" after the clock, log `clock: battery N%`.
- 7967cb6: boot square = swatch planes visible before swatch_draw (now hidden at init);
  PS3 Black strictly R==G==B (black sky, grey ribbon).
- Raw icon cache: ask the user before starting.
- PS3 layout tables: user sends xmb_plugin_normal.rco XML next; values /2.
