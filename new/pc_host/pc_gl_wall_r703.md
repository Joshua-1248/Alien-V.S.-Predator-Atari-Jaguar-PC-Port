# R703 — OpenGL source-wall diagnostic

An independently authored OpenGL 3.3 Core wall rasterization adapter, using
only the published Khronos OpenGL API (https://registry.khronos.org/OpenGL/).
It reuses the existing project's validated projected-wall stream (v1/v2/v3)
and R32 source texel contract, with an original GLSL 330 shader. No external
renderer implementation, SDK headers, drivers or binaries are incorporated.
Existing LICENSE.md and notices are unchanged; see pc_gl_present_r702.md.

The pass uploads geometry words through an R32UI texture buffer, source art
and the CRY lookup table through integer textures. The shader performs source
row selection, optional exact high-resolution row-map lookup, CRY intensity
adjustment, and RGB decoding. Mixed image slots are separate draws. It never
uploads completed software wall pixels. It clears the back buffer to black;
this is an opaque-wall diagnostic, not a composited world renderer. It leaves
successful output bound for readback; it does not swap the window. Incomplete
or unsupported sources are rejected before drawing (all referenced source
texels must be opaque). Any GPU failure invalidates the diagnostic output.
The diagnostic restores the R702 presenter program, texture and active unit.

The R702 gameplay path remains unchanged, including the Software default.
This stage does not yet feed live ray packets to OpenGL. No floor/ceiling,
portal, door, sprite or HUD composition, texture persistence, hardware GPU
performance or Windows support is claimed. The CRY test uses a synthetic LUT,
not actual retail data. Next: live scene capture and a separately gated
composite pass with exact parity checks, then texture caching.

Standalone build (from SOURCE):

```sh
cc -std=gnu11 -O2 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
  -Iinclude new/pc_host/tests/test_pc_gl_wall_r703.c \
  new/pc_host/src/pc_vulkan_wall_projection.c \
  new/pc_host/src/pc_vulkan_wall_pixel_oracle.c -Wl,--gc-sections \
  -lX11 -ldl -lm -o /tmp/test_gl_wall
# X11/GLX display at least 400x1080 (or Xvfb):
/tmp/test_gl_wall
```
