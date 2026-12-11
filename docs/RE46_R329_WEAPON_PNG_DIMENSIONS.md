# RE46 R329 — First-person RGBA weapon PNG dimension compatibility

## Root cause and verified inputs

R328 had correct FILES.DAT filename indexing for first-person weapon replacements,
but drew them only when the PNG's width and height were *the same integer multiple*
of the original FILES.DAT rectangle. This silently disabled otherwise valid art.

The two user-supplied files are both 8-bit RGBA and decode successfully:

| FILES.DAT ID | Retail canvas | Supplied PNG | R328 | R329 |
|--|--|--|--|--|
| 133 Pulse Rifle | 96x97 | 1247x1261 | fallback | accepted |
| 154 Flamethrower | 96x84 | 1254x1254 | fallback | accepted |

13x dimensions for ID 133 would be 1248x1261, illustrating why a one-pixel
width difference silently prevented replacement.

## Change

`avp_gpu_hires_fp_image_usable` is a first-person-only admission check. The
native FILES.DAT projected rectangle, original weapon offsets/sway, USE timing,
and frame selection are unchanged. PNG source UVs are normalized over the
original target rectangle; arbitrary PNG sizes can render at host resolution.

AAF props/enemies continue to require their previously established projected
rectangle and scale compatibility; the 74-panel geometry/sign loader and static
HUD policy remain unchanged. File lookup is relative to the *resolved executable*
path; `High Resolution Textures` must be enabled. A missing or malformed PNG
continues falling back to its original ROM image.

**Aspect ratio:** A source image with a different aspect ratio from the native
FILES.DAT record is stretched to that record's original display rectangle.
The user's 154.png is square, whereas its original 96x84 display rectangle is
wider than tall; the game will stretch it horizontally by roughly 14% relative
to its source proportions. For best artwork fidelity, supply a transparent PNG
with the matching 8:7 aspect ratio. An arbitrary pixel size is fine.

## Verification

- GCC and Clang strict Release builds pass with `-DAVP_BUILD_JAG_REFERENCE=ON`.
- 30 focused tests pass per compiler, including the new 133/154 dimension test.
- User-supplied, original 133.png and 154.png were placed in a **private test-only**
  `hi_res_weapons/` directory beside each built executable; both binaries
  reported two loaded weapons, with source dimensions, and reached the first
  retail-ROM simulation tick under Xvfb. The test images are NOT redistributed.
- The other rendering pipelines and Software/Vulkan selection are unchanged;
  this fix makes no FPS claim.
- A direct screenshot comparison of the replacement art to the exact in-game
  weapon poses on the user's desktop is still required for final visual approval.

## Packaging

Includes complete source and both native GCC + Clang executables in separate
archives. No original ROM, high-resolution textures or uploaded weapon PNGs.
