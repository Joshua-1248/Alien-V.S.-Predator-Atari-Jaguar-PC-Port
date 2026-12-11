# Alien vs Predator (Atari Jaguar) — RE #34 R72

**Base:** RE #33 R71 complete source. Retains the R71 enemy activation-distance enhancement, R70 spawn/movement guard, R60 projectile collision fix, the R51 bot baseline, and existing local multiplayer, Deathmatch, and Map Maker functions.

## Added features

1. **Multiplayer F2 → Level Select → `<Custom Map>`:** the existing Left/Right cycling now includes a sixteenth PC-only choice after retail Level 15 (and before Level 1). Two subordinate rows appear only when selected: the current `.avpm` filename and **Load Map**. Enter on **Load Map** opens the existing Map Maker-style keyboard/joystick browser, populated with valid `.avpm` maps in the executable's `custom_maps/` directory. The chosen filename persists in `settings.cfg` (`local_multiplayer.custom_map`). Selection doesn't overwrite the editable map in the editor.
2. **Custom game session isolation:** the PC host assigns **custom session ID 16** to selected maps and editor playtests. Critically, ID 16 is **not** passed as an index into original Jaguar arrays: a saved map's AVPM header still selects a retail resource bank 1–15 for art, sounds and other native resources. Custom geometry, placed actors, and custom door/exit metadata are bound independently; inherited retail AMP placements and default retail level scripts are suppressed. Retail-level travel is disabled for custom F2 sessions. Custom sessions use volatile EEPROM, protecting retail saves. Standalone Map Maker Play Test remains a separate process and now also uses the custom-session path.
3. **F12 → Cheats → New → Level Select:** provides Next/Previous Level, a Custom Map filename, a **Load Map** browser, and **Start Custom Map**. Original Banana Stops level-selection controls remain available in the original cheats page. F12 custom-map selection can also restart multiplayer as a custom session; standard single-player custom-map launch is supported.
4. **Map Maker → Escape → N:** starts a completely blank map, resets the draft name to `new_map` and clears the previous map's placements and custom scripts. When a map has changes since its last save, the modal asks **`You have unsaved changes. Continue?`**. **Y/Enter** discards edits and starts fresh; **N/Esc** cancels without modifying the map.
5. Custom-map file browsing and loading accept both saved `AVPMAP01` and `AVPMAP02` formats. Bare filename stems are validated to reject directory traversal.

## Verification performed

- Full strict Release Linux **GCC** `avp_pc`: **PASS**.
- Full strict Release Linux **Clang** `avp_pc`: **PASS**.
- Direct regression suite: **74 PASS / 81 enumerated per compiler**; four ROM/GUI-specific suites deliberately skipped by the generic launcher, and three need specific environments or arguments. The X11 idle-inhibition test separately **PASS** under Xvfb with both compilers.
- Updated and passed multiplayer selector/unit tests, Map Maker playtest AMP placement isolation, and F12/Map Maker New-dialog menu regression.
- Not executed: live custom-map gameplay with a user-provided verified retail ROM, controller-only gameplay, Windows builds, or real-hardware Jaguar comparison. The stand-alone custom session ID is a PC host identity, **not** an additional original Jaguar cartridge map slot.
- `test_local_mp_bot_retail_graph` requires user retail ROM and was not run. `test_pc_prototype_textures_s105`, when run with a temporary fixture directory, reported a source-build parent texture-pack path mismatch in a historical (non-map) case, both GCC/Clang. This is **not** being claimed as passing.

## How to use

Keep `AVP.jag` (owned retail game data) in the normal ROM location. Place saved `*.avpm` and optional accompanying `*.avpo` files under **`custom_maps/` beside the executable**. From the F2 multiplayer configuration select Level Select with Left/Right until `<Custom Map>` appears, move to **Load Map**, select a file with arrows and Enter, then Start Game. In a running game use F12 → Cheats → New → Level Select to browse and start a custom map. In the Map Maker press Escape, then N to make a new draft.

## Delivery

- `AVP_RE34_R72_COMPLETE_SOURCE.zip`: full source tree under `SOURCE/`.
- `AVP_RE34_R72_LINUX_BUILDS.zip`: both `LINUX/avp_pc` (GCC) and `LINUX/avp_pc_clang` (Clang), preserving executable permissions.
- `AVP_RE34_R71_TO_R72_CUSTOM_MAPS.patch`: unified patch applying with `patch -p1` inside a clean R71 `SOURCE/`.
- `AVP_RE34_R72_BUNDLE.zip`: source, Linux builds, patch, this release note and SHA-256 manifest.

No retail ROM, Jaguar firmware or extracted proprietary artwork is redistributed.
