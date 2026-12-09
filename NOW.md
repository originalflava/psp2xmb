# NOW (for you; overwritten each session)

**Date:** 2026-12-09
**Your last log:** Step 2 worked. Worst freeze went from 100-230 ms down to 14-28 ms.

**New build (install the latest CI artifact):**
- PS button fixed: one tap goes to the running app's LiveArea again (the "cards
  lined up with the XMB still on top" bug came from my swipe fix; now the strip
  only ignores touch while your finger is on the screen).
- Swipe left/right still only moves categories.
- Icons: rounded squares instead of circles (all icons get re-made once, at boot).

**Question for you:** a soft focus glow behind the selected icon costs one icon
of texture memory (the list keeps about 12 icons loaded instead of 13). Want it?
