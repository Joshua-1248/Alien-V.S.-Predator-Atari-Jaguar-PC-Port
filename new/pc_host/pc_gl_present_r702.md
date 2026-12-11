# R702 OpenGL presentation adapter: provenance and limitations

Independently authored for this project. Uses the published Khronos OpenGL 3.3
Core and GLX API/ABI, including GLX_ARB_create_context/profile, EXT and MESA swap
control. References: https://registry.khronos.org/OpenGL/ and
https://registry.khronos.org/OpenGL/extensions/ . The small private declarations
and two GLSL shaders are original project code; no third-party implementation,
SDK headers, OpenGL loader, driver or driver binaries are copied or bundled.
Linux uses the installed libGL.so.1 at runtime. The driver and system X11
libraries retain their own licenses. The repository LICENSE.md and existing
legal/provenance notices remain unchanged. No new licensing claim is made over
reconstructed Jaguar material. Retail game data remains external.

Renderer menu: Software (default), OpenGL (presentation), Vulkan (existing
experimental backend, only functional in Vulkan-enabled builds). Legacy
video.renderer=hardware retains its Vulkan meaning. video.renderer=opengl
selects OpenGL. Existing software frame, HUD, scaling, lighting and effects are
not replaced: the final RGB image is uploaded to a persistent GL texture, drawn
with a full-screen triangle into the existing X11 window, then swapped. Native
world rendering is still CPU-based. Menus, debug/GPS, spy/paused overlays and
unavailable GLX/context or requested VSync without swap control fall back to the
original Software path. GPU selection for GL is through the system driver, not
Vulkan's GPU chooser. Windows remains Software fallback for OpenGL. No actual
hardware or retail-ROM gameplay validation performed.

Standalone ROM-free test: `cc -std=gnu11 -O2 -Wall -Wextra -Werror new/pc_host/tests/test_pc_gl_present_r702.c -lX11 -ldl -o /tmp/test_gl`.
Run on an X11 display with GLX; use `--no-glx` on a separate server without GLX.
