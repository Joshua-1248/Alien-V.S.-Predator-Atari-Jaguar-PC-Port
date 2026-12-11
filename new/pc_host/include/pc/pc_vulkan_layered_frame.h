#ifndef AVP_PC_VULKAN_LAYERED_FRAME_H
#define AVP_PC_VULKAN_LAYERED_FRAME_H
/* RE47/R358: source-texel Vulkan preparation for original layered walls,
 * doors, windows and floor/ceiling. GPU receives source coordinates, NOT a
 * Software RGB frame. Binary source alpha is resolved in original layer order;
 * partial alpha and unsupported filtering FAIL CLOSED. Hardware still OFF. */
#include "pc/pc_vulkan_wall_layers.h"
#include "pc/pc_vulkan_flat_projection.h"
#include "pc/pc_vulkan_wall_slots.h"
#include "pc/pc_vulkan_wall_pixel_oracle.h"
#include "jaguar/avp_gpu/world_texture_transfer.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Inclusive minimum, exclusive maximum in native source-pixel coordinates. */
typedef struct AvpVkSourceBounds {
    uint32_t x0,y0,x1,y1;
} AvpVkSourceBounds;

/* Optional render-thread-owned cache. Entries own immutable packed words and
 * exact source snapshots. Frames retain their own references, so eviction or
 * renderer shutdown cannot invalidate a live packet. Zero-init before use. */
typedef struct AvpVkPackedArtEntry AvpVkPackedArtEntry;
typedef struct AvpVkPackedArtCache {
    AvpVkPackedArtEntry *entries[AVP_WORLD_SCENE_IMAGE_SLOTS];
    size_t retained_bytes;
    uint32_t hidden_age[AVP_WORLD_SCENE_IMAGE_SLOTS];
    uint64_t hits, misses, packed_bytes_avoided, hidden_evictions, pressure_bypasses;
} AvpVkPackedArtCache;
void avp_vk_packed_art_cache_dispose(AvpVkPackedArtCache *cache);

typedef struct AvpVkLayeredFrame {
    /* GL-only base-level bilinear tape. Never an AVFL/Vulkan certificate. */
    struct AvpGLBilinearR785 *filtered_records;
    struct AvpGLBilinearCompactR791 *filtered_compact; /* optional immutable GL transport */
    AvpVkFlatProjection geometry; /* final AVFL v1 16-byte/pixel SOURCE refs */
    AvpVkFlatProjection flats; /* original source-only flat refs for oracle */
    AvpVkWallLayers layers; /* original back-to-front wall/portal spans */
    AvpVkWallSlotPlan slots;
    const AvpGpuRgbImage *images[AVP_WORLD_SCENE_IMAGE_SLOTS];
    AvpGpuRgbImage upload_images[AVP_WORLD_SCENE_IMAGE_SLOTS];
    AvpVkWallPixelSource pixels[AVP_WORLD_SCENE_IMAGE_SLOTS];
    uint32_t *owned_words[AVP_WORLD_SCENE_IMAGE_SLOTS];
    AvpVkPackedArtEntry *shared_art[AVP_WORLD_SCENE_IMAGE_SLOTS];
    const uint32_t *cry_lut; /* immutable canonical table or private fallback */
    uint32_t *owned_cry_lut; /* NULL for borrowed process-lifetime table */
    uint32_t masked_pixels,wall_coverage_pixels;
    /* R375: set only after the original independent layer validator succeeds.
     * The game treats a validated frame as immutable until its GPU submit. */
    unsigned validated_build;
    AvpVkSourceBounds visible_bounds[AVP_WORLD_SCENE_IMAGE_SLOTS];
    /* Optional independently certified pre-CLUT world, owned by this tape. */
    uint32_t *verified_world;
    size_t verified_world_bytes;

} AvpVkLayeredFrame;

/* R792: source-only artwork acquisition. No geometry or framebuffer is
 * produced. Uses the existing exact packed-art cache and frame ownership. */
int avp_gl_direct_art_r792(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,const uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS],
    AvpVkLayeredFrame *out,AvpVkPackedArtCache *cache);

/* Empty initial output required. Only original source texture bytes and exact
 * geometry/row metadata are retained. Caller still owns scene and state.
 * upload_images have source RGB/CRY data but alpha NULL: this is safe ONLY
 * for this pre-resolved coverage tape, never for ordinary geometry draws. */
int avp_vk_layered_frame_build(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpVkLayeredFrame *out);
int avp_vk_layered_frame_build_cached(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpVkLayeredFrame *out,
    AvpVkPackedArtCache *cache);
