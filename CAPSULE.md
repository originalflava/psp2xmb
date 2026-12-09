# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09, untested on hw. Step 3 on hw: glow found, rounded icons OK.
PS bug: both builds that SetActivate'd the home strip froze SceShell's PS scroll
(screenshot: cards fanned out, XMB on top keeping input). Now: strip never touched
(CLAUDE rule 11). After a sideways drag on the XMB: strip_to_home() if it moved.

## New diagnostics in the log
- `strip: x N, P pages, home H, xmb V`: strip page-0 x whenever it moves >= 16 px.
- `buttons extra 0x...`: button bits above 0xFFFF (does SceShell see PS?).

## Next session
1. From the log: does PS move the strip (x to about -960) and hide the XMB?
   If PS shows the card view with x unchanged, the XMB needs another "not home"
   signal: use the strip log + `buttons extra` to pick one (no guessed offsets).
2. Swipe: does the strip peek / snap back? `strip type` + `strip snap` lines.
3. Boot hitch seen: layout worst 270 ms during the one-time icon re-conversion
   (rounded icons). Expected once; recheck on a normal boot.
4. Then Step 4 (waveparam): needs offsets from a probe or Ghidra; ask the user.
