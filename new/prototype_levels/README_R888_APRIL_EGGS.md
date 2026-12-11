# R888 — April Beta egg and Facehugger behavior

Baseline R887. Shared AMP, no separate engine. Changes follow the latched actor bank and not the map. Retail and other unreconstructed actor banks retain their existing behavior.

## Original ROM evidence

- $80ffa0 writes the egg's grid occupancy, checks its health, and compares the player's coordinates with the quantized actor position using $80f0f0 (128-unit inclusive square). Inside range, frame increases by one, saturating at 4; outside range, frame decreases by one, saturating at 0. It does not check line of sight or player species. The living-egg routine has no allocation or hatch transition. No automatic Facehugger spawning is invented.
- Death clamps health to zero, clears killable bit, sets frame 5, sets mode $80fd18 (no-op), and calls $80fb6e, whose egg score-table entry is 30. Host uses its existing static corpse representation and clears grid occupancy immediately, rather than retaining the original death-tick grid entry. Multiplayer existing score-owner dispatch recognizes the April lethal branch. Cheat kills still grant no score.
- Definition 4 starts directly in pursuit ($80e6e6), unlike the retail start_hug special case. Original close-range pursuit gate is 50 units ($80e89c..$80e978). The host uses the existing LOS and optional contact-range enhancement. Original attachment $80f4ee advances to frame 4, sets flag $28386, releases its slot and clears the grid. Existing native attachment mode already matches this sequence; the player-side overlay, damage and removal controls remain retail compatibility behavior, not a reconstruction of the prototype player routine.
- Activate All Facehugger Eggs intentionally forces the April egg to open and remain open without spawning a Facehugger. Selecting Retail actors preserves retail hatch behavior. This is a host cheat, not an original prototype behavior.

## Tests

`test_april_egg_r888.c` executes original egg and attachment routines with Musashi against the privately supplied April ROM, using the same projected AMP as the main build. Both GCC and Clang: 12,030 egg ticks and 12 attachment ticks. Tests cover fractional coordinates, inclusive range boundaries, all player species, wounded and lethal eggs, opening and closing, free slot conservation, score and actor-set isolation. The attachment tests start directly in attack mode; full pursuit/LOS selection is not compared against original gameplay. All prior R885, R886, R887 and R884 profile tests recompiled and passed.

From the CMake build's `avp_port_source` directory:
```
gcc -O2 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_egg_r888.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/avp_april_egg
/tmp/avp_april_egg '/path/to/April prototype ROM'
```

Full gameplay, actual multiplayer score attribution, original Facehugger player-side behavior, compatibility artwork/audio, Windows and physical GPU remain unverified. Clang emits the existing nonfatal .avp_game_state PROGBITS warning. No ROM is included.
