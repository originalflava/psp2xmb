# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Pushed 2026-12-09 (untested on hw): Step 7 e42fa2a, Step 8 try 959205c.
## Step 7: XMB Settings in place
- The XMB Settings app (system==2) -> cfg_inplace_open(): s_open_folder =
  FOLDER_CFG (MAX_FOLDERS+1), s_flist = ENTRY_CFG(r) (MAX_APPS+64+r), CFG_ROWS 9.
  layout_items draws them via cfg_line(); X -> launch_selected -> cfg_activate().
  s_cfg_dirty rebinds row text. Left/O closes like a folder.
- Wave row -> side panel OPT_WAVE "Colour": RCO planes xmb_swatch_0..7 +
  xmb_swatch_sel (tools/make_swatch.py), swatch_draw(); up/down -> wave_preview()
  (wave_apply 0.4 s); X saves; O/Triangle reverts to s_wave_preset.
- k_tints: 0 Original (Sony, needs restart), 1 Silver (default) ... Ocean.
- Hidden apps row still opens the side panel (OPT_HIDDEN); back closes it.
## Step 8 try
- First XMB show: s_page->SetMetaAlpha eased 0->1 over 1.4 s. Log `coldboot intro: done`.
- Native coldboot_plugin: no local docs (research cap hit) -> needs a user probe/Ghidra.
## Next
- Log check: `xmb settings: open in place`, `colour swatches found`, `settings: wave X`.
