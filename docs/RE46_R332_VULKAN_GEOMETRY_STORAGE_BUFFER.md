# Alien vs Predator (Atari Jaguar) PC Port — RE46 R332 Vulkan Geometry Storage Buffer

**Base:** R331. **Scope:** experimental Vulkan geometry-transfer diagnostic and clearer WSI capability reporting. The software renderer is unchanged and remains the active production renderer. No high-resolution texture images or game ROM are distributed.

## What is actually implemented

R331 already serializes completed wall-ray packets into a bounded, endian-stable stream. R332 validates the complete stream at the Vulkan boundary, creates a host-visible coherent staging buffer, allocates a GPU storage buffer, submits `vkCmdCopyBuffer`, issues a transfer-write → fragment-shader-read buffer barrier, and waits for an execution fence before releasing staging resources. It rejects malformed or stale streams before making any Vulkan calls. The uploaded result has explicit lifetime ownership and rejects overwrite of a live buffer.

The **optional standalone Vulkan WSI diagnostic** now uploads one *synthetic* 96-byte ray stream to a GPU-owned buffer as part of initialization, alongside its synthetic test textures. This is not a game scene, and no geometry shader or wall-rasterization pipeline consumes the buffer yet. The production game doesn't call these functions, even if `Renderer: Hardware` is saved in settings. SDK-backed execution on an actual device was **not available in this test environment**.

R332 also records more precise Vulkan device discovery failures: no X11 surface, unavailable WSI query, missing swapchain extension or missing graphics-plus-present queue. It prints `[Vulkan WSI] GPU: reason` to stderr on startup. It still shows Hardware as inactive and still falls back to Software. The `no WSI` screenshot is a **discovery failure**, not proof the NVIDIA GPU lacks Vulkan support; the new message should help isolate the precise local cause. Windows WSI is not implemented.

## Tests

- GCC/Clang strict Release production builds: PASS with `-DAVP_BUILD_JAG_REFERENCE=ON`, Musashi `m68k_execute` and native-title `AVP_PC_NATIVE_TITLE_JAGM=1` retained.
- GCC/Clang focused regression suites: 32/32 PASS each, including R332 wire validation.
- R332 Vulkan buffer API-call mocks: PASS with GCC and Clang against a private test API-shape header, including injected failure cleanup, transfer barrier, copy, fence synchronization. The private header is NOT distributed and is not claimed to be the official Vulkan SDK.
- GCC/Clang retail-ROM 1920×1080 Xvfb smoke: first simulation tick PASS. Both safely use Software with Hardware requested because the test environment has no usable Vulkan ICD.
- Not verified: official Vulkan-Headers compilation of the optional Vulkan diagnostic; shader compilation to SPIR-V; Vulkan GPU execution; WSI capability on the user's RTX 3060; software/GPU pixel parity; FPS improvements; safe production swapchain retirement. These remain release gates.

## Copyright and dependencies

No proprietary or emulator renderer code was copied. The optional diagnostic is built against the **user's installed official Khronos Vulkan SDK** and dynamically uses the system Vulkan loader; this source archive contains no Vulkan headers, graphics drivers, shader binaries, ROM, or high-resolution texture assets. Public Vulkan API use is subject to the upstream Khronos license terms.

## Follow-up

The next milestone is binding the geometry storage buffer into a descriptor set and updating a shader to consume valid column/hit records, then compiling and running that pipeline on a physical Vulkan device and comparing pixels. Do not activate Hardware gameplay until output parity, WSI/device-loss recovery, and presentation synchronization are verified.
