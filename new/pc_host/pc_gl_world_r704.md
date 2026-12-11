# R704 — OpenGL source-world composition (Linux/X11)

Independently authored for this project, using the published Khronos OpenGL
3.3/GLX API (https://registry.khronos.org/OpenGL/). Builds on the project's
R358 validated AVFL source-coordinate stream, R360 foreground capture and
R702 GLX presentation adapter. No external renderer code, SDK, driver,
third-party headers or retail data added. The existing LICENSE.md and
THIRD_PARTY_NOTICES.md remain unchanged; refer also to pc_gl_present_r702.md.

Select **OpenGL** in F12 Video settings (`video.renderer=opengl`). Software
remains the default. With a compatible Linux GLX context, the game captures
live floor, ceiling, wall and window/door layer visibility and source art in
the existing CPU projection pass. The GLSL 330 shader fetches original CRY16
or RGB texels, applies original intensity shifts, composites the exact CPU
actor/weapon/HUD foreground, and applies nearest integer scaling, reticle,
vignette and all twelve scanline styles. Output is letterboxed. An individual
texture slot's draw is restricted to its visible screen bounds. Texture
objects and shader persist; art is uploaded only on dimension/encoding/content
changes (exact byte comparison), invisible slots evicted, total visible art
limited to 128 MiB. Geometry and foreground are refreshed each frame.

The complete CPU render is intentionally retained: the source-world oracle
must match each captured Software world; the first accepted GPU frame must
also match its final RGB readback. `AVP_OPENGL_VERIFY_EVERY_FRAME=1` enables
synchronous full readback for every accepted source frame for auditing, not
performance. `AVP_OPENGL_SOURCE_WORLD=0` selects the R702 final-frame presenter
instead. Unsupported frames use the full Software image, with OpenGL final
frame presentation when compatible, otherwise X11 Software presentation.
GPU submission/readback error disables source-world until renderer reselected.
Menu, automap, debug/GPS, VR, terminal and multiplayer source-world support
remain pending. Unavailable swap control with requested VSync also falls back.
No GPU raycasting, native GPU sprite projection, full CPU bypass, physical-GPU
performance, Vulkan-enabled build, or Windows support is claimed.

## Verification

Configure with the normal project CMake command and build `avp_pc` and
`test_pc_gl_world_r704`. Run the latter on a GLX display, or
`ctest --test-dir BUILD -R '^pc_gl_world_r704$' --output-on-failure`
with Xvfb installed. Fixture has no game assets. Audit mode for a user-owned
retail ROM, on an isolated copy of the game with renderer set to OpenGL:

```
AVP_OPENGL_VERIFY_EVERY_FRAME=1 ./avp_pc --rom /path/to/retail.jag --diagnostic
```

With Xvfb/Mesa llvmpipe disable VSync because that virtual server lacks swap
control. The shutdown summary reports source frames, verified readbacks,
rejected captures and art upload/reuse counts. No ROM is supplied.
