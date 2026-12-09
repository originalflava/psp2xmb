# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Step 2 pushed 2026-12-09 (commits 71ff24d..db01e45), not yet tested on hardware.

## What Step 2 changed (find via CODE_MAP)
- png.cpp: size check before mallocs (leak).
- Dead bubble borrowing removed; log_mem now: paf heap + pool own/shared only.
- Icons: s_icon_budget = 1 load/frame, 0 while s_item_scroll moves >= 0.01/frame.
  layout_items retries only rows with icon_ok[k] == 0 (texture only, no SetString).
  app_icon evicts the farthest icon (distance > ITEM_SLOTS) when pool free < 16 KB.
  Rows without an icon show the category icon (no stale app icon).
- Log: after `theme done`, xs_log fills a 4 KB heap ring; log thread writes both
  files once a second. Lines: "log thread: started", "log: N lines dropped".
- Input home gate: 6 frames, then armed on first frame with no button held
  ("input armed after N frames"). Was 30 frames. Input code: user approved.

## Next session
1. Summarise the user's log: layout worst/avg/over8 per visit, icon failures,
   mem lines, "input armed" frame counts, any "lines dropped".
2. Pass: worst < 16 ms with a game suspended, no "texture memory full".
3. If hitches remain: next suspects are 9x SetString per scroll step (H9, ring slots)
   and save_played/save_user_cats on press. Measure before changing.
4. Then Step 3 (feel): exp_neg smoothing, rounded-square crop, shared focus glow.
