#ifndef AVP_JAGUAR_AVP_GPU_SOFTWARE_RENDERER_H
#define AVP_JAGUAR_AVP_GPU_SOFTWARE_RENDERER_H

#include "avp_types.h"
#include "jaguar/avp_gpu/state.h"
#include "jaguar/framebuffer.h"
#include "jaguar/avp_gpu/world_scene_packet.h"
#include "jaguar/avp_gpu/world_scene_gpu_wire.h"

#ifdef __cplusplus
extern "C" {
#endif

void avp_gpu_snapshot_sim(AvpAvpGpuState *state,const u8 *maze,u16 mw,u16 mh);
void avp_gpu_set_render_alpha(AvpAvpGpuState *state,double alpha);
/* Borrowed original ROM AAF animation assets; no generated textures.
 * This is per-viewport presentation data, not original gameplay state. */
int avp_gpu_set_other_players(AvpAvpGpuState *state,
                               const AvpGpuOtherPlayer *actors,unsigned count);
/* Jaguar HUD.S::HP2 event: two new sound-scope samples per game update.
 * The host renderer retains the previous scan rows across presented frames. */
/* Per-view local multiplayer visual contacts, independent of gameplay. */
void avp_gpu_show_map_teammates(AvpAvpGpuState *state,int enabled);
int avp_gpu_set_map_teammates(AvpAvpGpuState *state,
    const AvpGpuMapTeammate *players,unsigned count);
/* A matching visual roster for the map ONLY; original scanner remains on
 * map_teammates. Invalid counts leave both copies untouched. */
int avp_gpu_set_map_teammates_draw(AvpAvpGpuState *state,
    const AvpGpuMapTeammate *players,unsigned count);
void avp_gpu_set_map_zoom(AvpAvpGpuState *state,int steps);
void avp_gpu_predator_scope_step(AvpAvpGpuState *state,s16 previous,s16 midpoint,s16 next);
/* MAZE4 tracker distance must be available before HUD.S::TC makes the
 * sound decision at the authoritative 10 Hz update, not after a PC render. */
u32 avp_gpu_tracker_nearest_contact(u32 xpos,u32 ypos,u32 angle);
/* Same MAZE4 scanner with living same-level multiplayer player contacts. */
u32 avp_gpu_tracker_nearest_contact_for_view(const AvpAvpGpuState *state,
    u32 xpos,u32 ypos,u32 angle);

/* PC multiplayer overlay only; uses the original Jaguar HUD message font. */
/* Host-local DM only, no Jaguar HUD rule: 4 humans + 64 native bots. */
#define AVP_GPU_DM_NOTICE_MAX_PLAYERS AVP_LOCAL_MP_MAX_ACTORS
void avp_gpu_draw_dm_kill_notice(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                                 unsigned kind,unsigned other_player,
                                 int viewing_type);
void avp_gpu_hud_message_clear(AvpAvpGpuState *state);
void avp_gpu_hud_message_line(AvpAvpGpuState *state,unsigned line,const char *text,unsigned x_pixels);
void avp_gpu_computer_event(AvpAvpGpuState *state,unsigned event,s32 arg0,s32 arg1);
void avp_gpu_computer_draw_glyph(AvpAvpGpuState *state,unsigned brush,unsigned source_x,
    unsigned width,unsigned x,unsigned y,int clear);
void avp_gpu_computer_draw_retail_menu(AvpAvpGpuState *state,const char *record,u32 source_address);
/* FONT.S coordinate records can be layered without an intervening CLS. */
void avp_gpu_computer_draw_retail_overlay(AvpAvpGpuState *state,const char *record,u32 source_address);
int avp_gpu_computer_packet_r837(const AvpAvpGpuState *state,uint32_t *packet,size_t words);
void avp_gpu_computer_present(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb);
void avp_gpu_render_maze(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    int rom_ok,unsigned logical_level,u64 vblank_counter,
    int smooth_presentation,int debug_immediate);
/* R557: Linux single-player Software caller only, when retail texture
 * panels have not been replaced. Environment opt-in and native-size gates. */
void avp_gpu_render_maze_native_experiment(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    int rom_ok,unsigned logical_level,u64 vblank_counter,
    int smooth_presentation,int debug_immediate);
/* R334: source-faithful ray-only capture for a future real hardware backend.
 * Unlike avp_gpu_render_maze_capture(), performs NO CPU world rasterization.
 * Outputs visibility geometry ONLY; does not render a Vulkan frame. */
int avp_gpu_trace_world_rays(AvpAvpGpuState *state,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    unsigned logical_level,int smooth_presentation,
    uint32_t width,uint32_t height,AvpWorldScenePacket *packet);
/* R793: shared AMP sorting, sprite selection, clipping and projection, with
 * no framebuffer. Source column data is borrowed for this callback only.
 * Native nearest AAF path; replacement/filtered actors reject transactionally. */
typedef int (*AvpDirectActorColumnR793)(void *opaque,int x0,int x1,int y0,int y1,
    int source_top,unsigned rows,const u8 *cry_be,double origin_y,double scale_y,double forward);
int avp_gpu_capture_actor_columns_r793(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,AvpDirectActorColumnR793 emit,void *opaque);
/* Source-image capture for native bilinear and replacement point/bilinear actors.
 * The image is borrowed only for the duration of the callback. Coordinates
 * are the original AAF rectangle, independently of replacement resolution. */
typedef int (*AvpDirectActorImageR797)(void *opaque,int x0,int x1,int y0,int y1,
    const AvpGpuRgbImage *image,int left,int right,int top,int bottom,
    double cx,double origin_y,double scale_x,double scale_y,double forward,int mirror,int bilinear);
int avp_gpu_capture_actors_r797(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,AvpDirectActorColumnR793 emit,void *opaque,AvpDirectActorImageR797 image);
/* R833: optional per-actor heat coefficients for sidecar capture. Callback
 * runs immediately before that actor's column/image emissions, including
 * nonliving actors (zero coefficients). Existing R797 API is unchanged. */
typedef void (*AvpDirectActorHeatR833)(void *opaque,double temperature,double transmission,int cinematic);
int avp_gpu_capture_actors_heat_r833(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,AvpDirectActorColumnR793 emit,void *opaque,AvpDirectActorImageR797 image,
    unsigned heat_style,AvpDirectActorHeatR833 heat);
/* R794: emit the same native first-person object list as Software, without
 * rasterization. Source data and palette are borrowed only during callback. */
typedef int (*AvpDirectFpObjectR794)(void *opaque,const u8 *pix,size_t n,
    int sw,int sh,const u8 pal[208][3],unsigned colors,int nx,int ny,int four);
int avp_gpu_capture_fp_objects_r794(AvpAvpGpuState *state,u64 vblank_counter,
    int smooth_presentation,AvpDirectFpObjectR794 emit,void *opaque);
/* Caller explicitly supports indexed bilinear compositing: 1 = wide,
 * 2 = combined native OP overlay, 0 = point only. */
int avp_gpu_capture_fp_objects_r796(AvpAvpGpuState *state,u64 vblank_counter,
    int smooth_presentation,int direct_bilinear,AvpDirectFpObjectR794 emit,void *opaque);
/* R822: replacement PNG source capture, retaining retail OP ordering. */
typedef int (*AvpDirectFpImageR822)(void *opaque,const AvpGpuRgbImage *image,int sw,int sh,int nx,int ny);
int avp_gpu_fp_has_active_replacement_r822(AvpAvpGpuState *state);
int avp_gpu_capture_fp_objects_r822(AvpAvpGpuState *state,u64 vblank_counter,
    int smooth_presentation,int direct_bilinear,AvpDirectFpObjectR794 emit,AvpDirectFpImageR822 image,void *opaque);
/* Each native HUD cell records an optional opaque RGB overwrite (bit 31),
 * followed by up to six ordered nonzero CRY ink operations (bits 24..26
 * count, words 1..3 packed little lane first). No backdrop is sampled. */
#define AVP_DIRECT_HUD_WORDS_R794 (320u*228u*4u)
int avp_gpu_capture_hud_r794(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,u32 *words,size_t word_count,unsigned *left,unsigned *center_width);
/* R833: 0=normal, 2/6=RGB-derived retail VMODE, -1=native-word/unsupported fallback. */
int avp_gpu_direct_vision_r829(const AvpAvpGpuState *state);
void avp_gpu_direct_vision_styles_r833(const AvpAvpGpuState *state,unsigned *background,unsigned *heat);
/* R821 compatibility compositor: the GPU world remains authoritative. */
int avp_gpu_hud_layout_r821(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,unsigned *left,unsigned *center_width);
int avp_gpu_capture_hud_reason_r821(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,u32 *words,size_t word_count,unsigned *left,unsigned *center_width,const char **reason);
/* R824: ordered 3-bit supersample coverage per contact, zero terminator.
 * Coordinates are relative to the centered HUD crop. */
typedef struct { u32 *words; size_t capacity; unsigned x,y,w,h,ink; int overflow; size_t map_words_r834; } AvpTrackerTapeR824;
int avp_gpu_capture_tracker_r824(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t word_count,unsigned *left,unsigned *center_width,AvpTrackerTapeR824 *tape);
int avp_gpu_capture_scope_r827(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t word_count,unsigned *left,unsigned *center_width,AvpTrackerTapeR824 *tape);
int avp_gpu_capture_automap_r826(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t word_count,unsigned *left,unsigned *center_width,AvpTrackerTapeR824 *tape);
int avp_gpu_compose_hud_compat_r821(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,int smooth,AvpJaguarFramebuffer *crop);
/* Trace + pack in one operation. On any failure both outputs invalidate; a
 * future Vulkan frame cannot accidentally consume an earlier valid scene. */
int avp_gpu_trace_world_wire(AvpAvpGpuState *state,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    unsigned logical_level,int smooth_presentation,
    uint32_t width,uint32_t height,AvpWorldScenePacket *packet,
    AvpWorldGpuWire *wire);
/* R323 opt-in: same CPU world rendering, plus a GPU-ready RAW RAY packet.
 * Packet is per-call/per-viewport and contains NO completed CPU framebuffer.
 * Normal avp_gpu_render_maze() has no packet allocation or copying. The
 * capture is not a Vulkan renderer and does not alter gameplay or output. */
int avp_gpu_render_maze_capture(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    int rom_ok,unsigned logical_level,u64 vblank_counter,
    int smooth_presentation,int debug_immediate,AvpWorldScenePacket *packet);
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
/* Optional game build ONLY: captures the original GPU scene source packet
 * and an unmodified world-only XRGB snapshot in ONE Software render. The
 * snapshot is for extracting actor/weapon/HUD changes, not Vulkan world input. */
int avp_gpu_render_maze_capture_hybrid(AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,const u8 *maze,u16 mw,u16 mh,
    u32 xpos,u32 ypos,u32 angle,int rom_ok,unsigned logical_level,
    u64 vblank_counter,int smooth_presentation,int debug_immediate,
    AvpWorldScenePacket *packet,uint32_t *world,size_t world_pixels);
/* R734: synchronous host-only restore at the pre-raster boundary. Return 1
 * for an exact cached world, 2 to independently audit by rerasterizing, or 0
 * for a miss. The callback must not change simulation or depth storage. */
typedef int (*AvpHybridRasterRestore)(void *opaque,AvpWorldScenePacket *packet,
    AvpJaguarFramebuffer *fb,const AvpAvpGpuState *state);
int avp_gpu_render_maze_capture_hybrid_reuse(AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,const u8 *maze,u16 mw,u16 mh,
    u32 xpos,u32 ypos,u32 angle,int rom_ok,unsigned logical_level,
    u64 vblank_counter,int smooth_presentation,int debug_immediate,
    AvpWorldScenePacket *packet,uint32_t *world,size_t world_pixels,
    AvpHybridRasterRestore restore,void *opaque,int *result);
#endif


/* R850 isolated widescreen HUD: OpenGL command capture and Software fallback. */
int avp_gpu_wide_hud_active_r850(const AvpAvpGpuState *state,unsigned width,unsigned height);
int avp_gpu_capture_wide_hud_r850(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t count,unsigned *left,unsigned *width);

#ifdef __cplusplus
}
#endif

#endif

