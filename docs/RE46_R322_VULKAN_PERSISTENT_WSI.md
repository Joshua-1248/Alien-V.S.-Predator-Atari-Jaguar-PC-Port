# Alien vs Predator (Atari Jaguar PC Port) — RE #46 / R322 Vulkan lifecycle

**Baseline:** R321. **Feature state:** OPT-IN Vulkan presentation diagnostic only.
**Active production renderer:** Software, unchanged; selecting Hardware in Video
continues to report inactive/fallback. **No GPU-rendered game geometry or FPS
improvement is claimed.** The Jaguar ROM is still required from its owner.

## Concrete work completed

- Kept the existing R321 Vulkan Xlib one-frame GPU clear/present smoke program.
- Added `avp_vk_wsi_loop()` (1–4096 requested frames) to the **standalone**
  diagnostic. GPU instance, Xlib surface, logical device, graphics queue,
  command pool, command buffer, and frame fence persist across frames rather
  than being created once per frame. The GPU clears its own swapchain images;
  **game/software framebuffer pixels are not copied or uploaded**.
- Uses one outstanding graphics submission at a time, an acquire semaphore,
  a graphics submission fence, and one **present-wait semaphore per swapchain
  image**, indexed by the acquired image. Per-image semaphores avoid accidental
  early reuse when the presentation engine still owns a previously presented
  frame. See the Khronos Vulkan Guide link below.
- Added window-extent polling and swapchain recreation for resize,
  `VK_ERROR_OUT_OF_DATE_KHR`, and `VK_SUBOPTIMAL_KHR`, with a bounded 8-retry
  limit and separate fatal error reporting. Shutdown and error paths release
  tracked command objects, fences, semaphores, swapchain, device, surface, and
  instance.
- Added portable `pc_vulkan_frame_policy.c` with tests covering WSI status
  classification, minimized/zero-size surfaces, extent change, and retry
  limits. Its pure-C policy tests work without the Vulkan SDK or GPU.
- The optional X11 diagnostic is invoked with `--loop FRAMES [GPU_KEY]`.
  Its original one-frame mode remains the default for compatibility.
- Changed the diagnostic executable's failure return behavior: **77 means the
  environment has no usable Vulkan device**, while a failure after choosing a
  real logical device returns **1**, so CTest cannot hide a driver/lifecycle
  malfunction as merely an unavailable environment.

## Exact remaining Vulkan synchronization limitation

The public Khronos guide confirms that allocating present-wait semaphores per
swapchain image is the correct approach for reuse. However, it also explains
that `vkDeviceWaitIdle()` alone does **not** formally guarantee that the
presentation engine has finished with a *retired* swapchain and its semaphore
objects on all implementations (without a presentation-fence extension or
carefully deferred retirement). R322's experimental resize/teardown path still
uses `vkDeviceWaitIdle()`; it is **not production-certified** for swapchain
retirement. Before integrating into the game, implement and validate
`VK_EXT_swapchain_maintenance1` present fences where supported, plus a safe
legacy retirement strategy; test both with the Vulkan validation layers.

These restrictions are why `Renderer: Hardware` is still inactive in R322.
This code is a platform diagnostic, not a hardware gameplay renderer.

References consulted (technical specification/behavior, **not copied source**):

- https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html
- https://docs.vulkan.org/samples/latest/samples/api/swapchain_recreation/README.html
- https://github.com/KhronosGroup/Vulkan-Headers/blob/main/LICENSE.md

## Verification completed in this environment

- **GCC and Clang production builds:** PASS, strict Release,
  `-DAVP_BUILD_JAG_REFERENCE=ON`; Musashi `m68k_execute` linked to both.
  `AVP_BUILD_VULKAN_WSI_DIAGNOSTIC=OFF` for normal game builds.
