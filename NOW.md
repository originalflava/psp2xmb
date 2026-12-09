# NOW (for you; overwritten each session)

**Date:** 2026-12-09
**On your Vita:** build 9b097ad (touch swipe/tap). Working.

**Done this session:** workflow refactor (Step 0). No code changes.
- Local build script and code map added, so new sessions start much cheaper.
- Your log: no crashes. Two real problems:
  1. Short freezes (up to a quarter second) when icons load, worst with a game suspended.
  2. Some icons don't appear while a game is suspended (texture memory full).

**Next build (Step 1):** a measure-only build. Nothing on screen changes; it
logs free memory at boot, idle, scrolling, LiveArea and with a game suspended.

**What I need from you after Step 1:**
- Boot, wait 10 s, scroll each category, open one LiveArea, start a game,
  press PS and come back to the XMB, then start and leave Adrenaline.
- Send `ur0:data/xmbshell/xmbshell.log`.
