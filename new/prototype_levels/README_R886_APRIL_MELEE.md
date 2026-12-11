# R886 — April Beta Alien and Predator melee

Baseline R885. All changes live under `new/`; the projection inserts dispatch into the existing AMP implementation. No separate simulation or renderer. The latched actor set, not the map collection, selects the April behavior. Retail actor sets retain all prior melee behavior.

ROM evidence (addresses are 68000 cartridge addresses, file offset = address - 0x802000):
- $80f1da/$80f2b0 Alien wait and strike; $80f388/$80f460 Predator wait and strike.
- $803dca/$803dd6 attack descriptors, $803dde four frame list pointers, $803e34..$803e8e Alien families and Predator sequence.
- $80f0f0 actor coordinate quantization to 1/128 cell, inclusive square contact. Both melee species enter at 50 units, wait within 55 units, and deal one damage per in-range attack frame. Existing optional circular contact modifier remains honored.
- 12 updates to select a strike; Alien family 0 cycles through 22 original attack choices; families 1,2,3 use only the respective original attack. Predator cycles 0,1,1,0,0,1,1,1, not random selection. Bite 6 attack ticks; Alien swipe and tail share an 8-tick frame list; Predator attacks use 10 and 7 ticks. Damage is at most 6/8/8/10/7 per completed animation at unmodified settings. Termination is a separate tick returning to the wait state.
- A wounded Predator interrupts melee for five recovery updates ($80fbb6/$80fbd2). The shared recovery mode and compatibility knockback pose are used. The original frame indices and mode transitions are preserved for ordinary strikes, but prototype sprite artwork (including knife frame 6), death routines, pursuit, LOS, ranged combat, and damage outside these modes remain compatibility paths. No full AI parity claimed. Host damage-disable, invulnerability and damage multipliers remain active.

Verification: `test_april_melee_r886.c` executes the original routines using Musashi against a privately supplied ROM; compares actual projected native AMP handlers. 85,136 calls per compiler, including 52,723 wait ticks, 32,403 strike ticks and 10 recovery ticks. Entire sequences and wraparound, four Alien families, Predator, three prototype level collections, coordinate fractions, 50/55 inclusive boundaries, retail isolation and damage scaling. Previous R885 attack and R884 profile tests also retained. No physical GPU, Windows runtime or live multiplayer validation. ROM not included.

Run from the build's generated `avp_port_source` directory, with the matching compiler:

```
gcc -O2 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_melee_r886.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/avp_april_melee
/tmp/avp_april_melee '/path/to/Alien Vs. Predator (08-04-94 Beta).ROM'
```
