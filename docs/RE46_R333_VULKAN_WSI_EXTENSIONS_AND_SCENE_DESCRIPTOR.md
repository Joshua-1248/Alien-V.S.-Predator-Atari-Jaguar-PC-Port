# Alien vs Predator (Atari Jaguar) PC Port — RE46 R333

**Baseline:** R332; 2026-11-21. No high-resolution artwork or retail ROM is included.

## Status and scope

R333 fixes a reproducible false Vulkan WSI-negative in the production GPU enumerator. R332 discarded any device extension list larger than 128 entries. Modern drivers can expose more than that, so Vulkan-capable GPUs were sometimes labeled `(no WSI)` without checking `VK_KHR_swapchain`. R333 dynamically enumerates up to 4,096 extensions and verifies swapchain support. A test driver with 177 device extensions and `VK_KHR_swapchain` as the 177th entry makes R332 fail and R333 pass. The regular software renderer remains active by design.

A separate optional Vulkan diagnostic now binds an existing GPU-owned wall-ray storage buffer as set 0/binding 2, alongside source and lookup integer images (bindings 0/1). An opt-in GLSL fragment shader reads the synthetic 96-byte ray packet and rejects wrong contents through an existing pixel-readback comparison. This is NOT world rendering. The new descriptor path uses the Vulkan public API, no copied proprietary code, and keeps R326's legacy two-image descriptor layout supported. The Vulkan SDK must be supplied by the builder.

## Verified

* GCC and Clang Release production builds, `-DAVP_BUILD_JAG_REFERENCE=ON`: PASS.
* 32/32 focused regression tests per compiler: PASS.
* Mock Vulkan instance/WSI discovery, 177-extension driver: R332 FAIL, R333 PASS.
* Vulkan scene descriptor mock, including allocation failure injection: PASS (GCC/Clang). The private stand-in Vulkan type header is TEST-ONLY and is not included in either release archive.
* Both native game executables reach first retail-ROM simulation tick using Xvfb, without high-res artwork, and correctly preserve Software fallback.
* GCC/Clang native executables and resource directory permissions are 0755. Ordinary file permissions 0644.
* No high-resolution PNGs, retail Jaguar ROM, Vulkan headers, ICD, loader or GPU binaries bundled.

## Not yet verified

This host lacks the official Vulkan SDK development headers, glslangValidator, and a working hardware Vulkan ICD. The optional Vulkan code has not been built with the actual SDK or executed against a physical GPU. R333's GLSL has not been compiled to SPIR-V here. GPU output and its pixel-parity test therefore remain unverified, as do the NVIDIA RTX 3060's actual WSI result and any FPS gain.

## Remaining engineering gates for Hardware gameplay

Compile and run the synthetic diagnostic on an SDK-equipped Vulkan device; confirm WSI on the actual X11 window; validate real ray/texture data in the GPU shader; reproduce floor, ceiling, door, portal, sprite, HUD and lighting/fog output; resolve production swapchain retirement and device-loss recovery; compare Software and Hardware pixels and benchmark 1920x1080. Until then the Video menu deliberately shows Hardware as inactive.

The canonical retail game remains external to these packages. Existing five replacement folders are supported and intentionally empty in the Linux archive.