/* R787: same source-art ownership and overlay contract, distinct GL wire. */
int avp_gl_filtered_frame_build_r787(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpVkLayeredFrame *out,AvpVkPackedArtCache *cache);
int avp_gl_filtered_frame_ready_r787(const AvpVkLayeredFrame *frame);
int avp_gl_filtered_frame_matches_world_r787(const AvpVkLayeredFrame *frame,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,uint32_t *errors);
/* R788: filtered exact reuse never sets the AVFL/Vulkan certificate. */
int avp_gl_filtered_frame_reuse_r788(AvpVkLayeredFrame *frame,
    const AvpWorldScenePacket *previous,const AvpWorldScenePacket *current,
    const struct AvpAvpGpuState *state);
int avp_gl_filtered_frame_restore_r788(AvpVkLayeredFrame *frame,
    const AvpWorldScenePacket *previous,AvpWorldScenePacket *current,
    const struct AvpAvpGpuState *state,uint32_t *world,size_t world_pixels);
int avp_gl_filtered_frame_cached_matches_r788(AvpVkLayeredFrame *frame,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *errors,int *reused);
/* R775: identity of a byte-verified immutable shared art entry. Zero for
 * standalone/non-certified frames, missing entries or exhausted IDs.
 * IDs never recycle, even after cache eviction/disposal. */
uint32_t avp_vk_layered_frame_art_id_r775(const AvpVkLayeredFrame *frame,uint32_t slot);
/* Source-only direct GL packets need no geometry certificate. Identity is
 * restricted to an exact immutable packed entry, not scene validity. */
uint32_t avp_gl_direct_art_id_r798(const AvpVkLayeredFrame *frame,uint32_t slot);
/* R732: reuse only an immutable builder-certified frame and an exactly
 * matching complete scene plus all source artwork (including masked slots).
 * Refresh borrowed upload views on success. No state changes on rejection. */
int avp_vk_layered_frame_reuse_exact(AvpVkLayeredFrame *frame,
    const AvpWorldScenePacket *previous,const AvpWorldScenePacket *current,
    const struct AvpAvpGpuState *state);
/* R734: pre-ray reuse of an independently certified world. The caller must
 * separately prove that its previous CPU depth planes are still resident.
 * Fresh current packet from scene_begin; no destination write on rejection. */
int avp_vk_layered_frame_restore_world_exact(AvpVkLayeredFrame *frame,
    const AvpWorldScenePacket *previous,AvpWorldScenePacket *current,
    const struct AvpAvpGpuState *state,uint32_t *world,size_t world_pixels);
void avp_vk_layered_frame_dispose(AvpVkLayeredFrame *frame);
/* Verify the final tape against original layer spans and source alpha. */
int avp_vk_layered_frame_validate(const AvpVkLayeredFrame *frame);
/* Fast structural check for a builder-validated, immutable same-frame packet;
 * non-built packets must still pass the complete independent validator. */
int avp_vk_layered_frame_ready_for_present(const AvpVkLayeredFrame *frame);
/* Conservative per-slot VkScissor analogue in swapchain pixel coordinates.
 * Must cover every pixel that would pass the original per-slot shader test.
 * For uncertified packets, return the entire region to remain fail-closed. */
int avp_vk_layered_frame_slot_scissor(const AvpVkLayeredFrame *frame,
    uint32_t slot,uint32_t region_x,uint32_t region_y,
    uint32_t region_width,uint32_t region_height,
    uint32_t *x,uint32_t *y,uint32_t *width,uint32_t *height);
/* Exactly compare source colors from the previously layer-validated resolved
 * GPU tape against Software. No additional wall-depth replay is necessary:
 * the builder has already independently checked every resolved record. */
int avp_vk_layered_frame_validated_tape_matches_world(const AvpVkLayeredFrame *frame,
    const uint32_t *software_world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *mismatches);
/* R733: only for a freshly built immutable tape or one successfully retained
 * by reuse_exact. Every current pixel is compared; any difference invokes
 * original source sampling. Never call after mutating tape/source/LUT bytes. */
int avp_vk_layered_frame_cached_world_matches(AvpVkLayeredFrame *frame,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *mismatches,int *reused);
/* Independent expected RGBA/BGRA computed directly from the original flat
 * tape plus back-to-front layers, NOT from the final GPU tape. */
int avp_vk_layered_frame_oracle_make(const AvpVkLayeredFrame *frame,
    uint32_t format,uint8_t *dst,size_t bytes);
/* Full independent source oracle vs original Software world, fused into
 * one traversal. Does NOT compare against the final GPU geometry tape;
 * reads the original layer spans, flat refs and packed source texels. */
int avp_vk_layered_frame_oracle_matches_world(const AvpVkLayeredFrame *frame,
    const uint32_t *software_world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *mismatches);
int avp_vk_layered_frame_compare(const AvpVkLayeredFrame *frame,
    uint32_t format,const uint8_t *gpu,size_t bytes,uint32_t *mismatches);
#ifdef __cplusplus
}
#endif
#endif