- **20/20 focused tests on GCC, 20/20 on Clang:** PASS (19 R321 tests
  plus new R322 frame policy test). This includes prior high-resolution
  filtering, trim continuity, Vulkan menu/discovery, and 2x movement cheat.
- **Private deterministic mock-driver lifecycle:** PASS with GCC and Clang,
  70 GPU-submission API simulations, three forced swapchain recreation events,
  zero tracked resource leaks. Three separately injected failure modes
  (semaphore allocation, queue submit, image acquisition) passed cleanup
  checks on both compilers. Mock source and the temporary synthetic header
  were TEST-ONLY and are **not packaged** as a Vulkan SDK or driver.
- **GCC and Clang syntax checks** of optional WSI source passed with a
  temporary test-only API-shape header. This is strictly NOT equivalent to
  official Vulkan-Header SDK compilation or driver/WSI behavior validation.
- **Both production binaries** used a privately held exact retail `AVP.jag`
  under Xvfb and reached the first Jaguar simulation tick. Each loaded all
  74 high-resolution textures and assembled 18 sign composites. With the
  test host's Vulkan loader but no physical ICD, Software fallback succeeded.
- All 74 PNG replacements match R321 byte-for-byte (same SHA-256).
- **Official SDK build: NOT RUN. Real Vulkan GPU execution: NOT RUN.** This
  test host has `libvulkan.so.1`, but no Vulkan SDK headers or physical ICD.
  Hence **no real GPU performance data**, and no shader/scene validation.

A signal 15 at the end of headless retail startup logs is the deliberate
`timeout` shutdown, not a spontaneous crash.

## Build/use on real hardware (Linux X11 only)

Install an official Vulkan-Headers/loader development package, a non-CPU
Vulkan GPU driver, and X11 development files. Then:

```bash
cmake -S SOURCE -B build-vulkan -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DAVP_BUILD_JAG_REFERENCE=ON \
  -DAVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON
cmake --build build-vulkan --target avp_vulkan_wsi_smoke
# Original R321 diagnostic, one clear/present:
./build-vulkan/avp_vulkan_wsi_smoke
# Persistent 180-frame GPU-owned clear/present diagnostic:
./build-vulkan/avp_vulkan_wsi_smoke --loop 180
```

Diagnostics create their OWN X11 window. They do **not** render a Jaguar scene.
The `--loop` counter is frames *accepted by vkQueuePresentKHR*, not a visual
parity test. Resize during the loop to exercise the experimental recreation
path; run Vulkan validation layers and inspect any synchronization reports.

## Next meaningful gates

1. Real SDK compilation/validation-layer tests on physical AMD, Intel, and
   NVIDIA devices; correct swapchain retirement with present fences.
2. A backend-neutral packet carrying visible walls, floor/ceiling spans,
   texture IDs and UVs, fog/shading, portals, sprites, overlay order, and
   local-multiplayer viewports. CPU-produced visibility may be retained while
   GPU shaders do the costly **per-pixel** texture sampling.
3. Independent GPU shader/texture upload path with exact nearest-neighbor
   visual parity and optional filtering/anisotropic enhancements.
4. GPU-owned scene output, HUD composition, real backend switching, safe
   device-lost recovery, cross-platform Windows WSI, and 1920x1080 FPS tests.

## Licensing and redistribution

The Vulkan diagnostic and policy code were authored specifically for this
project based on publicly documented Vulkan APIs. No driver, emulator or
commercial engine renderer source was transplanted. The official Khronos
headers and system loader are **external build/runtime dependencies**, not
vendored or bundled. Vulkan-Headers license notices are on the linked upstream
repository; check the installed SDK's licenses when redistributing tools.

No Atari Jaguar ROM, original game art/audio, SDK, emulator binaries, or
third-party Vulkan driver is bundled. The user-supplied 74 replacement PNGs are
included unchanged at the user's request; their separate asset rights remain
with their respective creators. No blanket permissive license is asserted
for the reverse-engineered Atari-derived game source.
