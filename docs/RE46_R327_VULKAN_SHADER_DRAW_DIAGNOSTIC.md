# Alien vs Predator (Atari Jaguar) — RE #46 / R327
## Experimental Vulkan shader draw + asset-free packaging

**Base:** R326. **Active game rendering:** Software only. **User-provided external high-resolution textures:** supported but deliberately NOT bundled. **No GPU FPS claim.**

### New, independently authored Vulkan diagnostic

R327 advances the optional Xlib/Vulkan diagnostic from image uploads and descriptor bindings toward a **GPU-executed fragment shader**:

- `avp_diag_opaque.vert`: vertex-index fullscreen triangle, no CPU-generated color framebuffer or geometry arrays.
- `avp_diag_opaque.frag`: binds the `R32_UINT` source image at descriptor set 0/binding 0 and the `R32_UINT` CRY lookup at binding 1. Includes the R324 opaque integer sampling function and computes the bilinear result in the fragment shader. The source and lookup values provided by the diagnostic remain **synthetic**, and the smoke command uses RGB888 encoding and 0/1024 weights initially.
- `pc_vulkan_spirv_contract`: bounded structural check for SPIR-V word alignment, magic, header, stage, `main` entrypoint, Shader capability and MemoryModel. This is **not a substitute for spirv-val** or actual Vulkan driver validation.
- `pc_vulkan_opaque_pipeline`: creates Vulkan shader modules, a pipeline layout using R326's two descriptors plus a 16-byte push-constant block, and a graphics pipeline with a fullscreen triangle. Handles partial initialization failure and teardown.
- `avp_vk_wsi_shader_smoke`: new opt-in test path that requests a color-attachment-capable swapchain, creates a render pass, one image view/framebuffer and the opaque pipeline, binds both textures, records `vkCmdDraw(3,1,0,0)`, submits the GPU command and attempts presentation. This is deliberately **separate** from the existing clear-only and persistent-frame diagnostics. It does not draw the campaign or sample retail world textures.

### Building when the official SDK and GPU exist

The default game still has **no Vulkan SDK dependency**. With the official Khronos Vulkan SDK, `glslangValidator`, and an appropriate Linux/X11 GPU driver installed:

```sh
cmake -S . -B build_vk -DCMAKE_BUILD_TYPE=Release \
  -DAVP_BUILD_JAG_REFERENCE=ON \
  -DAVP_BUILD_VULKAN_WSI_DIAGNOSTIC=ON \
  -DAVP_BUILD_VULKAN_SHADER_DIAGNOSTIC=ON
cmake --build build_vk --target avp_vulkan_wsi_smoke -j4
build_vk/avp_vulkan_wsi_smoke --shader-test \
  build_vk/avp_vk_shader_r327/avp_diag_opaque.vert.spv \
  build_vk/avp_vk_shader_r327/avp_diag_opaque.frag.spv
```

`glslangValidator` builds SPIR-V from the included original GLSL source **only if requested**; no shader compiler or Khronos headers are redistributed. If `spirv-val` is installed, run it on both SPIR-V files before launching. `--shader-test` requires a suitable real X11 presentation GPU. Successful submission/presentation alone still does **not** establish pixel parity; GPU readback and comparison against R324's CPU oracle are outstanding. The diagnostic has not been compiled against the official SDK or run on a physical GPU in this environment.

### Tested here

- GCC and Clang strict game Release builds with `-DAVP_BUILD_JAG_REFERENCE=ON`: **PASS**.
- 28/28 focused filtering/high-res fallback, movement, Vulkan policy/scene tests: **PASS** on each compiler. Asset-content test now checks no-PNG fallback when the user pack is absent and retains 74-PNG content assertions when installed.
- Local temporary API-shape header syntax checks of the optional WSI/pipeline implementation: **PASS** GCC and Clang (not the official SDK).
- Local mocked Vulkan graphics pipeline creation (4 injected failures and success) and balanced cleanup: **PASS** GCC and Clang; these mocks do not execute shaders. The temporary API shape header is NOT shipped.
- Retail ROM 4 MiB/known hash, startup under Xvfb and first simulation tick: **PASS** both compilers, **zero external PNGs loaded** (as intentionally packaged). `timeout` terminates the game under test; its SIGTERM signal log is not an unexpected crash.
- Official Vulkan SDK compilation: **NOT RUN** (no SDK installed).
- glslangValidator/SPIR-V compilation/spirv-val: **NOT RUN** (tools not installed).
- Real GPU submit/present and pixel readback: **NOT RUN** (no suitable Vulkan driver/device).
- FPS impact: **NONE CLAIMED**; Software code unchanged.
- Historical full test build: **NOT CLEAN** on earlier unrelated `-Werror` initializer fixture; this predates R327 and is not changed here.

### Asset distribution policy (new from R327)

Both the source archive and Linux GCC/Clang archive **exclude all 74 high-resolution texture PNGs**. The loader is unchanged and still searches next to the resolved executable in `hi_res_textures/00.png` ... `73.png`; the user can keep their existing pack there. Neither source nor binaries bundle the retail `AVP.jag`, SDK headers, Vulkan loader, GPU driver, proprietary renderer, or third-party shader binaries.

### Remaining production gates

1. Compile against official Vulkan headers and validate the shaders with glslang/spirv-val; repair any real-API issues; test on Linux GPU and later Windows.
2. Read back GPU shader output and compare source/CRY lookup, sampling, edge wrapping, alpha, fog and shading with CPU reference. Diagnostic LUT is synthetic and not the actual Jaguar CRY LUT.
3. Connect R323 real scene packets, upload original and replacement textures, render wall/floor/ceiling surfaces, doors/portals/sprites/HUD with verified compositing.
4. Finish robust swapchain retirement/present synchronization and seamless runtime fallback. Keep Software selectable and Jaguar defaults unchanged.

### Legal provenance

R327's Vulkan C code and GLSL are independently written for this port from public API specifications and previously authored R324 source; no proprietary engine, emulator, driver, ROM, or copyrighted original replacement assets are redistributed. The normal PC source retains its existing third-party license information (e.g. Musashi). Any future redistribution of Khronos components must preserve their licensing notices; none are included here.
