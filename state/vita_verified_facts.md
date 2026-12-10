# Vita verified facts (3.65 Enso, SceShell `*main`)
Tag: [log] seen in device log, [code] in working code, [user] stated by user and not yet measured here.

## HOT
- Boot: one-shot hook on SceShell import `sceAVConfigRegisterCallback`, then `Plugin::LoadSync`. [code boot.c]
- Hooks are SceShell's own imports only: `PageOpen(IDParam)`, `PageClose(IDParam)`. No ScePaf export patches. [code][log]
- Widget changes only on paf's main thread (`MainThreadCallList::Register(frame)`). [code]
- Page hashes: home 5E9535B3, bubbles CBD8EDA5, page dots 39BDA15F, home scroller 9CC405A3. [code main.cpp:47]
- Boot pages: FFD7E3F0 (status bar root), 5E9535B3, 9F7C030D; impose 5FC861D1/F61972E0/8DF78D6E. [log]
- 2D42C31C + A3C0A317 open/close as a pair around every leave/return home. [log 2026-12-09]
- Texture pools are the real limit: own pool (512 KB) 319 KB free before theme, 223 after,
  15-127 KB once icons load; shared pool only 15-47 KB free all session. [log Step 1]
- paf global heap (sce_paf_malloc): 3506 KB free before home, 2518 after our boot,
  2440 with a game running, 2283-2500 later. Drifts down ~200 KB per session (LiveArea cards?). [log Step 1]
- sceKernelGetFreeMemorySize in SceShell: 1 MiB steps, global, goes negative (-1/-2 MiB). Useless for budgets. [log Step 1]
- Hidden bubble tree at hide time: 7 widgets total (CBD8EDA5 > 0E61B084 > 3). Suppressing it reclaims ~nothing. [log Step 1]
- Shared pool fills while a game is suspended: "texture memory full, 0 freed". [log 2026-12-09]
- SceShell USER_RW partition about 50 MiB; plugin budget < 2 MiB. [user] Earlier "paf heap 131-260 KB free" not seen: Step 1 measured 2.3-2.5 MB.
- Approved imports: SceTouch (C3 era), SceSysmem (Step 1, 2026-12-09).
- No SceAvPlayer or video decode inside SceShell. [user]
- Launch: `psgm:open?titleid=` (LiveArea), `psgm:play?titleid=` (start). Both return 0. [log]
- Settings: `sceAppMgrLaunchAppByName2ForShell` returns 0x000X0004 (fine). [log]
- Idle frame cost avg 6-14 us. Hitches of 55-231 ms when icons load or a game is suspended. [log 2026-12-09]
- Step 2 on hw: worst frame 14-28 ms (was 100-230), input arms after 7 frames. [log 2026-12-09]
- Home strip SetActivate(false), always or only during touch, breaks the PS button (frozen card view, XMB keeps input). Never touch it. [log+user+screenshot]
- PS press on home: buttons extra 0x40000000, then pages 2D42C31C + A3C0A317 open -> XMB hides. Works when strip untouched. [log]
- App switcher (PS on home, glowing Home + fanned cards): strip page 0 at x -5/-23, extra page. Normal home x 0. [log 2026-12-09]
- Wave: psp2wpp (MIT) registers a SceWaveParam (0x2A0 B) via ScePaf text+0xa7590 (FUN_810a8080) with
  ctx text+0x7f7b8, table text+0x9d40e (CEX 3.60-3.74 same offsets); live refresh = scePafGraphicsCurrentWave=0x20
  then scePafGraphicsUpdateCurrentWave(idx, secs). Stubs: shell/paf_wave_stub.S (NIDs from SDK db). [ref, untested]
- `exp_neg()` (main.cpp) is our libm-free exp; use it for smoothing. [code]
- Boot guard `ux0:data/xmbshell.boot`; L held at boot skips plugins. [code]
- Logs: `ur0:data/xmbshell/xmbshell.log` and `ux0:data/xmbshell.log` (both written per line, slow). [code]
- Data: `ux0:data/xmbshell/` holds apps.txt, state.txt, played.txt, categories.txt, settings.txt, theme/. [code]
- "status bar faded (meta alpha N%)" prints Sony's saved alpha, not the fade value. [code main.cpp:2059]

- Fonts (p26 log, 3.65): SceShell opens scePvfOpenDefaultJapanese/LatinFontOnSharedMemory, then scePvfOpen index 16 and 12 (mode 0), all after our module_start; SceLibPvf export hooks (lib 0x68D59260) attach. [verified]
---
## COLD
- Widget layout offsets and ScePaf NIDs come from ScePaf-RE (see README).
- `sizeof(App)` = 284 B with -fshort-wchar; MAX_APPS 256 = 72.7 KB heap. [review P2-7]
- png deflate tables are now HASH_BITS 12 / WINDOW 4096 (16+16 KB). [code png.cpp:282]
- Probe NIDs for other close paths: 0x7AA8DE18, 0xF9639E7F (not hooked). [review P0-6]
