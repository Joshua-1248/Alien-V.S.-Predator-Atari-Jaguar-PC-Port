# R887 — April Beta ranged attack reconstruction

Baseline R886. Uses the existing shared AMP launch, update, collision, resource and rendering infrastructure. Dispatch is based on the latched actor bank, not the level collection. Retail and player-fired projectiles keep their existing routines. No original Jaguar file was changed.

## ROM evidence

Addresses are April 8, 1994 cartridge addresses (file offset = address - 0x802000).

- $80f524: Predator disc attack launches on the fourth update, returns to pursuit on the sixth. Launch speed 20, projectile animation wraps after four frames. $80f5ea: movement before collision, 90-unit direct player contact; 20 damage.
- $80f93c: Predator bolt launches on the fourth update, then returns to pursuit. Speed 24, initial delay three, Y offset 20. $80f85a: delayed movement, animation saturates at six, 60-unit direct player contact; 20 damage. No retail bolt explosion on impact.
- $80f6a6: Marine flame attack spawns four records on update two, delays 1..4. First flame speed 12. $80f9fc: two recovery updates. The original allocator at $80e5d0 clobbers D0/D1 on the three subsequent allocations; their velocity components are the zero-based slot number and slot number multiplied by 48. This behavior is deliberately preserved rather than silently corrected. Quantization can cause low-index flames to remain stationary. It is not known whether a later original prototype routine compensates for that in full gameplay.
- $80b56e: original overflow-driven normalization differs from retail's current Vector helper. Velocity is produced by taking the signed high word of the scaled direction then multiplying by 512. The original uses unsigned multiplication for the final product; host represents equivalent positions/velocities modulo 24 bits.
- Both projectile flight paths quantize coordinates to 1/128 cell, then check world collision before player contact, then actor contact. $80fa5a/$80facc: actor contact uses inclusive 0xb400-unit square in raw fixed point, 10 damage. Original collision calls use height 20 (disc) or 80 (flame/bolt) and width 20. Shared host collision, damage modifiers, damage gate, and slot safety remain in effect. Original invalid zero-vector projectiles are retired by the host safety guard; allocation never overwrites a live slot when the pool is exhausted. No claim of exact full-world collision parity.

## Verification

`test_april_ranged_r887.c` directly executes original 68000 launch, flight and recovery routines through Musashi, and compares projected shared AMP handlers. 1,388 original calls, 150 projectile records, 1,038 flight ticks under GCC and Clang. Includes negative/positive directions, zero-distance aim, all authored delays, solid wall and actor impacts in controlled fixtures, actor bank isolation and unchanged player-projectile dispatch. Previous melee (85,136), crawler/Marine attacks (1,377) and actor selection (72) regressions pass per compiler.

From the CMake build's `avp_port_source` directory, using the matching compiler:

```
gcc -O2 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_ranged_r887.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/avp_april_ranged
/tmp/avp_april_ranged '/path/to/April prototype ROM'
```

Original ROM is not included. Compatibility sprites and sounds remain; original ranged attack selection/pursuit, multiplayer live gameplay, complete original emulator sessions, physical GPU verification and Windows runtime remain unverified. Clang has the existing nonfatal `.avp_game_state` PROGBITS linker warning.
