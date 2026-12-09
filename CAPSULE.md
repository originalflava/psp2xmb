# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Last code commit: 9b097ad (touch). Step 0 (workflow docs) committed 2026-12-09.
Hardware state (log 2026-12-09, user rebooted between boots): build 9b097ad runs.
Boot, folders, touch, launches and LiveArea all work. Open problems: hitches up to
231 ms, and icons fail when a suspended game fills the shared texture pool.

## Next: Build Step 1, memory probe (measure only, no behaviour change)
Goal: one log line `mem <tag>: main N KB, paf plugin heap N KB, pool N KB` at:
boot (after `theme done`), idle on XMB, during scroll (rate-limited, 1 per 2 s),
LiveArea open (`livearea:`), home hidden with game/Adrenaline suspended.
Plus: list hidden topmenu bubble pages (hash + child count) once, read-only.

APIs:
- `sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo*)` in psp2/kernel/sysmem.h
  (fields size_user, size_cdram, size_phycont). Already in SDK: no new library.
- paf heaps: `Framework::plugin_heap`, `decode_heap` are `memory::HeapAllocator*`
  (paf/framework.h:268-270). Free-size method unknown: one `rg` in paf headers
  for HeapAllocator, else ask the user for a probe. Don't guess NIDs.

Files: shell/main.cpp only (new `log_mem(tag)` near xs_log; calls at the points above).
Find call sites via CODE_MAP: `theme` log tag, `livearea` tag, `home` tag, frame.
Rules: nothing on boot path before `theme done`; no new static buffers; one commit.
Done when: `bash scripts/build.sh` is clean, pushed to main, and the user returns a log
with the mem lines. Then fill `state/vita_verified_facts.md` memory facts
(replace [user] with [log]).
