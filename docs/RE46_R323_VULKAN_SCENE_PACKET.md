# Alien vs Predator (Atari Jaguar PC Port) — RE #46 / R323
## Source-derived world scene packet for a future Vulkan renderer

**Baseline:** R322. **Actual renderer:** Software. **Hardware menu state:**
Vulkan preference/discovery/fallback are retained from R320; Hardware remains
**inactive**. This is source-geometry transfer groundwork, **not** Vulkan
shaders, GPU texture sampling or a hardware FPS improvement.

### What was implemented

- Added a backend-neutral, bounded per-viewport `AvpWorldScenePacket` in
  `include/jaguar/avp_gpu/world_scene_packet.h` and
  `src/jaguar/avp_gpu/world_scene_packet.c`. It snapshots the **actual final
  presentation maze** (including smooth/interpolated door bytes) and camera,
  level, projection, original level-dependent texture ID lookups, source
  texture dimensions/formats, door/window-pair tables, filtering options,
  fog/draw-distance options, and Map Maker-only pitch.
- The 74 real geometry panel IDs remain distinct from 18 sign composite
  slots (74..91). The source resolver selects the exact available original
  or optional 4x replacement graphics, *including* numbered signs and
  fallback. It does not invent/reassign Atari FILES.DAT IDs.
- New `avp_gpu_render_maze_capture()` is an **opt-in alternative** to the
  unchanged public `avp_gpu_render_maze()` call. It executes the same source
  wall raycaster and software rendering, but also collects the exact ray
  hits, distances, texture fractions, portal aperture clip bounds, wall
  codes, original door open bytes, and per-column depth buffer value.
  There is no duplicate raycast. The packet uses one slice per wall column,
  allowing the existing host raster workers to write independent memory.
- Bounded to 48 portal hits plus one primary hit per column. Exceeding this,
  an invalid hit, a failed preparation, or an incomplete column **invalidates
  the packet**; the later Vulkan consumer must reject it and stay Software.
  A computer-screen/non-world frame also invalidates previous captured data.
- `avp_world_scene_pack_image()` prepares exactly 32 bits per pixel for a
  future **integer Vulkan texture upload**: source CRY16 (low 16 bits) plus
  8-bit alpha, or RGB888 plus alpha when no CRY16 exists. CRY16 shades and
  source alpha are **not** converted to an invented premultiplied-RGB format.
  The future shader must reproduce Jaguar shade/clamping/RMW and native
  transparencies. CPU payloads are not yet uploaded to a Vulkan buffer.
- No hard-coded original sprite, weapon, HUD, sound or geometry art appears
  in this module. No Vulkan development headers or loader are bundled.

### Why the packet uses the existing raycaster

The current Software renderer already implements source-inspired hit
selection, windows, doors, plus-intersections, portal clipping, mirror
columns and custom texture IDs. A separate GPU-only raycaster at this stage
would risk diverging on unusual levels or custom maps. For the first
hardware version the CPU can continue **visibility** work, while the GPU
performs the high-cost wall/floor sampling and blending. The per-column
packet supports that division. GPU floor shading still needs a shader
using the copied maze, camera and flat lookup tables.

### Exact limitations / missing work

1. No working game Vulkan graphics/compute shader and no GPU texture atlas,
   image upload, descriptor sets, depth stencil, sprite/HUD render ordering.
2. No game Vulkan swapchain integration, hot renderer switching, or real FPS
   gain. R321/R322's standalone Vulkan diagnostic remains separate.
3. No full software-vs-hardware pixel comparison yet. The new packet/unit
   tests validate scene inputs and asset mapping under synthetic fixtures;
   an end-to-end GPU parity gate still requires real hardware.
4. The optional R321/R322 WSI diagnostic still needs official SDK/driver
   compilation, validation-layer testing, and safe retired-swapchain
   lifetime management before activating Hardware.
5. `AvpWorldScenePacket` is a **CPU-side structure**, not a Vulkan SSBO
   layout. Explicit serialization/upload is necessary; do NOT reinterpret
   its native C pointers, doubles or struct padding as shader-side bytes.
6. World hit capture is per viewport; later GPU rendering must separately
   reproduce enemy/prop sprites, first-person weapon, original Jaguar
   CLUT/Predator vision modes and all HUD overlays.
7. R323 does not claim Windows compiler verification for these new files.

### Verification

- GCC and Clang native Release builds: PASS, with
  `-DAVP_BUILD_JAG_REFERENCE=ON`, strict warnings, Musashi linked.
- 21/21 focused rendering, filtering, high-resolution texture,
  movement-cheat, Vulkan policy/menu and new scene-packet tests PASS
  on **each compiler**.
- R323 scene packet test: 1,920 independent columns; 74 panel + 18
  composite slots; original/4x/fallback image resolution; 49-hit bound;
  clipped portal representation; invalid-hit rejection; immutable maze
  snapshot; original CRY16 + alpha bit preservation.
- Both Linux executables reached the first retail-ROM simulation tick under
  Xvfb, with 74 replacement panels and 18 composed signs loaded. The
  GPU-less host correctly remained in Software mode.
- All 74 user-provided PNGs match the exact R322 baseline byte-for-byte.
- Official SDK Vulkan build: **NOT RUN** (development headers absent).
  GPU presentation on physical hardware: **NOT RUN** (no GPU ICD here).
- Whole-game FPS increase: **NOT CLAIMED**. The normal Software path does not
  create, fill or use the new scene packet.

### Copyright/licensing

The new packet and test code is independently authored for this port using
existing game-source behavior and public Vulkan data-interface concepts.
No proprietary engine, graphics driver, emulator or commercially licensed
renderer implementation was copied. The external Vulkan-Headers project
uses its own permissive licensing; no SDK header/loader/driver binaries are
redistributed here. No Jaguar ROM, original SDK or third-party emulator
binary is distributed. The supplied high-resolution PNG pack is preserved
under its respective asset rights, not relicensed by this report. The
existing reverse-engineered game-source licensing constraints remain.

### Next engineering gate

Implement a **real shader-side integer CRY16 sampler** and GPU-resident
image uploads, first for one fully source-backed wall plane, and compare
its pixels against the Software renderer at native and 1920x1080 host size.
Then add floors, ceiling, portal/window alpha, and sprites. Leave Hardware
inactive until a complete game scene has passed parity and driver testing.
