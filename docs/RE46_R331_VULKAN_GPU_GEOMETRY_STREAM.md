# RE #46 / R331 — deterministic Vulkan world ray geometry stream

## Scope

R331 continues from R330. It does not enable Hardware gameplay or change
Software image output. It introduces an explicit, architecture-independent
byte stream for the original CPU raycaster's geometry packet so a future
Vulkan buffer can consume the same wall visibility decisions.

The producer is `avp_world_gpu_wire_pack` in
`src/jaguar/avp_gpu/world_scene_gpu_wire.c`. It accepts only a **complete**
`AvpWorldScenePacket`, after all wall columns have finished, and never
serializes a finished CPU framebuffer. The packet's original `double`
ray distance and texture fraction are preserved by splitting their 64-bit
bit representations into little-endian low/high words. That is an exact
transport rule, **not** a shader-side precision or pixel-parity claim.

## Version 1 binary layout

Every field is a little-endian 32-bit integer unless noted. The total
payload is `32 + 24*width + 40*total_hits` bytes.

Header (32 bytes):

| Byte offset | Field |
|---:|---|
| 0 | Magic `0x57525641` (`AVRW`) |
| 4 | Version, exactly 1 |
| 8 | Output width (columns) |
| 12 | Output height |
| 16 | Total recorded ray hits |
| 20 | Column-table byte offset (32) |
| 24 | Hit-table byte offset (32 + 24*width) |
| 28 | Reserved zero |

Column record (24 bytes, indexed by output column):

| Byte offset | Field |
|---:|---|
| 0 | First hit index (in hit array, not bytes) |
| 4 | Hit count |
| 8,12 | Wall-depth IEEE-754 double, raw low/high words |
| 16 | Ready flag (1) |
| 20 | Overflow flag (0) |

Hit record (40 bytes, indexed by each column's offset/count):

| Byte offset | Field |
|---:|---|
| 0,4 | Ray distance double raw low/high words |
| 8,12 | Texture fraction double raw low/high words |
| 16 | Wall ID |
| 20 | Opening value |
| 24 | Vertical-wall flag |
| 28 | Final-hit flag |
| 32 | Signed low clip reinterpreted as uint32 bit pattern |
| 36 | Signed high clip reinterpreted as uint32 bit pattern |

No native C struct pointers, padding, endianness or compiler ABI are exposed
in the stream. The transfer function reuses its own heap buffer between frames.
When a frame is incomplete, malformed or nonfinite, the published byte count
becomes zero. A failed `avp_world_scene_begin` now also invalidates the old
completed packet rather than exposing previous-frame geometry.

## Verification

- GCC Release and Clang Release compiled with `-DAVP_BUILD_JAG_REFERENCE=ON`.
- 31/31 focused regression tests pass on each compiler.
- R331 1920x1080 stream test: 1,920 columns, 5,760 wall hits, every double
  bit pattern and 32-bit ID/flag/clip verified after serialization.
- Repeated serialization byte-identical; invalid/incomplete/stale frames rejected.
- Both game executables loaded the retail Jaguar ROM and reached the first
  simulation tick on an X11 test host with no replacement texture pack.

## Not yet implemented or proven

- Vulkan storage buffer creation/upload of this ray stream.
- Graphics shader consumption of wall hits or GPU wall/flat rasterization.
- Official Vulkan SDK shader compilation and hardware-device execution.
- Vulkan swapchain retirement validation on a physical GPU.
- Hardware gameplay, visual parity on GPU, or an FPS gain.

The new transfer format is independently authored and no original retail
assets, Vulkan headers, SDK files, proprietary code, or texture PNGs are
included in the game distribution.
