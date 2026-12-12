# psp2xmb: PS3-style XMB inside SceShell (PS Vita 3.65 Enso, taiHEN `*main` plugin)

## Read order (cold boot: about 5k tokens, stop when you have enough)
1. `CAPSULE.md`: last commit, exact next step, files to touch.
2. `CODE_MAP.md`: symbol -> file:line. **Check it before any grep or read.**
3. `head -n 35 state/<doc>.md`: HOT part only. Read below `---` only if the task needs it.
4. Source: read about 40 lines around a CODE_MAP line. Never read `main.cpp` whole (2.7k lines).

## Commands (Git Bash, repo root)
- Build (8 s, same as CI): `bash scripts/build.sh` (or `bash scripts/build.sh probe`)
- Map: `python scripts/map_repo.py` after every code change; commit CODE_MAP.md with it.
- Ship: commit to the test branch (`test/vita-wallpaper`) and push; run CI there (`gh workflow run build.yml --ref test/vita-wallpaper`). Nothing goes to `main` without the user's OK.
- Local gate: `.git/hooks/pre-push` (local only, not in git) builds shell + probe; a failed build cancels the push.
- Deploy (user does it): `psp2xmb.suprx` -> `ur0:tai/`, `psp2xmb.rco` and `icons/` -> `ur0:data/psp2xmb/`.
- Log: user attaches `ur0:data/psp2xmb/psp2xmb.log` (and `psp2xmb.old.log`).
  Summarise logs with a script; never paste them back.
- Crash: boot guard `ux0:data/psp2xmb.boot`; holding L at boot skips plugins.

## Folders
- `shell/`: the plugin (main.cpp UI + logic, boot.c hooks, png.cpp decode/encode, rco/ resources)
- `probe/`: xmbprobe read-only UI mapper (user + kernel helper)
- `tools/`: setup_paf.sh (toolchain), ps3_icons.py (icons -> gxt; needs Sony's psp2gxt.exe, not in git)
- `scripts/`: build.sh, map_repo.py
- `state/`: verified facts, locked decisions, timeline (HOT above `---`)
- `bugs/INDEX.md`: open and fixed defects. `queues/feedback.md`: append-only inbox.

## Routing
| Need | Go to |
|---|---|
| Offsets, hashes, NIDs, memory limits | `state/vita_verified_facts.md` |
| Locked decisions (don't re-argue) | `state/locked.md` |
| What to build next | `CAPSULE.md`, then `state/timeline.md` |
| Known defects | `bugs/INDEX.md` |

## Unbreakable rules (each earned by a bug or a user decision)
1. No newlib/libm, new libraries, new includes, or new persistent static buffers. (122 KB .bss, c269088)
2. Never use a NULL plugin surface pool; fall back to paf's shared pool. (decoder crash, main.cpp surface_pool)
3. Never hold LiveArea bubble textures; that crashed SceShell when apps closed. (main.cpp strip comment)
4. Fade Sony widgets with SetMetaAlpha, not SetColor on the root. (958da39)
5. No file I/O per input on the main thread; debounce and flush off the hot path. (state.txt, 7ab2a90)
6. Nothing new on the boot path; new threads start only after `theme done`. (boot hangs, review §4)
7. `quick_menu_open()` and input-ownership code are locked unless the user says otherwise. (user)
8. One change per commit; build locally before pushing main. (user tests every CI artifact)
9. Every build adds one `xs_log` line proving the new path ran. (8c23100 layout timing)
10. Measure memory before spending it; plugin budget < 2 MiB, no video in SceShell. (user lock)
11. Never SetActivate SceShell's home strip, not even briefly: PS button freezes in card view. (ea947f1, 2 builds)

## Session rules
- Research cap: `state/vita_verified_facts.md`, then at most 3 `rg` lookups in local refs. Still unknown -> ask the user for a probe or Ghidra run.
- `queues/feedback.md`: append during builds without reading; drain into bugs/ or state/ at session end, then truncate.
- End of session: overwrite `CAPSULE.md` and `NOW.md`, update `MAP.md`, rerun the map script.
