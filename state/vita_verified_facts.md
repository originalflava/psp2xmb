# Vita verified facts (3.65 Enso, SceShell `*main`)
Tag: [log] seen in device log, [code] in working code, [user] stated by user and not yet measured here.

## HOT
- Boot: one-shot hook on SceShell import `sceAVConfigRegisterCallback`, then `Plugin::LoadSync`. [code boot.c]
- Hooks are SceShell's own imports only: `PageOpen(IDParam)`, `PageClose(IDParam)`. No ScePaf export patches. [code][log]
- Widget changes only on paf's main thread (`MainThreadCallList::Register(frame)`). [code]
- Page hashes: home 5E9535B3, bubbles CBD8EDA5, page dots 39BDA15F, home scroller 9CC405A3. [code main.cpp:47]
- Boot pages: FFD7E3F0 (status bar root), 5E9535B3, 9F7C030D; impose 5FC861D1/F61972E0/8DF78D6E. [log]
- 2D42C31C + A3C0A317 open/close as a pair around every leave/return home. [log 2026-12-09]
- Texture pool: paf shared pool; plugin's own pool is tiny. 512 KB icon budget. [code][log]
- Shared pool fills while a game is suspended: "texture memory full, 0 freed". [log 2026-12-09]
- SceShell USER_RW partition about 50 MiB; plugin budget < 2 MiB; ScePaf heap 131-260 KB free. [user] Unmeasured, Build Step 1.
- Approved imports: SceTouch (C3 era), SceSysmem (Step 1, 2026-12-09).
- No SceAvPlayer or video decode inside SceShell. [user]
- Launch: `psgm:open?titleid=` (LiveArea), `psgm:play?titleid=` (start). Both return 0. [log]
- Settings: `sceAppMgrLaunchAppByName2ForShell` returns 0x000X0004 (fine). [log]
- Idle frame cost avg 6-14 us. Hitches of 55-231 ms when icons load or a game is suspended. [log 2026-12-09]
- `exp_neg()` (main.cpp) is our libm-free exp; use it for smoothing. [code]
- Boot guard `ux0:data/xmbshell.boot`; L held at boot skips plugins. [code]
- Logs: `ur0:data/xmbshell/xmbshell.log` and `ux0:data/xmbshell.log` (both written per line, slow). [code]
- Data: `ux0:data/xmbshell/` holds apps.txt, state.txt, played.txt, categories.txt, settings.txt, theme/. [code]
- "status bar faded (meta alpha N%)" prints Sony's saved alpha, not the fade value. [code main.cpp:2059]

---
## COLD
- Widget layout offsets and ScePaf NIDs come from ScePaf-RE (see README).
- `sizeof(App)` = 284 B with -fshort-wchar; MAX_APPS 256 = 72.7 KB heap. [review P2-7]
- png deflate tables are now HASH_BITS 12 / WINDOW 4096 (16+16 KB). [code png.cpp:282]
- Probe NIDs for other close paths: 0x7AA8DE18, 0xF9639E7F (not hooked). [review P0-6]
