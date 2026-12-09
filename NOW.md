# NOW (for you; overwritten each session)

**Date:** 2026-12-09
**New build:** Step 2, smoothness. Install the latest CI artifact.

**What should feel different:**
- Scrolling: no freezes while icons load. New icons appear when the list stops
  (one per frame); until then the row shows its category icon, never a wrong game icon.
- With a game suspended, icons should still load (off-screen ones are freed first).
- Coming back home: buttons work right away once you let go (was a 0.5 s dead zone).
- Log file is written once a second, so its last second can be missing after a crash.

**Please test:** scroll fast through Game and back, start a game, PS, scroll again,
open/close a LiveArea with O, then send `ur0:data/xmbshell/xmbshell.log`.
