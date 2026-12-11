# Alien vs Predator (Jaguar) PC Port — RE #46 / R326
## Vulkan integer-image descriptor binding (DIAGNOSTIC ONLY)

**Source baseline:** R325. **Active game renderer:** Software. **No GPU-gameplay FPS claim.**

### Implemented

- Adds `pc_vulkan_descriptors.[ch]`: two `VK_FORMAT_R32_UINT` 2D views, one nearest/clamp sampler, two `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` fragment bindings, a descriptor set layout, a one-set pool, and an allocated/updated descriptor set.
- The descriptor contract is **set 0, binding 0: source image; set 0, binding 1: 256×256 CRY16 color lookup**, both in `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. GLSL `usampler2D` + `texelFetch` reads original 32-bit integer texels. The sampler cannot secretly apply bilinear/anisotropic filtering: the shader will calculate those rules explicitly.
- The standalone `avp_vulkan_wsi_smoke` now creates a second synthetic R32_UINT image representing the lookup dimensions. These values are generated solely for diagnostics; this is **not** the actual Jaguar CRY LUT and is **not** a gameplay texture. After both image uploads, it creates the descriptor pair, then continues its existing GPU clear/present diagnostic. The images are **not sampled or drawn** yet.
- Descriptor objects are destroyed **before** the underlying uploaded images. The existing WSI teardown uses `vkDeviceWaitIdle` before resource destruction. Callers must never dispose descriptors while queued commands are still accessing them.
- Adds SDK-independent descriptor dimensions validation (source 1..16384, LUT exactly 256×256), and a strict test running 100,000 deterministic cases.
- Adds an opt-in SDK-dependent Vulkan API mock test, validating binding numbers, formats, sampler state, descriptor writes, no-double-ownership, six injected failures and cleanup.

### Verification performed

| Check | GCC | Clang |
|---|---|---|
| Normal game Release build, `-DAVP_BUILD_JAG_REFERENCE=ON` | PASS | PASS |
| Focused existing+R326 regressions | 27/27 PASS | 27/27 PASS |
| Descriptor policy 100,000 cases | PASS | PASS |
| API-call mock (private, disposable header **shape**) | PASS | PASS |
| WSI syntax (same private header shape) | PASS | PASS |
| Retail-ROM simulation startup, Hardware requested but unavailable | PASS | PASS |
| Complete high-resolution PNG pack, 74 SHA-256 checks | PASS | PASS |
| Official Vulkan SDK compilation | **NOT RUN** | **NOT RUN** |
| Real GPU sampled-image/readback validation | **NOT RUN** | **NOT RUN** |
| Compiled SPIR-V, graphics pipeline, actual geometry draw | **NOT IMPLEMENTED** | **NOT IMPLEMENTED** |

The test environment has a Vulkan runtime loader but no official Vulkan headers, shader compiler, graphics driver, or non-CPU GPU. The private test header is **not official** and is **not shipped**. Do not treat mocked API sequencing or C syntax checks as a Vulkan hardware success.

### Remaining gates before Hardware gameplay

1. Build with official Khronos headers and Vulkan loader on Linux/X11, then exercise the upload+descriptor diagnostic on a physical GPU with validation layers.
2. Compile and validate original authored GLSL to SPIR-V; create the GPU graphics pipeline and render target; sample uploaded source and actual exact CRY16 LUT on the GPU.
3. Read back test pixels and compare against existing R324 CPU oracle for native and 1254×1254 textures; verify transparency, texture address wrapping, shading, bilinear weights and anisotropic samples.
4. Connect existing R323 source scene packets to GPU world wall/floor/ceiling drawing and establish per-frame lifecycle, resource ownership, resize/retirement and crash-fallback behavior.
5. Only enable Hardware gameplay after matching scene outputs, proven GPU work and tested lifecycle. Preserve Software (nearest Jaguar default) unchanged.

### Licensing

The module is independently authored against the documented public Vulkan API. The normal game bundles no Vulkan SDK, loader/driver, proprietary renderer or retail Jaguar ROM. Keep existing third-party licenses and user-owned texture assets as currently packaged. Preserve Khronos license notices if headers or other Vulkan dependencies are redistributed in later releases; none are bundled in R326.
