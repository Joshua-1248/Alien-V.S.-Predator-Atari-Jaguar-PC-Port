# Alien vs Predator (Atari Jaguar PC Port) — RE #46 / R325
## Full-sweep findings and first actual Vulkan source-image transfer

**Baseline:** R324. **Release type:** Vulkan diagnostic development; Software gameplay remains the ONLY active rendering path. **No GPU gameplay FPS claims.** The 74 user-supplied high-resolution PNGs are unchanged.

### Changes actually made

- `pc_vulkan_upload.[ch]` implements a genuine, explicitly opt-in Vulkan upload sequence, compiled only when `AVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON`. This is an independently authored adapter to the official public Vulkan API. It creates and binds a HOST_VISIBLE | HOST_COHERENT buffer, maps and copies caller-supplied R32_UINT texels, creates a sampled optimal-tiled VkImage, selects compatible GPU memory, records `vkCmdCopyBufferToImage`, applies transfer and shader-read image layout transitions, submits to the GPU queue, waits on a fence, then releases staging memory. On success the VkImage and VkDeviceMemory are owned by the returned handle until explicit disposal. An already-live output is rejected rather than silently overwritten.
- The diagnostic WSI initializer uploads one *synthetic* 16×16 checkerboard source image (1,024 bytes). This is **not** the game frame, texture pack, or ROM; it is never drawn yet. Its transfer occurs once at diagnostic startup, **not** once per frame. The diagnostic reports whether a source-image upload was accepted.
- The system Vulkan SDK is **not** bundled or silently required by normal game builds. The existing `AVP_BUILD_VULKAN_WSI_DIAGNOSTIC` build option remains OFF. Game Software code receives no new Vulkan dependency or renderer call.
- SDK-independent upload dimension/memory selection functions were added. They reject invalid/oversized images and memory masks. A new strict C test performs **200,000 deterministic memory-selection cases**.
- A new Vulkan API-call mock test validates staging, command recording, two image barriers, submission/fence, resource teardown, already-owned output rejection, and **14 injection positions** plus a successful upload. This mock requires official Vulkan headers for normal optional builds. For the current test machine, its GCC/Clang checks used a small **private, non-distributable, non-ABI test header** for syntax. Those checks are NOT an official SDK build or real Vulkan execution.
- The old high-resolution PNG test was refreshed for the **completed 74-image pack**. This is a test-only correction to obsolete R316 expectations (56 images, missing signs); loader code was not modified.

### Tests actually performed

| Check | GCC | Clang |
|---|---|---|
| Strict Release game (`-DAVP_BUILD_JAG_REFERENCE=ON`) | PASS | PASS |
| Filter/hi-res/multiplayer movement/menu/Vulkan-policy regression selection | **26/26 PASS** | **26/26 PASS** |
| Upload-policy deterministic cases | **200,000 PASS** | **200,000 PASS** |
| Vulkan uploader mock-call sequencing / error cleanup | PASS (private shape) | PASS (private shape) |
| WSI + upload syntax check | PASS (private shape) | PASS (private shape) |
| Retail-ROM gameplay first simulation tick | PASS | PASS |
| 74 replacement textures / 18 sign composites | PASS | PASS |
| Requested Hardware, no available Vulkan driver -> Software fallback | PASS | PASS |
| Musashi `m68k_execute` linked | YES | YES |
| Vulkan SDK build / real Vulkan buffer-to-image copy | **NOT RUN** | **NOT RUN** |
| SPIR-V compilation / GPU shader pixels / real GPU FPS | **NOT RUN** | **NOT RUN** |

**Full old-project sweep attempt:** A strict full-target GCC build is blocked by a pre-existing incomplete `AvpGpuRgbImage` initializer in `tests/test_title_menu_aperture_r83.c`, which gained an alpha field in newer revisions. Separately, a broad, non-strict build attempting legacy targets reached `test_mjp_cross_field_cadence_r101` and failed linking missing historical externals (`cartcopy`, `readpad`, `player_type`, etc.). The full 136+ historical-test suite **did not pass or complete**; those legacy problems were not introduced or fixed here. Focused R325 regressions were built and tested independently without lowering strict compiler warnings.

**Runtime smoke:** Both executables reached the real user's retail-ROM-backed campaign with exact original ROM SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`, in an Xvfb session. The smoke process was intentionally stopped by `timeout` after gameplay had run. `FATAL signal 15` in that deliberately terminated test is not a spontaneous game crash. These checks do NOT benchmark windowed FPS or prove graphical parity.

### Known boundaries / remaining risks

1. The test environment has the Vulkan runtime loader but **no** official Vulkan development headers, glslang/SPIR-V validation tools, Vulkan ICD, or non-CPU device. The optional transfer module was not compiled against the official SDK or executed on a physical GPU. The private shape header used for temporary GCC/Clang syntax and API-call mocks is NOT redistributed, and cannot establish Vulkan API/ABI correctness.
2. There is still **no** GPU descriptor set, image view, graphics/compute shader pipeline, shader output, GPU pixel readback, or active hardware gameplay frame. Source-image upload is the next step toward these, not their replacement.
3. The old R322 WSI diagnostic still uses simple `vkDeviceWaitIdle`-based swapchain recreation. As noted previously, queue completion is not a full portable presentation-retirement proof. It remains **experimental**. The game does not activate Hardware rendering using this code.
4. Texture type/format/layout compatibility and memory model need live SDK validation, including validation layers, GPU-device loss and resize/recreation stress. Full source-renderer parity additionally needs windows/doors, floors/ceilings, sprites, shade, fog, vision, HUD and transparent layering.
5. No Software FPS regression expected because Software renderer and game simulation code are byte-for-byte unchanged. No performance gain is claimed for R325.

### Licensing

The production release does not include the retail Jaguar ROM, Atari SDK, GPU drivers, Vulkan SDK headers or proprietary renderer binaries. Vulkan API usage follows publicly documented interfaces; the R325 uploader and tests are independently authored. Continue preserving Khronos and any other required license and attribution notices for dependencies **if** redistributed in a future release. High-resolution PNGs are the user's supplied artwork and unchanged. The Musashi third-party dependency remains under its existing project terms.

### Next development priority

Build the **optional** Vulkan diagnostic against an official SDK; run it with a real Vulkan ICD and validation layers; verify the R32_UINT transfer, image format/features, memory barriers and lifetimes. Next implement image views + descriptors and shader compilation to SPIR-V, render an opaque sample on GPU, read back and compare pixel-exact results against R324's CPU reference. Only then connect the existing R323 scene packet to hardware wall rendering and expand to floors/ceilings and transparent objects. Do not enable Hardware gameplay until the output and lifecycle gates pass.
