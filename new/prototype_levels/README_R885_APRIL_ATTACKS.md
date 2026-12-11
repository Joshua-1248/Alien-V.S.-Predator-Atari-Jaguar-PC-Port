# R885 — April Beta crawler and Marine attack reconstruction

Based on R884. No separate engine: shared AMP mode handlers dispatch based on the latched prototype actor-set choice. Retail remains unchanged, even if a prototype actor preference is selected in a retail map. Selecting Retail actors in prototype maps retains retail attacks.

* April ROM $80f332 (ROM offset 0xd332): crawler frames 0,1,2,3,3,2,1,0; 1 raw player damage on each in-range animation tick; 65-unit range with the actor position quantized to 1/128 cell ($80f0f0); the terminator returns to chase with a 20-tick delay. The existing optional circular contact range, attack-disable and damage modifiers remain available. The shared approach and line-of-sight rules still apply; not claiming full chase parity.
* April ROM $80fa1c (ROM offset 0xda1c): Marine crouch-fire frames 0,1,2,2,3,2,1,0; 10 raw damage on terminator. Retail remains 100. The existing damage and optional LOS checks remain available. Full interruption, attack selection, sound and projectile behaviors are still compatibility implementations.
* Player health scale: April ROM initializes player energy at 1000 (offset 0x8952 instruction begins). Raw damage values above are not rescaled.

Verification: GCC/Clang Release builds; 1,377 original routine calls and tick-by-tick comparisons per compiler in test_april_attacks_r885.c; 72 prior actor profile checks per compiler; original source verification. No physical GPU, Windows build or full multiplayer session test. Only these two attack modes have new ROM-backed comparisons. Other April attacks and 1993 actor banks remain unreconstructed.

To rerun the focused test from the generated build's avp_port_source directory (replace gcc with clang for Clang build):

```
gcc -O2 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_attacks_r885.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/avp_april_attacks
/tmp/avp_april_attacks '/path/to/Alien Vs. Predator (08-04-94 Beta).ROM'
```
