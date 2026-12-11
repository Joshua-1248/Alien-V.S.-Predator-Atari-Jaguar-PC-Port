# Alien vs Predator (Atari Jaguar) PC port — RE #46 / R334

**Baseline:** R333. Scope: ray-only scene capture + honest full-build audit. Hardware gameplay **remains inactive**. This is not a completed Vulkan renderer or an FPS release.

## Main source correction

R323's optional `avp_gpu_render_maze_capture` calls the **full Software renderer** before emitting ray geometry. Feeding that into Vulkan would leave the costly floor/ceiling, wall, sprite, first-person, HUD and CLUT passes on the CPU. R334 adds `avp_gpu_trace_world_rays` and `avp_gpu_trace_world_wire`, which instead use the very same `cast_ray_hit`, `pc_portal_clip_column`, and `avp_wall_columns` visibility code, but bypass CPU pixel drawing. There is no separate invented raycaster.

The ray-only path also avoids allocating a redundant per-frame CPU Z buffer: depths are written directly to the packet. The new entry points are opt-in and not called by the production Software path. `avp_gpu_trace_world_wire` produces an R331-encoded stream validated by the existing SDK-independent `avp_vk_geometry_wire_valid`. It invalidates old packet/stream state on failure. An actual Vulkan renderer can pass the resulting data to R332's GPU storage upload after official-SDK validation.

The original 10 Hz game/simulation, filtering options, game assets, HUD, two-times speed cheat, sprite replacements, software renderer, local multiplayer, and Jaguar-based CPU fidelity behavior are not changed. The same Software wall worker remains intact for all normal frames.

## Verified here

* GCC and Clang Release `avp_pc` builds: PASS, both configured `-DAVP_BUILD_JAG_REFERENCE=ON`.
* `AVP_PC_NATIVE_TITLE_JAGM=1` and Musashi `m68k_execute`: linked in both binaries.
* 33/33 focused regressions **on each compiler**: PASS.
* Ray-only parity to the existing source raycaster, including 320x228, 853x480, 1920x1080 viewpoints: PASS. The test examines each column's distance, source fraction, wall/open state, final-hit flag, and aperture clipping.
* Ray-packet serialization, validation and old-frame rejection: PASS on both compilers.
* Retail 4 MiB AVP.jag ROM SHA256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`: both executables reached first simulation tick in Xvfb. ROM is **not** shipped.
* Software fallback with no Vulkan driver: PASS.
* No high-resolution textures bundled; all five replacement directories supported and empty. Linux executables/directories 0755.

## Full legacy build sweep and blockers

An unrestricted GCC `cmake --build` was attempted and advanced beyond the previous ~18% blocker to ~42%, but older standalone test targets still have missing link dependencies for new hi-res loader, Vulkan probe and texture-filter functions. These are inherited target-definition problems (e.g. `test_f12_enemy_activation_r71`, `test_f12_debug_refresh_r68`, `test_normalize_diagonal_contact_menu_r59`, `test_predator_thermal_sprite_r160`, and `test_alien_cocoon_assist_menu_r215`), **not evidence of failed R334 assertions**. Three simple test-only fixes were applied: add missing alpha initializer fields to title/intro fixtures and link texture_filter.c in the legacy floor test. The full historical suite **did not finish**. We did not disable warnings or edit gameplay to bypass it.

## Vulkan blocker: real GPU and SDK

This execution host has the Vulkan loader `libvulkan.so.1` but **no official Vulkan development headers, GLSL/SPIR-V compiler, or usable Vulkan physical device/ICD**. Therefore the optional Vulkan diagnostic is not compiled against the SDK, no shader has been executed on a physical GPU, no swapchain GPU frame or pixel parity has been validated here, and the user's RTX 3060 WSI state remains unverified. Production Hardware selection must stay `(inactive)`.

A functioning Hardware gameplay backend still needs: compile/run the R333 synthetic shader diagnostic on real Vulkan; connect the new ray-only wire to GPU storage and shaders; provide a 74-texture GPU resource layout; implement wall/door/portal and floor/ceiling shading; sprite/weapon/HUD compositing and fog/vision; resize, device loss and presentation lifetime validation; GPU-vs-Software pixel parity; 1920x1080 FPS measurements. No FPS gain is claimed for R334.

## Intellectual property and package policy

Original engine source is modified only in the user's PC port. Vulkan modules remain independent, using public Khronos API contracts. No proprietary Vulkan drivers, emulator internals, Jaguar ROM, official SDK binaries, copyrighted game art, or high-res PNG assets are bundled.
