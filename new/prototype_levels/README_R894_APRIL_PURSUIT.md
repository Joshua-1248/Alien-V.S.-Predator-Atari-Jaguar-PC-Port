# R894 — April pursuit preflight and health sampling

R893 cumulative baseline. Existing native AMP engine only. April actor-bank mobile enemies use the original quantized square activation range of 1152 units, with the existing activation-distance enhancement retained. Marines skip every other pursuit tick before the wound check. Alien, Predator and Marine wound reaction uses five recovery ticks; crawlers and Facehuggers do not take this recoil path during pursuit. Both the single-player and scoped multiplayer dispatchers copy the previous-health baseline after updating April living NPCs (including eggs), rather than retail's conditional pre-update copy. Player proxies and retail actor selections retain the existing behavior. Crawler attack initiation also uses the April actor-coordinate quantization.

Evidence: April ROM $80e776..$80e89c, $80f0f0, $80fbb6..$80fbf0, dispatcher $80e676..$80e6e4. The original SafePos subcall was stubbed to return safe in the new prefix test. Movement, collision preflight, subsequent combat selection and some attack-specific interruption paths remain incomplete; this is not full pursuit parity. Compatibility sprites and sounds are retained. No physical GPU, live multiplayer or Windows run performed.

Both GCC and Clang strict Release builds pass. Per compiler: 1,960 original safe-position pursuit prefix comparisons, 24 actual single-player/scoped multiplayer dispatcher cases, 12 shared chase recovery checks. Previous R885 attacks (1,377), R886 melee (85,136), R887 ranged (1,388), R888 eggs (12,030) and attachment (12), R893 death (25,776), R884 actor profiles (72) pass. The 2,481 files outside new/ in the R893 source package are byte-identical. The private ROM is not included.

Reproduce from the generated build's avp_port_source directory with the matching compiler:

```
gcc -O2 -DAVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1 -ffunction-sections -fdata-sections -Iinclude -Ithird_party/musashi new/prototype_levels/tests/test_april_pursuit_r894.c -Wl,--gc-sections -Wl,--start-group ../libavp_pc_core.a ../libavp_jaguar_compat.a ../libavp_prototype_access_r878.a ../libavp_musashi.a -Wl,--end-group -lm -o /tmp/test_april_pursuit_r894
/tmp/test_april_pursuit_r894 '/path/to/April prototype ROM'
```
