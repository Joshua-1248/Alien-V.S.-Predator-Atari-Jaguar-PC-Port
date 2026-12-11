# R705 — OpenGL CLUT and bounded geometry / foreground transfers

Independently authored project code using the public Khronos OpenGL 3.3/GLX
API (https://registry.khronos.org/OpenGL/). No external implementation,
SDK, driver, retail ROM or proprietary QCONV table is bundled. The QCONV
bytes are loaded at runtime by the existing cartridge loader. Existing
LICENSE.md and THIRD_PARTY_NOTICES.md are unchanged.

R705 preserves the R704 CPU world capture, independent pre-CLUT source
parity comparison, final foreground cap, first-frame readback, and full
Software fallback. A CPU reference-only copy of the world receives the
existing damage/fade blend after the source check, before extracting the
foreground. The GLSL sampler independently reconstructs the original RGB
source colors, QCONV branch and reciprocal calculation, signed CRY nibble
and intensity saturation, and exact 8-bit RGB endpoint interpolation.
Foreground pixels are already composited by the original CPU renderer and
are NOT transformed twice. Void pixels receive the CLUT when needed.
QCONV lookup data is a cached integer texture with exact content checking.
Unsupported global transformations may still fall back; no direct Predator
VMODE or enhanced heat/depth rendering is claimed.

The common AVFL wire remains 16 bytes per pixel. OpenGL alone converts it
to RGBA16UI, with a 0xffff void sentinel and signed shade biased by 255.
Bounds are checked before packing; the exact packed cache is compared
record by record. Reuse requires identical dimensions and all records from
a previously successful upload. A failed pack invalidates the reuse proof.
GPU upload payload is 8 bytes per pixel. The foreground texture retains
full dimensions but is updated only over the actual changed bounding box;
GL_UNPACK_ROW_LENGTH is restored, and inverse-nearest scissor bounds exclude
all stale texels outside the current box. Empty foreground skips its upload
and draw entirely. No Vulkan code or shared wire format was modified.

Testing: configure/build normally, then run test_pc_gl_world_r704 (the
historical target name is retained). Its expanded fixture covers moving
geometry, source art mutation, QCONV mutation, signed CLUT blend endpoints,
sparse/empty foreground, invalid reference rejection/cache recovery, odd
scaling/downsampling, letterbox, scanlines/vignette/reticle and context reset.
Use AVP_OPENGL_VERIFY_EVERY_FRAME=1 for audit runs with a user-owned ROM.
The new shutdown counters report CLUT shader frames, source geometry
upload/reuse counts and payload bytes, and foreground upload bytes. Counters
exclude texture storage allocation, driver overhead and CPU capture.

Validated on Linux/X11 Mesa llvmpipe with GCC and Clang. Physical-GPU FPS,
Windows, other campaigns, multiplayer, and a complete CPU raster bypass
remain unverified/unimplemented. The normal CPU reference frame is still
retained to preserve original blending, foreground and fallback fidelity.
