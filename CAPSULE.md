# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09, untested on hw. Confirmed on hw: PS button, ABM titles, glow.

## In this build
- on_home_page(): also 0 when strip page 1 sits < 600 px after page 0 (gap), or
  page 0 rests at x <= -3 for 250 ms. Reason: SceShell's app switcher (PS on home)
  keeps page 0 at x -5/-23 and the XMB stayed live under it, taking swipes.
  RISK: if `gap` is small in normal home the XMB never shows. Check log
  `strip: x N, gap G, ...` lines at x 0.
- Icons: wants_circle() per icon at conversion; cache `_auto64` (all re-made once).
  Log: `cache thread: ... N kept as drawn, M circle-cropped`.

## Next session
1. Verify gap at normal home (~960 expected) and in the switcher (< 600?).
2. Icon shapes OK? Email round, PS1/NFSU2 rectangular, Taiko as drawn.
3. Then Step 4 (waveparam): offsets needed from a probe or Ghidra; ask first.
