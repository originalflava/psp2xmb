# Bug index (status checked against code 2026-12-09; ids from xmbshell-review.md)

## HOT: open
| Id | Defect | Where (see CODE_MAP) | Step |
|---|---|---|---|
| H1 | Frame hitches 55-231 ms: sync icon Surface::Load, several per frame | app_icon, load_png_file | 2 |
| H2 | `s_cache_gen` bump rebinds all 9 ITEM_SLOTS per finished icon | layout_items, cache thread | 2 |
| H3 | xs_log writes two files per line (one on ur0 flash) on the main thread | xs_log | 2 |
| H4 | `vis_frames > 30`: 0.5 s dead input after returning home (P1-6) | frame | 2 |
| H5 | png.cpp:122 `ow < 1 || oh < 1` returns without freeing | png.cpp | 2 |
| H6 | scan_bubbles / s_bubble_ref dead code (never called) | main.cpp:852 | 2 |
| H7 | Texture pools nearly full (own 15 KB, shared 15-47 KB free): icons fail. Heap has 2.3 MB spare | app_icon, surface_pool | 2 |
| H8 | Drop sceKernelGetFreeMemorySize from log_mem (useless) + SceSysmem_stub | log_mem | 2 |
| P0-1 | Stale s_home/s_strip pointers after SceShell closes home page: verify | PageClose hook | check |
| P0-4 | LiveArea X uses s_la_app, not the card in view | livearea input | later |
| P0-5 | set_focus_tree blanket toggles focus on whole trees | set_focus_tree | later |
| P0-6 | Overlay count can stick above 0 on unhooked close paths | page events | later |
| P2-4 | `#define private public` around paf.h | main.cpp:19 | later |
| P3-3 | round_mask circle crop: replace with rounded square | round_mask | 3 |
| P2-2 | App auto-refresh (rescan) unreachable | start_rescan | later |

---
## COLD: fixed
- P0-2 deflate tables 256 KB -> 32 KB (png.cpp HASH_BITS 12).
- P0-3 large static parse buffers removed (c269088).
- P2-3 0xFFFFF launch flag removed; P2-1 ctrl hooks and xmb_unload removed.
- P1-1 (part) state.txt debounced (7ab2a90).
- P3-1 point decimation -> alpha-weighted box average (325de7a).
- P1-7 cache thread waits for s_xmb_front.
