# R722 — shared native OpenGL world path

The R721 presentation adapters remain in place. R722 extends the common source-world pipeline to the experimental Win32/WGL host. It uses the same GLSL 330 shaders, scene packet, source-art cache, geometry resolver, CPU reference, and foreground overlay as Linux. It does not introduce a parallel Windows raycaster. WGL world rendering is an opt-in build (`-DAVP_BUILD_WGL=ON -DAVP_BUILD_WGL_WORLD=ON`); default Windows builds retain R721 presentation. Disable both options for the original GDI-only route. The source-world environment switch `AVP_OPENGL_SOURCE_WORLD=0` also retains framebuffer presentation.

The WGL child cannot display GDI host overlays: show FPS, menus, status, and multiplayer still take the established fallback route. A failed swap now rejects the source submission; a failed framebuffer submission clears both world and CPU-art caches before destroying its context. The complete software image is always available. Windows uses the portable single-thread projection path as before. No native Windows SDK/MinGW compiler or Windows runtime is available here; compilation and runtime support are not verified.

## Shared source-world diagnostic

The existing `test_pc_gl_world_r704.c` now uses native bind/unbind, the platform GL function ABI, and a native test window. The Cocoa translation unit includes that same fixture, with no shader or CPU oracle fork. Test coverage includes masked layers, source mutation, CRY/CLUT effects, dirty geometry/foreground rectangles, cached uniforms, scanlines, vignette, crosshair, and context recreation. It is independent of the retail ROM and Vulkan SDK.

From SOURCE, on a native logged-in desktop:

```
cmake -S new/pc_host/tests/opengl_native_r721 -B build-gl-native -DCMAKE_BUILD_TYPE=Release
cmake --build build-gl-native --config Release
ctest --test-dir build-gl-native -C Release --output-on-failure
```

Two targets/tests: `avp_gl_native_smoke` (framebuffer) and `avp_gl_native_world` (source world). Use GCC/Clang with MinGW-w64 or a compatible GNU-style Windows toolchain, Apple Clang/Xcode CLT on macOS, or GCC/Clang and X11 development libraries on Linux. Linux can run under Xvfb. Windows/macOS test return code 77 means required native core context unavailable, not a pass. Windows/macOS test code is uncompiled and unexecuted in this environment. Mac uses a 4.1 Core NSOpenGLView at 1 pixel per point; Retina, input/audio/window game host and Intel/Apple Silicon validation are still outstanding. This is not a macOS game port.

## Provenance

New code is independently authored, using project-owned rendering sources and system OpenGL, WGL and Cocoa interfaces; no third-party loader, renderer, SDK or driver code copied or redistributed. Existing licensing and notices remain unchanged. Original Jaguar source remains protected. Refer to the R721 platform note for specification links.
