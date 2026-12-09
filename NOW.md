# NOW (for you; overwritten each session)

**Date:** 2026-12-09
**Your last build:** glow and rounded icons work. PS button was broken by my swipe
fix (frozen card view with the XMB still in control).

**New build:**
- PS: I no longer touch SceShell's home strip at all, which is how PS worked
  in the Step 1 build. One PS tap should go to the LiveArea and the XMB hides.
- Swipe: the strip may peek a little while you swipe; when you let go it snaps
  back home. A swipe can't land you on the LiveArea anymore.
- The log now records the strip position and button bits, so if PS still
  misbehaves the next log shows exactly what SceShell did.

**Please test:** PS tap on home (a few times), swipe left/right, then send the log.
