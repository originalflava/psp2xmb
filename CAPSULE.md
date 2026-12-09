# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09, untested on hw: Step 2 tested OK (worst 14-28 ms), then
- ea947f1 + fix: home strip SetActivate(false) only while s_touch_down or < 300 ms
  after release (always-off froze SceShell's PS scroll: cards lined up, XMB on top).
- Step 3: round_mask is now a rounded square (ICON_CORNER 5), cache `_rsq64.png`.
  Old `*_round64b.png` files stay in the cache dir (unused, about 46 small files).

## Next session
1. Check the user's log/report: PS tap goes to LiveArea and back (home visible 0/1),
   swipe left/right only moves categories, new icons have rounded corners.
2. If PS still breaks: drop the strip SetActivate entirely and accept the swipe,
   or ask the user for an xmbprobe run of the strip during PS.
3. Focus glow BUILT: s_glow (RCO xmb_focus_glow, tools/make_glow.py), ICON_CACHE 10.
   Check log for "focus glow found". Needs the NEW .rco installed too.
4. Then Step 4: waveparam ribbon tuning (needs offsets: probe or Ghidra, ask first).
5. H9 ring slots only if hitches > 16 ms come back.
