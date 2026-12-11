# RE #46 / R328 — Separate high-resolution sprite and HUD folders

## Status

Implemented in the native Software renderer in R328. This is not Vulkan gameplay
rendering and makes no FPS claim. All content is OPTIONAL and loaded relative to
**the resolved executable path**, not the current working directory.

```
<directory-containing-avp_pc>/
  avp_pc
  AVP.jag                     # User-owned retail ROM; never redistributed
  hi_res_textures/            # Existing 00.png .. 73.png (geometry + signs)
  hi_res_props/               # AAF sprites for pickups and props
  hi_res_enemies/             # AAF creatures and their animation frames
  hi_res_weapons/             # FILES.DAT first-person OP image IDs
  hi_res_hud/                 # FILES.DAT static HUD backgrounds
```

### File naming and the original IDs

* `hi_res_props/SS_FFF.png` — two-digit original AAF sheet number (00..62)
  and **zero-based** three-digit AAF frame number (000..255). Example:
  `hi_res_props/22_000.png` (when that sheet and frame exist in the ROM).
* `hi_res_enemies/SS_FFF.png` — same original AAF sheet/frame numbering,
  but a separate namespace. The current *creature type* determines whether
  the original renderer uses the prop or enemy replacement. AAF sheets may be
  shared without filename collision.
* `hi_res_weapons/NNN.png` — original FILES.DAT record 133..184, but ONLY
  the record IDs used by active first-person images are drawn; some records
  are palettes or otherwise not images. For example, `133.png` Pulse Rifle,
  `135.png` Smartgun, `149.png`..`152.png` Shotgun, `154.png` Flamethrower.
  Projectile flashes and overlay sprites also follow original image IDs.
* `hi_res_hud/185.png` Marine static HUD, `186.png` Alien static HUD,
  `187.png` Predator static HUD. These are 320x200 original HUD backgrounds,
  positioned at screen Y=14 on the original 320x228 plane.

### Dimensions and transparency

All replacements must be standard 8-bit **RGBA PNG** (including an explicit
alpha channel). This prevents the old background/empty pixels being painted
as opaque black when the art is enlarged. Invalid PNGs are rejected and
missing or invalid frames use ROM assets individually.

For props and enemies, the image must have the same aspect ratio and an
**integer uniform scale** of the original *image rectangle*, e.g. 4x. For AAF sheets the native rectangle
is determined from the original frame's left/right column limits and
minimum/maximum present column heights. The replacement PNG canvas is this
exact rectangle, NOT an arbitrary 256x256 padded scene. AAF mirror, occlusion,
visual-thermal handling, frame selection and world placement remain original.

First-person images accept **arbitrary positive RGBA PNG dimensions** (R329).
They are mapped to the original FILES.DAT screen rectangle, preserving position,
sway, USE overlays, and animation timing. Example: 133 is 96x97 natively;
1247x1261 is accepted (not just exact 13x dimensions 1248x1261). Record 154
is 96x84; even a 1254x1254 RGBA PNG is accepted. To avoid image distortion,
author weapon PNGs with an aspect ratio matching the native rectangle. An
authored square source for record 154 will be stretched to the original 96x84
rectangle. Missing/broken files still fall back to the ROM individually.

The HUD backgrounds are natively **320x200** (4x = 1280x800), not 320x228.
The renderer protects dynamic regions (map, scanner, ammo, energy, status,
Predator scope, weapon icon fade/select, HUD messages) by painting those from
original code. Pixels in those regions of a replacement HUD PNG are ignored;
treat them as transparent in authored art. This is a static HUD background
replacement, NOT yet individual high-res dynamic icon or HUD-font replacement.

### Toggle, fallback and performance

The existing `High Resolution Textures` setting currently controls all five
external replacement folders. It is OFF in Jaguar-default presentation. With
no files, original rendering remains unchanged. The optional high-res pack is
never a prerequisite for gameplay. Only a few images need exist: each is
loaded and checked independently. The sprite-pack memory budget is 512 MiB;
world textures use their existing separate 1 GiB safety ceiling.

Source PNGs are loaded once when retail assets are loaded or the setting is
toggled; world, enemy, prop, HUD, and weapon image data are borrowed by local
multiplayer views. The source keeps the Jaguar 10 Hz simulation, original AI,
weapon timing and collision separate from these PC-only presentation changes.

### Tests and limitations

* GCC and Clang Release builds use `-DAVP_BUILD_JAG_REFERENCE=ON`.
* `pc_hi_res_sprite_folders_r328`: exact AAF sheet/frame and original file
  indexing, per-frame sparse fallback, strict RGBA, corrupt/unsupported
  rejection and repeated load/destroy using synthetic private test PNGs.
* The production executables reach retail-ROM gameplay with all folders absent
  and with synthetic sample PNGs installed; the synthetic images are **not**
  present in release packages.
* Original filtering, movement, Vulkan menus and other regressions are tested.
* Visual fidelity of newly authored external sprite artwork still requires
  actual artwork and in-game comparisons for each active animation frame.
* Vulkan hardware gameplay remains experimental/inactive, unchanged from R327.

R328 redistributes **no original ROM, high-res replacement artwork, SDK or
proprietary drivers**. The PNG parser reuses the game's existing zlib dependency.
