# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09, untested on hw. Confirmed on hw: PS button works again
(strip never deactivated, CLAUDE rule 11), glow found.

## In this build
- Icons: circle crop again (user), cache `_round64b` (old files reused).
- SFO: text read up to max_len; UTF-16 detected at in_len >= 2. Any 1-char title
  logs `sfo <path>: 1-char title, len L max M bytes ...`.
- Swipe (user wants XMB only): during a sideways drag, if strip page-0 x < -1,
  strip_to_home() every 100 ms; log `swipe: strip followed to x N`.
  Previous log showed the strip never moved during swipes, so the user's
  "swipe controls both" is not explained yet: ask what else moved.

## Next session
1. Log: any `swipe:` lines? any `sfo ... 1-char title`? ABM titles right?
2. If swipe confusion persists without `swipe:` lines: ask the user exactly what
   moves (categories + what?). Maybe our own vertical/horizontal axis lock.
3. Then Step 4 (waveparam): offsets needed from a probe or Ghidra; ask first.
