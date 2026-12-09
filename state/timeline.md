# Timeline (one build per session; each tested on hardware before the next)

## HOT
| Step | Scope | Gate |
|---|---|---|
| 0 | Workflow docs, CODE_MAP, build.sh | done 2026-12-09 |
| 1 | DONE 2026-12-09: heap 2.3-2.5 MB free, texture pools 15-127 KB free, bubbles 7 widgets. Memory probe, measure only: free main memory, paf heap free, pool use at boot, idle, scroll, LiveArea, game or Adrenaline suspended; list hidden topmenu bubble pages | log from user |
| 2 | BUILT 2026-12-09, awaiting hw test. Hitches: per-slot icon invalidation, 1 icon load per frame, log ring + svc thread, vis_frames arm-on-release, png.cpp:122 leak, delete scan_bubbles/s_bubble_ref | worst frame < 16 ms with a game suspended |
| 3 | Feel: smoothing already springs (B1); rounded-square crop BUILT; focus glow BUILT (user OK), ICON_CACHE 10 | user feel test |
| 4 | BUILT 2026-12-09: wave presets (wave.cpp), PS3 Black + Stock | 672 B .bss |
| 5 | Bubble-page suppression test | DROPPED: Step 1 found 7 widgets |
| 6 | DROPPED 2026-12-09: user keeps the base font | - |
| 7 | BUILT 2026-12-09: XMB Settings in place + Colour panel (swatches, live preview) | user test |
| 8 | TRY BUILT 2026-12-09: XMB fade-in intro; native coldboot_plugin needs a probe (no local docs) | user test |

---
## COLD: history
- 2026-12-07: A1-A2, B1-B4, C1-C3, status bar fade, touch (9b097ad).
- Earlier: build 1 crash and memory fixes (c269088), step 0 layout timing (8c23100).
