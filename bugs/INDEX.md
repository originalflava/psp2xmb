# Bug index (status checked against code 2026-12-09; ids from xmbshell-review.md)

## HOT: open
| Id | Defect | Where (see CODE_MAP) | Step |
|---|---|---|---|
| H9 | Ring slots (P1-3): a scroll step still rebinds 9 titles (SetString) | layout_items | 3? |
| P0-1 | Stale s_home/s_strip pointers after SceShell closes home page: verify | PageClose hook | check |
| P0-4 | LiveArea X uses s_la_app, not the card in view | livearea input | later |
| P0-5 | set_focus_tree blanket toggles focus on whole trees | set_focus_tree | later |
| P0-6 | Overlay count can stick above 0 on unhooked close paths | page events | later |
| P2-4 | `#define private public` around paf.h | main.cpp:19 | later |
| P3-3 | round_mask circle crop: replace with rounded square | round_mask | 3 |
| P2-2 | App auto-refresh (rescan) unreachable | start_rescan | later |

---
## COLD: fixed
- Step 2 (2026-12-09, untested on hw): H1 1 icon load/frame, H2 per-row retry, H3 log thread,
  H4 arm-on-release, H5 png leak, H6 bubble dead code, H7 pool eviction, H8 sysmem dropped, P1-4 placeholder.
- P0-2 deflate tables 256 KB -> 32 KB (png.cpp HASH_BITS 12).
- P0-3 large static parse buffers removed (c269088).
- P2-3 0xFFFFF launch flag removed; P2-1 ctrl hooks and xmb_unload removed.
- P1-1 (part) state.txt debounced (7ab2a90).
- P3-1 point decimation -> alpha-weighted box average (325de7a).
- P1-7 cache thread waits for s_xmb_front.
