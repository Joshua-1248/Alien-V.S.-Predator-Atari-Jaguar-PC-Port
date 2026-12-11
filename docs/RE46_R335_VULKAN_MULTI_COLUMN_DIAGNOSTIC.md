# Alien vs Predator (Atari Jaguar) PC port — RE #46 / R335

**Baseline:** R334. **Scope:** full-width, geometry-dependent Vulkan shader diagnostic and SDK-independent verification. This is NOT a completed Hardware gameplay renderer. The active game remains Software.

## New R335 code

* `pc_vulkan_ray_columns.c` builds a synthetic full-width R331 geometry wire stream (1 ray per column, alternating 8-column wall ID groups), without ROM artwork, raycaster duplication, or a completed CPU framebuffer. The same bounded validator used by R332 accepts the output.
* `avp_diag_ray_columns.frag` performs guarded SSBO reads at the original 32-byte header / 24-byte column / 40-byte hit offsets; the wall ID determines the source-texture sample offset. It reads the actual GPU buffer, not hardcoded fixed ray ID 1. The source checkerboard and source image are synthetic.
* The optional Vulkan diagnostic can upload this stream, execute the shader, copy the Vulkan output image to a host-visible buffer, and compare each pixel with an independently built CPU oracle. `--ray-columns` is opt-in. The previous checkerboard and one-ray tests are retained.
* R335 checks both RGBA8 and BGRA8 readback layouts and detects deliberately corrupted pixels. A wrong/unbound geometry stream produces diagnostic magenta and fails the expected-image check.
* No new production-game drawing calls were added, and no gameplay, animation, HUD, menu, 2x cheat, filtering, raycasting, or replacement-assets code has changed.

## Verification actually completed here

* GCC and Clang Release `avp_pc` builds: PASS with `-DAVP_BUILD_JAG_REFERENCE=ON`.
* Both game executables SHA-256 byte-for-byte identical to R334; Software path and menu unchanged.
* 34/34 targeted regressions PASS with GCC and 34/34 PASS with Clang, including new ray-columns test.
* Test covers five wire extents (1x1, 319x257, 640x480, 1920x1080, 8192x8192), short-buffer rejection, invalid hit counts, not-ready columns, shader-index equivalents, four full-frame CPU parity checks, deliberate pixel mismatch detection, and differing geometry-dependent vs original checkerboard oracle.
* Strict GCC and Clang Vulkan diagnostic syntax checks PASS with private *shape-only* test header. This is NOT the official SDK and is NEVER bundled or used as a real ABI.
* Both native Linux executables reached first simulation tick from the verified retail AVP.jag under Xvfb, with Software fallback. The original ROM is NOT distributed.
* Neither archive bundles high-resolution texture PNGs, ROM, SDK binaries, shaders compiled by third parties, or copyrighted original art. Both Linux binaries and empty replacement directories have `0755` permissions.

## Verification that is still **not complete**

* Official Vulkan-Headers SDK compilation and glslangValidator SPIR-V compilation: NOT run here. The test host has `libvulkan.so.1` but no development headers, SPIR-V compiler or usable physical Vulkan GPU.
* Vulkan shader/descriptor draw + real GPU output readback: NOT run here. Passing CPU oracle, C syntax/mock tests and a Software game build does not establish GPU correctness.
* Real 1920x1080 Hardware gameplay output or FPS: NOT available. Floors, ceilings, opaque/translucent walls, portals, sprites, weapon/HUD overlay, fog/vision, device recovery and presentation still require implementation and parity checks. Hardware mode correctly remains `(inactive)`.
* Original Software ray/geometry capture remains the only functional gameplay path; this revision introduces an **optional synthetic full-width diagnostic**, not gameplay rasterization.

## How to build the optional GPU test on a compatible Linux Vulkan system

Use your system Vulkan-Headers, loader and `glslangValidator` tools, without bundling proprietary drivers. From `SOURCE`:

```
cmake -S . -B build_vk -DCMAKE_BUILD_TYPE=Release -DAVP_BUILD_JAG_REFERENCE=ON \
  -DAVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON \
  -DAVP_BUILD_VULKAN_SHADER_DIAGNOSTIC=ON
cmake --build build_vk --target avp_vulkan_wsi_smoke avp_vk_shaders_r327
ctest --test-dir build_vk --output-on-failure -R pc_vulkan_shader_ray_columns_r335
```

Requires an active X11 display, `VK_KHR_xlib_surface`, `VK_KHR_swapchain`, a supported GPU graphics/present queue, and a swapchain format with both COLOR_ATTACHMENT and TRANSFER_SRC support. Skipped tests on systems with no display/device are not validation. On a real device a shader mismatch must fail the test, not silently fall back.

## Next priority

Compile the shader via official glslang and execute it on a real GPU. Next bridge real R334 ray-only packet to GPU texture descriptors; then independently implement wall projection/portals and parity checking. Do not activate Hardware until the rest of the rendering passes, presentation safety and performance are verified.

## Copyright and distribution

All new source is independently authored against the documented public Vulkan interface. Any system-installed Khronos Vulkan-Headers and glslang must retain their respective license notices; no third-party Vulkan sources/drivers or ROM artwork are included. User-provided high-resolution texture pack remains external.
