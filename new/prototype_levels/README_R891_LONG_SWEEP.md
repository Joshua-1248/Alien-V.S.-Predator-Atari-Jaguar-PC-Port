# R891 — Shared rendering and prototype regression sweep

Baseline R890. All source changes confined to new/. No new engine, map or actor definitions.

## Fixes
- Explicit accepted HD aperture masks own wall coverage: strip redundant image alpha while retaining RGB, consistent with retail. Unusable masks retain original aperture fallback and alpha.
- Prototype HD memory budget raised from 256 MiB to the same 1 GiB limit used for retail; count RGB/RGBA bytes, log budget rejection. Not unlimited memory.
- Invalidate current/previous/direct world scene state and stale aperture pointers when switching resource banks or reloading artwork.
- Correct reflected type-13 single-side wall fractional sampling at native resolution; skip absent half in ray capture and draw paths even without aperture profile.
- Keep software aperture interpolation eligibility consistent with the GPU span builder for replacement textures at or below original resolution.

## Verification
GCC and Clang Release links passed. Each compiler: 870 captured April views (12 maps, native and simulated HD metadata, multiple headings and door states); 665984 exact point span comparisons; 14343 half-wall hits; 6675271 assertions. This compares shared span geometry, not independent Jaguar pixel output. Synthetic HD metadata, not the user's actual HD pack.
R890 aperture bank regression: 30196 assertions; R889 native profiles: 73363 assertions. Native door transport: 17427 assertions. All 920 supported placements, 686 living enemy health checks, 927 ROM records, 72 actor profile cases, 1377 attack ticks, 85136 melee ticks, 1388 ranged calls, 12030 egg ticks and 12 attachment ticks passed on each compiler. Alpha doors 19336 original routine calls; October controller 112 calls. Catalog bounds passed. 2481 files outside new/ unchanged from R890. Both compiler source-integrity gates passed.

Older R882 standalone actor harness did not link against the expanded core because it duplicates globals and stubs; the newer R883 harness covers its placement tests and passed. Initial transport harness link failed for the same reason; recompiling only doors, metadata, access and cheat modules resolved it and passed. Logs preserve these attempts.

Limitations: no new actor definitions, no complete live multiplayer traversal, no physical GPU/Windows run, no exact reproduction of the user's level 5 screenshot. Optional Vulkan GPU runtime not tested. No claim of pixel parity with prototype ROM. No new texture files needed. Retain existing masks and R889 resource data. Clang emits existing nonfatal game-state section linker warning.
