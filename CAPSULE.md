# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Step 4 pushed 2026-12-09, untested on hw. Earlier (also untested): app-switcher
check in on_home_page(), per-icon shape (cache _auto64).

## Step 4 (shell/wave.cpp, paf_wave_stub.S)
- wave_apply(preset): resolves ScePaf by module NID (CEX list), text base via
  sceKernelGetModuleInfo, registers the preset under scePafGraphicsCurrentWave,
  then CurrentWave=0x20 + UpdateCurrentWave(idx, 1.5 s).
- wave_boot_apply(0 s): first at plugin start (before the home page, settings
  loaded early), again at theme done only if that failed. Guard + latch wave.try.
  Re-applied with a 1.5 s blend on return home if the wave colour changed.
- Presets: k_presets {ps3black, stock}. Add colourways = new fill function + row.
- Log lines: `wave: ps3black on wave N (...): set R, update U` or a reason.

## Next session
1. Log: did the wave line appear, r/u values, did it look right (screenshot)?
   Tune in preset_ps3_black only (scale.y, translation, time_step, edge colors).
2. If boot crashed: crash.txt last stage "wave preset"; wave.try then disables it.
3. Strip gap check / icon shapes from the previous build: verify.
4. Next steps: New Rodin font (6), Level-2 menus incl. a Wave row (7), coldboot (8).
