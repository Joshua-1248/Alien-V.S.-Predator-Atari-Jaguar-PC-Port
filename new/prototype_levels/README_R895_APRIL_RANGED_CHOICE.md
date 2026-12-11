# R895 — April ranged selection and Predator roar

R894 cumulative baseline. The new decision handler executes in the existing shared AMP engine and follows the latched April actor bank. No retail source or retail actor behavior is changed.

## ROM evidence

- `$80e97c..$80eb2a`: after close attack selection, Predator ranged choices require a visible Predator (pose != 0) and no active projectile. The roar gate reads TOM beam word `$f00004 & 31 == 2` and takes precedence over distance and LOS tests. Roar does not require LOS. Earlier pursuit preflight still applies.
- Both Marine and Predator ranged decisions use a 768-unit square range, quantizing actor coordinates to 1/128 cell. The earlier 256-unit probe in the ROM is overwritten by the 768-unit result before any branch consumes it. The retail range of 576 is not used for April.
- Predator ranged chance gate is `random & 7 == 2`; only then is LOS checked, then a second RNG sample chooses bolt (0), cloak (1), or disc (2/3). Bit 9 in the original flags inhibits the cloak choice. The host preserves the raw gate on the otherwise egg-only flag position for Predator records; its original producer remains unresolved.
- Marine ranged decision checks projectile occupancy, distance, beam word `&7 == 2`, then LOS, then a second TOM read (`MOVE.L $f00004`, low bit from `$f00006`) chooses flame vs crouched shot. The host uses its existing beam abstraction rather than emulating a Jaguar raster; the test controls both samples independently. The April path no longer invokes the retail invisible-player lost-player gate before attack selection.
- `$80593e` / `$80fb88`: original roar list `0,1,2,3,4,5,2,1,1,0,0,0,-1`; it returns to standing/pursuit at the terminator. Exact frame indices are retained; compatibility sprites/audio are still used.

## Verification

`test_april_ranged_choice_r895.c` compares the actual original 68000 branches with the shared decision helper, including LOS/RNG/beam call ordering. LOS and RNG outputs are controlled fixtures, not a claim of full-world LOS, hardware timing, or stochastic parity. Each compiler: 147,456 decision comparisons, all seven outcomes exercised, 13 original roar ticks, plus retail roar isolation. The earlier R885-R894 combat, pursuit and actor-bank regressions pass. Both GCC and Clang Release builds pass. Original source checks pass; all 2,481 files outside new/ are identical to R894.

From the generated build's `avp_port_source` directory, using its compiler:

```
gcc -O2 -DAVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_ranged_choice_r895.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/test_april_ranged_choice_r895
/tmp/test_april_ranged_choice_r895 '/path/to/April prototype ROM'
```

The private ROM is not packaged. The actual cloak/decloak animations and hidden-state pursuit remain compatibility routines; attack selection is reconstructed, not full AI parity. Close-range combat and movement still have compatibility paths. Full gameplay, physical GPU, Windows and live multiplayer verification remain outstanding. Clang emits the existing nonfatal `.avp_game_state` PROGBITS warning.
