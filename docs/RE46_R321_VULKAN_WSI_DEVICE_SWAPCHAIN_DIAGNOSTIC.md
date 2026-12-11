# RE #46 / R321 — Vulkan logical-device, swapchain, and GPU-clear diagnostic

**Baseline:** R320 Vulkan discovery foundation (itself based on R319 gameplay).
**State:** diagnostic source available; **NOT an active Vulkan gameplay renderer**.
**Hardware gameplay selection:** still explicitly inactive. The existing Software renderer remains authoritative and completely unchanged.

## What changed

- Added `src/platform/pc/pc_vulkan_wsi.c` and `include/pc/pc_vulkan_wsi.h`, an independently authored, **standalone** Vulkan Xlib WSI bring-up that uses **official system-installed Khronos Vulkan-Headers**, not R320's provisional discovery-only ABI.
- When built on a host with the Vulkan SDK and a functioning compatible GPU/driver, the diagnostic creates an instance and Xlib surface, enumerates physical devices, excludes CPU-type Vulkan rasterizers, checks graphics + presentation queue family and `VK_KHR_swapchain`, selects a GPU according to the R320 name/device best-effort key or dedicated/integrated/virtual preference, creates a Vulkan logical device and GPU-owned swapchain, acquires a swapchain image, records an image layout transition + GPU clear command + present transition, submits, presents **one** frame, and tears all objects down.
- Uses FIFO presentation and a transfer-destination-capable swapchain; rejects devices/surfaces that lack the required capabilities. The display is a standalone diagnostic window with a solid color. It never uploads any CPU software-rendered game frame.
- Every allocation, Vulkan object and Xlib surface is cleaned up on success and error paths. This one-frame tool uses `vkDeviceWaitIdle` before teardown; it is **not** a frame-loop architecture, and no FPS claims are warranted.
- Added `src/platform/pc/pc_vulkan_wsi_policy.c` / header for pure Vulkan capability policy, including device-type ranking, image-count limits, extent sizing, and composite-alpha fallback. `tests/test_pc_vulkan_wsi_policy_r321.c` exercises these routines with 100,000 deterministic cases without any GPU or Vulkan SDK.
- Added `tests/avp_vulkan_wsi_smoke_main.c`. Build it **only** with `-DAVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON`, opt-in and independent from `avp_pc`. This flag requires `find_package(Vulkan REQUIRED)` and X11 at build time. No Vulkan development/runtime dependency is added to the normal PC game.
- **No game renderer, software filter, menu, gameplay, bot, movement cheat, ROM handling, sign, or high-resolution texture changes.** R320's software fallback and GPU discovery remain unchanged.

## How to compile and run the optional diagnostic (on a GPU-equipped Linux X11 machine)

Install the distribution's official Vulkan development SDK headers + loader (`libvulkan-dev` on many Debian-derived systems), its matching Vulkan GPU driver, and X11 development files. For example:

```sh
cmake -S SOURCE -B build-vulkan -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DAVP_BUILD_JAG_REFERENCE=ON \
    -DAVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON
cmake --build build-vulkan --target avp_vulkan_wsi_smoke
./build-vulkan/avp_vulkan_wsi_smoke
```

An optional first argument is an existing R320 GPU key; an empty argument chooses Automatic. Exit code `0` means that `vkQueuePresentKHR` accepted the diagnostic frame. Exit code `77` means unavailable/failed (CTest skips on unsupported hardware). Device/surface loss and resize errors are reported and do not replace the Software game.

The GPU diagnostic does **not** render a game scene, reproduce the Jaguar pixel pipeline, or guarantee image presentation remained visible. It has not been tested on physical AMD/NVIDIA/Intel graphics in this environment, and its shader and geometry correctness are not yet tested.

## Validation actually completed in RE #46 R321

- Linux GCC and Clang strict Release builds with `-DAVP_BUILD_JAG_REFERENCE=ON`: **PASS** for the production Software game. The new standalone Vulkan source is *not linked into that executable*.
- Both compilers: **19/19 targeted tests PASS**, including R304–R317 rendering/filtering, the R319 movement cheat, R320 Vulkan discovery/menu/mocked GPU tests, and the new R321 capability-policy test.
- Private, exact retail ROM starts successfully under Xvfb on both compiled game binaries and reaches actual first simulation ticks. Hardware requested but no Vulkan ICD: **Software fallback PASS**. All 74 user-provided high-resolution geometry/sign textures plus 18 sign composites loaded.
- A **temporary local API-shape header**, not included in distribution or the game, was used to *syntax-check only* the new WSI C source with strict GCC and Clang. This is **not an official-header compilation** and does not validate runtime ABI or GPU behavior.
- Explicit SDK-enabled CMake configuration correctly fails on this test host: `Could NOT find Vulkan (missing: Vulkan_LIBRARY Vulkan_INCLUDE_DIR)`. No shader compiler, usable Vulkan ICD, or physical GPU is available here. **A real Vulkan device/swapchain/present test was not performed.**
- All 74 texture PNGs SHA-256 match R320 byte-for-byte.

## Licensing, copyright and provenance

The R321 WSI and capability-policy source was authored specifically for this PC port from public Vulkan API specifications, without importing commercial-engine source, emulator code, driver code, sample-engine code or ROM data. No new blanket copyright license is asserted for the Atari-derived project. Refer to `LICENSE.md` and `docs/legal/`.

**Khronos Vulkan-Headers** (https://github.com/KhronosGroup/Vulkan-Headers) use permissive license notices; the official system-installed headers and system-provided Vulkan loader/driver are used **as build/runtime dependencies**, **not copied or repackaged** into the port. The portable policy component uses independently authored code. Retain the upstream license notices for any future vendored dependencies and verify license terms before distribution.

The retail `AVP.jag`, emulator binaries, proprietary game assets, and Jaguar SDKs are **not included**. The user-supplied 74 replacement textures are preserved exactly within the user-requested release bundles and remain subject to their creators' respective rights.

## Remaining work before "Renderer: Hardware" can be activated

1. Compile/run the standalone diagnostic against the official Vulkan SDK on actual AMD/NVIDIA/Intel X11 hosts; validate resize/device-lost behavior. Extend to Windows/Win32 separately using its own WSI surface type.
2. Build a persistent device/swapchain/command-buffer backend with synchronization, swapchain recreation, stable device UUIDs, and graceful switching; do not reuse the diagnostic's per-frame create/destroy pattern.
3. Define and validate a backend-independent **scene packet** for walls, floor/ceiling, sprites, HUD, original CRY16 shading, doors, transparency, split-screen, and title/terminal content; existing original-game software output is the parity oracle.
4. Implement actual GPU geometry and texture filtering using independently written shaders. Render real game images without CPU completing the entire frame first. Compare nearest-neighbor and other enhanced modes against Software at pixel level.
5. Only after visual parity and scene presentation pass should `Video → Renderer: Hardware` become active. Benchmark true game FPS at the user's 1920×1080 window size. Never claim speedups based only on a Vulkan clear-frame diagnostic.
