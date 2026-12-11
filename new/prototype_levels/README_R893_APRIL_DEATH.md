# R893 — April prototype enemy death and score

Baseline R892. Existing native AMP death dispatcher, not a separate engine. The selected April actor bank controls behavior; the map collection does not. Retail selection retains its death routines and acid behavior.

ROM evidence: $80e6e6..$80e772 enters death mode; $80fb12 advances on the old alternate-frame bit, using the original lists at $803d48 (Predator), $803d56 (Marine), $803d5e (Facehugger), and $803d90 (Alien and crawler). The latter list ends with 60, which clears frame and animation sequence then finishes. $80fb4e installs the no-op mode and releases the grid. $80fb6e adds an unsigned word from $803d2c directly to the score, without retail honor/character multipliers. Awards: Alien 1000, Predator 5000, Marine 500, Facehugger 90, crawler 600; egg 30 is unchanged from R888. No retail death splash or acid-puddle mode is invoked on this path. Original crawler identity remains intact for scoring. Existing corpse template IDs and compatibility artwork are retained. Host clears collision ownership on death entry (rather than the original final frame) for compatibility; the final frame does not clear a new occupant. Cheat kills suppress the award. Existing multiplayer score-credit dispatch recognizes the final frame; full multiplayer credit delivery and save/revisit behavior have not been exercised. Original death audio is not reconstructed. The existing host paths that decide when to enter death mode from other AI states are not all ROM-exact.

Both GCC and Clang strict Release builds passed. `test_april_death_r893.c`: 25,776 original routine invocations across 1,440 cases per compiler, all five mobile enemy types, three prototype map collections selecting April actors, all player species, initial alternate-frame states, hit/cloak flags and unsigned score wrap. Includes cheat kill and retail isolation tests, retail acid and score, and the multiplayer score-due boundary. R888 egg/attachment, R887 ranged, R886 melee and R884 profile regressions pass per compiler. All 2,481 existing SOURCE files outside new/ remain byte-identical to R892. Windows, live gameplay, GPU, prototype sprite/audio fidelity and complete AI parity remain unverified. No ROM is included.

Reproduce from the build's `avp_port_source` directory with its matching compiler:

```
gcc -O2 -DAVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_death_r893.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/test_april_death_r893
/tmp/test_april_death_r893 '/path/to/April prototype ROM'
```
