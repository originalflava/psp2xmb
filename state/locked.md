# Locked decisions (don't re-argue, don't brainstorm alternatives)

## HOT
- Wave: keep SceShell's native wave. Only tune its in-memory `waveparam` structs toward a PS3 ribbon (about 0 extra RAM). No custom shader or wave.
- App peel and LiveArea: `psgm:open` stays. O or Left on a LiveArea snaps back to the XMB via `strip_to_home()`.
- Bubbles: stay independent. Don't pin `s_bubble_ref` or borrow LiveArea bubble textures. Suppressing hidden `topmenu_plugin` bubble pages is tested only after Build Step 1 measures the gain.
- Memory: 50 MiB SceShell partition, plugin < 2 MiB, no video in SceShell.
- `quick_menu_open()` and input-ownership code: locked.
- Top-right date/clock (C1): stays.
- Custom folder names: presets only, no keyboard picker.
- Icons: shape per icon (user 2026-12-09): transparent corners kept, circle-on-flat-bg cropped round, rest rectangular. No rounded square.
- Touch: sideways swipe = XMB categories only, SceShell strip must not follow (user 2026-12-09).
- Font: subset of PS3 New Rodin (SCE-PS3-NR-*) as its own PAF font family.
- Later: Level-2 menus (XMB Settings in place), native ScePaf coldboot (`coldboot_plugin`).
- Workflow: commit straight to `main`, no branches or PRs. User tests every CI artifact.
