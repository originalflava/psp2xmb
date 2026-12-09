# NOW (for you; overwritten each session)

**Date:** 2026-12-09
**New build: Step 4, PS3 Black wave.** Install the latest CI artifact.
- At boot the wave starts as PS3 Black (switched before the home screen; at most a
  few frames of the old colour while SceShell starts): black sky, no fog, a narrower dark band with
  silver edges, slower motion. Changes nothing on flash; a reboot without the
  plugin is stock.
- Off switch: add the line `wave stock` to ux0:data/xmbshell/settings.txt.
- If changing wave colour in Settings, coming home re-applies it to the new colour.
- Safety: if a boot ever crashes in the wave step, the plugin sits out one boot,
  then the wave stays off for good (file ux0:data/xmbshell/wave.try; delete it to retry).

**Please send:** a photo/screenshot of the wave + the log.
