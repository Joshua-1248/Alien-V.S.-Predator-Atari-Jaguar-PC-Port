# R892 — Multi-opening static texture masks

Baseline R891. Shared wall renderer, no new engine or gameplay rules. The explicit retail `41_mask.png` (respan4) used to be rejected because some texture columns contain multiple holes. The original 1254 x 1254 mask is retained byte-for-byte; it has up to six transparent runs per column.

- Static cutouts may retain up to eight disjoint vertical openings in each native-resolution mask column. Layout emits all opaque runs between them (up to nine solid spans). Ray clipping uses the outer envelope only; the existing opaque per-pixel depth and wall-span compositor hide intervening solid strands. Nearest mask-column selection in the multi-run path preserves topology; single-opening interpolation is unchanged.
- Retail enables this for FILES 41, which is assigned to static WIN_SPRITES. Prototype mounts allow it for material IDs used exclusively as static framed walls (types 3, 13, 14, 15) in their material catalogs. April eligible IDs: 10, 11, 29, 38, 50, 51, 58; August: 2, 5, 34, 35; October: 5. Native profiles and moving-door masks retain their existing behavior. Masks with more than eight openings per column are rejected rather than truncated. A matching beauty texture is still required; the mask alone does not replace artwork.
- No new mask, original ROM, asset, map, actor or texture file required. Existing R889 window pair resource remains required.

Verification on each compiler: strict Release build and help smoke; real PNG decoded by the production loader; 26,785,352 assertions covering exact source-pixel coverage, all static types and reflected/half-wall variants, two software draw orders with actual RGB and depth checks, and GL/Vulkan wall span comparisons (3,293 spans per reflection). R891 870-view synthetic HD metadata sweep: 6,675,271 assertions and 665,984 spans, 14,343 half-wall hits. R869 aperture/door/UV regression: 3,350,793 checks. R890 aperture bank regression: 30,196 assertions. R889 original April ROM profile regression: 73,363 assertions. 2,481 SOURCE files outside new/ unchanged versus R891; source integrity check passed. No actual GPU framebuffer test, Windows build, live traversal or new actor reconstruction in this revision. Clang retains its nonfatal .avp_game_state section warning. The real mask test uses the mask RGB plane as a controlled source texture and a constant background wall, not the user's complete beauty texture pack.

Test reproduction from SOURCE, using the already configured out-of-tree build's projected include directory (required for the protected compatibility header overlays):

```
CC=gcc # or clang
BUILD=/absolute/path/to/build
$CC -std=gnu11 -O2 -ffunction-sections -fdata-sections \
  -I"$BUILD/avp_port_source/include" -Inew -Inew/pc_host/include \
  new/prototype_levels/tests/test_static_cutouts_r892.c \
  new/jaguar/avp_gpu/maze2_column.c new/jaguar/avp_gpu/maze2_occlusion.c \
  new/jaguar/avp_gpu/world_scene_packet.c new/pc_host/src/pc_vulkan_wall_layers.c \
  new/pc_host/src/pc_hi_res_textures.c new/jaguar/avp_gpu/texture_filter.c \
  -Wl,--gc-sections -lm -lz -o /tmp/test_static_cutouts_r892
/tmp/test_static_cutouts_r892 ../LINUX/hi_res_textures/41_mask.png
```
