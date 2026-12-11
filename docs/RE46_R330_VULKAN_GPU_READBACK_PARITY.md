# Alien vs Predator (Atari Jaguar PC port) — RE #46 / R330
## Vulkan shader-output readback and pixel-comparison gate

**Base:** R329, including fixed Linux permissions and optional high-resolution
artwork directories. R330 changes **no production Software rendering** or
Jaguar simulation paths. `Video → Renderer: Hardware` still correctly reports
inactive/fallback until verified gameplay rendering exists.

### Scope

The opt-in, standalone Linux/X11 Vulkan shader diagnostic now:

1. Requires a genuine, non-CPU Vulkan device with graphics/present support and
   a swapchain that supports **color attachment + transfer source** usage.
2. Requires an 8-bit **UNORM** BGRA or RGBA surface format. Unsupported sRGB
   swapchain formats are not silently treated as identical byte output.
3. Allocates a bounded, host-visible, HOST_COHERENT staging buffer for pixel
   readback (maximum 64 MiB).
4. Renders the already-defined synthetic checkerboard through the R327
   integer-texture fragment shader to a swapchain image.
5. Uses a render-pass external dependency to expose completed color writes
   to a `vkCmdCopyImageToBuffer` transfer, then transitions the image back to
   `PRESENT_SRC_KHR`.
6. Submits with a fence; only after GPU completion does it map the staging
   buffer and check **every pixel** against the independent CPU checkerboard
   oracle, accounting for BGRA/RGBA channel order and alpha.
7. Reports a parity mismatch as a diagnostic failure; presentation success
   alone no longer suffices. It then presents if verification succeeded.
8. Cleans up partial Vulkan allocations and preserves R329's Software fallback.

**Important:** The check uses synthetic pixels, not retail artwork, and
`--shader-test` is still a standalone diagnostic, NOT the actual game's
Hardware renderer. Its checkerboard uses RGB888 encoded texels, shade 0, and
bilinear weights (0,0); it does not yet certify CRY16, AF, fog, portals, or
Vulkan in-game rendering. Full GPU shader and Jaguar-to-GPU image parity
remain outstanding.

### Source changes

- New `include/pc/pc_vulkan_readback_policy.h` and
  `src/platform/pc/pc_vulkan_readback_policy.c`: SDK-free bounded byte-size,
  RGB/BGRA expected-byte comparison, and mismatch counting.
- New `include/pc/pc_vulkan_readback.h` and
  `src/platform/pc/pc_vulkan_readback.c`: actual Vulkan buffer allocation,
  copy-command recording, fence-delimited mapping and cleanup.
- `src/platform/pc/pc_vulkan_wsi.c`: integrated opt-in shader verification;
  retains one-shot GPU clear and multi-frame diagnostics unchanged.
- `CMakeLists.txt`: always-on SDK-free test, and Vulkan mock test only when
  `AVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON`.
- Two independent new tests (policy + API mock).

### Build

Normal production game, without Vulkan SDK:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DAVP_BUILD_JAG_REFERENCE=ON
cmake --build build --target avp_pc -j
```

Optional Vulkan diagnostic **requires the official Khronos Vulkan SDK**,
X11 headers, `glslangValidator`, and a Vulkan graphics/present driver:

```sh
cmake -S . -B build-vulkan -DCMAKE_BUILD_TYPE=Release \
  -DAVP_BUILD_JAG_REFERENCE=ON \
  -DAVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON \
  -DAVP_BUILD_VULKAN_SHADER_DIAGNOSTIC=ON
cmake --build build-vulkan --target avp_vulkan_wsi_smoke -j
ctest --test-dir build-vulkan -R 'pc_vulkan_(shader_draw_r327|readback_mock_r330)' --output-on-failure
```

On a system with a genuine eligible GPU and X11 display:

```sh
./build-vulkan/avp_vulkan_wsi_smoke --shader-test \
 build-vulkan/avp_vk_shader_r327/avp_diag_opaque.vert.spv \
 build-vulkan/avp_vk_shader_r327/avp_diag_opaque.frag.spv
```

### Verification (this workspace)

- GCC Release `avp_pc`: PASS.
- Clang Release `avp_pc`: PASS.
- 30/30 focused regressions: PASS on each compiler, including new output
  parity policy test. The new API mock also passes on both compilers using
  an **external, disposable compile-only test header**.
- Strict GCC/Clang syntax checking of optional Vulkan modules against that
  temporary API-shape header: PASS (not an SDK-equivalent build).
- Retail ROM startup, first simulation tick, and Software fallback: PASS
  with both binaries and **no high-resolution textures installed**.
- Both production executables are SHA-256 identical to R329.
- Official Vulkan SDK compile: **NOT TESTED** (SDK headers unavailable here).
- Vulkan GPU pixel readback: **NOT EXECUTED ON HARDWARE** (no Vulkan GPU driver).
- Live gameplay Hardware rendering / Vulkan FPS: **NOT IMPLEMENTED / NOT CLAIMED**.

### Safety and provenance

Independently authored C/GLSL using documented Vulkan interfaces. No Vulkan
SDK headers, game ROM, original proprietary game assets, driver binaries,
third-party emulator implementations, or high-resolution PNGs included.
The Vulkan SDK and driver remain external dependencies of the **optional**
diagnostic only. Existing production builds require neither.

### Known remaining work

Validate `vkCmdCopyImageToBuffer` and synchronization on official SDK + real
non-CPU driver; record validation layer logs. The R322 present-retirement
lifecycle still requires certification before production activation. Then
compare actual Jaguar CRY16, coordinates, mipmaps/AF, doors/portals, fog,
sprites, HUD and weapon overlays against R329 Software, before enabling
Hardware gameplay. Do not label synthetic checkerboard parity as game parity.
