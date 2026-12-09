# NOW (for you; overwritten each session)

**Date:** 2026-12-09
**New build:** Step 1, memory probe. Nothing on screen changes. It only writes
`mem ...` and `bub ...` lines to the log.

**Please test:**
1. Install the CI artifact and reboot. Wait 10 s on the XMB.
2. Scroll through every category.
3. Open one LiveArea, go back. Start a game, press PS, back to the XMB, wait 10 s.
4. Close the game. Start Adrenaline, press PS, back to the XMB, wait 10 s, close it.
5. Send `ur0:data/xmbshell/xmbshell.log`.

**Then:** I turn the numbers into the memory budget and start Step 2 (scroll freezes).
