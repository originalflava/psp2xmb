# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Last code commit: a1b3864 (Step 1 memory probe). Step 1 log analysed 2026-12-09.

## Step 1 results (details: state/vita_verified_facts.md HOT)
- paf heap: 2.3-2.5 MB free in normal use (not 131-260 KB). Drifts down ~200 KB/session.
- Texture pools are the bottleneck: own 512 KB pool down to 15 KB free, shared 15-47 KB.
- sceKernelGetFreeMemorySize: useless here (1 MiB steps, negative). Remove in Step 2 (H8).
- Bubble tree: 7 widgets. Step 5 (suppression) dropped.
- Hitches unchanged: worst 101-180 ms, avg up to 2.5 ms after leaving a LiveArea.
- Open question for user: rapid home 0/1 flips after Adrenaline (log lines 125-176):
  user pressing PS, or flicker?

## Next: Step 2 (hitches + texture pool), one commit each, build gate on push
1. png.cpp:122 leak: move `ow < 1` check above the mallocs (H5).
2. Delete scan_bubbles / s_bubble_ref / collect_bubbles / bubble_icon (H6).
3. Per-slot icon invalidation instead of s_cache_gen rebinding all 9 slots (H2).
4. At most 1 icon load per frame, none during an animation (H1).
5. Texture pool: icon cache must fit the own pool; evict off-screen first (H7).
6. xs_log: ring buffer flushed by a worker, ux0 only (H3). vis_frames arm-on-release (H4, input code: ask first).
7. Drop SceSysmem (H8).
Pass: worst frame < 16 ms with a game suspended; no "texture memory full".
