# Alien vs Predator (Atari Jaguar) — RE #46 / R320 Vulkan foundation

**Base:** R319 with the completed 74-replacement-texture pack.  
**Status:** Vulkan discovery and Video-menu integration are implemented. The **Vulkan rendering backend is NOT implemented** in R320. The live renderer remains the original PC Software path. No Vulkan FPS gains are claimed.

## What is implemented

- `F12 → Video → Renderer`: Software (default) or Hardware (inactive). The requested mode is persisted as `video.renderer=software|hardware` but a Hardware request does not switch the active renderer before a real Vulkan scene pipeline exists. The label explicitly says **Hardware (inactive)** when requested.
- `F12 → Video → Hardware GPU`: inactive while Software is requested; when Hardware is requested, cycles Automatic and the discovered physical GPUs. The stable best-effort key is saved as `video.hardware_gpu`, empty for Automatic.
- Dynamically load the user's system Vulkan loader (`libvulkan.so.1` on Linux or `vulkan-1.dll` on Windows), with no Vulkan loader bundled and no new mandatory runtime library.
- Create a temporary Vulkan instance and enumerate physical GPUs (integrated, discrete, virtual). CPU Vulkan devices (for example software rasterizers) are excluded from the Hardware GPU list.
- On Linux/X11, check `VK_KHR_surface`, `VK_KHR_xlib_surface`, `VK_KHR_swapchain`, and a queue family that supports both graphics and presentation for the current window. Resource cleanup occurs before returning; no Vulkan objects outlive the probe.
- On Windows, physical-device listing is preliminary; Win32 surface compatibility is not yet established. This is **not** Windows hardware-renderer support.
- Future device-choice rule: explicit compatible GPU first; otherwise compatible discrete, integrated, then virtual GPU; `-1` means none. Duplicate-GPU keys are best-effort and need device UUID support later.
- Keep existing F12 menu rows, filtering, aspect ratio, presentation options, cheats, multiplayer and all original Jaguar rendering unchanged.

## What is not implemented

- No Vulkan logical device or swapchain, no shader compilation, no wall/floor/ceiling/sprite/HUD rendering, no 3D command streams, and no presentation by Vulkan.
- **No CPU framebuffer upload is relabeled as "Hardware".** The Software renderer continues to own every displayed pixel.
- No verified hardware FPS gain and no GPU validation on a physical Radeon, GeForce, or Intel graphics device. This headless test host has the Vulkan loader but not a working Vulkan ICD.
- No active Windows Win32 surface support, driver-loss recovery, resize handling, HDR, or cross-vendor visual-parity claim yet.

## Engineering boundary for the real renderer

1. Keep the original Jaguar ROM decoding, 10 Hz simulation, AI, collision, multiplayer and state logic on the CPU. The new backend must consume presentation-only inputs and must never mutate the original game state.
2. Use **official Khronos Vulkan-Headers** for actual device, swapchain, render-pass/compute and synchronization implementation. R320 contains only an independently authored, narrowly scoped Vulkan-1.0 discovery ABI. Do not expand that limited ABI to implement graphics.
3. Create GPU-owned images and persistent uploads for original decoded panels and the external replacement textures. Avoid full-frame CPU→GPU copies as the main rendering architecture.
4. Retain the current CPU visibility/raycast semantics initially. Produce a backend-independent frame/column description, then rasterize the expensive walls, floors and ceilings on the GPU. Preserve per-column openings, doors, translucency, clip bounds and original CRY16 shading.
5. Implement original nearest-neighbor mapping before enhanced bilinear/mipmap/anisotropic modes. Built-in Vulkan samplers need not reproduce the R317 software footprint; use explicit shaders for exact comparisons where required.
6. Add sprites, weapons, HUD, effects, Predator modes, title and terminal overlays, automap, map editor, splitscreen, VR preview and every aspect/presentation setting without changing their timing or order.
7. Implement swapchain recreation on resizing/mode changes, actual GPU selection using physical-device UUIDs, synchronization, and device-loss fallback. Only switch the **active** renderer from Software to Hardware after an entire frame has been produced and displayed by the GPU and parity tests pass.
8. Benchmark at the user's **1920×1080 windowed** resolution with the 4:3 active view and all 74 textures. Compare Software and Vulkan under matched nearest, Bilinear, 8× and 16× AF conditions. No invented FPS figures.

## Validation performed

- Strict GCC and Clang Release builds with `-DAVP_BUILD_JAG_REFERENCE=ON`, `AVP_PC_NATIVE_TITLE_JAGM=1`, and linked Musashi `m68k_execute`.
- 18 targeted renderer, texture, movement-cheat, and Vulkan tests pass on EACH compiler. This includes the previous R308–R317 sampler regressions, the R316 opening-mask continuity check, R319 movement cheat, and new R320 tests.
- R320's mock Vulkan library is **test-only**. It exposes a mock CPU device, integrated GPU, and dedicated GPU; both builds exclude the CPU device and identify the correct graphics/present/swapchain candidate. The mock is not part of either game executable or binary release.
- Both native Linux game builds launch the verified 4 MiB retail `AVP.jag` under Xvfb, load all **74** external textures and **18** sign composites, and enter the real gameplay simulation while Hardware is requested but unavailable.
- A Linux mock-GPU integration smoke test confirms discovery succeeds while the **active renderer remains Software**.
- All 74 PNG replacements were byte-compared to R319; **zero changes**.

## Copyright, provenance, and distribution

- The new R320 source code and test mock are independently authored for this port. No emulator or commercial graphics-engine implementation is copied.
- Vulkan API concepts and type layouts are public interfaces, checked against official Khronos Vulkan 1.0 definitions. Official headers are documented at https://github.com/KhronosGroup/Vulkan-Headers, with the applicable permissive license notices in that repository. **No external Vulkan header or loader source is bundled in R320.**
- The local mock Vulkan loader is only part of unit-test source; it is not a graphics driver and is never shipped in the game runtime packages.
- Hardware drivers and the system Vulkan loader are supplied by the user's OS/vendor. We do not redistribute them.
- `AVP.jag`, Jaguar SDKs, emulator binaries and non-project third-party proprietary sources are NOT included.
- Existing upstream licenses and notices in `third_party/` and the rest of R319 are preserved without modification.

## Source files changed relative to R319

- Modified: `CMakeLists.txt`, `src/platform/pc/pc_video_x11.c`.
- Added: `include/pc/pc_vulkan_probe.h`, `src/platform/pc/pc_vulkan_probe.c`,
  `tests/mock_vulkan_loader_r320.c`, `tests/test_pc_vulkan_probe_r320.c`,
  `tests/test_pc_vulkan_menu_r320.c`, this report.
- No gameplay, collision, animation, software-rendering, filtering, CRY tables, or PNG source modifications.
