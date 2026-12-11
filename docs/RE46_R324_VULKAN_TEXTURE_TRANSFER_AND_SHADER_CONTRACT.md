# Alien vs Predator (Atari Jaguar PC port) — RE #46 / R324
## Source texture transfer and first shader-side CRY16 sampling contract

**Baseline:** R323. **Active renderer:** Software. **Vulkan Hardware menu:**
preference/discovery available but actual Hardware gameplay is **inactive**.
No GPU frame is rendered, no Vulkan transfer submitted, and no FPS gain is
claimed by R324.

### Implemented now

1. `world_texture_transfer.[ch]` defines reusable single-resource staging
   for source panel/sign images. It calls the *existing* R323 source-pixel
   packer, preserving original CRY16 and alpha values in the low 24 bits
   of a `uint32_t` (`VK_FORMAT_R32_UINT`), or RGB888+alpha in the same integer
   format. A failed preparation invalidates the payload, and `max_upload_bytes`
   is a strict caller-supplied bound. A buffer is allocated **per resource**,
   not a 74-asset staging atlas. The implementation assumes little-endian
   platforms (currently Linux/Windows x86-64); otherwise it refuses upload.
2. Builds a **256×256, R32_UINT CRY16 lookup image** in CPU memory. Its
   65,536 entries are generated at runtime using the port's original
   `avp_jaguar_cry16_to_rgb()`, without reimplementing or copying the color
   conversion table into a shader. The CPU reference oracle also implements
   the original opaque 10-bit fixed-weight bilinear rounding and per-texel
   clamp/shade behavior.
3. `avp_world_opaque_integer.glsl` is a **shader function library source**
   for CRY16/RGB integer texture fetch and opaque bilinear blending.
   It uses `usampler2D`, `texelFetch`, explicit alpha guard, exact 1024-step
   bilinear weights and per-tap CRY shade lookup. No hardware filtering of
   integer images is assumed. Texture `p00,p10,p01,p11`, 10-bit weights and
   shade must be resolved by the future per-pixel pipeline. This code is
   NOT a compiled SPIR-V module and is NOT linked to the running game.
4. The regular Software renderer, its filtering hot loops, all menus,
   bot/gameplay logic, and the 74 supplied hi-res PNGs are unchanged.
   Code added to the normal executable is unreachable from its render path.

### Exact buffer / Vulkan handoff requirements

* GPU texture: one `VkImage` with `VK_FORMAT_R32_UINT`,
  `VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT`,
  mip level 0 and a single array layer for the current source image;
  multiple levels of existing software mip chains require *separate* packing
  and associated parity tests before use. This revision does NOT create an
  image, allocate Vulkan memory, or issue a copy.
* For image uploads, a future `VkBufferImageCopy` should use
  `bufferOffset=0`, `bufferRowLength=0`, `bufferImageHeight=0`,
  a color aspect mask and an extent equal to the staged width/height/1.
  `byte_count` and dimensions are checked by `avp_world_gpu_stage_image()`.
* Per Khronos transfer guidance, the consumer must transition an image to
  `TRANSFER_DST_OPTIMAL`, copy staged bytes, and synchronize/transition to a
  shader-readable layout before drawing. Stage-buffer and image lifetime
  must last through execution and presentation dependencies. No unsafe
  async pointer retention or per-frame re-upload of all textures is allowed.
* Use two *integer* sampled images with nearest sampling: one for the
  actual source texture, one for CRY RGB LUT. Hardware linear/anisotropic
  filtering of `VK_FORMAT_R32_UINT` is not the pixel-equivalent route.
* `AVP_WORLD_IMAGE_CRY16_ALPHA8`: bits 0..15=CRY, 16..23=alpha.
  `AVP_WORLD_IMAGE_RGB8_ALPHA8`: bits 0..23=0xRRGGBB, 24..31=alpha.
  Alpha is not premultiplied. Transparent pixels explicitly **reject** the
  opaque shader path. Door/window/notice alpha blending is not solved here.
* The `AvpWorldScenePacket` from R323 is native CPU-side data, not std430.
  Its wall-ray geometry is **not** yet uploaded or executed on the GPU.

### Verification results

* GCC and Clang strict Release builds with `-DAVP_BUILD_JAG_REFERENCE=ON`:
  PASS; Musashi `m68k_execute` preserved.
* **22/22** targeted high-res/filter/menu/movement/Vulkan tests on each
  compiler: PASS. R324 adds 65,536 original CRY16 LUT comparisons and
  150,000 independent integer opaque-pixel comparisons, plus 128×128 and
  1254×1254 transfer bounds, edge weights, transparency rejection,
  invalidation and reuse tests.
* Both Linux executables reached retail-ROM simulation with all **74**
  replacement source textures and **18** sign composites prepared.
* All 74 PNG SHA-256 hashes match R323; source patch dry-run passes.
* GLSL 450 compilation to SPIR-V: **NOT RUN** (no shader compiler here).
* Official Vulkan SDK build / live Vulkan texture upload / real GPU shader
  execution / pixel equivalence to Software: **NOT RUN** (no SDK or GPU ICD).
* FPS improvement: **NOT CLAIMED**. This code is outside the running
  Software renderer and does not perform Vulkan gameplay rendering.

### Licensing and source provenance

No original Jaguar cartridge art, original ROM, Atari SDK, emulator binaries,
Khronos headers, driver libraries or vendor shader blobs are bundled.
The original conversion is called from the existing PC port's Jaguar
compatibility library; a matching lookup is generated at runtime using a
personally supplied ROM-derived runtime, not shipped as embedded graphics.
Any future integration of external Vulkan SDK tools/libraries must preserve
its applicable SPDX license notices and independently-authored source code.
The user-provided 74-texture pack remains the user's artwork, byte-identical
and not relicensed by this report.

### Next development gate

1. Compile the GLSL with an official toolchain, run validation layers and
   build a **real** Vulkan staging-buffer -> integer-image upload diagnostic.
2. Test that a GPU pixel returns the same CRY/RGB and bilinear result as the
   existing Software kernel for opaque walls on an actual GPU.
3. Only then connect the R323 ray packet into that shader pipeline;
   extend to floor/ceiling shading, alpha portals, sprites, HUD/Predator
   vision, and final output. Do not activate the Hardware setting until a
   complete scene matches Software with correct device/swapchain lifetime.
