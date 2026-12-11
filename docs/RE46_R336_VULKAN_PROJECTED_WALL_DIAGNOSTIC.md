# Alien vs Predator (Atari Jaguar) PC port — RE #46 / R336

**Baseline:** R335. **Scope:** guarded opaque-wall GPU-projection stream and opt-in Vulkan end-to-end diagnostic. **Not a completed Hardware gameplay renderer.** The active game remains Software, with no FPS claim.

## Implementation

* New `pc_vulkan_wall_projection.c` and header create a bounded, fixed-endian wire format (32-byte header, 44 bytes per column) from the **existing** R334/R335 original ray-only scene packet. Records contain the visible wall band, source texture slot, wall ID, centered projected height and source texel coordinates. The CPU does not rasterize the world to build the stream. The code rejects unsupported portal/window/door/multiple-hit cases rather than drawing them incorrectly.
* Supports original 128x128 and enhanced 1254x1254 image dimensions, only for ordinary solid opaque walls; the initial shader diagnostic uses a **single synthetic 16x16 source texture**, with no included ROM art. This is not general multi-texture scene rendering.
* New `avp_diag_projected_wall.frag` reads the wall stream at Vulkan descriptor binding 2 and samples descriptor 0's integer source texture. The diagnostic draws a fullscreen triangle, clears the output, performs GPU readback, and compares every pixel to a CPU oracle using the original Jaguar-derived projection helpers. It can be selected using `avp_vulkan_wsi_smoke --projected-wall <vertex.spv> <fragment.spv>` when the optional Vulkan SDK/shader diagnostic is built.
* `avp_vk_geometry_upload()` now accepts the new, fully validated projected-wall stream alongside the existing R331 raw-ray stream. Before this fix the new diagnostic would have been rejected by the GPU buffer uploader. The existing R332 upload and R330 readback mock tests pass after updating their optional test linkage.
* Incomplete or stale frames are rejected, bounds are validated, and the Software path remains untouched. Original Jaguar visibility and projection functions are reused. The shader does not yet certify original Alpha coverage, fog, palette shading, AF, depth, portal compositing, sprites, weapons, HUD, or original gameplay output.

## Verification completed

* GCC and Clang strict Release builds: PASS with `-DAVP_BUILD_JAG_REFERENCE=ON`; both production executables **byte-for-byte identical** to their R335 counterparts.
* 35/35 focused regressions PASS (GCC) and 35/35 PASS (Clang). New `test_pc_vulkan_wall_projection_r336` checks source-derived ray columns, 320/853/1920-column projections, native and high-res image sizes, source rows, wire corruption, stale-frame behavior, RGBA/BGRA CPU readback oracles, and deliberately wrong pixels.
* R332 upload and R330 readback Vulkan call mocks PASS under GCC and Clang with private API-shape headers (not shipped). Source-only Vulkan diagnostic syntax PASS under both compilers with a private shape-only test header.
* Both production game executables reached the first simulation tick with the verified user's retail `AVP.jag` in Xvfb and gracefully remain Software. ROM not bundled.
* ZIPs include no high-resolution PNGs or ROM and preserve 0755 for Linux executables and directory traversal.

## NOT verified / must not be represented as complete

* The system has `libvulkan.so.1`, but not official Vulkan development headers, `glslangValidator`/`glslc`, or an accessible Vulkan GPU. Hence official-SDK compilation, shader SPIR-V generation, GPU readback parity, RTX 3060 WSI suitability, and real GPU rendering remain **unverified**.
* The optional shader diagnostic is not connected to the normal gameplay renderer. Hardware Video setting correctly remains inactive. There are no measured or claimed FPS gains.
* Vulkan present-retirement/resizing remains experimental. Do not enable live gameplay without full rendering completeness and device testing.

## Optional GPU test on a compatible Linux machine

The diagnostic is intentionally opt-in. With distro-provided Vulkan-Headers, Vulkan Loader, X11 and glslangValidator:

```
cmake -S SOURCE -B build_vk -DCMAKE_BUILD_TYPE=Release -DAVP_BUILD_JAG_REFERENCE=ON \
  -DAVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON -DAVP_BUILD_VULKAN_SHADER_DIAGNOSTIC=ON
cmake --build build_vk --target avp_vulkan_wsi_smoke avp_vk_projected_wall_shader_r336
ctest --test-dir build_vk --output-on-failure -R pc_vulkan_shader_projected_wall_r336
```

Actual GPU validation **must** check for a passing shader draw and pixel parity, not merely a SKIP when no compatible X11 GPU/driver is detected.

## Next priorities

1. Obtain official SDK/GLSL shader compiler and run the projection test on a real GPU (including the user's RTX 3060). Address any shader compilation, descriptor alignment, WSI and pixel parity issues.
2. Generalize descriptors to many real game textures and source-informed wall lighting/fog, then doors/windows/portals, floors, ceilings, sprites, HUD. Only activate Hardware mode once parity, lifecycle safety and complete frame output have been validated.

## Source and licensing

Code added here is independently authored using the documented public Vulkan API. Khronos system headers/toolchain must be used under their respective open-source license terms. Neither user-owned Jaguar ROM/assets nor third-party Vulkan headers/drivers/binaries are redistributed.
