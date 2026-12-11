# R896 — April Predator cloak/decloak

Cumulative R895. Original April 68000 routines at $80fbf2 and $80fc2c and frame lists at $805958/$80597c are used by the existing shared AMP modes when the latched actor group is April. No new engine, mode-pointer identities, or retail source modifications.

- Cloak stream: 0, eleven 1 frames, 2, 3, 4, 5, 6, terminator. On the eighteenth update the actor becomes hidden and immediately returns to pursuit, preserving its last frame and grid occupancy. No retail random hold, grid clearing or cloak sound command occurs in this original routine.
- Decloak stream: 6, 5, 4, 3, 2, 0, terminator. On the seventh update the actor returns to run pose and pursuit, frame zero. No explicit sound or grid-write call occurs in the original routine. The existing close-combat dispatch starts decloak for hidden Predators.
- Host timer represents the original ROM stream pointer as an index; invalid indices are bounded. Original flags, vectors, positions and health are unaffected. Retail mode branches and sound cues remain unchanged.

Verification: GCC and Clang Release builds linked successfully. Each compiler passed 800 original ROM cloak/decloak routine calls across the four available April actor-set selections, eight seeds and both directions. Compared animation sequence/frame, normalized timer cursor, mode, flags, vectors, position and health; host occupancy retained. Eight non-April actor-set cases per compiler retain retail cloak/decloak. All R885–R895 attack, egg, death, pursuit and ranged-choice regressions and 72 R884 actor-bank tests passed. 2,481 original source-package files outside new/ are byte-identical to R895. Build retains existing nonfatal Clang section-type warning.

Reproduce from a generated avp_port_source directory using the appropriate compiler:

```
gcc -O2 -DAVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_cloak_r896.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/test_april_cloak_r896
/tmp/test_april_cloak_r896 '/path/to/April prototype ROM'
```

No ROM is packaged. Isolated routines only: full hidden pursuit/collision, attack reentry under live gameplay, multiplayer, prototype sprite fidelity, physical GPU and Windows runtime remain unverified. The shared movement path remains partially compatibility-based; this is not full original AI reconstruction.
