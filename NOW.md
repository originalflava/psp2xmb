# NOW (for you; overwritten each session)

**Date:** 2026-12-09
**Confirmed working:** PS button, ABM titles, focus glow.

**New build:**
- App switcher (PS on home): the XMB now hides and lets go of input there,
  so swipes only move SceShell's cards. Back on home it returns.
- Icons: each icon keeps its own shape. Round/transparent ones as drawn, Email-style
  circles on a black square get cropped round, PS1/NFS-style art stays rectangular.
  All icons are re-made once after boot (give it a few seconds).

**If the XMB doesn't show at all on home**, hold L at boot to skip plugins and
send the log: the new switcher check would be misreading the home screen.
