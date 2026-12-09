# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09 after the a4b9f00 test (3 commits, untested on hw):
1. Wave: preset = Sony effects_black shape/motion, colours only (black sky/fog,
   silver edges). wave_apply registers it on all 32 slots at plugin start
   (before SceShell picks the saved wave); no reapply on colour change needed.
   Log: `wave: ps3black on N/32 slots (F failed), current wave C, 0 ms`.
2. PS on home: ps_switch_poll() in on_home_page(): PS edge (0x10000) toggles
   s_ps_switch; XMB hidden + no input/touch/snap. Off: PS again, x0 <= -480 or
   home hidden, or x0 > -3 for 400 ms after it moved. Log `ps: switcher ...`.
3. Icons: no circle crop; cache name _drawn64 (rebuilds; old _auto64 files unused).

## Open
- Boot flash: if `current wave` at plugin start is already the saved wave, the
  32-slot trick may be too late for frame 1; psp2wpp's next lever is hooking
  SceShell's ScePafMisc_B9FB9BD6 (pd0:wave/waveparam.bin load), format unknown.
- Bubble flash at boot: hide bubbles from the PageOpen hook of 5E9535B3 (not done).
- PS3 rectangle icons (20:11, ICON0 320x176): needs pool (≈+50%/icon) and RCO
  plane change; waiting for user go-ahead.
- First-session layout worst 228 ms is boot + icon loading, not the wave (GPU).
