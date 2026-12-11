#include "prototype_material_r874.h"
#include "tracker_geometry_r848.h"
#include "jaguar/avp_gpu/heading_radians.h"
#include <limits.h>
#include "jaguar/avp_gpu/software_renderer.h"
#include "jaguar/avp_gpu/automap_enemy_marker.h"
#include "jaguar/avp_gpu/presentation_interp.h"
#include "actor_interp_r571.h"
#include "jaguar/avp_gpu/overlay_presentation.h"
#include "jaguar/avp_gpu/bridge.h"
#include "jaguar/avp_gpu/maze2_column.h"
#include "jaguar/avp_gpu/maze2_occlusion.h"
#include "sprite_depth_r619.h"
#if AVP_MAZE2_MAX_RAY_PORTALS != AVP_WORLD_SCENE_MAX_PORTALS
#error "GPU scene packet portal limit must follow the original CPU raycaster"
#endif
#include "jaguar/avp_gpu/wall_raster_dda.h"
#include "jaguar/avp_gpu/wall_shade_cache.h"
#include "jaguar/avp_gpu/fp_column_uv.h"
#include "fp_replacement_cache_r564.h"
#include "sprite_rgba_r567.h"
#include "sprite_rgba_r605.h"
#include "actor_heat_r606.h"
#include "hires_alpha_blend_r604.h"
#include "jaguar/avp_gpu/sprite_sampling.h"
#include "jaguar/avp_gpu/thermal_vision.h"
#include "vision_coverage_r537.h"
#include "vision_coverage_parallel_r618.h"
#include "vision_init_r620.h"
#include "native_cry_live_r557.h"
#include "native_cry_floor_span_r562.h"
#include "native_cry_wall_fast_r563.h"
#include "native_cry_vmode.h"
#include "hud_coverage_r541.h"
#include "jaguar/avp_gpu/sprite_projection.h"
#include "jaguar/avp_gpu/host_widescreen.h"
#include "jaguar/avp_gpu/fp_wide_blit.h"
#include "jaguar/avp_gpu/host_distance.h"
#include "jaguar/avp_gpu/floor_cell_sampling.h"
#include "jaguar/avp_gpu/floor_row_cell_cache.h"
#include "jaguar/avp_gpu/flat_usage.h"
#include "jaguar/avp_gpu/host_flat_shading.h"
#include "jaguar/avp_gpu/aaf_columns.h"
#include "jaguar/avp_gpu/fp_overlay.h"
#include "jaguar/avp_gpu/overlay_scale_composite.h"
#include "jaguar/avp_gpu/hires_wall_sample.h"
#include "jaguar/avp_gpu/hires_window_mask.h"
#include "jaguar/avp_gpu/hires_alpha_blend.h"
#include "jaguar/avp_gpu/texture_filter.h"
#include "wall_filter_uv_r786.h"
#include "floor_bilinear_r625.h"
#include "floor_bilinear_r627.h"
#include "floor_bilinear_r628.h"
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
#include "floor_filter_r629.h"
#if defined(__clang__) && defined(__x86_64__) && defined(__SSE2__)
#include "floor_filter_r632.h"
#define avp_floor_opaque_filter avp_r632_floor_filter
#else
#define avp_floor_opaque_filter avp_r629_floor_filter
#endif
#include "floor_rgb_r629.h"
#include "floor_rgb_af_r632.h"
#include "floor_rgb_af_r633.h"
#include "wall_rgb_r630.h"
#include "wall_rgb_af_r634.h"
#include "wall_cry_horizontal_r634.h"
#endif
/* R628: the polynomial cache wins on GCC; Clang retains R627. */
#if defined(__linux__) && defined(__GNUC__) && !defined(__clang__) && UINTPTR_MAX > UINT32_MAX
#define AvpFloorMagnifiedCache AvpFloorBilinearR628
#define avp_floor_magnified_sample avp_r628_floor_bilinear_128
#else
#define AvpFloorMagnifiedCache AvpFloorBilinearR627
#define avp_floor_magnified_sample avp_r627_floor_bilinear_128
#endif
#include "jaguar/avp_gpu/hud_rmw_host_composite.h"
#include "jaguar/avp_gpu/hires_automap_sample.h"
#include "automap_gpu_glyph_r839.h"
#include "automap_hatch_cache_r839.h"
#include "jaguar/avp_gpu/hires_hud_details.h"
#include "jaguar/avp_gpu/popup_message_color.h"
#include "jaguar/avp_gpu/tracker_brush.h"
#include "jaguar/avp_gpu/tracker_contact_math.h"
#include "tracker_contact_q8_r544.h"
#include "jaguar/avp_gpu/hud_fade.h"
#include "jaguar/avp_gpu/hud_weapon_icons.h"
#include "jaguar/avp_gpu/pred_scope_raster.h"
#include "jaguar/cry.h"
#include "../../game_micro_optimization/cry_rmw_fast.h"
#include "../../game_micro_optimization/damage_clut_fast.h"
#include "native_cry_clut_r577.h"
#include "../../game_micro_optimization/gameplay_fade_r750.h"
#include "rgb_clut_r578.h"
#include "../../game_micro_optimization/point_floor_row.h"
#include "../../game_micro_optimization/hud_replay_fast.h"
#if defined(__linux__) && defined(__SSE2__) && defined(__GNUC__)
#include "../../game_micro_optimization/hud_replay_sparse_reset.h"
#define AVP_HUD_SPARSE_GCC 1
#endif
#if defined(__linux__) /* R447 experiment: GCC and Clang */
#include "../../game_micro_optimization/hud_brush_fast.h"
#endif
#include "../../game_micro_optimization/depth_clear_fast.h"
#include "../../game_micro_optimization/frame_copy_fast.h"
#include "../../game_micro_optimization/gameplay_fade_r623.h"
#include "../../game_micro_optimization/fullscreen_scale_r613.h"
#include "../../game_micro_optimization/scanline_fast.h"
#include "pc/pc_vignette.h"
#if !defined(__clang__) /* R427: fullscreen-tested GCC path only */
#include "../../game_micro_optimization/fp_wide_fast.h"
#endif
#include "../../game_micro_optimization/fp_wide_r529.h"
#include "../../game_micro_optimization/fp_row_cache_r531.h"
#include "../../game_micro_optimization/opaque_wall_fast.h"
#include "../../game_micro_optimization/sprite_order_r525.h"
#include "../../game_micro_optimization/static_world_reuse_r527.h"
#include "../../game_micro_optimization/static_world_restore_r617.h"
#include "../../game_micro_optimization/static_world_save_r622.h"
#if defined(__linux__) || (defined(__clang__) && !defined(_WIN32)) || defined(AVP_R434_TEST_SPRITE_SPANS)
#include "../../game_micro_optimization/sprite_span_fast.h"
#endif
#ifndef _WIN32 /* R569: sparse interpolation */
#include "../../game_micro_optimization/maze_interp_fast.h"
#endif
#include "hud_message.h"
#include "player.h"
#include "weapons.h"
#include "amp.h"
#include "levels.h"
#include "mazescrn.h"
#include "maze.h"
#include "hud.h"
#include "collectables.h"
#include <math.h>
#if defined(__clang__) && !defined(_WIN32)
#include <float.h>
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef AVP_HUD_SPARSE_GCC

/* R443: keep the ordinary full reset and untracked recorder when the
 * Micro-Optimization setting is off. The pass mode is latched at begin. */
static inline void *avp_hud_replay_allocate(size_t count)
{
#ifdef AVP_HUD_SPARSE_GCC
    (void)count;
    return avp_hud_sparse_create();
#else
    return malloc(count*sizeof(AvpHudRmwOps));
#endif
}
static inline AvpHudRmwOps *avp_hud_replay_begin(void *storage,size_t count,int enabled)
{
#ifdef AVP_HUD_SPARSE_GCC
    (void)count;
    return avp_hud_sparse_begin((AvpHudSparseReplay*)storage,enabled);
#else
    (void)enabled;
    AvpHudRmwOps *ops=(AvpHudRmwOps*)storage;
    if(ops)memset(ops,0,count*sizeof(*ops));
    return ops;
#endif
}
static inline void avp_hud_replay_record_pass(void *storage,size_t offset,uint16_t ink)
{
#ifdef AVP_HUD_SPARSE_GCC
    avp_hud_sparse_record((AvpHudSparseReplay*)storage,offset,ink);
#else
    avp_gpu_hud_replay_record((AvpHudRmwOps*)storage,offset,ink);
#endif
}

#endif
#ifndef _WIN32
#include <time.h>
#endif
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define ScreenOff avp_winnt_ScreenOff /* winnt.h enumerator vs game routine */
#include <windows.h>
#undef ScreenOff
#endif
#ifndef _WIN32
#include <pthread.h>
#include <unistd.h>
#include "../../game_micro_optimization/raster_row_queue.h"
#endif

void avp_gpu_predator_scope_step(AvpAvpGpuState *state,s16 previous,s16 midpoint,s16 next)
{
    if(!state)return;
    if(!state->mp_waveform_enabled && (!state->hud_base[2]||
       state->hud_base_size[2]<320u*200u))return;
    if(!state->predator_scope_valid){
        if(state->mp_waveform_enabled && state->mp_waveform_species!=2u)
            memset(state->predator_scope,0,sizeof(state->predator_scope));
        else if(state->hud_base[2]&&state->hud_base_size[2]>=320u*200u)
            avp_pred_scope_initial(state->predator_scope,state->hud_base[2]);
        else memset(state->predator_scope,0,sizeof(state->predator_scope));
        state->predator_scope_valid=1;
        memset(state->predator_scope_seg_valid,0,sizeof(state->predator_scope_seg_valid));
    }
    /* Keep the exact native 43x45 Jaguar bitmap; separate PC display-only
     * spans can subdivide the original three samples without inventing
     * audio measurements or updating at host presentation FPS. */
    memmove(state->predator_scope_seg_a,state->predator_scope_seg_a+2,
            (AVP_PRED_SCOPE_H-2u)*sizeof(state->predator_scope_seg_a[0]));
    memmove(state->predator_scope_seg_b,state->predator_scope_seg_b+2,
            (AVP_PRED_SCOPE_H-2u)*sizeof(state->predator_scope_seg_b[0]));
    memmove(state->predator_scope_seg_valid,state->predator_scope_seg_valid+2,
            (AVP_PRED_SCOPE_H-2u)*sizeof(state->predator_scope_seg_valid[0]));
    state->predator_scope_seg_a[AVP_PRED_SCOPE_H-2u]=(s16)avp_pred_scope_clamp(previous);
    state->predator_scope_seg_b[AVP_PRED_SCOPE_H-2u]=(s16)avp_pred_scope_clamp(midpoint);
    state->predator_scope_seg_a[AVP_PRED_SCOPE_H-1u]=(s16)avp_pred_scope_clamp(midpoint);
    state->predator_scope_seg_b[AVP_PRED_SCOPE_H-1u]=(s16)avp_pred_scope_clamp(next);
    state->predator_scope_seg_valid[AVP_PRED_SCOPE_H-2u]=1u;
    state->predator_scope_seg_valid[AVP_PRED_SCOPE_H-1u]=1u;
    avp_pred_scope_step(state->predator_scope,previous,midpoint,next);
}

static uint32_t rgb(unsigned r,unsigned g,unsigned b){return (r<<16)|(g<<8)|b;}
/* R557: scoped native-size experiment; 320x228 raster dispatch stays serial. */
#if defined(_MSC_VER)
static __declspec(thread) AvpNativeCrySurface *r557_surface;
#else
static __thread AvpNativeCrySurface *r557_surface;
#endif
/* R563: separately opt-in until live performance is qualified. */
static _Thread_local int r563_wall_enabled;
static AvpNativeCrySurface *r557_for(const AvpJaguarFramebuffer *fb){
    return r557_surface && fb && fb->pixels==r557_surface->rgb &&
        (size_t)fb->width*fb->height==r557_surface->count ? r557_surface : NULL;
}
typedef struct R558HudMap { AvpJaguarFramebuffer *scratch; AvpNativeCrySurface *surface; unsigned stride,xe[321],ye[229]; } R558HudMap;
static _Thread_local R558HudMap *r558_hud_map;
/* Only a private native HUD command surface can intercept these writes.
 * The regular Software renderer always uses the existing operations. */
typedef struct AvpDirectHudCaptureR794 {
    AvpJaguarFramebuffer *target;u32 *words;int failed,filtered,single_ink_r841;
} AvpDirectHudCaptureR794;
static _Thread_local AvpDirectHudCaptureR794 *direct_hud_r794;
static inline int direct_hud_ink_r794(AvpJaguarFramebuffer *fb,size_t i,u16 ink){
    AvpDirectHudCaptureR794 *c=direct_hud_r794;
    if(!c||c->target!=fb)return 0;
    if(i>=320u*228u){c->failed=1;return 1;}
    if(!ink)return 1;
    if(c->single_ink_r841){if(c->words[i])c->failed=1;else c->words[i]=ink;return 1;}
    u32 *w=c->words+i*4u;unsigned count=(w[0]>>24u)&7u;
    if(count>=6u){c->failed=1;return 1;}
    w[1u+count/2u]|=(u32)ink<<((count&1u)*16u);
    w[0]=(w[0]&0xf8ffffffu)|((count+1u)<<24u);return 1;
}
static void put(AvpJaguarFramebuffer*fb,int x,int y,uint32_t c){if(x>=0&&y>=0&&(unsigned)x<fb->width&&(unsigned)y<fb->height){size_t at=(size_t)y*fb->width+(unsigned)x;
    if(direct_hud_r794&&direct_hud_r794->target==fb){if(direct_hud_r794->single_ink_r841){u32 *v=&direct_hud_r794->words[at];if(*v)direct_hud_r794->failed=1;else *v=0x80000000u|(c&0xffffffu);return;}u32 *w=direct_hud_r794->words+at*4u;if(direct_hud_r794->filtered&&((w[0]>>24u)&7u))direct_hud_r794->failed=1;w[0]=0x80000000u|(c&0xffffffu);w[1]=w[2]=w[3]=0;return;}
    fb->pixels[at]=c;
    R558HudMap *m=r558_hud_map;
    if(m && m->scratch==fb){for(unsigned yy=m->ye[y];yy<m->ye[y+1];yy++)for(unsigned xx=m->xe[x];xx<m->xe[x+1];xx++){size_t i=(size_t)yy*m->stride+xx;m->surface->rgb[i]=c;avp_native_cry_set_valid(m->surface,i,0);}}
    AvpNativeCrySurface *native=r557_for(fb);if(native)avp_native_cry_set_valid(native,at,0);}}
static void line(AvpJaguarFramebuffer*fb,int x0,int y0,int x1,int y1,uint32_t c){int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;for(;;){put(fb,x0,y0,c);if(x0==x1&&y0==y1)break;{int e2=2*e;if(e2>=dy){e+=dy;x0+=sx;}if(e2<=dx){e+=dx;y0+=sy;}}}}

void avp_gpu_snapshot_sim(AvpAvpGpuState *state,const u8*maze,u16 mw,u16 mh){size_t n;if(!state)return;state->prev_damage=avp_damage_sample(fade_c,xtra_c,player_type,cur_level,fade_level==0 && !destruct_flag && !player_dead && player_energy>0);for(unsigned i=0;i<AVP_NUM_AMPS;i++){state->amp_prev_x[i]=level1amps[i].xpos;state->amp_prev_y[i]=level1amps[i].ypos;state->amp_prev_angle[i]=level1amps[i].angle;state->amp_prev_generation[i]=avp_amp_slot_generation(i);}{AvpFirstPersonOverlayState old;avp_mazescrn_get_overlay_state(&old);state->prev_overlay_id=old.overlay_visible?old.overlay_id:-1;
    state->prev_overlay_visible=old.overlay_visible;
    state->prev_overlay_snapshot_valid=1u;
    state->prev_overlay_species=player_type;
    state->prev_overlay_weapon=cur_wepno;
    /* Alien and Predator Combi-Stick first visible move_in poses are
     * derived from the original
     * command stream.  Smooth Presentation must start its NEXT 10-Hz
     * interpolation from that displayed pose, not the invisible frame0
     * coordinates, or it reintroduces the same dip with smoothing on.
     * Preserve the previously verified Marine snapshot path unchanged. */
    state->prev_wep_x=(old.intro_preview &&
        (player_type==PT_ALIEN || (player_type==PT_PREDATOR&&cur_wepno==1)))?
        old.intro_x:wep_x;
    state->prev_wep_y=(old.intro_preview &&
        (player_type==PT_ALIEN || (player_type==PT_PREDATOR&&cur_wepno==1)))?
        old.intro_y:wep_y;
    }state->prev_swing_x=swing_x;state->prev_swing_y=swing_y;n=(size_t)mw*(size_t)mh*8u;if(n>sizeof(state->prev_maze))n=sizeof(state->prev_maze);if(maze&&n){memcpy(state->prev_maze,maze,n);state->prev_maze_size=n;}else state->prev_maze_size=0;state->have_prev_sim=1;}
int avp_gpu_set_other_players(AvpAvpGpuState *state,
                               const AvpGpuOtherPlayer *actors,unsigned count)
{
    if(!state || count>AVP_GPU_OTHER_PLAYERS_MAX || (count && !actors))return 0;
    for(unsigned i=0;i<count;i++){
        if(actors[i].creature!=AC_HUMAN && actors[i].creature!=AC_PREDATOR &&
           actors[i].creature!=AC_ALIEN)return 0;
        /* Original AMP animation families, not a three-state placeholder.
         * AS_HIDDEN lets a cloaked Predator disappear without removing the
         * other player's world state. Attack and recoil use original AAF. */
        if(actors[i].animation>AS_FIGHT6)return 0;
    }
    /* Full validation first; bad input must not erase an existing view. */
    if(count)memcpy(state->other_players,actors,count*sizeof(*actors));
    state->other_player_count=count;
    return 1;
}
void avp_gpu_show_map_teammates(AvpAvpGpuState *state,int enabled)
{
    if(state)state->map_hide_teammates=(unsigned char)!enabled;
}
int avp_gpu_set_map_teammates(AvpAvpGpuState *state,
    const AvpGpuMapTeammate *players,unsigned count)
{
    if(!state || count>AVP_GPU_MAP_TEAMMATES || (count && !players))return 0;
    if(count){
        memcpy(state->map_teammates,players,count*sizeof(*players));
        /* Default to original tick positions if smoothing is disabled or
         * no presentation roster was supplied this frame. */
        memcpy(state->map_teammates_draw,players,count*sizeof(*players));
    }
    state->map_teammate_count=count;
    return 1;
}
int avp_gpu_set_map_teammates_draw(AvpAvpGpuState *state,
    const AvpGpuMapTeammate *players,unsigned count)
{
    if(!state || count!=state->map_teammate_count ||
       (count && !players))return 0;
    if(count)memcpy(state->map_teammates_draw,players,count*sizeof(*players));
    return 1;
}
void avp_gpu_set_map_zoom(AvpAvpGpuState *state,int steps)
{
    if(state)state->map_zoom_steps=steps>8?8:(steps< -8?-8:steps);
}
void avp_gpu_set_render_alpha(AvpAvpGpuState *state,double a){if(!state)return;if(a<0.0)a=0.0;if(a>1.0)a=1.0;state->render_alpha=a;}

/* R428: retain the R427 ray structure and dispatch on GCC/Windows. */
#if defined(__clang__) && !defined(_WIN32)
#define AVP_R428_FRESH_DEPTH_FIELD unsigned fresh_depth;
#define AVP_R428_FRESH_DEPTH_INIT ,0
#else
#define AVP_R428_FRESH_DEPTH_FIELD
#define AVP_R428_FRESH_DEPTH_INIT
#endif
typedef struct PcRayHit { double d,tc; u8 wall,open; int hit,vertical; int clip_lo,clip_hi; AVP_R428_FRESH_DEPTH_FIELD } PcRayHit;
typedef struct PcBoundary { u8 wall,open; } PcBoundary;
static int wall_visible_code(u8 wall){
    unsigned t;if(!wall)return 0;t=(wall>>3)&15u;
    /* Retail MAZE2 wall_jumps renders 0..11 and 13..15.  $60/type 12 is
       the sole unknown/non-rendering slot in the ordinary game build. */
    return t!=12u;
}
/* MAZE2.GAS::Q_ENE..Q_SSE scans the directed wall in the current
 * cell.  Opposite walls in adjacent cells are *not* a fallback: both are
 * independently authored in the retail maps and frequently differ.  The
 * former neighbor fallback inserted spurious distant columns/arches and
 * incorrectly opened views when looking along some corridor walls. */
static PcBoundary boundary_info(const u8 *maze,u16 w,u16 h,
                                int cx,int cy,int nx,int ny,int vertical)
{
    const u8 *c,*n=NULL;
    PcBoundary z={0,0};
    if(cx<0||cy<0||cx>=w||cy>=h){z.wall=1;return z;}
    c=maze+((size_t)cy*w+(size_t)cx)*8u;
    if(nx>=0&&ny>=0&&nx<w&&ny<h)
        n=maze+((size_t)ny*w+(size_t)nx)*8u;
    if(vertical){
        if(nx>cx){z.wall=c[2];z.open=n?n[6]:0;}
        else{z.wall=c[0];z.open=c[6];}
    }else{
        if(ny>cy){z.wall=c[3];z.open=n?n[7]:0;}
        else{z.wall=c[1];z.open=c[7];}
    }
    if(!wall_visible_code(z.wall))z.wall=0;
    return z;
}
/* MAZE2.GAS::common_win collapses clip_top/clip_bottom when the
 * source column has no window (win_top == win_bottom).  Keep the ray
 * from crossing such columns.  The window pair belongs to the resolved
 * wall image; don't infer a generic opening from the wall's type alone. */
static int pc_hr_layout_r869(const AvpAvpGpuState *s,unsigned level,u8 wall,u8 open,double tc,AvpHiresLayoutR869 *g){
    unsigned fid;
    return s&&avp_material_wall_texture_file_r874(s,level,wall,&fid)&&
        avp_hr_layout_r869(avp_material_aperture_r890(s,fid),wall,open,tc,g);
}
static int window_column_transmits(const AvpAvpGpuState *state,unsigned level,
                                   u8 wall,double tc,unsigned type)
{
    unsigned wf;
    int tx=(int)(tc*128.0);
    if(tx<0)tx=0;
    if(tx>127)tx=127;
    if(wall&0x80u)tx=127-tx;
    if(type==13u){
        /* MAZE2.GAS::singles reads the wall code through hit_ptr;
         * unlike a door handler, it never invokes OPEN_DOOR. */
        if(!avp_gpu_maze2_singles_source_col(tx,(wall&0x80u)!=0,&tx))
            return 1; /* no wall was drawn on this half */
    }
    if(!state || !avp_material_wall_window_pair_file_r874(state,level,wall,&wf) ||
       wf<74u || wf>86u || !state->window_pair_loaded[wf-74u])
        return 0; /* no source window list: never expose geometry behind */
    return avp_gpu_maze2_window_pair_transmits(state->window_pairs[wf-74u],(unsigned)tx);
}
/* MAZE2.GAS::bup_draw/cup_draw/bub_draw/cub_draw supply an actual
 * vertical opening.  A door with no opening must terminate the room
 * scan; otherwise the host displays distant rooms behind closed doors.
 * Retain authored window-list limits for doors with bulkheads. */
static int vertical_door_source_aperture(const AvpAvpGpuState *state,
                                         unsigned level,u8 wall,u8 open,double tc,
                                         int *source_lo,int *source_hi)
{
    unsigned type=(wall>>3)&15u,wf;
    int tx=(int)(tc*128.0),wt=-64,wb=64;
    if(type<7u||type>11u||!source_lo||!source_hi)return 0;
    if(tx<0)tx=0;
    if(tx>127)tx=127;
    if(wall&0x80u)tx=127-tx;
    if(type>=9u){
        if(!state||!avp_material_wall_window_pair_file_r874(state,level,wall,&wf)||
           wf<74u||wf>86u||!state->window_pair_loaded[wf-74u])return 0;
        wt=(int)(int8_t)state->window_pairs[wf-74u][(size_t)tx*2u];
        wb=(int)(int8_t)state->window_pairs[wf-74u][(size_t)tx*2u+1u];
        if(wt<-64)wt=-64;
        if(wt>64)wt=64;
        if(wb<-64)wb=-64;
        if(wb>64)wb=64;
        if(wb<=wt)return 0;
    }
    return avp_gpu_maze2_vertical_door_aperture(type,open,wt,wb,
                                                  source_lo,source_hi);
}
/* A centred sliding door is not an unrestricted portal.  The Jaguar
 * either draws an opaque door column, no column at all, or a windowed column.
 * Only the last case contributes a clipping aperture to subsequent rooms. */
static int centered_door_visibility(const AvpAvpGpuState *state,unsigned level,
                                    u8 wall,u8 open,double tc)
{
    unsigned type=(wall>>3)&15u,wf;
    int tx=(int)(tc*128.0);
    const u8 *pairs=NULL;
    if(tx<0)tx=0;
    if(tx>127)tx=127;
    if(wall&0x80u)tx=127-tx;
    if((type==4u||type==6u)&&state&&
       avp_material_wall_window_pair_file_r874(state,level,wall,&wf)&&
       wf>=74u&&wf<=86u&&state->window_pair_loaded[wf-74u])
        pairs=state->window_pairs[wf-74u];
    return avp_gpu_maze2_centered_visibility(type,open,tx,pairs);
}
/* Retain every framed crossing inside the configured ray range.
 * If the scan exceeds the portal capacity, treat the last
 * crossed wall as opaque instead of accidentally exposing rooms behind a
 * window whose clip range cannot be recorded. */
static int pc_record_portal(PcRayHit *portals,unsigned *count,unsigned cap,
                            PcRayHit hit)
{
    if(!portals || !count || *count>=cap)return 0;
    portals[(*count)++]=hit;
    return 1;
}
static PcRayHit cast_ray_hit(const AvpAvpGpuState *state,unsigned logical_level,
                             const u8*maze,u16 w,u16 h,double px,double py,double dx,double dy,
                             PcRayHit *portals,unsigned *portal_count,unsigned portal_cap)
{
    /* Preserve numeric PC mode 0..4, not merely its enabled/disabled state.
     * A logical && here previously collapsed 24/32/Unlimited into 16 rooms. */
    const double max_depth=avp_host_ray_limit(state ? state->host_extend_draw_distance : 0);
    int cx=(int)floor(px),cy=(int)floor(py),stepx=dx<0?-1:1,stepy=dy<0?-1:1,n;
    double adx=fabs(dx),ady=fabs(dy),tx,ty,dtx,dty;PcRayHit miss={max_depth,0.0,0,0,0,0,0,0 AVP_R428_FRESH_DEPTH_INIT};
    if (portal_count) *portal_count = 0;
    if (adx < 1e-9) adx = 1e-9;
    if (ady < 1e-9) ady = 1e-9;
    dtx=1.0/adx;dty=1.0/ady;tx=(dx<0?(px-cx):(cx+1.0-px))*dtx;ty=(dy<0?(py-cy):(cy+1.0-py))*dty;
    for(n=0;n<128;n++){
        if(avp_gpu_maze2_right_wall_first(tx,ty)){double d=tx;int nx;if(d>=max_depth)break;nx=cx+stepx;PcBoundary bi=boundary_info(maze,w,h,cx,cy,nx,cy,1);if(bi.wall){double hy=py+dy*d,tc=avp_gpu_maze2_orient_fraction(hy-floor(hy),1,stepx);unsigned type=(bi.wall>>3)&15u;
            AvpHiresLayoutR869 hg;
            if(avp_hr_absent_single_r891(bi.wall,tc)){}
            else if(pc_hr_layout_r869(state,logical_level,bi.wall,bi.open,tc,&hg)){
                PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};
                if(!hg.visibility)return h;
                if(hg.visibility==2&&!pc_record_portal(portals,portal_count,portal_cap,h))return h;
            }else if(type==3u||type==13u||type==14u||type==15u){
                /* A zero-height source window terminates the original
                   MAZE2 scan.  Only a genuine opening admits farther rooms. */
                if(!window_column_transmits(state,logical_level,bi.wall,tc,type)){
                    PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;
                }
                {PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};if(!pc_record_portal(portals,portal_count,portal_cap,h))return h;}
            }else if(type>=4u&&type<=6u){
                int visibility=centered_door_visibility(state,logical_level,bi.wall,bi.open,tc);
                if(!visibility){PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;}
                if(visibility==2){
                    PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};
                    if(!pc_record_portal(portals,portal_count,portal_cap,h))return h;
                }
            }else if(type>=7u&&type<=11u){
                int opening_lo,opening_hi;
                if(!vertical_door_source_aperture(state,logical_level,bi.wall,
                                                   bi.open,tc,&opening_lo,&opening_hi)){
                    PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;
                }
                {PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};if(!pc_record_portal(portals,portal_count,portal_cap,h))return h;}
            }else{PcRayHit h={d,tc,bi.wall,bi.open,1,1,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;}}cx=nx;tx+=dtx;}
        else{double d=ty;int ny;if(d>=max_depth)break;ny=cy+stepy;PcBoundary bi=boundary_info(maze,w,h,cx,cy,cx,ny,0);if(bi.wall){double hx=px+dx*d,tc=avp_gpu_maze2_orient_fraction(hx-floor(hx),0,stepy);unsigned type=(bi.wall>>3)&15u;
            AvpHiresLayoutR869 hg;
            if(avp_hr_absent_single_r891(bi.wall,tc)){}
            else if(pc_hr_layout_r869(state,logical_level,bi.wall,bi.open,tc,&hg)){
                PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};
                if(!hg.visibility)return h;
                if(hg.visibility==2&&!pc_record_portal(portals,portal_count,portal_cap,h))return h;
            }else if(type==3u||type==13u||type==14u||type==15u){
                if(!window_column_transmits(state,logical_level,bi.wall,tc,type)){
                    PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;
                }
                {PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};if(!pc_record_portal(portals,portal_count,portal_cap,h))return h;}
            }else if(type>=4u&&type<=6u){
                int visibility=centered_door_visibility(state,logical_level,bi.wall,bi.open,tc);
                if(!visibility){PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;}
                if(visibility==2){
                    PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};
                    if(!pc_record_portal(portals,portal_count,portal_cap,h))return h;
                }
            }else if(type>=7u&&type<=11u){
                int opening_lo,opening_hi;
                if(!vertical_door_source_aperture(state,logical_level,bi.wall,
                                                   bi.open,tc,&opening_lo,&opening_hi)){
                    PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;
                }
                {PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};if(!pc_record_portal(portals,portal_count,portal_cap,h))return h;}
            }else{PcRayHit h={d,tc,bi.wall,bi.open,1,0,0,0 AVP_R428_FRESH_DEPTH_INIT};return h;}}cy=ny;ty+=dty;}
        if(cx<0||cy<0||cx>=w||cy>=h)break;
    }
    return miss;
}
/* MAZE2.GAS::restart_scan retains the intersection of successive window
 * apertures.  The original GPU clips each column before walking into the
 * next room.  The host draws wall hits back-to-front, so retain the same
 * surviving clip for each recorded hit; otherwise a more distant wall may
 * be painted outside an earlier opening. */
static int hires_window_enabled(const AvpAvpGpuState *s,unsigned level,u8 wall,unsigned height)
{
    unsigned fid,ni;
    if(!s||height<=228u||!s->host_world_tex_enabled||
       !*s->host_world_tex_enabled||!s->host_world_tex||
       !avp_material_wall_texture_file_r874(s,level,wall,&fid)||fid>=74u)return 0;
    if(s->host_world_tex[fid].rgb&&s->host_world_tex[fid].width>128)return 1;
    return fid==16u && s->host_notice_tex &&
        avp_material_wall_notice_index_r874(s,level,wall,&ni) && ni<18u &&
        s->host_notice_tex[ni].rgb&&s->host_notice_tex[ni].width>128;
}
static double hires_mask_subcolumn(double tc,int reflect,int unreflect)
{
    return avp_gpu_hires_wall_subcolumn(tc,reflect,unreflect);
}
static int pc_portal_aperture(const AvpAvpGpuState *state,unsigned level,
                              const PcRayHit *p,unsigned fb_height,
                              int *out_lo,int *out_hi)
{
    int tx,source_col,wall_h,y0;unsigned type,wf;
    int top,bottom;
    if(!p || !out_lo || !out_hi || p->d<=0.0)return 0;
    AvpHiresLayoutR869 hg;
    if(pc_hr_layout_r869(state,level,p->wall,p->open,p->tc,&hg)){
        if(hg.visibility!=2)return 0;
        wall_h=avp_gpu_maze2_project_wall_height(p->d,fb_height);
        {int y1;avp_gpu_maze2_centered_wall_bounds(fb_height,wall_h,&y0,&y1);wall_h=y1-y0;}
        if(state->map_editor_world_only)y0+=(int)(state->map_editor_pitch*(double)fb_height*0.52);
        *out_lo=avp_hr_edge_r869(y0,wall_h,hg.lo);
        *out_hi=avp_hr_edge_r869(y0,wall_h,hg.hi);return 1;
    }
    type=(p->wall>>3)&15u;
    if(type>=7u&&type<=11u){
        if(!vertical_door_source_aperture(state,level,p->wall,p->open,p->tc,
                                          &top,&bottom))return 0;
        wall_h=avp_gpu_maze2_project_wall_height(p->d,fb_height);
        {int y1;avp_gpu_maze2_centered_wall_bounds(fb_height,wall_h,&y0,&y1);wall_h=y1-y0;}
        *out_lo=avp_gpu_maze2_host_edge_y(y0,wall_h,top);
        *out_hi=avp_gpu_maze2_host_edge_y(y0,wall_h,bottom);
        return 1;
    }
    if(type!=3u && type!=4u && type!=6u &&
       type!=13u && type!=14u && type!=15u)return 0;
    if(!state || !avp_material_wall_window_pair_file_r874(state,level,p->wall,&wf) ||
       wf<74u || wf>86u || !state->window_pair_loaded[wf-74u])return 0;
    tx=(int)(p->tc*128.0);
    if(tx<0)tx=0;
    if(tx>127)tx=127;
    if(p->wall&0x80u)tx=127-tx;
    if(type==6u){
        int shifted;
        if(!avp_gpu_maze2_centered_door_source_col(tx,p->open,&shifted))return 0;
        tx=shifted;
    }
    if(type==13u){
        source_col=tx;
        if(!avp_gpu_maze2_singles_source_col(tx,(p->wall&0x80u)!=0,&source_col))return 0;
        tx=source_col;
    }
    top=(int)(int8_t)state->window_pairs[wf-74u][(size_t)tx*2u];
    bottom=(int)(int8_t)state->window_pairs[wf-74u][(size_t)tx*2u+1u];
    wall_h=avp_gpu_maze2_project_wall_height(p->d,fb_height);
    {int y1;avp_gpu_maze2_centered_wall_bounds(fb_height,wall_h,&y0,&y1);wall_h=y1-y0;}
    if(hires_window_enabled(state,level,p->wall,fb_height) && bottom>top){
        double ft,fb;
        avp_gpu_hires_window_pair(state->window_pairs[wf-74u],tx,
            hires_mask_subcolumn(p->tc,(p->wall&0x80u)!=0,type==13u),
            1,&ft,&fb);
        *out_lo=avp_gpu_hires_edge_y(y0,wall_h,ft);
        *out_hi=avp_gpu_hires_edge_y(y0,wall_h,fb);
    }else{
        *out_lo=avp_gpu_maze2_host_edge_y(y0,wall_h,top);
        *out_hi=avp_gpu_maze2_host_edge_y(y0,wall_h,bottom);
    }
    return 1;
}
static void pc_portal_clip_column(const AvpAvpGpuState *state,unsigned level,
                                  PcRayHit *portals,unsigned count,PcRayHit *last,
                                  unsigned fb_height)
{
    unsigned k;int lo=0,hi=(int)fb_height;
    for(k=0;k<count;k++){
        int opening_lo,opening_hi;
        PcRayHit *p=&portals[k];
        p->clip_lo=lo;p->clip_hi=hi;
        if(pc_portal_aperture(state,level,p,fb_height,&opening_lo,&opening_hi))
            avp_gpu_maze2_clip_intersect(&lo,&hi,opening_lo,opening_hi);
    }
    if(last){last->clip_lo=lo;last->clip_hi=hi;}
}
static uint32_t sample_tex(const AvpGpuRgbImage*t,int x,int y)
{
    const u8*p;if(!t||!t->rgb||t->width<=0||t->height<=0)return rgb(90,70,45);
    x%=t->width;y%=t->height;if(x<0)x+=t->width;if(y<0)y+=t->height;
    p=t->rgb+((size_t)y*(size_t)t->width+(size_t)x)*3u;return rgb(p[0],p[1],p[2]);
}


/* Shading changes only the Y byte of a Jaguar CRY pixel.  Use the exact
 * existing Jaguar CRY conversion to create a once-only lookup table, rather
 * than recalculating its three chroma products for every host-resolution
 * world pixel.  This is a pixel-identical optimization, not a new palette. */
static uint32_t k_cry_rgb[65536];
static int k_cry_rgb_ready;
static void ensure_cry_rgb_table(void)
{
    if(k_cry_rgb_ready)return;
    for(unsigned i=0;i<65536u;i++){
        u8 r,g,b;
        avp_jaguar_cry16_to_rgb((u16)i,&r,&g,&b);
        k_cry_rgb[i]=rgb(r,g,b);
    }
    k_cry_rgb_ready=1;
}
static uint32_t sample_tex_shaded(const AvpGpuRgbImage *t,int x,int y,int delta)
{
    u16 cry;
    if(!t||t->width<=0||t->height<=0)return rgb(90,70,45);
    /* Both authored callers supply already-bounded texture coordinates.
     * Avoid two variable integer divisions per shaded output pixel; retain
     * exact wrapping behavior for any future out-of-range caller. */
    if(x<0||x>=t->width){x%=t->width;if(x<0)x+=t->width;}
    if(y<0||y>=t->height){y%=t->height;if(y<0)y+=t->height;}
    if(!t->cry16)return sample_tex(t,x,y);
    cry=t->cry16[(size_t)y*(size_t)t->width+(size_t)x];
    /* Identical to avp_jaguar_srcshade_cry: saturate Y, keep CR chroma.
     * Inline here because this is the hottest path at window resolution. */
    {
        int intensity=(int)(cry&0xffu)+delta;
        if(intensity<0)intensity=0;
        if(intensity>255)intensity=255;
        cry=(u16)((cry&0xff00u)|(u16)intensity);
    }
    return k_cry_rgb[cry];
}

static void draw_wall_seg_shift(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,const PcRayHit *hit,unsigned sx,int y0,int y1,int base_y0,
                                int wall_h,const AvpGpuRgbImage *t,int source_tx,
                                int source_y_shift,int shade,AvpMaze2Occlusion *occlusion,float depth)
{
    int yy;
    const int high_y=t && t->height>128;
    double sample_y=0.0,step_y=0.0;
    if(!t||!t->rgb||wall_h<=0||!hit)return;
    if(y0<hit->clip_lo)y0=hit->clip_lo;
    if(y1>hit->clip_hi)y1=hit->clip_hi;
    if(y0<0)y0=0;
    if(y1>(int)fb->height)y1=(int)fb->height;
    if(y0>=y1)return;
    if(source_tx<0)source_tx=0;
    if(source_tx>127)source_tx=127;
    const int raw_source_tx=source_tx;
    if(t->width>128){
        const unsigned wall_type=((unsigned)hit->wall>>3)&15u;
        source_tx=avp_gpu_hires_wall_x(source_tx,hit->tc,
                                      (hit->wall&0x80u)!=0,wall_type==13u,
                                      (unsigned)t->width);
    }else source_tx=source_tx*t->width/128;
    if(source_tx>=t->width)source_tx=t->width-1;
    /* The column, shade and source texture do not change inside this call.
     * At host resolutions above Jaguar native, neighboring output rows often
     * select the same source texel. Reuse its exact CRY-shaded RGB result. */
    if(high_y){
        step_y=(double)t->height/(double)wall_h;
        sample_y=((double)(y0-base_y0)+0.5)*step_y+
                 (double)source_y_shift*(double)t->height/128.0;
    }
    /* R308: a separate opt-in sampler. Never disturb the unchanged Jaguar
     * point path, collision masks or depth comparison when filtering is off. */
    if(state && (state->host_filter_mask & (1u<<AVP_FILTER_GEOMETRY)) &&
       (state->host_filter_mode || state->host_aniso>1u)){
        const AvpFilterImage *mips=(state->host_filter_mode==AVP_TEXFILTER_NEAREST_MIP ||
                                     state->host_aniso>1u) ?
            avp_filter_cache_lookup_ready(state->host_filter_cache,t) : NULL;
        /* Projected depth and vertical pixel footprint determine minification.
         * The horizontal footprint is estimated from the wall ray's depth;
         * the floor pass below uses full perspective row derivatives. */
        AvpFilterDerivatives dd={0};
        dd.dudx=(hit->d<0.001?0.001:hit->d)*2.0/(double)fb->width;
        dd.dvdy=1.0/(double)wall_h;
        const unsigned mode=state->host_filter_mode;
        const unsigned aniso=state->host_aniso;
        double u=avp_wall_filter_u_r891(hit->tc,raw_source_tx,source_tx,(unsigned)t->width,(hit->wall&0x80u)!=0u,(hit->wall>>3)&15u);
        const AvpFilterPlan plan=
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
            state->host_game_micro_optimization && fb->width>=1920u && fb->height>=1080u && aniso>1u ?
                avp_filter_plan_r631(t,mips,dd,mode,aniso) :
#endif
                avp_filter_plan(t,mips,dd,mode,aniso);
        /* Fog shade is invariant for a projected wall column. Give the
         * identical row-shade CRY lookup to the source-texture sampler and
         * resolve opaque/CRY/clamped state outside the AF tap loop. */
        /* R388: adjacent wall columns usually share a fog shade. Reuse
         * its identical 256-entry CLUT locally to the calling raster thread;
         * no global state or locks are touched by parallel wall workers.
         * C99 compilers without thread-local storage retain the old path. */
#if defined(_MSC_VER)
        static __declspec(thread) AvpWallShadeCache shade_cache;
        const uint8_t *wall_shade_lut=avp_wall_shade_cache_get(&shade_cache,shade);
#elif defined(__GNUC__) || defined(__clang__)
        static __thread AvpWallShadeCache shade_cache;
        const uint8_t *wall_shade_lut=avp_wall_shade_cache_get(&shade_cache,shade);
#else
        uint8_t wall_shade_lut_storage[256];
        avp_filter_make_shade_lut(wall_shade_lut_storage,shade);
        const uint8_t *wall_shade_lut=wall_shade_lut_storage;
#endif
        /* R630: opaque clamped RGB base level, magnified columns only. */
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
        if(state->host_game_micro_optimization && fb->width>=1920u && fb->height>=1080u &&
           t->rgb && !t->cry16 && !t->alpha && plan.bilinear && plan.level==0u && plan.taps==1u &&
           t->width>=128 && t->height>=128 && t->width<=4096 && t->height<=4096 &&
           wall_h>=t->height && y1-y0>=128 && isfinite(u)){
            AvpR630RgbWall col;
            avp_r630_rgb_wall_prepare(&col,t,u,shade);
            for(yy=y0;yy<y1;yy++){
                const size_t at=(size_t)yy*fb->width+sx;
                if(occlusion&&occlusion->depth&&occlusion->width==fb->width&&
                   occlusion->height==fb->height&&occlusion->depth[at]<=depth)continue;
                double v=avp_wall_filter_v_r786(yy,base_y0,wall_h,source_y_shift);
                const uint32_t c=avp_r630_rgb_wall_sample(&col,v);
                if(occlusion&&occlusion->depth&&occlusion->width==fb->width&&
                   occlusion->height==fb->height)occlusion->depth[at]=depth;
                fb->pixels[at]=c;
            }
            return;
        }
#endif
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
        /* R634: prepare exact horizontal AF coordinates and RGB fog once
         * for opaque base-level replacement columns. Keep all mip/alpha,
         * single-tap and short-column rendering on their previous paths. */
        if(state->host_game_micro_optimization && fb->width>=1920u && fb->height>=1080u &&
           !t->cry16 && !t->alpha && plan.level==0u && plan.bilinear && plan.taps>1u &&
           t->width>=128 && t->height>=128 && y1-y0>=128){
            AvpR634RgbAfWall col;
            if(avp_r634_rgb_wall_prepare(&col,t,u,plan,shade)){
                const int has_depth=occlusion&&occlusion->depth&&occlusion->width==fb->width&&occlusion->height==fb->height;
                for(yy=y0;yy<y1;yy++){
                    const size_t at=(size_t)yy*fb->width+sx;
                    if(has_depth&&occlusion->depth[at]<=depth)continue;
                    double v=avp_wall_filter_v_r786(yy,base_y0,wall_h,source_y_shift);
                    const uint32_t c=avp_r634_rgb_wall_sample(&col,v);
                    if(has_depth)occlusion->depth[at]=depth;
                    fb->pixels[at]=c;
                }
                return;
            }
        }
#endif
        AvpFilterCryWallColumn filtered_column;
        const int fast_cry_column=avp_filter_cry_wall_column_prepare(
            &filtered_column,t,mips,u,plan,0,k_cry_rgb,wall_shade_lut);
        /* R565: only magnified single-tap opaque replacement columns.
         * Cache lifetime is exactly one column, with no shared state. */
        const int cached_column=fast_cry_column && state->host_game_micro_optimization &&
            (t->width>128 || t->height>128
#if defined(__linux__)
             || (fb->width>=1920u && fb->height>=1080u && t->width==128 && t->height==128)
#endif
            ) && plan.taps==1u &&
            (unsigned)wall_h>=filtered_column.height;
        AvpFilterWallRowCache row_cache={{{~0u,0,0,0},{~0u,0,0,0}}};
        /* R568: only a horizontal multi-tap footprint with vertical reuse.
         * All other anisotropic and replacement paths remain unchanged. */
        const int eligible_af_column=fast_cry_column && state->host_game_micro_optimization &&
            plan.taps>1u && plan.dv==0.0 && (unsigned)wall_h>=filtered_column.height;
        const char *af_opt=eligible_af_column?getenv("AVP_WALL_AF_R568"):NULL;
        const int cached_af_column=af_opt && af_opt[0]=='1' && !af_opt[1];
        AvpFilterWallAfCacheR568 af_cache;
        if(cached_af_column)af_cache.slot[0].row=af_cache.slot[1].row=~0u;
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
        /* Share exact V for horizontal-only AF, including minified rows.
         * The R568 explicit experimental cache takes precedence. */
        if(!cached_af_column && fast_cry_column && state->host_game_micro_optimization &&
           fb->width>=1920u && fb->height>=1080u && plan.taps>=4u && plan.dv==0.0 &&
           filtered_column.width>=128u && filtered_column.height>=128u &&
           filtered_column.width<=4096u && filtered_column.height<=4096u && y1-y0>=128){
            const int has_depth=occlusion&&occlusion->depth&&occlusion->width==fb->width&&occlusion->height==fb->height;
            for(yy=y0;yy<y1;yy++){
                const size_t at=(size_t)yy*fb->width+sx;
                if(has_depth&&occlusion->depth[at]<=depth)continue;
                double v=avp_wall_filter_v_r786(yy,base_y0,wall_h,source_y_shift);
                const uint32_t c=avp_r634_cry_horizontal(&filtered_column,v);
                if(has_depth)occlusion->depth[at]=depth;
                fb->pixels[at]=c;
            }
            return;
        }
#endif
        for(yy=y0;yy<y1;yy++){
            size_t at=(size_t)yy*fb->width+sx;
            if(occlusion&&occlusion->depth&&occlusion->width==fb->width&&
               occlusion->height==fb->height&&occlusion->depth[at]<=depth)continue;
            double v=avp_wall_filter_v_r786(yy,base_y0,wall_h,source_y_shift);
            unsigned alpha=255u;
            uint32_t c=cached_af_column ?
                avp_filter_cry_wall_horizontal_af_r568(&filtered_column,&af_cache,v) :
                cached_column ?
                avp_filter_cry_wall_column_cached_r565(&filtered_column,&row_cache,v) :
                fast_cry_column ? avp_filter_cry_wall_column_sample(&filtered_column,v) :
                avp_filter_sample_prepared_shaded(t,mips,u,v,plan,
                                          0,shade,k_cry_rgb,&alpha,wall_shade_lut);
            if(!alpha)continue;
            if(occlusion&&occlusion->depth&&occlusion->width==fb->width&&
               occlusion->height==fb->height)occlusion->depth[at]=depth;
            fb->pixels[at]=alpha==255u?c:avp_gpu_hires_alpha_blend(fb->pixels[at],c,alpha);
        }
        return;
    }
#if defined(__clang__) && !defined(_WIN32)
    /* R428: no portal has written this column, and the terminal wall has
     * exactly one opaque span. The depth surface was cleared to FLT_MAX. */
    if(!r557_for(fb) && hit->fresh_depth && state && state->host_game_micro_optimization &&
       wall_h>=128 && t->width==128 && t->height==128 && t->cry16 && !t->alpha &&
       occlusion && occlusion->depth && occlusion->width==fb->width &&
       occlusion->height==fb->height && depth<FLT_MAX){
        avp_micro_opaque_wall128_fresh(fb->pixels,occlusion->depth,fb->width,sx,
            y0,y1,base_y0,wall_h,t->cry16,(unsigned)source_tx,source_y_shift,
            shade,k_cry_rgb,depth);
        return;
    }
#endif
#if defined(__GNUC__) && !defined(__clang__)
    /* R419 measured a GCC benefit but a Clang regression; retain the
     * previous renderer for Clang until a better implementation exists. */
    if(!r557_for(fb) && state && state->host_game_micro_optimization && wall_h>=128 &&
       t->width==128 && t->height==128 && t->cry16 && !t->alpha &&
       occlusion && occlusion->depth && occlusion->width==fb->width &&
       occlusion->height==fb->height){
        avp_micro_opaque_wall128(fb->pixels,occlusion->depth,fb->width,sx,
            y0,y1,base_y0,wall_h,t->cry16,(unsigned)source_tx,source_y_shift,
            shade,k_cry_rgb,depth);
        return;
    }
#endif
    AvpNativeCrySurface *native=r557_for(fb);
    if(r563_wall_enabled && native && state && state->host_game_micro_optimization && wall_h>=128 &&
       t->width==128 && t->height==128 && t->cry16 && !t->alpha &&
       (fb->width&7u)==0u && occlusion && occlusion->depth &&
       occlusion->width==fb->width && occlusion->height==fb->height){
#if defined(__clang__) && !defined(_WIN32)
        if(hit->fresh_depth && depth<FLT_MAX){
            avp_native_wall128_r563(native,occlusion->depth,fb->width,sx,
                y0,y1,base_y0,wall_h,t->cry16,(unsigned)source_tx,source_y_shift,
                shade,k_cry_rgb,depth,1);
            return;
        }
#endif
        avp_native_wall128_r563(native,occlusion->depth,fb->width,sx,
            y0,y1,base_y0,wall_h,t->cry16,(unsigned)source_tx,source_y_shift,
            shade,k_cry_rgb,depth,0);
        return;
    }
#if defined(__linux__) && defined(__GNUC__) && !defined(__clang__)
    /* R624: opaque high-Y point sampling does not use the retail row DDA.
     * Preserve advance-on-unoccluded-pixel behavior, including portals. */
    if(high_y && !native && state && state->host_game_micro_optimization &&
       fb->width>=1920u && fb->height>=1080u && wall_h>=128 && wall_h<=512 &&
       t->width>0 && !t->alpha && !t->cry16 &&
       occlusion && occlusion->depth && occlusion->width==fb->width &&
       occlusion->height==fb->height){
        int previous=-1;
        uint32_t color=0;
        size_t at=(size_t)y0*fb->width+sx;
        for(yy=y0;yy<y1;yy++,at+=fb->width){
            if(occlusion->depth[at]<=depth)continue;
            occlusion->depth[at]=depth;
            int ty=(int)sample_y;
            sample_y+=step_y;
            if(ty<0)ty=0;
            if(ty>=t->height)ty=t->height-1;
            if(ty!=previous){
                const size_t offset=(size_t)ty*(unsigned)t->width+(unsigned)source_tx;
                const u8 *q=t->rgb+offset*3u;
                color=rgb(q[0],q[1],q[2]);
                previous=ty;
            }
            fb->pixels[at]=color;
        }
        return;
    }
#endif
    int cached_ty=-1;
    u16 cached_word=0;
    uint32_t cached_color=0;
    unsigned cached_alpha=255u;
    if(wall_h>=128){
        AvpWallRowDda rows=avp_wall_row_dda_begin(y0-base_y0,wall_h);
        const int have_depth=occlusion && occlusion->depth &&
                             occlusion->width==fb->width &&
                             occlusion->height==fb->height;
        for(yy=y0;yy<y1;yy++){
            const size_t pixel_index=(size_t)yy*fb->width+sx;
            int source_row,ty;
            if(have_depth){
                float *owner=&occlusion->depth[pixel_index];
                if(*owner<=depth){avp_wall_row_dda_advance(&rows);continue;}
                if(!t->alpha)*owner=depth;
            }
            source_row=avp_wall_row_dda_value(&rows)+source_y_shift;
            if(source_row<0)source_row=0;
            if(source_row>127)source_row=127;
            ty=high_y?(int)sample_y:source_row*t->height/128;
            if(high_y)sample_y+=step_y;
            if(ty<0)ty=0;
            if(ty>=t->height)ty=t->height-1;
            if(ty!=cached_ty){
                if(native && t->cry16 && !t->alpha){
                    const u16 c=t->cry16[(size_t)ty*(unsigned)t->width+(unsigned)source_tx];
                    int intensity=(int)(c&255u)+shade;
                    cached_word=(u16)((c&0xff00u)|(intensity<0?0:intensity>255?255:intensity));
                    cached_color=k_cry_rgb[cached_word];
                }else cached_color=sample_tex_shaded(t,source_tx,ty,shade);
                cached_alpha=t->alpha?t->alpha[(size_t)ty*t->width+(unsigned)source_tx]:255u;
                cached_ty=ty;
            }
            if(t->alpha){
                if(cached_alpha==0u){avp_wall_row_dda_advance(&rows);continue;}
                if(have_depth)occlusion->depth[pixel_index]=depth;
                fb->pixels[pixel_index]=avp_gpu_hires_alpha_blend(
                    fb->pixels[pixel_index],cached_color,cached_alpha);
            }else fb->pixels[pixel_index]=cached_color;
            if(native){
                if(t->cry16 && !t->alpha)avp_native_cry_store(native,pixel_index,cached_word);
                else avp_native_cry_set_valid(native,pixel_index,0);
            }
            avp_wall_row_dda_advance(&rows);
        }
    }else{
        for(yy=y0;yy<y1;yy++){
            const size_t pixel_index=(size_t)yy*fb->width+sx;
            int source_row,ty;
            if(occlusion && occlusion->depth &&
               occlusion->width==fb->width && occlusion->height==fb->height){
                float *owner=&occlusion->depth[pixel_index];
                if(*owner<=depth)continue;
                if(!t->alpha)*owner=depth;
            }
            source_row=avp_gpu_maze2_host_source_row(yy-base_y0,wall_h,source_y_shift);
            ty=high_y?(int)sample_y:source_row*t->height/128;
            if(high_y)sample_y+=step_y;
            if(ty<0)ty=0;
            if(ty>=t->height)ty=t->height-1;
            if(ty!=cached_ty){
                if(native && t->cry16 && !t->alpha){
                    const u16 c=t->cry16[(size_t)ty*(unsigned)t->width+(unsigned)source_tx];
                    int intensity=(int)(c&255u)+shade;
                    cached_word=(u16)((c&0xff00u)|(intensity<0?0:intensity>255?255:intensity));
                    cached_color=k_cry_rgb[cached_word];
                }else cached_color=sample_tex_shaded(t,source_tx,ty,shade);
                cached_alpha=t->alpha?t->alpha[(size_t)ty*t->width+(unsigned)source_tx]:255u;
                cached_ty=ty;
            }
            if(t->alpha){
                if(cached_alpha==0u){continue;}
                if(occlusion && occlusion->depth &&
                   occlusion->width==fb->width && occlusion->height==fb->height)
                    occlusion->depth[pixel_index]=depth;
                fb->pixels[pixel_index]=avp_gpu_hires_alpha_blend(
                    fb->pixels[pixel_index],cached_color,cached_alpha);
            }else fb->pixels[pixel_index]=cached_color;
            if(native){
                if(t->cry16 && !t->alpha)avp_native_cry_store(native,pixel_index,cached_word);
                else avp_native_cry_set_valid(native,pixel_index,0);
            }
        }
    }
}
static void draw_wall_seg(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,const PcRayHit *hit,unsigned sx,int y0,int y1,int base_y0,
                          int wall_h,const AvpGpuRgbImage *t,int source_tx,int shade,
                          AvpMaze2Occlusion *occlusion,float depth)
{
    draw_wall_seg_shift(state,fb,hit,sx,y0,y1,base_y0,wall_h,t,source_tx,0,shade,occlusion,depth);
}
static int wall_edge_y(int base_y0,int wall_h,int signed_source_y)
{
    return avp_gpu_maze2_host_edge_y(base_y0,wall_h,signed_source_y);
}

static void draw_hit_column(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,unsigned sx,const PcRayHit *h,
                            unsigned logical_level,int frame_only,AvpMaze2Occlusion *occlusion)
{
    double d;
    int wall_h,y0,y1,tx,shade;
    unsigned fid=999u,type,reflected;
    const AvpGpuRgbImage *t=NULL;
    if(!h||!h->hit)return;
    d=h->d<0.001?0.001:h->d;
    wall_h=avp_gpu_maze2_project_wall_height(d,fb->height);
    if(!avp_gpu_maze2_centered_wall_bounds(fb->height,wall_h,&y0,&y1))return;
    /* Detached Map Maker camera: move the projection horizon, never the
     * Jaguar gameplay camera. Original/game output takes the unchanged path. */
    if(state && state->map_editor_world_only){
        int dy=(int)(state->map_editor_pitch*(double)fb->height*0.52);
        y0+=dy;y1+=dy;
    }
    wall_h=y1-y0;
    reflected=h->wall&0x80u;
    tx=(int)(h->tc*128.0);
    if(tx<0)tx=0;
    if(tx>127)tx=127;
    if(reflected)tx=127-tx;
    if(avp_material_wall_texture_file_r874(state,logical_level,h->wall,&fid)&&fid<74u&&state->panel_tex[fid].rgb)
        t=&state->panel_tex[fid];
    if(!t)return;
    if(fid!=16u && state->host_world_tex && state->host_world_tex_enabled &&
       *state->host_world_tex_enabled && state->host_world_tex[fid].rgb)
        t=&state->host_world_tex[fid];
    if(fid==16u){
        unsigned ni;
        if(avp_material_wall_notice_index_r874(state,logical_level,h->wall,&ni) && ni<18u){
            /* High-resolution signs are separate display assets: the retail
             * 128x128 composites remain untouched when the option is OFF. */
            if(state->host_world_tex_enabled && *state->host_world_tex_enabled &&
               state->host_notice_tex && state->host_notice_tex[ni].rgb)
                t=&state->host_notice_tex[ni];
            else if(state->notice_tex[ni].rgb)t=&state->notice_tex[ni];
        }else if(state->host_world_tex_enabled && *state->host_world_tex_enabled &&
                 state->host_world_tex && state->host_world_tex[16u].rgb)
            t=&state->host_world_tex[16u];
    }
    shade=avp_host_fog_shade_delta(avp_gpu_retail_wall_intensity_delta(
        avp_host_fog_distance(d,state ? state->host_extend_fog_distance : 0)),
        state && state->host_disable_fog);
    type=(h->wall>>3)&15u;
    AvpHiresLayoutR869 hg;
    if(pc_hr_layout_r869(state,logical_level,h->wall,h->open,h->tc,&hg)){
        for(unsigned k=0;k<hg.count;k++){
            const AvpHiresSpanR869 *sp=&hg.spans[k];
            draw_wall_seg_shift(state,fb,h,sx,avp_hr_edge_r869(y0,wall_h,sp->top),
                avp_hr_edge_r869(y0,wall_h,sp->bottom),y0,wall_h,t,sp->col,sp->shift,shade,occlusion,(float)d);
        }
        return;
    }

    if(type==3u||type==13u||type==14u||type==15u){
        unsigned wf=0;int top_pair=0,bottom_pair=0;
        if(type==13u&&!avp_gpu_maze2_singles_source_col(tx,reflected!=0,&tx))return;
        if(avp_material_wall_window_pair_file_r874(state,logical_level,h->wall,&wf) &&
           wf>=74u&&wf<=86u&&state->window_pair_loaded[wf-74u]){
            int pair_tx=tx;
            top_pair=(int)(int8_t)state->window_pairs[wf-74u][pair_tx*2];
            bottom_pair=(int)(int8_t)state->window_pairs[wf-74u][pair_tx*2+1];
            {
                int mt=wall_edge_y(y0,wall_h,top_pair);
                int mb=wall_edge_y(y0,wall_h,bottom_pair);
                if(t->width>128 && fb->height>228u && bottom_pair>top_pair){
                    double ft,fbm;
                    avp_gpu_hires_window_pair(state->window_pairs[wf-74u],pair_tx,
                        hires_mask_subcolumn(h->tc,reflected!=0,type==13u),1,&ft,&fbm);
                    mt=avp_gpu_hires_edge_y(y0,wall_h,ft);
                    mb=avp_gpu_hires_edge_y(y0,wall_h,fbm);
                }
                draw_wall_seg(state,fb,h,sx,y0,mt,y0,wall_h,t,tx,shade,occlusion,(float)d);
                draw_wall_seg(state,fb,h,sx,mb,y1,y0,wall_h,t,tx,shade,occlusion,(float)d);
            }
        }else if(!frame_only){
            /* Fail closed as a solid column only when the authored window list
               is unavailable; canonical retail resources should always load. */
            draw_wall_seg(state,fb,h,sx,y0,y1,y0,wall_h,t,tx,shade,occlusion,(float)d);
        }
        return;
    }

    if(type>=4u&&type<=6u){
        int have=0,top_pair=0,bottom_pair=0,door_tx=tx;
        unsigned wf=0;
        if(type==6u){
            if(!avp_gpu_maze2_centered_door_source_col(tx,h->open,&door_tx))return;
        }
        if((type==4u||type==6u) &&
           avp_material_wall_window_pair_file_r874(state,logical_level,h->wall,&wf) &&
           wf>=74u&&wf<=86u&&state->window_pair_loaded[wf-74u]){
            int pair_tx=(type==6u)?door_tx:tx;
            top_pair=(int)(int8_t)state->window_pairs[wf-74u][pair_tx*2];
            bottom_pair=(int)(int8_t)state->window_pairs[wf-74u][pair_tx*2+1];
            have=1;
        }
        if(have){
            int mt=wall_edge_y(y0,wall_h,top_pair);
            int mb=wall_edge_y(y0,wall_h,bottom_pair);
            if(t->width>128 && fb->height>228u && bottom_pair>top_pair){
                double ft,fbm;
                avp_gpu_hires_window_pair(state->window_pairs[wf-74u],
                    type==6u?door_tx:tx,hires_mask_subcolumn(h->tc,reflected!=0,0),
                    1,&ft,&fbm);
                mt=avp_gpu_hires_edge_y(y0,wall_h,ft);
                mb=avp_gpu_hires_edge_y(y0,wall_h,fbm);
            }
            int base_tx=(type==6u)?door_tx:tx;
            draw_wall_seg(state,fb,h,sx,y0,mt,y0,wall_h,t,base_tx,shade,occlusion,(float)d);
            draw_wall_seg(state,fb,h,sx,mb,y1,y0,wall_h,t,base_tx,shade,occlusion,(float)d);
            if(!frame_only&&mt<mb&&type!=6u){
                int moving=tx;
                if(avp_gpu_maze2_centered_door_source_col(tx,h->open,&moving))
                    draw_wall_seg(state,fb,h,sx,mt,mb,y0,wall_h,t,moving,shade,occlusion,(float)d);
            }
        }else if(!frame_only){
            int moving=(type==6u)?door_tx:tx;
            if(type==6u||avp_gpu_maze2_centered_door_source_col(tx,h->open,&moving))
                draw_wall_seg(state,fb,h,sx,y0,y1,y0,wall_h,t,moving,shade,occlusion,(float)d);
        }
        return;
    }

    if(type>=7u&&type<=11u){
        int open=(int)h->open;
        if(open<0)open=0;
        if(open>127)open=127;
        if(type==7u){
            /* bup_draw: source base advances by `open` rows while the lower
               screen edge rises from +64 to +64-open. */
            int edge=wall_edge_y(y0,wall_h,64-open);
            draw_wall_seg_shift(state,fb,h,sx,y0,edge,y0,wall_h,t,tx,+open,shade,occlusion,(float)d);
        }else if(type==8u){
            /* cup_draw: two halves retract symmetrically.  GPU source bases
               are +open for the upper half and -open for the lower half. */
            int et=wall_edge_y(y0,wall_h,-open);
            int eb=wall_edge_y(y0,wall_h,+open);
            draw_wall_seg_shift(state,fb,h,sx,y0,et,y0,wall_h,t,tx,+open,shade,occlusion,(float)d);
            draw_wall_seg_shift(state,fb,h,sx,eb,y1,y0,wall_h,t,tx,-open,shade,occlusion,(float)d);
        }else{
            /* BUB/CUB use their authored bulkhead window list plus one/two
               moving internal edges.  This is a direct source-coordinate
               translation of bub_draw/cub_draw -> like_cub in MAZE2.GAS. */
            unsigned wf=0;int wt=-64,wb=64;
            if(avp_material_wall_window_pair_file_r874(state,logical_level,h->wall,&wf) &&
               wf>=74u&&wf<=86u&&state->window_pair_loaded[wf-74u]){
                wt=(int)(int8_t)state->window_pairs[wf-74u][tx*2];
                wb=(int)(int8_t)state->window_pairs[wf-74u][tx*2+1];
                if(wt<-64)wt=-64;
                if(wt>64)wt=64;
                if(wb<-64)wb=-64;
                if(wb>64)wb=64;
                if(wb<wt){int q=wt;wt=wb;wb=q;}
            }
            if(type==9u||type==10u){
                int xe=wb-open;
                if(xe<wt)xe=wt;
                if(xe>wb)xe=wb;
                draw_wall_seg(state,fb,h,sx,y0,wall_edge_y(y0,wall_h,wt),y0,wall_h,t,tx,shade,occlusion,(float)d);
                draw_wall_seg_shift(state,fb,h,sx,wall_edge_y(y0,wall_h,wt),wall_edge_y(y0,wall_h,xe),y0,wall_h,t,tx,+open,shade,occlusion,(float)d);
                draw_wall_seg(state,fb,h,sx,wall_edge_y(y0,wall_h,wb),y1,y0,wall_h,t,tx,shade,occlusion,(float)d);
            }else{
                int xt=12-open,xb=12+open;
                if(xt<wt)xt=wt;
                if(xt>wb)xt=wb;
                if(xb<wt)xb=wt;
                if(xb>wb)xb=wb;
                if(xb<xt){int q=xt;xt=xb;xb=q;}
                draw_wall_seg(state,fb,h,sx,y0,wall_edge_y(y0,wall_h,wt),y0,wall_h,t,tx,shade,occlusion,(float)d);
                draw_wall_seg_shift(state,fb,h,sx,wall_edge_y(y0,wall_h,wt),wall_edge_y(y0,wall_h,xt),y0,wall_h,t,tx,+open,shade,occlusion,(float)d);
                draw_wall_seg_shift(state,fb,h,sx,wall_edge_y(y0,wall_h,xb),wall_edge_y(y0,wall_h,wb),y0,wall_h,t,tx,-open,shade,occlusion,(float)d);
                draw_wall_seg(state,fb,h,sx,wall_edge_y(y0,wall_h,wb),y1,y0,wall_h,t,tx,shade,occlusion,(float)d);
            }
        }
        return;
    }
    draw_wall_seg(state,fb,h,sx,y0,y1,y0,wall_h,t,tx,shade,occlusion,(float)d);
}


static u16 pc_be16(const u8*p){return (u16)(((u16)p[0]<<8)|p[1]);}
static u32 pc_be32(const u8*p){return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|p[3];}

typedef struct PcSpriteChoice { int aaf; int mirror; } PcSpriteChoice;
static PcSpriteChoice sprite_choice(const AvpAmp *a,double px,double py)
{
    PcSpriteChoice z={-1,0}; unsigned sidx;
    if(!a||a->animseq==AS_HIDDEN)return z;
    sidx=(unsigned)a->animseq-1u;
    switch(a->creature){
    case AC_ALIEN:{static const int t[]={8,1,5,-1,4,3,48,8};if(sidx<sizeof(t)/sizeof(t[0]))z.aaf=t[sidx];break;}
    case AC_PREDATOR:{static const int t[]={29,37,23,-1,45,29,42,32,38,36,40};if(sidx<sizeof(t)/sizeof(t[0]))z.aaf=t[sidx];break;}
    case AC_HUMAN:
        /* An observing player must not see the enemy Marine's AAF 15
         * standing/firing loop while the other Marine is simply idle.
         * For the player-only stand pose, borrow a directional source sheet
         * and hold frame zero; preserve native enemy Marine choices. */
        if(a->animseq==AS_RUN ||
           ((a->flags&(1u<<AMP_PLAYER)) &&
            (a->animseq==AS_WALK || a->animseq==AS_FIGHT1 ||
             a->animseq==AS_FIGHT2))){
            double dx=(double)a->xpos/65536.0-px,dy=(double)a->ypos/65536.0-py;
            double look=atan2(dy,dx),face=-(double)a->angle*(2.0*M_PI/65536.0),rel=look-face;
            while(rel<-M_PI)rel+=2.0*M_PI;
            while(rel>M_PI)rel-=2.0*M_PI;
            /* The dedicated rear run sheet is AAF 56; the principal Marine
             * run sheet (AAF 24) is frontal. The old host mapping selected
             * these in reverse, while its AAF 55 side/mirror path was right. */
            if((a->flags&(1u<<AMP_PLAYER)) &&
               (a->animseq==AS_FIGHT1 || a->animseq==AS_FIGHT2) &&
                fabs(rel)>3.0*M_PI/4.0){
                /* Original enemy Marine sprite_choice table maps FIGHT1
                 * (pulse burst) to AAF18 and FIGHT2 (flame) to AAF15.
                 * Other angles borrow the directional idle player sheet. */
                z.aaf=a->animseq==AS_FIGHT1?18:15;
            }else if(fabs(rel)<M_PI/4.0)z.aaf=56;
            else if(fabs(rel)>3.0*M_PI/4.0)z.aaf=24;
            else {z.aaf=55;z.mirror=rel>0.0;}
        }else{static const int t[]={15,21,-1,-1,31,18,15,25};if(sidx<sizeof(t)/sizeof(t[0]))z.aaf=t[sidx];}
        break;
    case AC_EGG:z.aaf=(sidx==0)?20:-1;break;
    case AC_FACEHUG:{static const int t[]={28,27,28,-1,-1,26};if(sidx<sizeof(t)/sizeof(t[0]))z.aaf=t[sidx];break;}
    case AC_ACRAWL:{static const int t[]={33,-1,33,-1,17,34};if(sidx<sizeof(t)/sizeof(t[0]))z.aaf=t[sidx];break;}
    case AC_SMART:z.aaf=(sidx==0)?43:-1;break;
    case AC_BOLT:z.aaf=(sidx==0)?11:-1;break;
    case AC_FIRE:z.aaf=(sidx==0)?39:-1;break;
    case AC_SPARK1:z.aaf=(sidx==0)?47:-1;break;
    case AC_AID:z.aaf=(sidx==0)?2:-1;break;
    case AC_AMMO1:z.aaf=(sidx==0)?6:-1;break;
    case AC_AMMO2:z.aaf=(sidx==0)?7:-1;break;
    case AC_CAN:z.aaf=(sidx==0)?12:-1;break;
    case AC_CART:z.aaf=(sidx==0)?13:-1;break;
    case AC_CHAIN:z.aaf=(sidx==0)?14:-1;break;
    case AC_COCOON:z.aaf=(sidx==0)?16:-1;break;
    case AC_DRUM:z.aaf=(sidx==0)?51:-1;break;
    case AC_FOOD:z.aaf=(sidx==0)?22:-1;break;
    case AC_SHELLS:z.aaf=(sidx==0)?46:-1;break;
    case AC_TABLE1:z.aaf=(sidx==0)?49:-1;break;
    case AC_TABLE2:z.aaf=(sidx==0)?50:-1;break;
    case AC_DEADOFF:z.aaf=(sidx==0)?9:-1;break;
    case AC_DEADMED:z.aaf=(sidx==0)?10:-1;break;
    case AC_ABLOOD:z.aaf=(sidx==0)?0:-1;break;
    case AC_PBLOOD:z.aaf=(sidx==0)?44:-1;break;
    case AC_MBLOOD:z.aaf=(sidx==0)?30:-1;break;
    case AC_CRYO:z.aaf=(sidx==0)?19:-1;break;
    case AC_OPTABLE:z.aaf=(sidx==0)?41:-1;break;
    case AC_BED:z.aaf=(sidx==0)?35:-1;break;
    case AC_AQUEEN:{static const int t[]={58,60,58,-1,60,61,59,62};if(sidx<sizeof(t)/sizeof(t[0]))z.aaf=t[sidx];break;}
    case AC_GEN:{static const int t[]={53,54};if(sidx<2)z.aaf=t[sidx];break;}
    case AC_AQSHIELD:{static const int t[]={52,57};if(sidx<2)z.aaf=t[sidx];break;}
    default:break;
    }
    return z;
}

/* R328: high-resolution AAF PNGs use ORIGINAL sheet/frame IDs and the
 * ORIGINAL projected AAF rectangle. Never change sprite timing or placement.
 * Each replacement has alpha and must have uniform integer scale. */
static int hires_image_matches(const AvpGpuRgbImage *im,int w,int h)
{
    return im&&im->rgb&&im->alpha&&w>0&&h>0&&im->width>=w&&im->height>=h&&
           im->width%w==0&&im->height%h==0&&im->width/w==im->height/h;
}
static const AvpGpuRgbImage *host_sprite_image(const AvpAvpGpuState *state,
                                               int enemy,unsigned sheet,unsigned frame)
{
    if(!state||!state->host_external_sprites||
       !state->host_world_tex_enabled||!*state->host_world_tex_enabled||
       sheet>=AVP_HIRES_AAF_SHEETS||frame>=AVP_HIRES_AAF_FRAMES)return NULL;
    return enemy?state->host_external_sprites->enemies[sheet][frame]:
                 state->host_external_sprites->props[sheet][frame];
}
/* Native source AAF bounds, not guessed PNG padding, anchor replacements. */
static int aaf_frame_bounds(const u8 *d,size_t n,unsigned fi,
                            int *left,int *right,int *top,int *bottom)
{
    unsigned frames,cols;size_t fo,tab;
    if(!d||n<4||!left||!right||!top||!bottom)return 0;
    frames=pc_be16(d);if(!frames||fi>=frames||4u+(size_t)frames*4u>n)return 0;
    fo=pc_be32(d+4u+(size_t)fi*4u);if(fo+2u>n)return 0;
    *left=(int)(int8_t)d[fo];*right=(int)(int8_t)d[fo+1u];
    if(*right<=*left)return 0;
    cols=(unsigned)(*right-*left);tab=fo+2u;
    if(tab+(size_t)cols*2u>n)return 0;
    *top=128;*bottom=-128;
    for(unsigned ci=0;ci<cols;ci++){
        size_t rel=pc_be16(d+tab+(size_t)ci*2u),co=fo+rel;
        if(!avp_gpu_aaf_column_offset_valid(rel,cols)||co+2u>n)continue;
        int t=(int)(int8_t)d[co],b=(int)(int8_t)d[co+1u];
        if(b<=t||co+2u+(size_t)(b-t)*2u>n)continue;
        if(t<*top)*top=t;
        if(b>*bottom)*bottom=b;
    }
    return *bottom>*top && *bottom-*top<=256;
}
typedef void (*AvpRasterSpanFn)(void *,unsigned,unsigned);
static void avp_raster_spans(AvpRasterSpanFn fn,void *context,unsigned total,unsigned pixels);
#if defined(__linux__) && defined(__x86_64__)
typedef struct AvpSpriteRowsR635 {
    AvpJaguarFramebuffer *fb;
    const AvpGpuRgbImage *source;
    const AvpSpriteAxisR567 *axes,*rows;
    const int *columns;
    unsigned count;
    int y0,sparse,living;
    const float *depth;
    float forward;
    u32 *thermal;
    AvpActorHeatR606 heat;
} AvpSpriteRowsR635;
static void avp_sprite_rows_r635(void *arg,unsigned first,unsigned last)
{
    const AvpSpriteRowsR635 *p=arg;
    for(unsigned j=first;j<last;j++){
        const int y=p->y0+(int)j;
        const AvpSpriteAxisR567 axis_y=p->rows[j];
        const size_t row=(size_t)y*p->fb->width;
        for(unsigned i=0;i<p->count;i++){
            const size_t at=row+(unsigned)p->columns[i];
            if(p->depth){const float d=p->depth[at];if(d!=FLT_MAX && p->forward>=d)continue;}
            unsigned alpha=0;
            const u32 c=p->sparse?avp_sprite_rgba_sample_r605(p->source,p->axes[i],axis_y,&alpha):
                avp_sprite_rgba_sample_r567(p->source,p->axes[i],axis_y,&alpha);
            if(!alpha)continue;
            p->fb->pixels[at]=alpha==255u?c:avp_hires_alpha_blend_r604(p->fb->pixels[at],c,alpha);
            if(p->thermal)p->thermal[at]=p->living&&alpha>=128u?
                avp_thermal_record(avp_actor_heat_sample_r606(p->heat,c),c):0u;
        }
    }
}
#endif
typedef struct AvpActorCaptureR793 {
    AvpDirectActorColumnR793 emit;void *opaque;int failed;AvpDirectActorImageR797 image; AvpDirectActorHeatR833 heat;
} AvpActorCaptureR793;
/* R800: submit the selected source mip, not a CPU-rasterized sprite.
 * The shared filter plan already chooses the mip once per projected actor.
 * Source mip generation remains asset-side CPU work; all destination
 * sampling, depth testing and blending stay on OpenGL. */
static int avp_capture_actor_mip_r800(AvpActorCaptureR793 *capture,
    int x0,int x1,int y0,int y1,const AvpGpuRgbImage *source,
    const AvpFilterImage *mips,AvpFilterPlan plan,
    int left,int right,int top,int bottom,double cx,double oy,double sx,double sy,
    double forward,int mirror){
    if(!capture||!capture->image||plan.taps!=1u)return 0;
    if(!plan.level)return capture->image(capture->opaque,x0,x1,y0,y1,source,left,right,top,bottom,
        cx,oy,sx,sy,forward,mirror,(int)plan.bilinear);
    if(!mips||plan.level>=mips->levels||plan.level>=AVP_FILTER_MIP_MAX)return 0;
    const AvpFilterMip *m=&mips->mip[plan.level];
    if(!m->rgba||!m->width||!m->height||m->width>4096||m->height>4096)return 0;
    size_t n=(size_t)m->width*m->height;
    u8 *data=malloc(n*4u);if(!data)return 0;
    AvpGpuRgbImage im={0};im.width=(int)m->width;im.height=(int)m->height;im.rgb=data;
    im.alpha=source->alpha?data+3u*n:NULL;im.cry16=m->cry;
    for(size_t i=0;i<n;i++){
        const u8 *p=m->rgba+i*4u;unsigned a=p[3];
        for(unsigned c=0;c<3;c++)im.rgb[i*3u+c]=(u8)(a?(unsigned)p[c]*255u/a:0u);
        if(im.alpha)im.alpha[i]=(u8)a;
    }
    int ok=capture->image(capture->opaque,x0,x1,y0,y1,&im,left,right,top,bottom,
        cx,oy,sx,sy,forward,mirror,(int)plan.bilinear);
    free(data);return ok;
}
static int draw_amp_sprite_replacement_r797(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const AvpAmp *a,PcSpriteChoice ch,const AvpGpuRgbImage *source,
    double px,double py,double fx,double fy,double rx,double ry,double focal,
    const double *zbuf,const AvpMaze2Occlusion *occlusion,
    u32 *thermal_pixels,unsigned heat_style,unsigned target,AvpActorCaptureR793 *capture)
{
    int left,right,top,bottom,x0,x1,y0,y1;double sx_scale,sy_scale;
    const u8 *d=state->aaf[ch.aaf];size_t n=state->aaf_size[ch.aaf];
    unsigned frames=n>=4u?pc_be16(d):0;
    if(!frames||!aaf_frame_bounds(d,n,(unsigned)a->animframe%frames,
                                   &left,&right,&top,&bottom) ||
       !hires_image_matches(source,right-left,bottom-top))return 0;
    double wx=(double)a->xpos/65536.0-px,wy=(double)a->ypos/65536.0-py;
    double forward=wx*fx+wy*fy;
    if(forward<=0.04||forward>=avp_host_ray_limit(state->host_extend_draw_distance))return 1;
    double side=wx*rx+wy*ry;
    double cx=fb->width*0.5+(side/forward-state->host_stereo_projection_shift)*focal;
    avp_gpu_sprite_viewport_scale(fb->width,fb->height,focal,forward,sprite_rescale,
                                  &sx_scale,&sy_scale);
    if(sx_scale<0.03||sy_scale<0.03)return 1;
    double oy=(double)fb->height*0.5+a->yoffset*sy_scale;
    x0=(int)floor(cx+left*sx_scale);x1=(int)ceil(cx+right*sx_scale);
    y0=(int)floor(oy+top*sy_scale);y1=(int)ceil(oy+bottom*sy_scale);
    if(!avp_gpu_sprite_clip_span(&x0,&x1,(int)fb->width)||
       !avp_gpu_sprite_clip_span(&y0,&y1,(int)fb->height))return 1;
    const unsigned mode=(state->host_filter_mask&(1u<<target))?
                         state->host_filter_mode:AVP_TEXFILTER_NEAREST;
    const AvpFilterDerivatives dd={1.0/((right-left)*sx_scale),0.0,0.0,
                                   1.0/((bottom-top)*sy_scale)};
    const AvpFilterImage *mips=NULL;
    if(mode==AVP_TEXFILTER_NEAREST_MIP && state->host_filter_cache)
        mips=avp_filter_cache_lookup(state->host_filter_cache,source);
    const AvpFilterPlan plan=avp_filter_plan(source,mips,dd,mode,0u);
    if(capture){
        if((mode!=AVP_TEXFILTER_NEAREST&&mode!=AVP_TEXFILTER_BILINEAR&&mode!=AVP_TEXFILTER_NEAREST_MIP)||
           !avp_capture_actor_mip_r800(capture,x0,x1,y0,y1,source,mips,plan,left,right,top,bottom,
               cx,oy,sx_scale,sy_scale,forward,ch.mirror))capture->failed=1;
        return 1;
    }
    const int use_occlusion=occlusion&&occlusion->depth&&
        occlusion->width==fb->width&&occlusion->height==fb->height;
    const float *direct_depth=avp_sprite_depth_r619(occlusion,use_occlusion,state->host_game_micro_optimization && !r557_for(fb));
    const int living=thermal_pixels&&avp_thermal_is_living(a);
    const double dist=living?hypot(wx,wy):0;
    const int prepared_heat=living&&state->host_game_micro_optimization;
    const AvpActorHeatR606 heat=prepared_heat?avp_actor_heat_prepare_r606(a,dist,heat_style):
        (AvpActorHeatR606){0};
    /* R390: identical V expression once per source output row rather than
     * once for each x column. If allocation fails use the exact old path. */
    double *sample_v=avp_gpu_sprite_scratch_rows(
        &state->host_aaf_sprite_scratch,(size_t)(y1-y0));
    if(sample_v)for(int y=y0;y<y1;y++)
        sample_v[y-y0]=(((double)y+0.5-oy)/sy_scale-top)/(bottom-top);
    /* R567: precompute the two clamped texels and fractional weight for
     * each output row and column. Stack-local; no cross-frame stale cache. */
    AvpSpriteAxisR567 prepared_rows[AVP_SPRITE_RGBA_ROWS_R567];
    const int prepared=state->host_game_micro_optimization &&
        (y1-y0)<=AVP_SPRITE_RGBA_ROWS_R567 &&
        avp_sprite_rgba_eligible_r567(source,plan);
    const int sparse=prepared && avp_sprite_rgba_sparse_r605(source,(unsigned)(x1-x0),(unsigned)(y1-y0));
    if(prepared)for(int y=y0;y<y1;y++){
        const double v=sample_v?sample_v[y-y0]:
            (((double)y+0.5-oy)/sy_scale-top)/(bottom-top);
        prepared_rows[y-y0]=avp_sprite_axis_r567(v,(unsigned)source->height);
    }
#if defined(__linux__) && defined(__x86_64__)
    /* R635: for large prepared RGBA sprites, traverse destination rows so
     * color, depth and thermal writes use contiguous cache lines. Each pixel
     * belongs to exactly one column; actor ordering remains unchanged. */
    if(prepared && !r557_for(fb) && (!use_occlusion || direct_depth) && (x1-x0)<=2048 && (x1-x0)>=256 && (y1-y0)>=256 &&
       (uint64_t)(x1-x0)*(unsigned)(y1-y0)>=307200u){
        AvpSpriteAxisR567 axes[2048];
        int columns[2048];unsigned count=0;
        for(int x=x0;x<x1;x++){
            if(zbuf&&forward>=zbuf[x])continue;
            double u=(((double)x+0.5-cx)/sx_scale-left)/(right-left);
            if(ch.mirror)u=1.0-u;
            columns[count]=x;axes[count++]=avp_sprite_axis_r567(u,(unsigned)source->width);
        }
        AvpSpriteRowsR635 pass={fb,source,axes,prepared_rows,columns,count,y0,sparse,living,
            direct_depth,(float)forward,thermal_pixels,heat};
        /* Every actor remains ordered: dispatch is synchronous and each row
         * writes disjoint RGB and thermal pixels. No worker reads game state. */
        avp_raster_spans(avp_sprite_rows_r635,&pass,(unsigned)(y1-y0),count*(unsigned)(y1-y0));
        return 1;
    }
#endif
    for(int x=x0;x<x1;x++){
        if(zbuf&&forward>=zbuf[x])continue;
        double u=(((double)x+0.5-cx)/sx_scale-left)/(right-left);
        if(ch.mirror)u=1.0-u;
        AvpSpriteAxisR567 prepared_x={0,0,0.0};
        if(prepared)prepared_x=avp_sprite_axis_r567(u,(unsigned)source->width);
        for(int y=y0;y<y1;y++){
            if(avp_sprite_blocked_r619(direct_depth,occlusion,use_occlusion,fb->width,x,y,(float)forward))continue;
            const double v=sample_v?sample_v[y-y0]:
                (((double)y+0.5-oy)/sy_scale-top)/(bottom-top);
            unsigned alpha=0;
            const u32 c=prepared ? (sparse ? avp_sprite_rgba_sample_r605(source,prepared_x,prepared_rows[y-y0],&alpha) :
                avp_sprite_rgba_sample_r567(source,prepared_x,prepared_rows[y-y0],&alpha)) :
                avp_filter_sample_prepared(source,mips,u,v,plan,0,0,k_cry_rgb,&alpha);
            if(!alpha)continue;
            size_t at=(size_t)y*fb->width+(unsigned)x;
            fb->pixels[at]=alpha==255u?c:prepared ?
                avp_hires_alpha_blend_r604(fb->pixels[at],c,alpha) :
                avp_gpu_hires_alpha_blend(fb->pixels[at],c,alpha);
            if(thermal_pixels)thermal_pixels[at]=living&&alpha>=128u?avp_thermal_record(
                prepared_heat?avp_actor_heat_sample_r606(heat,c):
                ((heat_style==AVP_VISION_ENHANCED_THERMAL||
                   heat_style==AVP_VISION_ENHANCED_INFRARED)?
                   avp_thermal_heat_intensity(a,dist,c):avp_thermal_intensity(a,dist,c)),c):0u;
        }
    }
    return 1;
}

/* R308: decode exactly one requested original AAF frame into a transient
 * covered image for source-space sampling. Empty AAF columns and cry==0
 * remain transparent, rather than blurring arbitrary framebuffer contents.
 * The unchanged column raster below is used for every disabled target. */
#if defined(__linux__) && defined(__x86_64__)
typedef struct AvpAafRowsR636 {
    AvpJaguarFramebuffer *fb;
    const AvpGpuRgbImage *sprite;
    AvpFilterPlan plan;
    const double *u,*v;
    const int *columns;
    unsigned count;
    int y0,living;
    const float *depth;
    float forward;
    u32 *thermal;
    AvpActorHeatR606 heat;
} AvpAafRowsR636;
static void avp_aaf_rows_r636(void *arg,unsigned first,unsigned last)
{
    const AvpAafRowsR636 *p=arg;
    for(unsigned j=first;j<last;j++){
        const size_t row=(size_t)(p->y0+(int)j)*p->fb->width;
        for(unsigned i=0;i<p->count;i++){
            const size_t at=row+(unsigned)p->columns[i];
            if(p->depth){const float d=p->depth[at];if(d!=FLT_MAX && p->forward>=d)continue;}
            unsigned alpha=255u;
            const u32 c=avp_filter_sample_prepared(p->sprite,NULL,p->u[i],p->v[j],p->plan,0,0,k_cry_rgb,&alpha);
            if(!alpha)continue;
            p->fb->pixels[at]=alpha==255u?c:avp_gpu_hires_alpha_blend(p->fb->pixels[at],c,alpha);
            if(p->thermal)p->thermal[at]=p->living&&alpha>=128u?
                avp_thermal_record(avp_actor_heat_sample_r606(p->heat,c),c):0u;
        }
    }
}
#endif
static int draw_amp_sprite_filtered_r797(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const AvpAmp *a,PcSpriteChoice ch,double px,double py,double fx,double fy,
    double rx,double ry,double focal,const double *zbuf,
    const AvpMaze2Occlusion *occlusion,u32 *thermal_pixels,unsigned heat_style,AvpActorCaptureR793 *capture)
{
    const u8 *d=state->aaf[ch.aaf];
    size_t n=state->aaf_size[ch.aaf];
    if(n<4)return 0;
    unsigned frames=pc_be16(d);
    if(!frames||4u+(size_t)frames*4u>n)return 0;
    unsigned fi=(unsigned)a->animframe%frames;
    size_t fo=pc_be32(d+4u+(size_t)fi*4u);
    if(fo+2u>n)return 0;
    int left=(int)(int8_t)d[fo],right=(int)(int8_t)d[fo+1u];
    if(right<=left)return 0;
    unsigned cols=(unsigned)(right-left);
    size_t table=fo+2u;
    if(table+(size_t)cols*2u>n)return 0;
    /* R389: visibility is independent of the decoded AAF pixels. Reject
     * actors behind the camera/outside the draw limit before decoding and
     * allocating their whole source image on every presentation frame. */
    double wx=(double)a->xpos/65536.0-px,wy=(double)a->ypos/65536.0-py;
    double forward=wx*fx+wy*fy;
    if(forward<=0.04||forward>=avp_host_ray_limit(state->host_extend_draw_distance))
        return 1;
    double side=wx*rx+wy*ry;
    double cx=(double)fb->width*0.5+
        (side/forward-state->host_stereo_projection_shift)*focal;
    double sx_scale,sy_scale;
    avp_gpu_sprite_viewport_scale(fb->width,fb->height,focal,forward,sprite_rescale,
                                  &sx_scale,&sy_scale);
    if(sx_scale<0.03||sy_scale<0.03)return 1;
    int x0=(int)floor(cx+left*sx_scale),x1=(int)ceil(cx+right*sx_scale);
    if(!avp_gpu_sprite_clip_span(&x0,&x1,(int)fb->width))return 1;
    int top=128,bottom=-128;
    size_t frame_end=table+(size_t)cols*2u;
    for(unsigned ci=0;ci<cols;ci++){
        size_t rel=pc_be16(d+table+(size_t)ci*2u),co=fo+rel;
        if(!avp_gpu_aaf_column_offset_valid(rel,cols)||co+2u>n)continue;
        int a0=(int)(int8_t)d[co],a1=(int)(int8_t)d[co+1u];
        if(a1<=a0||co+2u+(size_t)(a1-a0)*2u>n)continue;
        const size_t end=co+2u+(size_t)(a1-a0)*2u;
        if(end>frame_end)frame_end=end;
        if(a0<top)top=a0;
        if(a1>bottom)bottom=a1;
    }
    if(top>=bottom||bottom-top>256)return 0;
    unsigned height=(unsigned)(bottom-top);
    size_t pixels=(size_t)cols*height;
    if(!pixels||pixels>256u*256u)return 0;
    const double origin_y=(double)fb->height*0.5+(double)a->yoffset*sy_scale;
    int y0=(int)floor(origin_y+top*sy_scale),y1=(int)ceil(origin_y+bottom*sy_scale);
    if(!avp_gpu_sprite_clip_span(&y0,&y1,(int)fb->height))return 1;
    /* R389: each viewport owns its filtered AAF decode buffers. Retain
     * their capacity across actors/frames; clear exactly as the three old
     * calloc() calls did before filling the currently selected frame. */
    AvpGpuSpriteScratch *scratch=&state->host_aaf_sprite_scratch;
    /* Cache only large mipmapped source frames. The exact byte comparison
     * includes every valid column, even if its payload aliases another. */
    const int cache_enabled=state->host_game_micro_optimization &&
        state->host_filter_mode==AVP_TEXFILTER_NEAREST_MIP &&
        k_cry_rgb_ready && pixels>=2048u && frame_end-fo<=AVP_AAF_CACHE_MAX_SOURCE;
    /* Invalid columns might become valid if the asset grows. Include the
     * sheet length in the key as well as the complete accepted frame bytes. */
    const int hit=cache_enabled && avp_gpu_sprite_cache_hit(scratch,d+fo,
        frame_end-fo,n,(unsigned)ch.mirror,state->qconv,state->qconv_size);
    const int admit=cache_enabled && avp_gpu_sprite_cache_admit(scratch,d+fo,
        frame_end-fo,n,(unsigned)ch.mirror);
    if(!cache_enabled)scratch->candidate_span=0;
    if(!hit && !avp_gpu_sprite_scratch_prepare(scratch,pixels))
        return 0;
    AvpGpuRgbImage sprite={0};
    sprite.width=(int)cols;sprite.height=(int)height;
    sprite.rgb=state->host_aaf_sprite_scratch.rgb;
    sprite.cry16=state->host_aaf_sprite_scratch.cry16;
    sprite.alpha=state->host_aaf_sprite_scratch.alpha;
    if(!hit)for(unsigned ci=0;ci<cols;ci++){
        unsigned sci=ch.mirror?cols-1u-ci:ci;
        size_t rel=pc_be16(d+table+(size_t)sci*2u),co=fo+rel;
        if(!avp_gpu_aaf_column_offset_valid(rel,cols)||co+2u>n)continue;
        int a0=(int)(int8_t)d[co],a1=(int)(int8_t)d[co+1u];
        if(a1<=a0||co+2u+(size_t)(a1-a0)*2u>n)continue;
        for(int row=a0;row<a1;row++){
            u16 cry=pc_be16(d+co+2u+(size_t)(row-a0)*2u);
            if(!cry)continue;
            size_t offset=(size_t)(row-top)*cols+ci;
            u8 *rgb8=sprite.rgb+offset*3u;
            uint32_t c=k_cry_rgb[cry];
            rgb8[0]=(u8)(c>>16u);rgb8[1]=(u8)(c>>8u);rgb8[2]=(u8)c;
            sprite.cry16[offset]=cry;sprite.alpha[offset]=255u;
        }
    }
    AvpFilterImage *mips=&state->host_aaf_sprite_scratch.mip_chain;
    if(state->host_filter_mode==AVP_TEXFILTER_NEAREST_MIP){
        if(!hit){
            (void)avp_filter_image_rebuild(mips,&sprite,state->qconv,state->qconv_size);
            if(admit)avp_gpu_sprite_cache_store(scratch,d+fo,frame_end-fo,n,
                (unsigned)ch.mirror,state->qconv,state->qconv_size);
        }else mips->source=&sprite;
    }
    AvpFilterDerivatives dd={1.0/((double)cols*sx_scale),0.0,0.0,
                             1.0/((double)height*sy_scale)};
    /* R310: the source dimensions and projected size are constant over this
     * AAF sprite. Resolve the exact same mip/filter plan once per sprite,
     * never once per destination pixel. In crowded MP this avoids thousands
     * of repeated hypot/log2 evaluations for each sprite. */
    const AvpFilterPlan sprite_plan=avp_filter_plan(&sprite,
        (state->host_filter_mode==AVP_TEXFILTER_NEAREST_MIP && mips->levels)?mips:NULL,dd,state->host_filter_mode,0u);
    if(capture){
        if((state->host_filter_mode!=AVP_TEXFILTER_BILINEAR&&state->host_filter_mode!=AVP_TEXFILTER_NEAREST_MIP)||
           !avp_capture_actor_mip_r800(capture,x0,x1,y0,y1,&sprite,mips,sprite_plan,left,right,top,bottom,
               cx,origin_y,sx_scale,sy_scale,forward,0))capture->failed=1;
        return 1;
    }
    const int use_occlusion=occlusion&&occlusion->depth&&
        occlusion->width==fb->width&&occlusion->height==fb->height;
    const int living=thermal_pixels&&avp_thermal_is_living(a);
    const double dist=living?hypot(wx,wy):0.0;
    const int prepared_heat=living&&state->host_game_micro_optimization;
    const AvpActorHeatR606 heat=prepared_heat?avp_actor_heat_prepare_r606(a,dist,heat_style):
        (AvpActorHeatR606){0};
    double *sample_v=avp_gpu_sprite_scratch_rows(
        &state->host_aaf_sprite_scratch,(size_t)(y1-y0));
    if(sample_v)for(int y=y0;y<y1;y++)
        sample_v[y-y0]=(((double)y+0.5-origin_y)/sy_scale-(double)top)/(double)height;
#if defined(__linux__) && defined(__x86_64__)
    /* R636: original AAF filtering retains the exact sampler. Scratch
     * storage stays read-only until the synchronous dispatch returns. */
    const uint64_t projected_area=(uint64_t)(x1-x0)*(unsigned)(y1-y0);
    const int large_rows=(x1-x0)>=256 && (y1-y0)>=256 && projected_area>=307200u;
    const int prepared_rows_r637=k_cry_rgb_ready && sprite_plan.level==0u && sprite_plan.taps==1u &&
        sprite_plan.bilinear && (x1-x0)>=64 && (y1-y0)>=64 &&
        (y1-y0)<=AVP_SPRITE_RGBA_ROWS_R567 && projected_area>=16384u;
    if(state->host_game_micro_optimization && !r557_for(fb) && sample_v &&
       state->host_filter_mode==AVP_TEXFILTER_BILINEAR && (x1-x0)<=2048 &&
       (large_rows || prepared_rows_r637)){
        const float *depth=avp_sprite_depth_r619(occlusion,use_occlusion,1);
        if(!use_occlusion || depth){
            double us[2048];int columns[2048];unsigned count=0;
            for(int x=x0;x<x1;x++){
                if(zbuf&&forward>=zbuf[x])continue;
                columns[count]=x;
                us[count++]=(((double)x+0.5-cx)/sx_scale-(double)left)/(double)cols;
            }
            /* R637: decoded straight RGB is the same immutable CRY lookup
             * used by shade-zero bilinear filtering. Transparent texels
             * contribute zero. Reuse exact prepared axes and RGB worker. */
            if(prepared_rows_r637){
                AvpSpriteAxisR567 axes[2048],rows[AVP_SPRITE_RGBA_ROWS_R567];
                for(unsigned i=0;i<count;i++)axes[i]=avp_sprite_axis_r567(us[i],cols);
                for(int y=y0;y<y1;y++)rows[y-y0]=avp_sprite_axis_r567(sample_v[y-y0],height);
                const int sparse=avp_sprite_rgba_sparse_r605(&sprite,(unsigned)(x1-x0),(unsigned)(y1-y0));
                AvpSpriteRowsR635 prepared={fb,&sprite,axes,rows,columns,count,y0,sparse,living,
                    depth,(float)forward,thermal_pixels,heat};
                avp_raster_spans(avp_sprite_rows_r635,&prepared,(unsigned)(y1-y0),count*(unsigned)(y1-y0));
                mips->source=NULL;
                return 1;
            }
            AvpAafRowsR636 pass={fb,&sprite,sprite_plan,us,sample_v,columns,count,y0,living,
                depth,(float)forward,thermal_pixels,heat};
            avp_raster_spans(avp_aaf_rows_r636,&pass,(unsigned)(y1-y0),count*(unsigned)(y1-y0));
            mips->source=NULL;
            return 1;
        }
    }
#endif
    for(int x=x0;x<x1;x++){
        if(zbuf&&forward>=zbuf[x])continue;
        double u=(((double)x+0.5-cx)/sx_scale-(double)left)/(double)cols;
        for(int y=y0;y<y1;y++){
            if(use_occlusion&&avp_gpu_maze2_occlusion_blocks(occlusion,x,y,(float)forward))continue;
            double v=sample_v?sample_v[y-y0]:
                (((double)y+0.5-origin_y)/sy_scale-(double)top)/(double)height;
            unsigned alpha=255u;
            uint32_t c=avp_filter_sample_prepared(&sprite,
                (state->host_filter_mode==AVP_TEXFILTER_NEAREST_MIP && mips->levels)?mips:NULL,
                u,v,sprite_plan,0,0,k_cry_rgb,&alpha);
            if(!alpha)continue;
            size_t at=(size_t)y*fb->width+(unsigned)x;
            fb->pixels[at]=alpha==255u?c:avp_gpu_hires_alpha_blend(fb->pixels[at],c,alpha);
            if(thermal_pixels){
                thermal_pixels[at]=living&&alpha>=128u?avp_thermal_record(
                    prepared_heat?avp_actor_heat_sample_r606(heat,c):
                    ((heat_style==AVP_VISION_ENHANCED_THERMAL||
                      heat_style==AVP_VISION_ENHANCED_INFRARED)?
                    avp_thermal_heat_intensity(a,dist,c):avp_thermal_intensity(a,dist,c)),c):0u;
            }
        }
    }
    /* Mip level zero borrows sprite (a stack-local descriptor), not its
     * storage. Never retain a dangling descriptor between sprite draws. */
    mips->source=NULL;
    return 1;
}

/* Preserve the original internal software-only entry points for standalone
 * renderer regressions that include this translation unit. */
static inline int draw_amp_sprite_replacement(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const AvpAmp *a,PcSpriteChoice ch,const AvpGpuRgbImage *source,
    double px,double py,double fx,double fy,double rx,double ry,double focal,
    const double *zbuf,const AvpMaze2Occlusion *occlusion,
    u32 *thermal_pixels,unsigned heat_style,unsigned target){
    return draw_amp_sprite_replacement_r797(state,fb,a,ch,source,px,py,fx,fy,rx,ry,focal,
        zbuf,occlusion,thermal_pixels,heat_style,target,NULL);
}
static inline int draw_amp_sprite_filtered(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const AvpAmp *a,PcSpriteChoice ch,double px,double py,double fx,double fy,
    double rx,double ry,double focal,const double *zbuf,
    const AvpMaze2Occlusion *occlusion,u32 *thermal_pixels,unsigned heat_style){
    return draw_amp_sprite_filtered_r797(state,fb,a,ch,px,py,fx,fy,rx,ry,focal,
        zbuf,occlusion,thermal_pixels,heat_style,NULL);
}

static void draw_amp_sprite_capture_r793(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,const AvpAmp *a,double px,double py,double fx,double fy,double rx,double ry,double focal,const double *zbuf,const AvpMaze2Occlusion *occlusion,u32 *thermal_pixels,unsigned heat_style,AvpActorCaptureR793 *capture)
{
    PcSpriteChoice ch=sprite_choice(a,px,py); const u8 *d,*fr; size_t n,fo,coltab; unsigned frames,fi,ncols,ci; int left,right,use_occlusion; double wx,wy,forward,side,cx,scale_x,scale_y;
    if(ch.aaf<0||ch.aaf>=63||!state->aaf[ch.aaf])return;
    {
        const unsigned enemy=(a->creature==AC_ALIEN||a->creature==AC_PREDATOR||
            a->creature==AC_HUMAN||a->creature==AC_EGG||a->creature==AC_FACEHUG||
            a->creature==AC_ACRAWL||a->creature==AC_AQUEEN);
        const unsigned frame=state->aaf_size[ch.aaf]>=4u && pc_be16(state->aaf[ch.aaf])?
            (unsigned)a->animframe%pc_be16(state->aaf[ch.aaf]):0u;
        const AvpGpuRgbImage *rep=host_sprite_image(state,(int)enemy,(unsigned)ch.aaf,frame);
        if(capture&&rep&&!capture->image){capture->failed=1;return;}
        if(rep){
            const unsigned target=enemy?AVP_FILTER_ENEMIES:AVP_FILTER_PROPS;
            const int drawn=capture?
                draw_amp_sprite_replacement_r797(state,fb,a,ch,rep,px,py,fx,fy,rx,ry,
                    focal,zbuf,occlusion,thermal_pixels,heat_style,target,capture):
                draw_amp_sprite_replacement(state,fb,a,ch,rep,px,py,fx,fy,rx,ry,
                    focal,zbuf,occlusion,thermal_pixels,heat_style,target);
            if(drawn)return;
        }
    }
    if(state->host_filter_mode){
        const unsigned enemy=(a->creature==AC_ALIEN||a->creature==AC_PREDATOR||
            a->creature==AC_HUMAN||a->creature==AC_EGG||a->creature==AC_FACEHUG||
            a->creature==AC_ACRAWL||a->creature==AC_AQUEEN);
        const unsigned target=enemy?AVP_FILTER_ENEMIES:AVP_FILTER_PROPS;
        if(capture&&(state->host_filter_mask&(1u<<target))&&(!capture->image||(state->host_filter_mode!=AVP_TEXFILTER_BILINEAR&&state->host_filter_mode!=AVP_TEXFILTER_NEAREST_MIP))){capture->failed=1;return;}
        if(state->host_filter_mask&(1u<<target)){
            const int drawn=capture?
                draw_amp_sprite_filtered_r797(state,fb,a,ch,px,py,fx,fy,rx,ry,focal,
                    zbuf,occlusion,thermal_pixels,heat_style,capture):
                draw_amp_sprite_filtered(state,fb,a,ch,px,py,fx,fy,rx,ry,focal,
                    zbuf,occlusion,thermal_pixels,heat_style);
            if(drawn)return;
        }
    }
    d=state->aaf[ch.aaf];n=state->aaf_size[ch.aaf];if(n<4)return;frames=pc_be16(d);if(!frames||4u+(size_t)frames*4u>n)return;
    fi=(unsigned)a->animframe%frames;fo=pc_be32(d+4u+(size_t)fi*4u);if(fo+2u>n)return;fr=d+fo;left=(int)(int8_t)fr[0];right=(int)(int8_t)fr[1];if(right<left)return;ncols=(unsigned)(right-left);coltab=fo+2u;if(coltab+(size_t)ncols*2u>n)return;
    wx=(double)a->xpos/65536.0-px;wy=(double)a->ypos/65536.0-py;forward=wx*fx+wy*fy;if(forward<=0.04||forward>=avp_host_ray_limit(state ? state->host_extend_draw_distance : 0))return;side=wx*rx+wy*ry;cx=(double)fb->width*0.5+(side/forward-(state?state->host_stereo_projection_shift:0.0))*focal;
    avp_gpu_sprite_viewport_scale(fb->width,fb->height,focal,forward,sprite_rescale,
                                  &scale_x,&scale_y);
    if(scale_x<0.03||scale_y<0.03)return;
    use_occlusion=occlusion&&occlusion->depth&&occlusion->width==fb->width&&occlusion->height==fb->height;
    const float *direct_depth=avp_sprite_depth_r619(occlusion,use_occlusion,state->host_game_micro_optimization && !r557_for(fb));
    /* The same original sprite visibility, clipping and depth logic decides
     * which heat texels can actually be seen. Other actors/props overwrite
     * older coverage as the existing far-to-near layer is drawn. */
    AvpNativeCrySurface *native=r557_for(fb);
    const int living=thermal_pixels && avp_thermal_is_living(a);
    const double heat_distance=living?hypot(wx,wy):0.0;
    /* Sample exactly one source AAF texel at each destination pixel centre.
     * The old source-texel rectangles overlap not only when minified but also
     * with NON-INTEGER magnification.  A transparent texel cannot overwrite
     * the adjacent opaque texel's overshoot, leaving the impact/napalm fringe
     * streaks seen at close range.  Use the same inverse-projection sampling
     * for all positive scales (with the original zero-color transparency). */
    /* R572: all AAF columns share one vertical projection.  Signed source
     * rows have a bounded domain, so compute their exact destination spans
     * lazily once per sprite draw, including empty/clipped spans. */
    const int reuse_rows=state->host_game_micro_optimization && ncols>=4u;
    struct { int first,last; } row_span_r572[256];
    unsigned char row_ready_r572[256];
    if(reuse_rows)memset(row_ready_r572,0,sizeof(row_ready_r572));
    for(ci=0;ci<ncols;ci++){
        unsigned sci=ch.mirror?(ncols-1u-ci):ci;size_t rel=pc_be16(d+coltab+(size_t)sci*2u),co=fo+rel;int top,bottom,npix,syi,x0,x1,sx;
        /* AAF column offsets are frame-relative.  Zero marks an EMPTY
         * column, not a reference back to the frame header.  The latter
         * interpretation renders the column-offset table as CRY16 pixels:
         * the original cartridge contains zero offsets in, among others,
         * the impact puff (AAF 47 frame 3) and flame (AAF 39 frame 5).
         * Never convert those metadata words to blue/purple pixels. */
        if(!avp_gpu_aaf_column_offset_valid(rel,ncols)||co+2u>n)continue;
        top=(int)(int8_t)d[co];bottom=(int)(int8_t)d[co+1u];npix=bottom-top;
        if(npix<=0||co+2u+(size_t)npix*2u>n)continue;
        x0=(int)floor(cx+((double)left+(double)ci)*scale_x);x1=(int)ceil(cx+((double)left+(double)ci+1.0)*scale_x);if(x1<=x0)x1=x0+1;
        if(!avp_gpu_sprite_clip_span(&x0,&x1,(int)fb->width))continue;
        if(capture){
            /* Exact inverse X ownership, same as the native raster below.
             * The GPU computes inverse Y and samples the original CRY column. */
            while(x0<x1&&avp_gpu_sprite_sample_coord(x0,cx,scale_x)!=(int)left+(int)ci)++x0;
            while(x1>x0&&avp_gpu_sprite_sample_coord(x1-1,cx,scale_x)!=(int)left+(int)ci)--x1;
            if(x0>=x1)continue;
            const double origin=(double)fb->height*0.5+(double)a->yoffset*scale_y;
            int y0=(int)floor((double)fb->height*0.5+((double)top+(double)a->yoffset)*scale_y);
            int y1=(int)ceil((double)fb->height*0.5+((double)bottom+(double)a->yoffset)*scale_y);
            if(!avp_gpu_sprite_clip_span(&y0,&y1,(int)fb->height))continue;
            if(!capture->emit(capture->opaque,x0,x1,y0,y1,top,(unsigned)npix,d+co+2u,origin,scale_y,forward)){
                capture->failed=1;return;
            }
            continue;
        }

        /* A single AAF source column projects to many host screen columns at
         * high resolutions. Its vertical spans and decoded CRY colors do not
         * depend on destination X. Compute these once for this column, while
         * leaving the original visibility/depth tests inside the pixel loop. */
        /* The inverse nearest-neighbour Y sample depends on this source row,
         * not on the destination X column. Its floor(affine Y) mapping is
         * monotonic for positive scale, so matching Y pixels form a single
         * contiguous interval. Trim that interval once per source column,
         * preserving the exact pixel-centre rule and paint order. */
        const double sample_y_origin=(double)fb->height*0.5+(double)a->yoffset*scale_y;
        struct { int y0,y1; u32 color,heat; u16 cry; int active; } source_rows[256];
        for(syi=0;syi<npix;syi++){
            int y0,y1;
            const int row=top+syi;
            const unsigned slot=(unsigned)(row+128);
            u16 cry=pc_be16(d+co+2u+(size_t)syi*2u);
            source_rows[syi].active=0;
            if(cry==0)continue;
            if(reuse_rows && row_ready_r572[slot]){
                y0=row_span_r572[slot].first;
                y1=row_span_r572[slot].last;
            }else{
                y0=(int)floor((double)fb->height*0.5+((double)top+(double)syi+(double)a->yoffset)*scale_y);
                y1=(int)ceil((double)fb->height*0.5+((double)top+(double)syi+1.0+(double)a->yoffset)*scale_y);
                if(y1<=y0)y1=y0+1;
                if(!avp_gpu_sprite_clip_span(&y0,&y1,(int)fb->height))y1=y0;
                while(y0<y1 && avp_gpu_sprite_sample_coord(y0,sample_y_origin,scale_y)!=row)++y0;
                while(y1>y0 && avp_gpu_sprite_sample_coord(y1-1,sample_y_origin,scale_y)!=row)--y1;
                if(reuse_rows){
                    row_span_r572[slot].first=y0;
                    row_span_r572[slot].last=y1;
                    row_ready_r572[slot]=1;
                }
            }
            if(y0>=y1)continue;
            source_rows[syi].y0=y0;
            source_rows[syi].y1=y1;
            if(state->host_game_micro_optimization && k_cry_rgb_ready)
                source_rows[syi].color=k_cry_rgb[cry];
            else{
                u8 rr,gg,bb;
                avp_jaguar_cry16_to_rgb(cry,&rr,&gg,&bb);
                source_rows[syi].color=rgb(rr,gg,bb);
            }
            source_rows[syi].cry=cry;
            source_rows[syi].heat=living ? avp_thermal_record(
                ((heat_style==AVP_VISION_ENHANCED_THERMAL ||
                  heat_style==AVP_VISION_ENHANCED_INFRARED) ?
                 avp_thermal_heat_intensity(a,heat_distance,source_rows[syi].color) :
                 avp_thermal_intensity(a,heat_distance,source_rows[syi].color)),
                source_rows[syi].color) : 0u;
            source_rows[syi].active=1;
        }
#if defined(__linux__) || (defined(__clang__) && !defined(_WIN32)) || defined(AVP_R434_TEST_SPRITE_SPANS)
        /* R434: group the same visible source-column samples into contiguous
         * runs and paint row-major. Keep the thermal path and small spans on
         * the original loop. X ownership is still tested with the exact
         * inverse projection, and the wall column test is unchanged. */
        if(!native && state->host_game_micro_optimization && !thermal_pixels && x1-x0>=4){
            sx=x0;
            while(sx<x1){
                while(sx<x1 && (avp_gpu_sprite_sample_coord(sx,cx,scale_x)!=(int)left+(int)ci ||
                    (zbuf&&forward>=zbuf[sx])))++sx;
                int start=sx;
                while(sx<x1 && avp_gpu_sprite_sample_coord(sx,cx,scale_x)==(int)left+(int)ci &&
                    !(zbuf&&forward>=zbuf[sx]))++sx;
                if(start==sx)continue;
                for(syi=0;syi<npix;syi++)if(source_rows[syi].active)
                    avp_micro_sprite_span(fb->pixels,use_occlusion?occlusion->depth:NULL,
                        fb->width,start,sx,source_rows[syi].y0,source_rows[syi].y1,
                        source_rows[syi].color,(float)forward);
            }
            continue;
        }
#endif
        for(sx=x0;sx<x1;sx++){
            if(avp_gpu_sprite_sample_coord(sx,cx,scale_x)!=(int)left+(int)ci)continue;
            /* A closed, full-height boundary terminates the ray even when
               the pixel-wise window occlusion mask is available.  The old
               either/or check skipped the solid-boundary depth test whenever
               that mask was allocated, letting parts of distant AMPs appear
               past an occluding wall (notably outside its projected span).
               A framed opening remains traversable: cast_ray_hit only puts
               the next opaque hit into zbuf, while the mask clips the frame. */
            if(zbuf&&forward>=zbuf[sx])continue;
            for(syi=0;syi<npix;syi++){
                int yy;
                if(!source_rows[syi].active)continue;
                for(yy=source_rows[syi].y0;yy<source_rows[syi].y1;yy++){
                    if(avp_sprite_blocked_r619(direct_depth,occlusion,use_occlusion,fb->width,sx,yy,(float)forward))continue;
                    const size_t at=(size_t)yy*fb->width+(unsigned)sx;
                    if(native)avp_r558_store_covered(native,at,source_rows[syi].cry,k_cry_rgb);
                    else fb->pixels[at]=source_rows[syi].color;
                    if(thermal_pixels)thermal_pixels[at]=source_rows[syi].heat;
                }
            }
        }
    }
}

/* Preserve the Software entry point and its focused sprite regressions. */
static void draw_amp_sprite(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,const AvpAmp *a,double px,double py,double fx,double fy,double rx,double ry,double focal,const double *zbuf,const AvpMaze2Occlusion *occlusion,u32 *thermal_pixels,unsigned heat_style)
{
    draw_amp_sprite_capture_r793(state,fb,a,px,py,fx,fy,rx,ry,focal,zbuf,occlusion,thermal_pixels,heat_style,NULL);
}

static void draw_amp_layer(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,double px,double py,double fx,double fy,double rx,double ry,double focal,const double *zbuf,const AvpMaze2Occlusion *occlusion,int smooth_presentation,u32 *thermal_pixels,unsigned heat_style,AvpActorCaptureR793 *capture)
{
    unsigned i, count=0;
    double dist[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
    unsigned order[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
    /* R526: remove only actors whose exact rendered position would fail
     * the existing forward-depth test. Sorting still uses the live (not
     * interpolated) squared distance and original slot order. A non-finite
     * camera can produce NaN sort barriers; keep the original path there. */
    const int interpolate=smooth_presentation&&state->have_prev_sim;
#if (defined(__linux__) && defined(__clang__)) || defined(AVP_R526_TEST_CULL)
    const int cull=state->host_game_micro_optimization &&
        isfinite(px)&&isfinite(py)&&isfinite(fx)&&isfinite(fy)&&
        (!interpolate||isfinite(state->render_alpha));
#else
    /* GCC's integrated layer timings were mixed; keep its existing path. */
    const int cull=0;
#endif
    const double limit=avp_host_ray_limit(state->host_extend_draw_distance);
    s32 render_x[AVP_NUM_AMPS],render_y[AVP_NUM_AMPS];
    u8 render_interpolated[AVP_NUM_AMPS];
    for(i=0;i<AVP_NUM_AMPS;i++)if(level1amps[i].mode||level1amps[i].host_static){
        double dx=(double)level1amps[i].xpos/65536.0-px;
        double dy=(double)level1amps[i].ypos/65536.0-py;
        if(cull){
            const AvpAmp *a=&level1amps[i];
            if(a->animseq==AS_HIDDEN)continue;
            s32 x=a->xpos,y=a->ypos;
            const int ip=interpolate&&state->amp_prev_generation[i]==avp_amp_slot_generation(i);
            if(ip){
                avp_r571_actor_xy(state->amp_prev_x[i],state->amp_prev_y[i],
                    &x,&y,state->render_alpha,state->host_game_micro_optimization);
            }
            const double wx=(double)x/65536.0-px,wy=(double)y/65536.0-py;
            const double forward=wx*fx+wy*fy;
            if(forward<=0.04||forward>=limit)continue;
            render_x[i]=x;render_y[i]=y;render_interpolated[i]=(u8)ip;
        }
        dist[count]=dx*dx+dy*dy;order[count++]=i;
    }
    /* Same distance sort as native AMP sprites: a nearby player must not
     * draw through a nearer enemy, or behind a farther enemy. */
    for(i=0;i<state->other_player_count&&i<AVP_GPU_OTHER_PLAYERS_MAX;i++){
        const AvpGpuOtherPlayer *a=&state->other_players[i];
        double dx=(double)a->x/65536.0-px,dy=(double)a->y/65536.0-py;
        if(cull){
            const double forward=dx*fx+dy*fy;
            if(a->animation==AS_HIDDEN||forward<=0.04||forward>=limit)continue;
        }
        dist[count]=dx*dx+dy*dy;order[count++]=AVP_NUM_AMPS+i;
    }
    if(state->host_game_micro_optimization && count>=128u){
        double tmp_dist[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
        unsigned tmp_order[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
        avp_sprite_order_hybrid(dist,order,tmp_dist,tmp_order,count);
    }else avp_sprite_order_insertion(dist,order,count);
    for(i=0;i<count;i++){
        unsigned oi=order[i];AvpAmp t;
        if(oi>=AVP_NUM_AMPS){
            const AvpGpuOtherPlayer *p=&state->other_players[oi-AVP_NUM_AMPS];
            memset(&t,0,sizeof(t));
            t.xpos=p->x;t.ypos=p->y;t.angle=p->angle;
            t.creature=p->creature;t.animseq=p->animation;t.animframe=p->frame;
            /* Host-only sprite proxy: this flag never makes a gameplay AMP
             * or mutates the shared collision/AI grid. */
            t.flags=(u16)(1u<<AMP_PLAYER);
            if(t.creature==AC_HUMAN && t.animseq==AS_WALK)
                t.animframe=0;
            if(t.creature==AC_PREDATOR && t.animseq==AS_STAND)
                t.animframe=0;
        }else{
            t=level1amps[oi];
            const int ip=cull?render_interpolated[oi]:
                (interpolate&&state->amp_prev_generation[oi]==avp_amp_slot_generation(oi));
            if(cull){t.xpos=render_x[oi];t.ypos=render_y[oi];}
            if(ip){
                double a=state->render_alpha;
                if(!cull){
                    avp_r571_actor_xy(state->amp_prev_x[oi],state->amp_prev_y[oi],
                        &t.xpos,&t.ypos,a,state->host_game_micro_optimization);
                }
                {u16 pa=state->amp_prev_angle[oi],ca=t.angle;
                 s16 da=(s16)(ca-pa);
                 if(da<=0x3000&&da>=-0x3000)t.angle=(u16)(pa+(s16)((double)da*a));}
            }
        }
        if(capture&&capture->heat){
            const AvpActorHeatR606 h=avp_actor_heat_prepare_r606(&t,
                hypot((double)t.xpos/65536.0-px,(double)t.ypos/65536.0-py),heat_style);
            capture->heat(capture->opaque,h.temperature,h.transmission,h.cinematic);
        }
        if(capture)draw_amp_sprite_capture_r793(state,fb,&t,px,py,fx,fy,rx,ry,focal,zbuf,occlusion,thermal_pixels,heat_style,capture);
        else draw_amp_sprite(state,fb,&t,px,py,fx,fy,rx,ry,focal,zbuf,occlusion,thermal_pixels,heat_style);
        if(capture&&capture->failed)return;
    }
}

int avp_gpu_capture_actors_heat_r833(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,AvpDirectActorColumnR793 emit,void *opaque,AvpDirectActorImageR797 image,
    unsigned heat_style,AvpDirectActorHeatR833 heat){
    if(!state||!scene||!emit||!avp_world_scene_complete(scene)||state->computer_active||
       state->map_editor_world_only||scene->editor_world_only)return 0;
    AvpJaguarFramebuffer dimensions={0};dimensions.width=scene->width;dimensions.height=scene->height;
    AvpActorCaptureR793 capture={emit,opaque,0,image,heat};
    draw_amp_layer(state,&dimensions,scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,
        scene->right_x,scene->right_y,scene->focal,NULL,NULL,smooth_presentation,NULL,heat_style,&capture);
    return !capture.failed;
}
int avp_gpu_capture_actors_r797(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,AvpDirectActorColumnR793 emit,void *opaque,AvpDirectActorImageR797 image){
    return avp_gpu_capture_actors_heat_r833(state,scene,smooth_presentation,emit,opaque,image,0,NULL);
}
int avp_gpu_capture_actor_columns_r793(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,AvpDirectActorColumnR793 emit,void *opaque){
    return avp_gpu_capture_actors_r797(state,scene,smooth_presentation,emit,opaque,NULL);
}

static void r558_draw_fp(AvpJaguarFramebuffer *fb,const u8 *pix,size_t n,int iw,int ih,const u16 *pal,unsigned colors,int x,int y,int four,int wide){
    AvpNativeCrySurface *native=r557_for(fb);if(!native||!pix||!pal||iw<=0||ih<=0||iw>320||ih>240||colors>208u)return;
    const size_t rb=four?((size_t)iw+1u)/2u:(size_t)iw;if(rb*(size_t)ih>n)return;
    unsigned cw=wide?avp_host_wide_center_width(fb->height):fb->width;if(!cw||cw>fb->width)cw=fb->width;
    unsigned xe[321],ye[241];const int64_t left=(fb->width-cw)/2u;
    for(int i=0;i<=iw;i++)xe[i]=avp_fp_wide_clip_edge(left+avp_fp_wide_ceil_div((int64_t)(x+i)*cw,320),fb->width);
    for(int j=0;j<=ih;j++)ye[j]=avp_fp_wide_clip_edge(avp_fp_wide_ceil_div((int64_t)(y+j)*fb->height,228),fb->height);
    for(int j=0;j<ih;j++)for(int i=0;i<iw;i++){
        unsigned pi=four?((pix[(size_t)j*rb+(unsigned)i/2u]>>((i&1)?0:4))&15u):pix[(size_t)j*rb+i];
        if(!pi||pi>=colors)continue;
        for(unsigned yy=ye[j];yy<ye[j+1];yy++)for(unsigned xx=xe[i];xx<xe[i+1];xx++)avp_r558_store_covered(native,(size_t)yy*fb->width+xx,pal[pi],k_cry_rgb);
    }
}
typedef struct AvpDirectFpCaptureR794 {
    AvpJaguarFramebuffer *target;AvpDirectFpObjectR794 emit;void *opaque;int failed;AvpDirectFpImageR822 image;
} AvpDirectFpCaptureR794;
static _Thread_local AvpDirectFpCaptureR794 *direct_fp_r794;
static inline int direct_fp_object_r794(AvpJaguarFramebuffer *fb,const u8 *pix,size_t n,int iw,int ih,
    const u8 pal[208][3],unsigned colors,int x,int y,int four){
    AvpDirectFpCaptureR794 *c=direct_fp_r794;if(!c||c->target!=fb)return 0;
    if(!c->failed&&!c->emit(c->opaque,pix,n,iw,ih,pal,colors,x,y,four))c->failed=1;
    return 1;
}
static void draw_indexed_native(AvpJaguarFramebuffer*fb,const u8*pix,size_t n,int iw,int ih,const u8 pal[208][3],unsigned colors,int x,int y,const u16 *native_pal)
{
    if(direct_fp_object_r794(fb,pix,n,iw,ih,pal,colors,x,y,0))return;
    if(r557_for(fb)&&native_pal){r558_draw_fp(fb,pix,n,iw,ih,native_pal,colors,x,y,0,0);return;}
    int dx,dy;if(!pix||!pal||iw<=0||ih<=0||(size_t)iw*(size_t)ih>n)return;
    for(dy=0;dy<ih;dy++)for(dx=0;dx<iw;dx++){
        u8 pi=pix[(size_t)dy*(size_t)iw+(size_t)dx];int nx=x+dx,ny=y+dy;
        if(!pi||pi>=colors||nx<0||ny<0||nx>=320||ny>=228)continue;
        AvpNativeCrySurface *native=r557_for(fb);
        if(native && native_pal)avp_r558_store_covered(native,(size_t)ny*fb->width+(unsigned)nx,native_pal[pi],k_cry_rgb);
        else put(fb,nx,ny,rgb(pal[pi][0],pal[pi][1],pal[pi][2]));
    }
}

static void draw_indexed4_native(AvpJaguarFramebuffer*fb,const u8*pix,size_t n,int iw,int ih,const u8 pal[208][3],unsigned colors,int x,int y,const u16 *native_pal)
{
    if(direct_fp_object_r794(fb,pix,n,iw,ih,pal,colors,x,y,1))return;
    if(r557_for(fb)&&native_pal){r558_draw_fp(fb,pix,n,iw,ih,native_pal,colors,x,y,1,0);return;}
    int dx,dy;size_t rowbytes;
    if(!pix||!pal||iw<=0||ih<=0)return;
    rowbytes=((size_t)iw+1u)/2u;
    if(rowbytes*(size_t)ih>n)return;
    /* Jaguar 4-bpp phrase pixels are consumed high nibble first.  OT_USE uses
       OBJ_TRANS, so palette index 0 is transparent; its OP index selects the
       retail 208..223 CLUT range, already rebound here as a local 16-colour pal. */
    for(dy=0;dy<ih;dy++)for(dx=0;dx<iw;dx++){
        u8 b=pix[(size_t)dy*rowbytes+(size_t)dx/2u];
        u8 pi=(u8)((dx&1)?(b&0x0fu):(b>>4));
        int nx=x+dx,ny=y+dy;
        if(!pi||pi>=colors||nx<0||ny<0||nx>=320||ny>=228)continue;
        AvpNativeCrySurface *native=r557_for(fb);
        if(native && native_pal)avp_r558_store_covered(native,(size_t)ny*fb->width+(unsigned)nx,native_pal[pi],k_cry_rgb);
        else put(fb,nx,ny,rgb(pal[pi][0],pal[pi][1],pal[pi][2]));
    }
}

static const AvpGpuRgbImage *host_fp_image(const AvpAvpGpuState *state,unsigned file);
static int direct_fp_image_r822(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,unsigned file,int sw,int sh,int x,int y){
    AvpDirectFpCaptureR794 *c=direct_fp_r794;
    if(!c||c->target!=fb||!c->image)return 0;
    const AvpGpuRgbImage *im=host_fp_image(state,file);
    if(!avp_gpu_hires_fp_image_usable(im,sw,sh))return 0;
    if(!c->failed&&!c->image(c->opaque,im,sw,sh,x,y))c->failed=1;
    return 1;
}
static void draw_fp_use(AvpAvpGpuState*state,AvpJaguarFramebuffer*fb,const AvpFirstPersonOverlayState*st,int use_id)
{
    AvpFpUseOverlayDesc d;int slot,x,y;
    if(!avp_gpu_fp_use_overlay_desc(use_id,&d))return;
    slot=d.file-133;
    if(slot<0||slot>=52||!state->fp_img[slot]||state->fp_pal_valid[slot]!=16u)return;
    x=(r557_for(fb)?160:(int)(fb->width/2u))+d.x_offset+(int)(st->x>>16)+(st->swing_enabled?st->swing_x:0);
    y=(r557_for(fb)?114:(int)(fb->height/2u))+d.y_offset+(int)(st->y>>16)+(st->swing_enabled?st->swing_y:0);
    if(direct_fp_image_r822(state,fb,d.file,d.width,d.height,x,y))return;
    draw_indexed4_native(fb,state->fp_img[slot],state->fp_size[slot],d.width,d.height,state->fp_pal[slot],state->fp_pal_valid[slot],x,y,state->fp_pal_cry[slot]);
}

static void overlay_first_person(AvpAvpGpuState*state,AvpJaguarFramebuffer*fb,u64 vblank_counter,int smooth_presentation)
{
    AvpFirstPersonOverlayState st;AvpFpOverlayDesc inf;unsigned phase;int x,y,slot;
    avp_mazescrn_get_overlay_state(&st);
    /* Retail set_opic stores every weapon/use picture's authored coordinates
       relative to the screen centre. update_wep then adds the same integer
       weapon position and swing to all three OP objects. */
    avp_gpu_overlay_present_state(state,&st,smooth_presentation,player_type,cur_wepno);

    /* Source-authored first move_in pose for Marine, Alien and Predator
     * Combi-Stick. No gameplay commands are executed early. */
    if(st.intro_preview){st.x=st.intro_x;st.y=st.intro_y;}

    /* Object-list order is MAZE -> USE1 -> USE2 -> OVER -> HUD.  Therefore
       flashes are composited first and the gun body can legitimately cover
       portions of them. vf_pulse alternates which use object is hidden every
       60 Hz VBL whenever both are logically shown. */
    phase=avp_gpu_fp_vblank_parity(vblank_counter);
    if(st.use1_visible&&st.use2_visible){
        if(phase==0u)draw_fp_use(state,fb,&st,st.use1_id);
        else draw_fp_use(state,fb,&st,st.use2_id);
    }else{
        if(st.use1_visible)draw_fp_use(state,fb,&st,st.use1_id);
        if(st.use2_visible)draw_fp_use(state,fb,&st,st.use2_id);
    }

    if(!st.overlay_visible||!avp_gpu_fp_overlay_desc(st.overlay_id,&inf))return;
    slot=inf.file-133;if(slot<0||slot>=52||!state->fp_img[slot]||state->fp_pal_valid[slot]!=208u)return;
    x=(r557_for(fb)?160:(int)(fb->width/2u))+inf.x_offset+(int)(st.x>>16)+(st.swing_enabled?st.swing_x:0);
    y=(r557_for(fb)?114:(int)(fb->height/2u))+inf.y_offset+(int)(st.y>>16)+(st.swing_enabled?st.swing_y:0);
    if(direct_fp_image_r822(state,fb,inf.file,inf.width,inf.height,x,y))return;
    draw_indexed_native(fb,state->fp_img[slot],state->fp_size[slot],inf.width,inf.height,state->fp_pal[slot],state->fp_pal_valid[slot],x,y,state->fp_pal_cry[slot]);
}

/* The world may use host resolution, but the original Jaguar first-person
 * OP sprites are authored for a 320x228 surface.  Composite only covered
 * native pixels back onto the high-resolution world, preserving the world
 * underneath transparent sprite pixels.  Reuse the existing HUD tiles: the
 * HUD pass runs later and may overwrite the scratch area safely. */
static void overlay_first_person_scaled(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                                        u64 vblank_counter,int smooth_presentation)
{
    const size_t count=320u*228u;
    AvpJaguarFramebuffer native;
    u32 *before,*after;
    if(r557_for(fb)||(fb->width==320u&&fb->height==228u)){
        overlay_first_person(state,fb,vblank_counter,smooth_presentation);
        return;
    }
    if(!state->hud_native_tiles){
        state->hud_native_tiles=(u32*)malloc(2u*count*sizeof(u32));
        if(!state->hud_native_tiles)return;
    }
    before=state->hud_native_tiles;
    after=before+count;
    /* OP transparency is source index zero, not RGB equality with the
     * world. Use a non-RGB sentinel to record every opaque write, even
     * when its colour matches the sampled background. Both native sprite
     * writers emit only 24-bit RGB and skip index zero. */
    memset(before,0xff,count*sizeof(*before));
    memcpy(after,before,count*sizeof(u32));
    native.width=320u;native.height=228u;native.pixels=after;
    overlay_first_person(state,&native,vblank_counter,smooth_presentation);
    /* Invert the same native sampling map and visit only covered OP texels.
     * Sparse first-person sprites no longer require a full high-res screen
     * comparison or a width/height division for each destination pixel. */
    if(state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
       (state->host_filter_mask & (1u<<AVP_FILTER_WEAPONS)))
        avp_filter_native_overlay(fb->pixels,fb->width,fb->height,before,after);
    else avp_gpu_overlay_scaled_composite(fb->pixels,fb->width,fb->height,before,after);
}

/* RE40 R197: render only first-person OPs directly across the expanded
 * host world.  The former 4:3 op_view scratch clipped the Predator right
 * arm/Combi-Stick and other original OP sprites at x=320 before the wider
 * host frame could see them.  Keep the original weapon offsets, retail
 * palettes, 60-Hz USE alternation and interpolated sway; clip only at the
 * REAL framebuffer edge.  The Jaguar 4:3 path remains byte-for-byte the
 * original overlay_first_person_scaled() implementation above. */
static const AvpGpuRgbImage *host_fp_image(const AvpAvpGpuState *state,unsigned file)
{
    if(!state||!state->host_external_sprites||!state->host_world_tex_enabled||
       !*state->host_world_tex_enabled||file<AVP_HIRES_FILES_FIRST||
       file>=AVP_HIRES_FILES_FIRST+AVP_HIRES_FILES_COUNT)return NULL;
    return state->host_external_sprites->weapons[file-AVP_HIRES_FILES_FIRST];
}
/* The replacement PNG is mapped to the original retail OP screen rectangle,
 * regardless of source resolution. The original screen footprint, sway and
 * animation selection are invariant. PNGs with a different aspect ratio are
 * stretched to that original rectangle; authors should preserve the native
 * aspect ratio to avoid intentional/unintentional distortion. */
static int draw_fp_rgba_wide(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                             const AvpGpuRgbImage *img,int sw,int sh,int nx,int ny)
{
    unsigned cw;double left,scale_x,scale_y;int x0,x1,y0,y1;
    if(!avp_gpu_hires_fp_image_usable(img,sw,sh)||!fb||!fb->pixels)return 0;
    cw=avp_host_wide_center_width(fb->height);
    if(!cw||cw>fb->width)return 0;
    left=((double)fb->width-(double)cw)*0.5;
    scale_x=(double)cw/320.0;scale_y=(double)fb->height/228.0;
    x0=(int)floor(left+nx*scale_x);x1=(int)ceil(left+(nx+sw)*scale_x);
    y0=(int)floor(ny*scale_y);y1=(int)ceil((ny+sh)*scale_y);
    if(!avp_gpu_sprite_clip_span(&x0,&x1,(int)fb->width)||
       !avp_gpu_sprite_clip_span(&y0,&y1,(int)fb->height))return 1;
    const unsigned mode=(state->host_filter_mode==AVP_TEXFILTER_BILINEAR&&
        (state->host_filter_mask&(1u<<AVP_FILTER_WEAPONS)))?
        AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;
    const AvpFilterDerivatives dd={1.0/(sw*scale_x),0.0,0.0,1.0/(sh*scale_y)};
    const AvpFilterPlan plan=avp_filter_plan(img,NULL,dd,mode,0u);
    if(state->host_game_micro_optimization && state->host_external_sprites){
        const AvpFpReplacementKey key={img,fb->width,fb->height,cw,mode,sw,sh,nx,ny,x0,x1,y0,y1};
        if(avp_fp_replacement_cached_draw(state->host_external_sprites->fp_replacement_cache,&key,fb->pixels,plan,k_cry_rgb))return 1;
    }
    /* R388: the weapon's U projection is invariant across all output rows.
     * Retain the exact old expression per X; do not introduce incremental
     * floating-point UV drift. Oversized viewports use the original path. */
    double column_uv[AVP_FP_COLUMN_UV_CACHE_MAX];
    const int have_column_uv=avp_gpu_fp_column_uv_fill(column_uv,
        AVP_FP_COLUMN_UV_CACHE_MAX,x0,x1,left,scale_x,nx,sw);
    for(int y=y0;y<y1;y++){
        /* Every pixel on this scanline shares the same vertically projected
         * source coordinate. Keep the original floating-point expression and
         * evaluation order; do not alter the actual texture sampler. */
        const double v=(((double)y+0.5)/scale_y-ny)/sh;
        for(int x=x0;x<x1;x++){
        const double u=have_column_uv?column_uv[x-x0]:
            (((double)x+0.5-left)/scale_x-nx)/sw;
        unsigned alpha=0;
        u32 color=avp_filter_sample_prepared(img,NULL,u,v,plan,0,0,k_cry_rgb,&alpha);
        if(!alpha)continue;
        size_t at=(size_t)y*fb->width+(unsigned)x;
        fb->pixels[at]=alpha==255u?color:
            avp_gpu_hires_alpha_blend(fb->pixels[at],color,alpha);
        }
    }
    return 1;
}

static void draw_fp_use_wide(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                             const AvpFirstPersonOverlayState *st,int use_id)
{
    AvpFpUseOverlayDesc d;int slot,x,y;
    if(!avp_gpu_fp_use_overlay_desc(use_id,&d))return;
    slot=d.file-133;
    if(slot<0||slot>=52||!state->fp_img[slot]||state->fp_pal_valid[slot]!=16u)return;
    x=160+d.x_offset+(int)(st->x>>16)+(st->swing_enabled?st->swing_x:0);
    y=114+d.y_offset+(int)(st->y>>16)+(st->swing_enabled?st->swing_y:0);
    if(r557_for(fb)){r558_draw_fp(fb,state->fp_img[slot],state->fp_size[slot],d.width,d.height,state->fp_pal_cry[slot],16u,x,y,1,1);return;}
    if(draw_fp_rgba_wide(state,fb,host_fp_image(state,d.file),d.width,d.height,x,y))return;
#if defined(__clang__) /* Retain R426 after fullscreen regression. */
    (state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
     (state->host_filter_mask & (1u<<AVP_FILTER_WEAPONS))?
     avp_gpu_fp_wide_blit_bilinear:avp_gpu_fp_wide_blit)(fb->pixels,fb->width,fb->height,
        state->fp_img[slot],state->fp_size[slot],d.width,d.height,
        state->fp_pal[slot],state->fp_pal_valid[slot],x,y,1);
#else
    (state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
     (state->host_filter_mask & (1u<<AVP_FILTER_WEAPONS))?
     avp_gpu_fp_wide_blit_bilinear:
     (state->host_game_micro_optimization && fb->height>=1080u
      ?avp_micro_fp_wide_blit:avp_gpu_fp_wide_blit))(fb->pixels,fb->width,fb->height,
        state->fp_img[slot],state->fp_size[slot],d.width,d.height,
        state->fp_pal[slot],state->fp_pal_valid[slot],x,y,1);
#endif
}

static void overlay_first_person_wide(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                                      u64 vblank_counter,int smooth_presentation)
{
    AvpFirstPersonOverlayState st;AvpFpOverlayDesc inf;unsigned phase;int x,y,slot;
    avp_mazescrn_get_overlay_state(&st);
    avp_gpu_overlay_present_state(state,&st,smooth_presentation,player_type,cur_wepno);
    if(st.intro_preview){st.x=st.intro_x;st.y=st.intro_y;}
    phase=avp_gpu_fp_vblank_parity(vblank_counter);
    if(st.use1_visible&&st.use2_visible){
        if(phase==0u)draw_fp_use_wide(state,fb,&st,st.use1_id);
        else draw_fp_use_wide(state,fb,&st,st.use2_id);
    }else{
        if(st.use1_visible)draw_fp_use_wide(state,fb,&st,st.use1_id);
        if(st.use2_visible)draw_fp_use_wide(state,fb,&st,st.use2_id);
    }
    if(!st.overlay_visible||!avp_gpu_fp_overlay_desc(st.overlay_id,&inf))return;
    slot=inf.file-133;
    if(slot<0||slot>=52||!state->fp_img[slot]||state->fp_pal_valid[slot]!=208u)return;
    x=160+inf.x_offset+(int)(st.x>>16)+(st.swing_enabled?st.swing_x:0);
    y=114+inf.y_offset+(int)(st.y>>16)+(st.swing_enabled?st.swing_y:0);
    if(r557_for(fb)){r558_draw_fp(fb,state->fp_img[slot],state->fp_size[slot],inf.width,inf.height,state->fp_pal_cry[slot],208u,x,y,0,1);return;}
    if(draw_fp_rgba_wide(state,fb,host_fp_image(state,inf.file),inf.width,inf.height,x,y))return;
    /* Thread-private, content-keyed storage: MP viewers can alternate without
     * sharing decoded asset pointers or requiring state lifetime changes. */
    if(state->host_game_micro_optimization &&
       !(state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
         (state->host_filter_mask&(1u<<AVP_FILTER_WEAPONS))) &&
       (fb->height==1440u || fb->height==1080u)){
        static _Thread_local AvpR531Cache rows;
        if(avp_r531_cached_draw(&rows,fb->pixels,fb->width,fb->height,
            state->fp_img[slot],state->fp_size[slot],inf.width,inf.height,
            state->fp_pal[slot],state->fp_pal_valid[slot],x,y)){
            /* One opt-in diagnostic per rendering thread, not per frame. */
            static _Thread_local int audit_checked;
            if(!audit_checked){audit_checked=1;if(getenv("AVP_FP_CACHE_AUDIT"))
                fprintf(stderr,"R531 weapon row cache draw %ux%u file=%d\n",fb->width,fb->height,inf.file);}
            return;
        }
    }
#if defined(__clang__) /* Retain R426 after fullscreen regression. */
    (state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
     (state->host_filter_mask & (1u<<AVP_FILTER_WEAPONS))?
     avp_gpu_fp_wide_blit_bilinear:
     (state->host_game_micro_optimization && fb->height==1440u
      ?avp_micro_fp_wide_blit_r529:avp_gpu_fp_wide_blit))(fb->pixels,fb->width,fb->height,
        state->fp_img[slot],state->fp_size[slot],inf.width,inf.height,
        state->fp_pal[slot],state->fp_pal_valid[slot],x,y,0);
#else
    (state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
     (state->host_filter_mask & (1u<<AVP_FILTER_WEAPONS))?
     avp_gpu_fp_wide_blit_bilinear:
     (state->host_game_micro_optimization && fb->height==1440u
      ?avp_micro_fp_wide_blit_r529:
      (state->host_game_micro_optimization && fb->height>=1080u
       && !(inf.file>=179 && inf.file<=182)
       ?avp_micro_fp_wide_blit:avp_gpu_fp_wide_blit)))(fb->pixels,fb->width,fb->height,
        state->fp_img[slot],state->fp_size[slot],inf.width,inf.height,
        state->fp_pal[slot],state->fp_pal_valid[slot],x,y,0);
#endif
}

/* Do not change the original native OP raster merely because some *other*
 * weapon record has a replacement. The currently displayed IDs alone decide
 * whether we need the direct, host-resolution replacement compositor. */
static int fp_has_active_replacement(AvpAvpGpuState *state)
{
    AvpFirstPersonOverlayState st;
    AvpFpOverlayDesc body;
    AvpFpUseOverlayDesc use;
    if(!state||!state->host_external_sprites||!state->host_world_tex_enabled||
       !*state->host_world_tex_enabled||!state->host_external_sprites->weapon_count)return 0;
    avp_mazescrn_get_overlay_state(&st);
    if(st.overlay_visible&&avp_gpu_fp_overlay_desc(st.overlay_id,&body)&&
       avp_gpu_hires_fp_image_usable(host_fp_image(state,body.file),body.width,body.height))return 1;
    if(st.use1_visible&&avp_gpu_fp_use_overlay_desc(st.use1_id,&use)&&
       avp_gpu_hires_fp_image_usable(host_fp_image(state,use.file),use.width,use.height))return 1;
    if(st.use2_visible&&avp_gpu_fp_use_overlay_desc(st.use2_id,&use)&&
       avp_gpu_hires_fp_image_usable(host_fp_image(state,use.file),use.width,use.height))return 1;
    return 0;
}

int avp_gpu_fp_has_active_replacement_r822(AvpAvpGpuState *state){return fp_has_active_replacement(state);}
int avp_gpu_capture_fp_objects_r822(AvpAvpGpuState *state,u64 vblank_counter,
    int smooth_presentation,int direct_bilinear,AvpDirectFpObjectR794 emit,AvpDirectFpImageR822 image,void *opaque){
    if(!state||!emit||direct_fp_r794||state->computer_active||state->map_editor_world_only||
       (direct_bilinear<0||direct_bilinear>2)||
       (!direct_bilinear&&state->host_filter_mode==AVP_TEXFILTER_BILINEAR && (state->host_filter_mask&(1u<<AVP_FILTER_WEAPONS)))||
       (fp_has_active_replacement(state)&&(!image||direct_bilinear==2)))return 0;
    AvpJaguarFramebuffer native={0};native.width=320;native.height=228;
    AvpDirectFpCaptureR794 capture={&native,emit,opaque,0,image};direct_fp_r794=&capture;
    overlay_first_person(state,&native,vblank_counter,smooth_presentation);
    direct_fp_r794=NULL;return !capture.failed;
}
int avp_gpu_capture_fp_objects_r796(AvpAvpGpuState *state,u64 vblank_counter,
    int smooth_presentation,int direct_bilinear,AvpDirectFpObjectR794 emit,void *opaque){
    return avp_gpu_capture_fp_objects_r822(state,vblank_counter,smooth_presentation,direct_bilinear,emit,NULL,opaque);
}
int avp_gpu_capture_fp_objects_r794(AvpAvpGpuState *state,u64 vblank_counter,
    int smooth_presentation,AvpDirectFpObjectR794 emit,void *opaque){
    return avp_gpu_capture_fp_objects_r796(state,vblank_counter,smooth_presentation,0,emit,opaque);
}

void avp_gpu_hud_message_clear(AvpAvpGpuState *state)
{
    if(!state)return;
    state->hud_msg_valid=0;
    memset(state->hud_msg,0,sizeof(state->hud_msg));
    memset(state->hud_msg_x,0,sizeof(state->hud_msg_x));
}
void avp_gpu_hud_message_line(AvpAvpGpuState *state,unsigned line,const char *text,unsigned x_pixels)
{
    if(!state||line>=3u||!text)return;
    snprintf(state->hud_msg[line],sizeof(state->hud_msg[line]),"%s",text);
    state->hud_msg_x[line]=x_pixels;
    state->hud_msg_valid|=(1u<<line);
}



static uint32_t computer_bg(void){return rgb(5,18,12);}
static uint32_t computer_col(const AvpAvpGpuState *state,unsigned v)
{
    /* COMPUTER.S uses the 2-bit CTEXT Object Processor palette bank at
     * entries 252..255 of FILES 102 (compbg_pal).  In the retail cartridge
     * these last four slots form a separately authored four-entry group;
     * the previous PC rasterizer substituted three invented green shades.
     * CTEXT index zero is transparent even if its CLUT entry is nonzero. */
    static const uint32_t fallback[4]={0,0x00204a32u,0x004ea56bu,0x0094efacu};
    v&=3u;
    if(v!=0u&&state&&state->computer_palette_valid)
        return state->computer_palette[252u+v];
    return fallback[v];
}
static void computer_clear(AvpAvpGpuState *state)
{
    if(!state)return;
    /* The original COMPUTER.S uses independent objects for the background,
       artwork and CTEXT plane.  Keep CTEXT transparent until final compositing. */
    memset(state->computer_pixels,0,sizeof(state->computer_pixels));
    /* A CLS discards the previous cursor image as well as its pixels.
     * Otherwise the next menu's first CURS update erases a glyph-shaped
     * rectangle from fresh retail text using a stale row number. */
    state->computer_cursor=-1;
}

/* COMPUTER.S::cobj_tab recovered from retail RDB.DTA at $293B4.
   FILES record 104 is the first weapon image and 128..132 are the five maps.
   Coordinates in this table are relative to the screen center (160,120). */
typedef struct ComputerArtPlacement {u16 width,height; s16 x,y;} ComputerArtPlacement;
static const ComputerArtPlacement computer_art[29]={
    {192,127,-112,-52}, {304,114,-140,-57}, {256,72,-128,-40},
    {272,83,-132,-45}, {112,100,-159,-100}, {112,100,-159,0},
    {112,100,-159,-100}, {112,100,-159,0}, {112,100,-159,-100},
    {112,100,-159,0}, {112,100,-159,-100}, {112,100,-159,0},
    {80,43,0,0}, {64,60,-130,-70}, {64,60,-130,-70},
    {64,60,-130,-70}, {64,60,-130,-70}, {64,60,-130,-70},
    {64,60,-130,-70}, {64,60,-130,-70}, {64,60,-130,15},
    {64,60,-130,15}, {64,60,-130,15}, {64,60,-130,15},
    {272,178,-136,-89}, {304,171,-152,-85}, {304,181,-152,-90},
    {320,130,-160,-65}, {272,178,-136,-89}
};
static uint32_t computer_art_pixel(const AvpAvpGpuState *state,int file,int x,int y,uint32_t back)
{
    unsigned idx,pal;
    const ComputerArtPlacement *placement;
    const u8 *data;
    int xx,yy;
    if(!state||file<104||file>132||!state->computer_palette_valid)return back;
    idx=(unsigned)(file-104);placement=&computer_art[idx];
    data=state->computer_overlay_img[idx];
    if(!data||state->computer_overlay_size[idx]<(size_t)placement->width*placement->height)return back;
    xx=x-160-placement->x;yy=y-120-placement->y;
    if(xx<0||yy<0||xx>=(int)placement->width||yy>=(int)placement->height)return back;
    pal=data[(size_t)yy*placement->width+(unsigned)xx];
    return pal?state->computer_palette[pal]:back; /* Jaguar OP transparent index */
}
static int computer_font_bitpair(const AvpAvpGpuState *state,unsigned brush,unsigned x,unsigned y)
{
    size_t off;unsigned shift;
    if(!state||brush>=3u||!state->computer_font[brush]||y>=9u||x>=256u)return 0;
    off=(size_t)y*64u+(size_t)(x>>2);
    if(off>=state->computer_font_size[brush])return 0;
    shift=(3u-(x&3u))*2u;
    return (state->computer_font[brush][off]>>shift)&3u;
}
static int computer_column_nonblank(const AvpAvpGpuState *state,unsigned brush,unsigned x)
{
    for(unsigned y=0;y<9u;y++)if(computer_font_bitpair(state,brush,x,y))return 1;
    return 0;
}
static int computer_find_glyph(const AvpAvpGpuState *state,unsigned ch,
                               unsigned *out_brush,unsigned *out_x,unsigned *out_w)
{
    unsigned want,out=0;
    if(ch<33u)return 0;
    want=ch-33u;
    for(unsigned b=0;b<3u;b++){
        unsigned pixel=0,width=0,blank=0,start=0;
        if(!state->computer_font[b])continue;
        for(unsigned guard=0;guard<2048u&&pixel<256u;guard++){
            ++width;++pixel;
            if(computer_column_nonblank(state,b,pixel-1u)){blank=0;continue;}
            if(++blank==2u)break;
            if(out==want){if(out_brush)*out_brush=b;if(out_x)*out_x=start;if(out_w)*out_w=width;return 1;}
            ++out;start=pixel;width=0;
        }
    }
    return 0;
}
void avp_gpu_computer_draw_glyph(AvpAvpGpuState *state,unsigned brush,unsigned source_x,
                                 unsigned width,unsigned x,unsigned y,int clear)
{
    if(!state||brush>=3u)return;
    /* FONT.S positions are Jaguar signed 16-bit coordinates.  The generic
     * runtime callback transports their raw 16-bit representation as an
     * unsigned argument: convert it back before clipping the Blitter brush.
     * In particular an X of -2 is a partly visible glyph, not a glyph at
     * unsigned X=65534 that should disappear entirely.  Signed wider
     * arithmetic also avoids accidental wraparound at the right edge. */
    const int origin_x=(int)(s16)(u16)x;
    const int origin_y=(int)(s16)(u16)y;
    for(unsigned yy=0;yy<9u;yy++)for(unsigned xx=0;xx<width;xx++){
        const int64_t dx=(int64_t)origin_x+(int64_t)xx;
        const int64_t dy=(int64_t)origin_y+(int64_t)yy;
        int pv;
        if(dx<0||dx>=320||dy<0||dy>=240)continue;
        pv=computer_font_bitpair(state,brush,source_x+xx,yy);
        if(clear||pv==0)state->computer_pixels[(size_t)dy*320u+(size_t)dx]=0;
        else state->computer_pixels[(size_t)dy*320u+(size_t)dx]=0xff000000u|computer_col(state,(unsigned)pv);
    }
}
static void computer_text(AvpAvpGpuState *state,int x,int y,const char *t)
{
    if(!state||!t)return;
    while(*t){
        unsigned ch=(unsigned char)*t++,b,sx,w;
        if(ch==' '){x+=6;continue;}
        if(computer_find_glyph(state,ch,&b,&sx,&w)){
            avp_gpu_computer_draw_glyph(state,b,sx,w,(unsigned)x,(unsigned)y,0);
            x+=(int)w;
        }else x+=6;
    }
}
/* Render the actual RDB.DTA terminal menu record, rather than PC-authored
 * replacement text.  FONT.S uses BE x/y words, an optional typewriter flag,
 * and $FF followed by a word-aligned new x/y pair.  The menu's CPU timing and
 * input remain owned by the unmodified COMPUTER.S C translation.  This is a
 * presentation-only rasterization of the original cartridge's authored text. */
static void computer_retail_record(AvpAvpGpuState *state,
                                   const char *record,u32 source_address,int clear)
{
    const u8 *p=(const u8 *)record;
    unsigned off=0u;
    int x=0,y=0;
    if(!state||!state->computer_active||!p)return;
    if(clear)computer_clear(state); /* a fresh FONT.S CLS, not an overlay */
    while(off+4u<=2048u){
        x=(s16)(((u16)p[off]<<8)|p[off+1u]);
        y=(s16)(((u16)p[off+2u]<<8)|p[off+3u]);
        off+=4u;
        for(;off<2048u;){
            unsigned ch=p[off++],b,sx,w;
            if(ch==0u)return;
            if(ch==0xffu){
                /* Cartridge address, not C malloc address, controls padding. */
                if((source_address+off)&1u)++off;
                break;
            }
            if(ch==0xfeu||ch==0xfdu)continue;
            if(ch==' '){x+=6;continue;}
            if(ch<33u)continue;
            if(computer_find_glyph(state,ch,&b,&sx,&w)){
                /* FONT.S advances to the next 15-pixel line when a glyph
                   would cross the 319-pixel typewriter edge. */
                if(x+(int)w>319){y+=15;x=0;}
                /* The Jaguar clips glyph brushes against the CTEXT plane;
                 * don't discard a whole glyph when its signed origin is
                 * just outside the screen and some columns remain visible. */
                avp_gpu_computer_draw_glyph(state,b,sx,w,
                                            (unsigned)(u16)x,(unsigned)(u16)y,0);
                x+=(int)w;
            }else x+=6;
        }
    }
}

void avp_gpu_computer_draw_retail_menu(AvpAvpGpuState *state,const char *record,u32 source_address)
{
    computer_retail_record(state,record,source_address,1);
}
void avp_gpu_computer_draw_retail_overlay(AvpAvpGpuState *state,const char *record,u32 source_address)
{
    computer_retail_record(state,record,source_address,0);
}

static void computer_line(AvpAvpGpuState *state,int x0,int y0,int x1,int y1,uint32_t c)
{
    int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;
    if(!state)return;
    for(;;){
        if(x0>=0&&x0<320&&y0>=0&&y0<240)state->computer_pixels[(size_t)y0*320u+(unsigned)x0]=0xff000000u|c;
        if(x0==x1&&y0==y1)break;
        {int e2=2*e;if(e2>=dy){e+=dy;x0+=sx;}if(e2<=dx){e+=dx;y0+=sy;}}
    }
}
static void computer_menu(AvpAvpGpuState *state,unsigned tag,int opts)
{
    const char *a=NULL,*b=NULL,*c=NULL,*title=NULL;
    state->computer_menu_tag=tag;state->computer_menu_opts=opts;
    if(tag==0x47454e4du){title="SECURITY TERMINAL";a="SECURITY SCHEMATIC";b="LOG";if(opts>=3)c="SELF DESTRUCT";}
    else if(tag==0x41524d4du){title="ARMOURY TERMINAL";a="ARSENAL";b="LOG";}
    else if(tag==0x4d45444cu){title="MEDICAL LOGS";a="LOG";b="SPECIES DATABASE";}
    else if(tag==0x4d45444du){title="MEDICAL TERMINAL";a="FIRST AID";b="MEDICAL LOGS";}
    else if(tag==0x504f444du){title="ESCAPE POD";a="LAUNCH ESCAPE POD";}
    /* With retail FONT.S brushes bound, CPU pr_string() renders the exact
     * cartridge stream (including timed characters).  Host English remains
     * solely as a fallback for non-retail resource-less unit contexts. */
    if(state->computer_font[0])return;
    if(title)computer_text(state,42,42,title);
    if(a)computer_text(state,52,82,a);
    if(b)computer_text(state,52,102,b);
    if(c)computer_text(state,52,122,c);
}
void avp_gpu_computer_event(AvpAvpGpuState *state,unsigned event,s32 arg0,s32 arg1)
{
    int x,y;
    if(!state)return;
    if(event==0x4350414cu){ /* CPAL */
        state->computer_active=arg0?1u:0u;
        if(arg0){state->computer_obj1=state->computer_obj2=-1;state->computer_menu_tag=0;computer_clear(state);}
        return;
    }
    if(!state->computer_active)return;
    if(event==0x434c53u){computer_clear(state);state->computer_menu_tag=0;return;} /* CLS */
    if(event==0x434f31u){state->computer_obj1=arg0;return;}
    if(event==0x434f32u){state->computer_obj2=arg0;return;}
    if(event==0x43555253u){ /* CURS */
        /* The retail prpoint record (RDB.DTA $265AE) is one '>' glyph at
         * (35,80), with menu rows 20 pixels apart.  The former host-only
         * 16x70 rectangle erase destroyed unrelated CTEXT pixels on every
         * cursor poll.  Clear only the old glyph's actual brush footprint;
         * the original FONT.S glyph rasterizer owns the same 2bpp bounds. */
        unsigned brush,source_x,width;
        int previous_y=80+state->computer_cursor*20;
        if(state->computer_cursor>=0&&state->computer_cursor<3&&
           computer_find_glyph(state,(unsigned)'>',&brush,&source_x,&width))
            avp_gpu_computer_draw_glyph(state,brush,source_x,width,35u,
                                         (unsigned)previous_y,1);
        state->computer_cursor=(int)arg0;
        if(arg0>=0&&arg0<3)
            computer_text(state,35,80+(int)arg0*20,">");
        return;
    }
    if(event==0x484cu||event==0x564cu){
        x=(s16)((u32)arg0>>16);y=(s16)((u32)arg0&0xffffu);
        if(event==0x484cu)computer_line(state,x,y,x+arg1,y,computer_col(state,3u));
        else computer_line(state,x,y,x,y+arg1,computer_col(state,3u));
        return;
    }
    if(event==0x47454e4du||event==0x41524d4du||event==0x4d45444cu||
       event==0x4d45444du||event==0x504f444du){
        computer_clear(state);
        computer_menu(state,event,(int)arg0);return;
    }
    /* All these events introduce a new retail FONT.S text record.  Unlike
     * the page-footer overlay, they replace the previous CTEXT contents.
     * Clear before the first timed glyph without clearing the artwork layer. */
    if(event==0x504f444eu||event==0x5741524eu||event==0x44455354u||
       event==0x5343484du||event==0x4152534eu||event==0x53504543u||
       event==0x46414944u||event==0x4c41554eu)
        computer_clear(state);
    if(state->computer_font[0]){
        if(event==0x504f444eu||event==0x5741524eu||event==0x44455354u||
           event==0x5343484du||event==0x4152534eu||event==0x53504543u||
           event==0x46414944u||event==0x4c41554eu)return;
    }
    if(event==0x504f444eu){computer_text(state,52,84,"ESCAPE POD OFFLINE");computer_text(state,52,104,"SELF DESTRUCT NOT ACTIVE");return;}
    if(event==0x5741524eu){computer_text(state,42,78,"SELF DESTRUCT WARNING");computer_text(state,42,98,"A: ARM   C: CANCEL");return;}
    if(event==0x44455354u){computer_text(state,42,88,"SELF DESTRUCT ARMED");return;}
    if(event==0x5343484du){
        /* COMPUTER.S::scheme prints ex3_text after clearing CTEXT.  The level
           image itself is selected by the CPU's original maplist. */
        computer_text(state,30,210,"C. EXIT");return;
    }
    if(event==0x4152534eu){
        static const char *name[4]={"FLAMETHROWER","PULSE RIFLE","SHOTGUN","SMART GUN"};
        static const int x[4]={115,120,135,125};
        if(arg0>=0&&arg0<4)computer_text(state,x[arg0],52,name[arg0]);
        computer_text(state,65,195,"A. NEXT B. PREVIOUS C. EXIT");return;
    }
    if(event==0x53504543u){
        /* Literal 1994 COMPUTER.S::creatab/xxxtext fields.  The sixth entry
           skips the commented-out Jasonite item, as in the retail code. */
        static const char *info[6][5]={
            {"SPECIES: XT","LOCATION: UNKNOWN","ATMOSPHERE: HIGHLY ACIDIC","TERRAIN: HOSTILE","INTELLIGENCE: HIGH"},
            {"SPECIES: CRAVENOR","LOCATION: PLANET BRABENSD","ATMOSPHERE: OXYGEN","TERRAIN: MOUNTAINOUS","INTELLIGENCE: LIMITED"},
            {"SPECIES: SWAMPWORM","LOCATION: PLANET CHENG IM","ATMOSPHERE: SULPHUROUS","TERRAIN: SWAMPLANDS","INTELLIGENCE: MEDIOCRE"},
            {"SPECIES: ALIEN EGG","LOCATION: UNKNOWN","ATMOSPHERE: ACIDIC","TERRAIN: HOSTILE","INTELLIGENCE: NIL"},
            {"SPECIES: FACEHUGGER","LOCATION: UNKNOWN","ATMOSPHERE: ACIDIC","TERRAIN: HOSTILE","INTELLIGENCE: HIGH"},
            {"SPECIES: SNORGETH","LOCATION: PLANET SNORGRON","ATMOSPHERE: RADIOACTIVE","TERRAIN: HUGE LAKES","INTELLIGENCE: GENIUS"}
        };
        if(arg0>=0&&arg0<6)for(int n=0;n<5;n++)computer_text(state,100,80+n*20,info[arg0][n]);
        computer_text(state,100,200,"A. NEXT  B. PREVIOUS C. EXIT");return;
    }
    if(event==0x46414944u){
        if(arg0>0)computer_text(state,52,88,"FIRST AID APPLIED");
        else if(arg0==0)computer_text(state,52,88,"NO TREATMENT REQUIRED");
        else computer_text(state,52,88,"ACCESS DENIED");
        return;
    }
    if(event==0x4c41554eu){computer_text(state,52,88,"ESCAPE POD LAUNCHED");return;}
}
/* The native COMPUTER.S/OP terminal surface is 320x240.  Multiple host
 * pixels can select the same native artwork/text sample at higher window
 * resolutions.  Composite each native row once and expand the result using
 * the exact inverse of the previous floor(x*320/width) sampling rule.
 * No terminal simulation, palette, artwork or overlay state is cached. */
#include "../../pc_video/terminal_packet_r837.h"
int avp_gpu_computer_packet_r837(const AvpAvpGpuState *state,uint32_t *packet,size_t words)
{
    if(!state||!state->computer_active||!packet||words!=AVP_TERM_WORDS_R837)return 0;
    AvpTerminalLayerR837 layers[3]={{state->computer_bg_img,state->computer_bg_img_size,320u,240u,0,0},{0},{0}};
    int ids[2]={state->computer_obj1,state->computer_obj2};
    for(unsigned i=0;i<2;i++)if(ids[i]>=104&&ids[i]<=132){
        unsigned j=(unsigned)(ids[i]-104);const ComputerArtPlacement *p=&computer_art[j];
        layers[i+1]=(AvpTerminalLayerR837){state->computer_overlay_img[j],state->computer_overlay_size[j],p->width,p->height,160+p->x,120+p->y};
    }
    avp_terminal_packet_r837(packet,state->computer_pixels,state->computer_palette,state->computer_palette_valid,computer_bg(),layers);
    return 1;
}
void avp_gpu_computer_present(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb)
{
    uint32_t native[320];
    unsigned spans[321];
    unsigned previous_sy=240u;
    if(!state||!fb||!state->computer_active)return;
    if(!fb->width||!fb->height)return;
    for(unsigned sx=0;sx<=320u;sx++)
        spans[sx]=(unsigned)(((uint64_t)sx*fb->width+319u)/320u);
    for(unsigned y=0;y<fb->height;y++){
        unsigned sy=(unsigned)(((uint64_t)y*240u)/fb->height);
        uint32_t *row=fb->pixels+(size_t)y*fb->width;
        if(sy>239u)sy=239u;
        /* A repeated Jaguar source line has the identical terminal pixels.
         * Reuse the previous finished host row instead of expanding all
         * 320 source spans again.  Every source-line transition still uses
         * exactly the original 320:width nearest-neighbour mapping. */
        if(sy==previous_sy){
            memcpy(row,row-fb->width,(size_t)fb->width*sizeof(*row));
            continue;
        }
        if(sy!=previous_sy){
            for(unsigned sx=0;sx<320u;sx++){
                uint32_t col;
                if(spans[sx]==spans[sx+1u])continue; /* not sampled at this width */
                col=computer_bg();
                if(state->computer_palette_valid&&state->computer_bg_img&&
                   state->computer_bg_img_size>=320u*240u)
                    col=state->computer_palette[state->computer_bg_img[(size_t)sy*320u+sx]];
                col=computer_art_pixel(state,state->computer_obj1,(int)sx,(int)sy,col);
                col=computer_art_pixel(state,state->computer_obj2,(int)sx,(int)sy,col);
                {uint32_t fg=state->computer_pixels[(size_t)sy*320u+sx];
                 if(fg&0xff000000u)col=fg&0x00ffffffu;}
                native[sx]=col;
            }
            previous_sy=sy;
        }
        for(unsigned sx=0;sx<320u;sx++)
            for(unsigned x=spans[sx];x<spans[sx+1u];x++)row[x]=native[sx];
    }
}

/* R328: static background PNGs cannot overwrite live HUD information.
 * The rectangles below are the same authored native HUD coordinates already
 * used by the original HUD compositor, plus the weapon icon table. */
static int hud_dynamic_pixel_core(unsigned sp,int x,int sy,int include_message)
{
    const int local_y=sy-14;
    if((sp==0u && ((x>=151&&x<231&&sy>=22&&sy<31)||
                   (x>=43&&x<59&&sy>=104&&sy<113))) ||
       (sp==1u&&x>=148&&x<228&&sy>=24&&sy<34) ||
       (sp==2u&&x>=111&&x<221&&sy>=24&&sy<36))return 1;
    /* FILES 197 replaces three 32x32 Alien cocoon cells. Empty and
     * transparent pixels must expose the scene, not a replacement PNG. */
    if(sp==1u && x>=44 && x<76 &&
       ((sy>=90&&sy<122)||(sy>=130&&sy<162)||(sy>=170&&sy<202)))return 1;
    if(x>=nrg_x&&x<nrg_x+nrg_barwidth &&
       sy>=nrg_y+14&&sy<nrg_y+14+nrg_height)return 1;
    if(sp==2u&&x>=AVP_PRED_SCOPE_X&&x<AVP_PRED_SCOPE_X+AVP_PRED_SCOPE_W&&
       sy>=AVP_PRED_SCOPE_Y+14&&sy<AVP_PRED_SCOPE_Y+14+AVP_PRED_SCOPE_H)return 1;
    if(sp==0u&&show_mt&&x>=16&&x<128&&sy>=125&&sy<214)return 1;
    if(map_on&&x>=map_info.x&&x<map_info.x+map_info.w&&
       sy>=map_info.y+14&&sy<map_info.y+14+map_info.h)return 1;
    for(int i=0;i<num_weps&&i<6;i++){
        const AvpAmmoInfo *a=&ammo_info[i];
        if(x>=a->x&&x<a->x+44&&sy>=a->y+14&&sy<a->y+22)return 1;
    }
    const unsigned slots=sp==0u?4u:sp==1u?3u:6u;
    for(unsigned slot=1;slot<=slots;slot++){
        AvpHudWeaponIconRect r=avp_hud_weapon_rect(sp,slot);
        /* Checkerboard clear can touch the right/bottom neighbour. */
        if(x>=r.x&&x<=r.x+r.width&&local_y>=r.y&&
           local_y<=r.y+r.height)return 1;
    }
    /* All HUD message cells should remain native, including temporary
     * notices appearing over otherwise static artwork. */
    if(include_message&&sy>=14&&sy<50&&x>=20&&x<300)return 1;
    return 0;
}
/* R850 deliberately does NOT reserve the entire top-panel message strip.
 * Actual messages are captured AFTER the static HUD and remain live. */
static int hud_dynamic_pixel(unsigned sp,int x,int sy){
    return hud_dynamic_pixel_core(sp,x,sy,1);
}
static int hud_wide_dynamic_pixel_r850(unsigned sp,int x,int sy){
    return hud_dynamic_pixel_core(sp,x,sy,0);
}
static int hud_selected_dynamic_pixel_r850(const AvpAvpGpuState *state,unsigned sp,int x,int y){
    return state->host_replace_hud_static==2u?
        hud_wide_dynamic_pixel_r850(sp,x,y):hud_dynamic_pixel(sp,x,y);
}
static const AvpGpuRgbImage *host_hud_static_image(const AvpAvpGpuState *state,
                                                   unsigned sp)
{
    if(!state||!state->host_external_sprites||!state->host_world_tex_enabled||
       !*state->host_world_tex_enabled||sp>=AVP_HIRES_HUD_COUNT)return NULL;
    const AvpGpuRgbImage *im=state->host_external_sprites->hud[sp];
    return hires_image_matches(im,320,200)?im:NULL;
}
/* R634: static PNG replacement HUD writes disjoint RGB/coverage rows.
 * Dynamic mask construction stays on the caller; workers read it only. */
typedef struct AvpStaticHudPassR634 {
    AvpJaguarFramebuffer *fb;
    const AvpGpuRgbImage *im;
    const unsigned char *dynamic;
    AvpFilterPlan plan;
    unsigned mode;
    u32 *mask;
    unsigned mask_stride;
} AvpStaticHudPassR634;
static void avp_r634_static_hud_rows(void *arg,unsigned first,unsigned last)
{
    const AvpStaticHudPassR634 *p=(const AvpStaticHudPassR634 *)arg;
    AvpJaguarFramebuffer *fb=p->fb;
    const AvpGpuRgbImage *im=p->im;
    const unsigned char *dynamic=p->dynamic;
    const AvpFilterPlan plan=p->plan;
    const unsigned mode=p->mode;
    u32 *mask=p->mask;
    const unsigned mask_stride=p->mask_stride;
    for(unsigned y=first;y<last;y++){
        const double native_y=((double)y+0.5)*228.0/fb->height;
        if(native_y<14.0||native_y>=214.0)continue;
        /* The point HUD compositor expands native texels using inverse
         * floor mapping. Use the identical ownership, not the PNG's
         * centre sample, at fractional viewport scales. */
        const unsigned mask_y=mode==AVP_TEXFILTER_NEAREST?
            (unsigned)((uint64_t)y*228u/fb->height):(unsigned)native_y;
        if(mask_y<14u||mask_y>=214u)continue;
        const double v=(native_y-14.0)/200.0;
        for(unsigned x=0;x<fb->width;x++){
            const double native_x=((double)x+0.5)*320.0/fb->width;
            const unsigned mask_x=mode==AVP_TEXFILTER_NEAREST?
                (unsigned)((uint64_t)x*320u/fb->width):(unsigned)native_x;
            if(dynamic[(mask_y-14u)*320u+mask_x])continue;
            const double u=native_x/320.0;
            unsigned alpha=0;
            u32 c=avp_filter_sample_prepared(im,NULL,u,v,plan,0,0,k_cry_rgb,&alpha);
            if(!alpha)continue;
            size_t at=(size_t)y*fb->width+x;
            fb->pixels[at]=alpha==255u?c:
                avp_gpu_hires_alpha_blend(fb->pixels[at],c,alpha);
            if(mask)mask[(size_t)y*mask_stride+x]=1u;
        }
    }
}
#if defined(__linux__) && defined(__x86_64__)
/* R635: straight RGBA HUDs can reuse the existing exact clamped sprite
 * interpolation. Horizontal coordinates and native mask indices do not
 * depend on the row. Opaque (no alpha), CRY and nearest retain R634. */
typedef struct AvpStaticHudPreparedR635 {
    const AvpStaticHudPassR634 *p;
    const AvpSpriteAxisR567 *axes;
    const unsigned *mask_x;
    int sparse;
} AvpStaticHudPreparedR635;
static void avp_static_hud_prepared_rows_r635(void *arg,unsigned first,unsigned last)
{
    const AvpStaticHudPreparedR635 *job=arg;
    const AvpStaticHudPassR634 *p=job->p;
    AvpJaguarFramebuffer *fb=p->fb;
    for(unsigned y=first;y<last;y++){
        const double native_y=((double)y+0.5)*228.0/fb->height;
        if(native_y<14.0||native_y>=214.0)continue;
        const unsigned mask_y=(unsigned)native_y;
        const unsigned char *dynamic=p->dynamic+(mask_y-14u)*320u;
        const AvpSpriteAxisR567 axis_y=avp_sprite_axis_r567((native_y-14.0)/200.0,(unsigned)p->im->height);
        const size_t row=(size_t)y*fb->width;
        for(unsigned x=0;x<fb->width;x++){
            if(dynamic[job->mask_x[x]])continue;
            unsigned alpha=0;
            const u32 c=job->sparse?avp_sprite_rgba_sample_r605(p->im,job->axes[x],axis_y,&alpha):
                avp_sprite_rgba_sample_r567(p->im,job->axes[x],axis_y,&alpha);
            if(!alpha)continue;
            const size_t at=row+x;
            fb->pixels[at]=alpha==255u?c:avp_hires_alpha_blend_r604(fb->pixels[at],c,alpha);
            if(p->mask)p->mask[(size_t)y*p->mask_stride+x]=1u;
        }
    }
}
static int avp_static_hud_prepared_r635(const AvpStaticHudPassR634 *p,unsigned count)
{
    if(p->mode!=AVP_TEXFILTER_BILINEAR || p->fb->width>4096u ||
       !avp_sprite_rgba_eligible_r567(p->im,p->plan))return 0;
    AvpSpriteAxisR567 axes[4096];unsigned mx[4096];
    for(unsigned x=0;x<p->fb->width;x++){
        const double native_x=((double)x+0.5)*320.0/p->fb->width;
        mx[x]=(unsigned)native_x;
        axes[x]=avp_sprite_axis_r567(native_x/320.0,(unsigned)p->im->width);
    }
    AvpStaticHudPreparedR635 pass={p,axes,mx,avp_sprite_rgba_sparse_r605(p->im,p->fb->width,p->fb->height)};
    avp_raster_spans(avp_static_hud_prepared_rows_r635,&pass,p->fb->height,count);
    return 1;
}
#endif
static void avp_r634_static_hud_composite(AvpStaticHudPassR634 *p,int micro)
{
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
    const uint64_t count=(uint64_t)p->fb->width*p->fb->height;
    if(micro && !r557_surface && p->fb->width>=1920u && p->fb->height>=1080u &&
       count<=UINT_MAX && (!p->mask || p->mask_stride>=p->fb->width)){
#if defined(__x86_64__)
        if(avp_static_hud_prepared_r635(p,(unsigned)count))return;
#endif
        avp_raster_spans(avp_r634_static_hud_rows,p,p->fb->height,(unsigned)count);
        return;
    }
#else
    (void)micro;
#endif
    avp_r634_static_hud_rows(p,0,p->fb->height);
}

/* Composite ONLY static HUD art in screen space. The native dynamic HUD
 * renderer still supplies exact score, bars, tracker, fading icons and text.
 * Skip those regions even if a PNG contains opaque pixels there. */
static int draw_hud_static_png(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                              u32 *mask,unsigned mask_stride)
{
    unsigned sp=(unsigned)player_type>>2;
    if(sp>2u)sp=0u;
    const AvpGpuRgbImage *im=host_hud_static_image(state,sp);
    if(!im||!fb||!fb->pixels||!fb->width||!fb->height)return 0;
    /* A fixed 320x200 mask avoids re-evaluating weapon/map/HUD rectangles
     * for every one of the million-plus output pixels at 1080p. Local to
     * this render call, safe for split-screen/parallel host presentation. */
    unsigned char dynamic[320u*200u];
    for(int sy=14;sy<214;sy++)for(int sx=0;sx<320;sx++)
        dynamic[(size_t)(sy-14)*320u+(unsigned)sx]=(unsigned char)
            hud_dynamic_pixel(sp,sx,sy);
    const unsigned mode=(state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
        (state->host_filter_mask&(1u<<AVP_FILTER_HUD)))?
        AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;
    const AvpFilterDerivatives dd={1.0/fb->width,0,0,1.0/fb->height};
    const AvpFilterPlan plan=avp_filter_plan(im,NULL,dd,mode,0u);
    AvpStaticHudPassR634 pass={.fb=fb,.im=im,.dynamic=dynamic,.plan=plan,
        .mode=mode,.mask=mask,.mask_stride=mask_stride};
    avp_r634_static_hud_composite(&pass,state->host_game_micro_optimization);
    return 1;
}

/* MAZE5 writes the $EC palette index into the HUD layer; zero pixels in
 * that layer are transparent when the Jaguar Object Processor displays it. */
/* One HUD-only compositor bridge for the static brush, live meters,
 * tracker, weapon bars and automap. OFF follows retail Jaguar RMW bit-for-
 * bit; ON substitutes only the destination hue, not the source palette,
 * brightness, ink or underlying world scene. */
static u32 hud_rmw_pixel(const AvpAvpGpuState *state,u32 backdrop,u16 ink)
{
    if(state->host_game_micro_optimization && !state->hud_fixed_hue && k_cry_rgb_ready)
        return avp_micro_cry_rmw(backdrop,ink,state->qconv,state->qconv_size,k_cry_rgb);
    return state->hud_fixed_hue ?
        avp_jaguar_rmw_fixed_hue_xrgb8888(backdrop,ink,state->qconv,state->qconv_size) :
        avp_jaguar_rmw_xrgb8888(backdrop,ink,state->qconv,state->qconv_size);
}

/* Capture every original HUD ink operation while rendering its unchanged
 * native brush. Replay those operations on each host pixel later; unlike
 * enlarging already blended native pixels, this preserves 3D detail visible
 * behind the translucent HUD. */
static void hud_rmw_apply_native(const AvpAvpGpuState *state,
                                  AvpJaguarFramebuffer *fb,size_t offset,u16 ink)
{
    if(direct_hud_ink_r794(fb,offset,ink))return;
    R558HudMap *m=r558_hud_map;
    if(m && m->scratch==fb){
        unsigned x=(unsigned)(offset%320u),y=(unsigned)(offset/320u);
        if(y>=228u)return;
        for(unsigned yy=m->ye[y];yy<m->ye[y+1];yy++)for(unsigned xx=m->xe[x];xx<m->xe[x+1];xx++){
            size_t i=(size_t)yy*m->stride+xx;
            if(avp_native_cry_valid(m->surface,i))avp_r557_blend(m->surface,i,ink,k_cry_rgb);
            else m->surface->rgb[i]=hud_rmw_pixel(state,m->surface->rgb[i],ink);
        }
        fb->pixels[offset]=hud_rmw_pixel(state,fb->pixels[offset],ink);return;
    }
    if(state && state->host_hud_replay_active &&
       fb->width==320u && fb->height==228u)
#ifdef AVP_HUD_SPARSE_GCC
        avp_hud_replay_record_pass(state->host_hud_replay_active,
#else
        avp_gpu_hud_replay_record((AvpHudRmwOps*)state->host_hud_replay_active,
#endif
                                  offset,ink);
    AvpNativeCrySurface *native=r557_for(fb);
    if(native && !state->hud_fixed_hue && avp_native_cry_valid(native,offset))
        avp_r557_blend(native,offset,ink,k_cry_rgb);
    else fb->pixels[offset]=hud_rmw_pixel(state,fb->pixels[offset],ink);
}
static u32 hud_rmw_host_callback(void *context,u32 backdrop,u16 ink)
{
    return hud_rmw_pixel((const AvpAvpGpuState*)context,backdrop,ink);
}

/* R598: only a proven zero scenery cache opts into the extra per-pixel
 * equality check. Actor, weapon and replacement HUD pixels may be nonzero;
 * the exact host/native backdrop comparisons in the filter retain them. */
static void hud_filter_replay_r598(AvpAvpGpuState *state,uint32_t *host,unsigned w,unsigned h,
    const uint32_t *before,const uint32_t *after,const AvpHudRmwOps *ops,
    uint32_t *mask,unsigned stride)
{
    avp_filter_hud_replay_r624(host,w,h,before,after,ops,hud_rmw_host_callback,state,
        mask,stride,state->host_game_micro_optimization && state->host_static_world &&
        state->host_static_world->valid && state->host_static_world->rgb_black,
        state->host_game_micro_optimization);
}

/* The Jaguar map's teammate/player/cheat glyphs retain their authored HUD
 * pixel sizes. When drawing the map at output resolution, expand only these
 * tiny glyphs to their exact native-HUD spans; wall strokes are sampled at
 * host pixel centres separately below. */
/* R826: one ordered full-coverage ink operation per map write. A
 * saturated tape falls back rather than losing overlapping map glyphs. */
static void map_tape_ink_r826(AvpTrackerTapeR824 *t,unsigned x,unsigned y){
    if(x<t->x||y<t->y||x-t->x>=t->w||y-t->y>=t->h){t->overflow=1;return;}
    u32 *v=t->words+(size_t)(y-t->y)*t->w+x-t->x;
    unsigned shift=0;while(shift<30u&&((*v>>shift)&7u))shift+=3u;
    if(shift==30u){t->overflow=1;return;}*v|=4u<<shift;
}
/* Compact automap packet: header, 512x512 bits, 64x64 hatch bytes,
 * exact Q32.32 row starts, then native-resolution glyph operations. */
enum { MAP_BITS_R834=16, MAP_HATCH_R834=8208, MAP_ROWS_R834=9232 };
static void map_pack64_r834(u32 *p,int64_t v){uint64_t u=(uint64_t)v;p[0]=(u32)u;p[1]=(u32)(u>>32);}
static void map_pack_bytes_r834(u32 *p,const u8 *src,size_t n){
    for(size_t i=0;i<n;i+=4u)p[i/4u]=(u32)src[i]|((u32)src[i+1u]<<8u)|((u32)src[i+2u]<<16u)|((u32)src[i+3u]<<24u);
}
enum { MAP_GLYPH_MAX_R839=AVP_NUM_AMPS+AVP_GPU_MAP_TEAMMATES+1u };
static void map_add_glyph_r839(AvpTrackerTapeR824 *t,uint32_t *commands,size_t *n,int x,int y,unsigned type){
    if(x<-7||y<-7||x>=(int)t->words[2]||y>=(int)t->words[3])return;
    if(*n>=MAP_GLYPH_MAX_R839){t->overflow=1;return;}
    commands[(*n)++]=avp_map_glyph_pack_r839(x,y,type);
}
static void hud_map_ink(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                        int x,int y,int x0,int y0,int x1,int y1,
                        u32 *background_mask,unsigned background_stride,AvpTrackerTapeR824 *tape)
{
    unsigned sp;
    size_t di;
    if(x<x0||x>=x1||y<y0||y>=y1||x<0||y<0||!fb||
       (!fb->pixels&&!tape&&!(direct_hud_r794&&direct_hud_r794->target==fb&&fb->width==320u&&fb->height==228u)))return;
    if(tape&&tape->map_words_r834){tape->overflow=1;return;}
    sp=(unsigned)player_type>>2;
    if(sp>2u)sp=0u;
    if(fb->width!=320u||fb->height!=228u){
        unsigned sx0=avp_gpu_hires_automap_edge((unsigned)x,fb->width,320u);
        unsigned sx1=avp_gpu_hires_automap_edge((unsigned)x+1u,fb->width,320u);
        unsigned sy0=avp_gpu_hires_automap_edge((unsigned)y,fb->height,228u);
        unsigned sy1=avp_gpu_hires_automap_edge((unsigned)y+1u,fb->height,228u);
        for(unsigned yy=sy0;yy<sy1;yy++)for(unsigned xx=sx0;xx<sx1;xx++){
            if(tape){map_tape_ink_r826(tape,xx,yy);continue;}
            di=(size_t)yy*fb->width+xx;
            fb->pixels[di]=hud_rmw_pixel(state,fb->pixels[di],state->hud_active_pal[sp][0xecu&31u]);
            if(background_mask)background_mask[(size_t)yy*background_stride+xx]=1u;
        }
        return;
    }
    if((unsigned)x>=fb->width||(unsigned)y>=fb->height)return;
    di=(size_t)y*fb->width+(unsigned)x;
    hud_rmw_apply_native(state,fb,di,state->hud_active_pal[sp][0xecu&31u]);
}

/* The Jaguar expands MAZE5.GAS's one-bit map_data into an 8-bit
 * temporary image before rotating it into HUD.S's per-species map window.
 * Keep this native 320x228 HUD stage independent of world 3D resolution. */
static void overlay_automap(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                            const u8 *maze,u16 mw,u16 mh,double px,double py,
                            double fx,double fy,double rx,double ry,
                            u32 *background_mask,unsigned background_stride,AvpTrackerTapeR824 *tape)
{
    /* HUD.S stores map_info in the 320x200 HUD bitmap's local coords.
     * MAZESCRN.S positions that Object Processor bitmap at Y=14.  The
     * map is drawn over the scene only after this OP translation. */
    int mx0=map_info.x,my0=map_info.y+14,mwpx=map_info.w,mhpx=map_info.h;
    int mcx=mx0+mwpx/2,mcy=my0+mhpx/2;
    int sy,sx;
    u8 completed_hatch[64u*64u];
    uint32_t glyph_commands[MAP_GLYPH_MAX_R839];size_t glyph_count=0;
    u32 viewpoint_x,viewpoint_y;
    s32 viewpoint_sin,viewpoint_cos;
    double zoom=1.0;
    (void)rx;(void)ry;
    /* Original output for single-player and for the default 1x setting. */
    if(state->map_zoom_steps>0)
        for(int z=0;z<state->map_zoom_steps;z++)zoom*=1.25;
    else
        for(int z=0;z>state->map_zoom_steps;z--)zoom/=1.25;
    if(!map_on||!maze||mw==0||mh==0||!state||!fb)return;
    if(state->host_fill_automap_hatch_gaps){
        if(tape&&tape->map_words_r834){
            static _Thread_local AvpMapHatchCacheR839 hatch_cache;
            avp_map_hatch_cached_r839(&hatch_cache,state,maze,mw,mh,completed_hatch);
        }else avp_gpu_automap_hatch_completion(state,maze,mw,mh,completed_hatch);
    }
    viewpoint_x=state->map_smooth_camera?(u32)(px*65536.0):x_pos;
    viewpoint_y=state->map_smooth_camera?(u32)(py*65536.0):y_pos;
    /* sin_d0/cos_d0 are signed 1.15 fixed point (peak 32767).
     * Smooth Presentation must use the same scale: 16384 magnified the
     * automap by 2x whenever interpolation was enabled. */
    viewpoint_sin=state->map_smooth_camera?(s32)(-fy*32767.0):sin_ang;
    viewpoint_cos=state->map_smooth_camera?(s32)(fx*32767.0):cos_ang;
    /* Window-Resolution 3D: draw each *output* map pixel from the original
     * 512x512 explored bitmap. The native 320x228 pass below remains exact
     * when the enhancement is disabled, or when the view is too small. */
    if(state->host_hires_automap && fb->width>320u && fb->height>228u){
        unsigned mx_begin=avp_gpu_hires_automap_edge((unsigned)mx0,fb->width,320u);
        unsigned mx_end=avp_gpu_hires_automap_edge((unsigned)(mx0+mwpx),fb->width,320u);
        unsigned my_begin=avp_gpu_hires_automap_edge((unsigned)my0,fb->height,228u);
        unsigned my_end=avp_gpu_hires_automap_edge((unsigned)(my0+mhpx),fb->height,228u);
        const double xstep=320.0/(double)fb->width/zoom;
        const double xstart=((double)mx_begin+0.5)*320.0/(double)fb->width;
        unsigned sp=(unsigned)player_type>>2;
        u16 ink;
        if(sp>2u)sp=0u;
        ink=state->hud_active_pal[sp][0xecu&31u];
        if(tape&&tape->map_words_r834){
            tape->words[0]=(u32)mx0;tape->words[1]=(u32)my0;
            tape->words[2]=(u32)mwpx;tape->words[3]=(u32)mhpx;
            map_pack_bytes_r834(tape->words+MAP_BITS_R834,state->automap_bits,sizeof state->automap_bits);
            if(state->host_fill_automap_hatch_gaps)map_pack_bytes_r834(tape->words+MAP_HATCH_R834,completed_hatch,sizeof completed_hatch);
        }
        for(unsigned hy=my_begin;hy<my_end;hy++){
            const double ny=((double)hy+0.5)*228.0/(double)fb->height-0.5;
            const double sample_y=(ny-(double)mcy)/zoom+(double)(mhpx/2);
            const double sample_x=(xstart-0.5-(double)mcx)/zoom+(double)(mwpx/2);
            AvpGpuHiresAutomapRow row;
            avp_gpu_hires_automap_row_begin(&row,viewpoint_x,viewpoint_y,
                viewpoint_sin,viewpoint_cos,(unsigned)mwpx,(unsigned)mhpx,
                sample_x,sample_y,xstep);
            if(tape&&tape->map_words_r834){
                u32 *out=tape->words+MAP_ROWS_R834+4u*(hy-my_begin);
                map_pack64_r834(out,row.x);map_pack64_r834(out+2,row.y);
                map_pack64_r834(tape->words+4,row.step_x);map_pack64_r834(tape->words+6,row.step_y);
                continue;
            }
            for(unsigned hx=mx_begin;hx<mx_end;hx++){
                int ix,iy,lit=0;
                avp_gpu_hires_automap_row_next(&row,&ix,&iy);
                if(ix>=0&&iy>=0&&ix<512&&iy<512){
                    lit=(state->automap_bits[(size_t)iy*AVP_AUTOMAP_ROW_BYTES+(unsigned)ix/8u]&
                         (0x80u>>(unsigned)(ix&7)))!=0;
                    if(!lit&&state->host_fill_automap_hatch_gaps&&
                       completed_hatch[(unsigned)(iy>>3)*64u+(unsigned)(ix>>3)]){
                        static const u8 hatch[4]={0x11u,0x22u,0x44u,0x88u};
                        lit=(hatch[iy&3]&(0x80u>>(ix&7)))!=0;
                    }
                }
                if(lit){
                    if(tape){map_tape_ink_r826(tape,hx,hy);continue;}
                    size_t di=(size_t)hy*fb->width+hx;
                    fb->pixels[di]=hud_rmw_pixel(state,fb->pixels[di],ink);
                    if(background_mask)background_mask[(size_t)hy*background_stride+hx]=1u;
                }
            }
        }
    }else for(sy=my0;sy<my0+mhpx;sy++){
        for(sx=mx0;sx<mx0+mwpx;sx++){
            int ix,iy,lit=0;
            /* Keep the MAZE5.GAS 16.16 blitter transformation unchanged.
             * Smooth Presentation substitutes only the host's interpolated
             * player viewpoint; explored map pixels remain simulation-owned. */
            avp_gpu_automap_sample(viewpoint_x,viewpoint_y,viewpoint_sin,viewpoint_cos,
                                   (unsigned)mwpx,(unsigned)mhpx,
                                   (int)lrint((double)(sx-mcx)/zoom)+(mwpx/2),
                                   (int)lrint((double)(sy-mcy)/zoom)+(mhpx/2),&ix,&iy);
            if(ix>=0&&iy>=0&&ix<512&&iy<512){
                lit=(state->automap_bits[(size_t)iy*AVP_AUTOMAP_ROW_BYTES+(unsigned)ix/8u]&
                     (0x80u>>(unsigned)(ix&7)))!=0;
                if(!lit&&state->host_fill_automap_hatch_gaps&&
                   completed_hatch[(unsigned)(iy>>3)*64u+(unsigned)(ix>>3)]){
                    static const u8 hatch[4]={0x11u,0x22u,0x44u,0x88u};
                    lit=(hatch[iy&3]&(0x80u>>(ix&7)))!=0;
                }
            }
            /* MAZE5.GAS writes 0xEC to the PIXEL8 HUD bitmap where a map
             * bit is set, and index zero everywhere else. In the original
             * HUD Object Processor layer zero is transparent: never paint
             * solid black over the 3D world for an absent map bit. */
            if(lit)hud_map_ink(state,fb,sx,sy,mx0,my0,mx0+mwpx,my0+mhpx,
                               background_mask,background_stride,tape);
        }
    }
    /* Project teammate positions through the INVERSE of the unchanged
     * Jaguar MAZE5 fixed-point map transform. Only living same-level
     * participants are submitted by the local multiplayer host. No fog/map reveal. */
    if(!state->map_hide_teammates && state->map_teammate_count){
        double sn=(double)viewpoint_sin,cs=(double)viewpoint_cos;
        double denom=2.0*(sn*sn+cs*cs);
        if(denom>1.0)for(unsigned i=0;i<state->map_teammate_count;i++){
            /* The camera already uses the interpolated host pose. Drawing
             * dots from raw 10-Hz scanner contacts makes them jump relative
             * to the otherwise smooth rotating/translating automap. */
            const AvpGpuMapTeammate *dots=state->map_smooth_camera?
                state->map_teammates_draw:state->map_teammates;
            double dx=((double)(s32)dots[i].x-(double)(s32)viewpoint_x)*8.0;
            double dy=((double)(s32)dots[i].y-(double)(s32)viewpoint_y)*8.0;
            int xx=mcx+(int)lrint(((sn*dx+cs*dy)/denom)*zoom);
            int yy=mcy+(int)lrint(((-cs*dx+sn*dy)/denom)*zoom);
            if(tape&&tape->map_words_r834){map_add_glyph_r839(tape,glyph_commands,&glyph_count,xx-1-mx0,yy-1-my0,AVP_MAP_GLYPH_DOT_R839);continue;}
            for(int cy=0;cy<2;cy++)for(int cx=0;cx<2;cx++)
                hud_map_ink(state,fb,xx-1+cx,yy-1+cy,
                            mx0,my0,mx0+mwpx,my0+mhpx,background_mask,background_stride,tape);
        }
    }
    /* R227 cheat: the POSITION rotates with the Jaguar map, but the glyph
     * never does. Every label is an upright 5x7 HUD raster centered on its
     * actor's actual 16.16 position, not on its tile. Smooth presentation
     * interpolates the SAME AMP snapshot/generation as the 3D sprite pass. */
    if(state->host_show_enemies_on_map){
        static const u8 rows[6][7]={
          {14,17,17,31,17,17,17}, /* A */
          {14,17,17,17,21,18,13}, /* Q */
          {31,16,16,30,16,16,16}, /* F */
          {31,16,16,30,16,16,31}, /* E */
          {17,27,21,21,17,17,17}, /* M */
          {30,17,17,30,16,16,16}  /* P */
        };
        for(unsigned ai=0;ai<AVP_NUM_AMPS;ai++){
            const AvpAmp *a=&level1amps[ai];
            s32 ex=a->xpos,ey=a->ypos;
            int gx,gy,gi;
            char letter=avp_gpu_automap_enemy_letter(a);
            if(!letter)continue;
            if(state->map_smooth_camera && state->have_prev_sim &&
               state->amp_prev_generation[ai]==avp_amp_slot_generation(ai)){
                avp_r571_actor_xy(state->amp_prev_x[ai],state->amp_prev_y[ai],
                    &ex,&ey,state->render_alpha,state->host_game_micro_optimization);
            }
            switch(letter){case 'A':gi=0;break;case 'Q':gi=1;break;
                case 'F':gi=2;break;case 'E':gi=3;break;
                case 'M':gi=4;break;default:gi=5;break;}
            if(!avp_gpu_automap_enemy_screen((s32)viewpoint_x,(s32)viewpoint_y,
                viewpoint_sin,viewpoint_cos,zoom,ex,ey,mcx,mcy,&gx,&gy))continue;
            /* Center-coordinate clipping also bounds the glyph draw work. */
            if(gx<mx0-2||gx>=mx0+mwpx+2||gy<my0-3||gy>=my0+mhpx+3)continue;
            if(tape&&tape->map_words_r834){map_add_glyph_r839(tape,glyph_commands,&glyph_count,gx-2-mx0,gy-3-my0,(unsigned)gi);continue;}
            for(int row=0;row<7;row++)for(int col=0;col<5;col++)
                if(rows[gi][row] & (1u<<(4-col)))
                    hud_map_ink(state,fb,gx+col-2,gy+row-3,
                                mx0,my0,mx0+mwpx,my0+mhpx,background_mask,background_stride,tape);
        }
    }
    /* MAZE5.GAS ends with a distinct 2x2 player blit at the centre. */
    if(tape&&tape->map_words_r834){
        map_add_glyph_r839(tape,glyph_commands,&glyph_count,mcx-1-mx0,mcy-1-my0,AVP_MAP_GLYPH_DOT_R839);
        const size_t n=avp_map_glyph_build_r839(tape->words,tape->capacity,MAP_ROWS_R834+4u*(size_t)tape->h,(unsigned)mwpx,(unsigned)mhpx,glyph_commands,glyph_count);
        if(!n)tape->overflow=1;else tape->map_words_r834=n;
        return;
    }
    for(int yy=0;yy<2;yy++)for(int xx=0;xx<2;xx++)
        hud_map_ink(state,fb,mcx-1+xx,mcy-1+yy,
                    mx0,my0,mx0+mwpx,my0+mhpx,background_mask,background_stride,tape);
}

/* Jaguar MAZESCRN.S places the 320x200 HUD object at screen Y=14.
 * MAZE4 tracker coordinates below are HUD-local, just like weapon bar Y.
 * Apply the offset to the whole dynamic scanner, not just its static brushes. */
enum { TRACKER_HUD_SCREEN_Y = 14 };

/* MAZE4 paints the original scanner into an indexed HUD scratch picture;
 * the Jaguar Object Processor composites that finished picture once.  R105
 * instead blended each brush, compass line, blip and digit directly into
 * already-composited world pixels.  Multiple non-opaque overlays compounded
 * the CRY RMW shade and produced bright square numeral cells. */
enum { TRACKER_TILE_X=16, TRACKER_TILE_Y=111,
       TRACKER_TILE_W=112, TRACKER_TILE_H=89 };
typedef struct AvpTrackerCanvas { u8 pixel[TRACKER_TILE_W*TRACKER_TILE_H]; } AvpTrackerCanvas;

static void tracker_put(AvpTrackerCanvas *canvas,int x,int y,u8 pixel)
{
    if(!canvas||x<TRACKER_TILE_X||x>=TRACKER_TILE_X+TRACKER_TILE_W||
       y<TRACKER_TILE_Y||y>=TRACKER_TILE_Y+TRACKER_TILE_H)return;
    canvas->pixel[(size_t)(y-TRACKER_TILE_Y)*TRACKER_TILE_W+(unsigned)(x-TRACKER_TILE_X)]=pixel;
}

static void tracker_blit_indexed(AvpTrackerCanvas *canvas,
                                 const u8 *src,size_t src_size,int sw,int sh,int dx,int dy)
{
    if(!canvas||!src||sw<=0||sh<=0||src_size<(size_t)sw*(size_t)sh)return;
    for(int y=0;y<sh;y++)for(int x=0;x<sw;x++){
        u8 pi=src[(size_t)y*(size_t)sw+(size_t)x];
        if(pi)tracker_put(canvas,dx+x,dy+y,pi);
    }
}

/* MAZE4 operates on the 320x200 *HUD bitmap*, not on the displayed frame.
 * The upper and lower scanner brushes abut at HUD-local y=175.  The Jaguar
 * OP's 14-pixel vertical offset belongs solely in tracker_composite().
 * Applying it here as well (R106) displaced both brushes and clipped the
 * meter panel, leaving the distance glyphs on top of the wrong artwork. */
/* Retail GPU trace, HUD-local coordinates: FILES 192/193/196 are
 * unconditional byte copies (B_CMD $01800601). FILES 194 is the selective
 * late foreground restore (B_CMD $09800609, source zero inhibited). */
static void tracker_copy_indexed(AvpTrackerCanvas *canvas,
                                 const u8 *src,size_t src_size,int sw,int sh,int dx,int dy)
{
    if(!canvas||!src||sw<=0||sh<=0||src_size<(size_t)sw*(size_t)sh)return;
    for(int y=0;y<sh;y++)for(int x=0;x<sw;x++)
        tracker_put(canvas,dx+x,dy+y,src[(size_t)y*(size_t)sw+(size_t)x]);
}
static void tracker_restore_upper(const AvpAvpGpuState *state,AvpTrackerCanvas *canvas)
{
    tracker_copy_indexed(canvas,state->tracker_base1,state->tracker_base1_size,
                         96,64,16,111);
}
static void tracker_restore_lower(const AvpAvpGpuState *state,AvpTrackerCanvas *canvas)
{
    tracker_copy_indexed(canvas,state->tracker_base2,state->tracker_base2_size,
                         96,25,16,175);
    tracker_copy_indexed(canvas,state->tracker_basex,state->tracker_basex_size,
                         16,2,112,198);
    tracker_blit_indexed(canvas,state->tracker_kill,state->tracker_kill_size,
                         80,10,24,165);
}

/* Enhanced contacts occur at the original contact layer, after upper
 * art/sweep but before the three late blits. The upper brush is NOT an
 * occluder. Match the byte ownership of those late blits, not their RGB. */
static int tracker_foreground_blocks(const AvpAvpGpuState *state,int x,int y)
{
    if(!state)return 0;
    if(x>=16&&x<112&&y>=175&&y<200)
        return state->tracker_base2 && state->tracker_base2_size>=96u*25u;
    if(x>=112&&x<128&&y>=198&&y<200)
        return state->tracker_basex && state->tracker_basex_size>=16u*2u;
    return x>=24&&x<104&&y>=165&&y<175&&
        state->tracker_kill && state->tracker_kill_size>=80u*10u &&
        state->tracker_kill[(size_t)(y-165)*80u+(unsigned)(x-24)]!=0;
}

static int tracker_bit(const u8 *src,size_t src_size,int stride_bytes,int x,int y)
{
    size_t off;
    if(!src||x<0||y<0||stride_bytes<=0)return 0;
    off=(size_t)y*(size_t)stride_bytes+(unsigned)x/8u;
    if(off>=src_size)return 0;
    return (src[off]&(u8)(0x80u>>((unsigned)x&7u)))!=0;
}

static int hud_font1_bit(const u8 *font,size_t font_size,int stride_bytes,int x,int y)
{
    size_t off;
    if(!font||x<0||y<0||stride_bytes<=0)return 0;
    off=(size_t)y*(size_t)stride_bytes+(unsigned)x/8u;
    if(off>=font_size)return 0;
    return (font[off]&(u8)(0x80u>>((unsigned)x&7u)))!=0;
}

static void hud_put_palette_index(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                                  unsigned sp,int x,int y,u8 pixel)
{
    size_t di;unsigned idx;
    if(!state||!fb||sp>=3u||x<0||y<0||x>=(int)fb->width||y>=(int)fb->height)return;
    idx=(unsigned)pixel&31u;di=(size_t)y*fb->width+(unsigned)x;
    hud_rmw_apply_native(state,fb,di,state->hud_active_pal[sp][idx]);
}

static void tracker_composite(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                              const AvpTrackerCanvas *canvas)
{
    if(!state||!fb||!canvas)return;
    for(int y=0;y<TRACKER_TILE_H;y++)for(int x=0;x<TRACKER_TILE_W;x++){
        u8 pi=canvas->pixel[(size_t)y*TRACKER_TILE_W+(unsigned)x];
        if(pi)hud_put_palette_index(state,fb,0,TRACKER_TILE_X+x,
                                     TRACKER_TILE_Y+y+TRACKER_HUD_SCREEN_Y,pi);
    }
}

static void hud_draw_decimal_1bpp(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                                  unsigned sp,const u8 *font,size_t font_size,int font_stride,
                                  unsigned value,unsigned digits,int x,int y,int char_w,int char_h,
                                  int spacing,int suppress_zeroes,int draw_bg,u8 bg,u8 fg)
{
    unsigned pow10=1u;
    int found=0;
    if(!font||digits==0u)return;
    for(unsigned i=1u;i<digits;i++)pow10*=10u;
    for(unsigned pos=0;pos<digits;pos++){
        unsigned d=pow10?value/pow10:value;
        if(pow10)value%=pow10;
        if(pow10>1u)pow10/=10u;else pow10=0u;
        if(d>9u)d=9u;
        if(pos+1u==digits||d!=0u)found=1;
        if(draw_bg)for(int yy=0;yy<char_h;yy++)for(int xx=0;xx<char_w;xx++)hud_put_palette_index(state,fb,sp,x+xx,y+yy,bg);
        if(!suppress_zeroes||found){int sx=(int)d*char_w;for(int yy=0;yy<char_h;yy++)for(int xx=0;xx<char_w;xx++)if(hud_font1_bit(font,font_size,font_stride,sx+xx,yy))hud_put_palette_index(state,fb,sp,x+xx,y+yy,fg);}
        x+=char_w+spacing;
    }
}

static void hud_draw_decimal_8bpp(const AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                                  unsigned sp,const u8 *font,size_t font_size,int font_stride,
                                  unsigned value,unsigned digits,int x,int y,int char_w,int char_h,
                                  int suppress_zeroes)
{
    unsigned pow10=1u;int found=0;
    if(!font||digits==0u)return;
    for(unsigned i=1u;i<digits;i++)pow10*=10u;
    for(unsigned pos=0;pos<digits;pos++){
        unsigned d=pow10?value/pow10:value;
        if(pow10)value%=pow10;
        if(pow10>1u)pow10/=10u;else pow10=0u;
        if(d>9u)d=9u;
        if(pos+1u==digits||d!=0u)found=1;
        if(!suppress_zeroes||found){int sx=(int)d*char_w;for(int yy=0;yy<char_h;yy++)for(int xx=0;xx<char_w;xx++){size_t off=(size_t)yy*(size_t)font_stride+(size_t)(sx+xx);if(off<font_size&&font[off])hud_put_palette_index(state,fb,sp,x+xx,y+yy,font[off]);}}
        x+=char_w;
    }
}

/* OVERS.DB::tinyfont has 16 bytes per row, five rows, and 8 source bits
 * per character; the first four pixels are its actual 3px numeral + spacing.
 * MAZE4's tracker packs the two hundredths into adjoining 4px cells.
 * Do not paint overlapping eight-pixel backgrounds across the preceding digit. */
static void tracker_draw_hundredths(const AvpAvpGpuState *state,AvpTrackerCanvas *canvas,
                                    unsigned hundredths,int x,int y)
{
    if(!state||!state->hud_tiny_font||state->hud_tiny_font_size<80u)return;
    for(unsigned pos=0;pos<2u;pos++){
        unsigned digit=(pos==0u)?((hundredths/10u)%10u):(hundredths%10u);
        for(int yy=0;yy<5;yy++)for(int xx=0;xx<4;xx++){
            int sx=(int)digit*8+xx;
            u8 ink=hud_font1_bit(state->hud_tiny_font,state->hud_tiny_font_size,16,sx,yy)?0xe3u:0xebu;
            tracker_put(canvas,x+(int)pos*4+xx,y+yy,ink);
        }
    }
}

static void tracker_draw_whole(const AvpAvpGpuState *state,AvpTrackerCanvas *canvas,
                               unsigned whole,int x,int y)
{
    if(!state||!state->hud_score_font[0]||state->hud_score_font_size[0]<90u)return;
    /* The Marine HUD stores ten adjacent 8x9 1bpp numeral glyphs.  Replace
     * both complete digit cells *in the indexed picture*, retaining the
     * original $EB background and $E3 foreground pixels. */
    for(unsigned pos=0;pos<2u;pos++){
        unsigned d=(pos==0u)?((whole/10u)%10u):(whole%10u);
        for(int yy=0;yy<9;yy++)for(int xx=0;xx<8;xx++){
            u8 ink=hud_font1_bit(state->hud_score_font[0],state->hud_score_font_size[0],10,(int)d*8+xx,yy)?0xe3u:0xebu;
            tracker_put(canvas,x+(int)pos*10+xx,y+yy,ink);
        }
    }
}

/* MAZE4 uses a 16.16 Blitter line: rounded half-pixel origin, Q15
 * rotation, positive major-axis increment, signed truncated minor slope,
 * ceil(major extent)+1 samples. Reconstructed from 493 retail commands. */
static const int tracker_compass_lines[][4]={
        {0,-14,0,-29},{-3,-31,3,-31},{-1,-32,1,-32},{-2,-33,2,-33},{-1,-35,1,-35},{0,-34,0,-37},
        {-14,0,-33,0},{-34,-3,-35,0},{-35,0,-34,3},{-37,0,-36,-3},{-36,-4,-35,-5},{-37,0,-36,3},{-36,4,-35,5},
        {14,0,33,0},{34,-3,35,0},{35,0,34,3},{37,0,36,-3},{36,-4,35,-5},{37,0,36,3},{36,4,35,5},
        {0,14,0,33},{-3,34,0,35},{0,35,3,34},
        {10,-10,27,-27},{-10,-10,-27,-27},{10,10,27,27},{-10,10,-27,27},
        {-1,0,1,0},{0,-1,0,1}
    };
typedef struct TrackerCompassLine {
    s32 x,y,dx,dy; unsigned count;
} TrackerCompassLine;

static TrackerCompassLine tracker_compass_line(unsigned i,s32 sn,s32 cs)
{
    const int *v=tracker_compass_lines[i];
    /* Original table is horizontally mirrored relative to the old PC table.
     * Preserve the retail segment order and major-axis tie direction. */
    s32 x0=(64*65536+32768)+2*(-v[0]*cs-v[1]*sn);
    s32 y0=(154*65536+32768)+2*(v[1]*cs-v[0]*sn);
    s32 x1=(64*65536+32768)+2*(-v[2]*cs-v[3]*sn);
    s32 y1=(154*65536+32768)+2*(v[3]*cs-v[2]*sn);
    s32 dx=x1-x0,dy=y1-y0;
    int vertical=abs(dy)>=abs(dx);
    if((vertical?dy:dx)<0){x0=x1;y0=y1;dx=-dx;dy=-dy;}
    s32 major=vertical?dy:dx;
    TrackerCompassLine line={x0,y0,0,0,1};
    if(major){
        line.dx=(s32)((int64_t)dx*65536/major);
        line.dy=(s32)((int64_t)dy*65536/major);
        line.count=(unsigned)((major+65535)/65536)+1u;
    }
    return line;
}
static void tracker_draw_compass_q15(AvpTrackerCanvas *canvas,s32 sn,s32 cs)
{
    for(unsigned i=0;i<sizeof tracker_compass_lines/sizeof tracker_compass_lines[0];i++){
        TrackerCompassLine l=tracker_compass_line(i,sn,cs);
        for(unsigned j=0;j<l.count;j++,l.x+=l.dx,l.y+=l.dy){
            int x=l.x/65536,y=l.y/65536;
            if(x>=16&&x<112&&y>=111&&y<200)tracker_put(canvas,x,y,0xeau);
        }
    }
}
static void tracker_heading_q15(const AvpAvpGpuState *state,double fx,double fy,s32 *out_sn,s32 *out_cs)
{
    s32 sn,cs;
    if(state&&(state->map_smooth_camera||state->host_continuous_heading)){
        /* PC-only interpolation stays continuous up to Q15 precision. */
        sn=(s32)lrint(-fy*32767.0);cs=(s32)lrint(fx*32767.0);
    }else{
        /* The camera basis is derived from the negative guest angle. Use the
         * original game lookup rather than floating-point rotation. */
        u16 heading=(u16)(s32)lrint(-atan2(fy,fx)*(65536.0/(2.0*M_PI)));
        sn=sin_d0(heading);cs=cos_d0(heading);
    }
    *out_sn=sn;*out_cs=cs;
}
static void tracker_draw_compass(const AvpAvpGpuState *state,AvpTrackerCanvas *canvas,double fx,double fy){
    s32 sn,cs;tracker_heading_q15(state,fx,fy,&sn,&cs);tracker_draw_compass_q15(canvas,sn,cs);
}
static void tracker_draw_ring(AvpAvpGpuState *state,AvpTrackerCanvas *canvas)
{
    const unsigned frame=avp_hud_tracker_frame()&7u;
    const size_t frame_bytes=16u*60u;
    if(state&&state->tracker_ring&&state->tracker_ring_size>=(size_t)(frame+1u)*frame_bytes){
        for(unsigned y=0;y<60u;y++)for(unsigned x=0;x<128u;x++)
            if(avp_gpu_tracker_ring_bit(state->tracker_ring,state->tracker_ring_size,frame,x,y))
                tracker_put(canvas,24+(int)x,115+(int)y,0xedu);
    }else{
        /* Retain a minimal ring in asset-free diagnostic geometry only. */
        int r=7+(int)frame*4;
        for(int d=0;d<360;d+=5){double q=(double)d*(M_PI/180.0);
            int x=64+(int)lrint(cos(q)*r),y=154+(int)lrint(sin(q)*r);
            if(x>=16&&x<112&&y>=111&&y<200)
                tracker_put(canvas,x,y,0xedu);
        }
    }
}

u32 avp_gpu_tracker_nearest_contact(u32 xpos,u32 ypos,u32 angle)
{
    const u16 heading=(u16)(angle>>16);
    const s32 cs=cos_d0(heading),sn=sin_d0(heading);
    u32 nearest=AVP_TRACKER_MAX_Q16;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        const AvpAmp *a=&level1amps[i];
        AvpTrackerContactQ8 contact;
        if(!(a->mode||a->host_static)||!(a->flags&(1u<<AMP_MOTION)))continue;
        if(avp_tracker_project_world((u32)a->xpos,(u32)a->ypos,xpos,ypos,cs,sn,&contact)&&
           contact.distance<nearest)nearest=contact.distance;
    }
    return nearest;
}

/* Native camera coordinates are the unsigned 16.16 renderer inputs. Smooth
 * Presentation/Enhanced Analog Controls and PC-only peers retain their
 * previous continuous projection. Native actors use the original MAZE1 GMP
 * calculation followed by the original MAZE4 contact operation. */
static int tracker_native_camera(const AvpAvpGpuState *state)
{
    return !state||(!state->map_smooth_camera&&!state->host_continuous_heading);
}
static u16 tracker_camera_heading(double fx,double fy)
{
    return (u16)(s32)lrint(-atan2(fy,fx)*(65536.0/(2.0*M_PI)));
}
static u32 tracker_camera_position(double p)
{
    /* Native renderer receives an exact 16.16 position; diagnostic views
       may pass signed positions, which retain the same guest bit pattern. */
    return (u32)llrint(p*65536.0);
}

/* Multiplayer extension: living same-level participants are supplied in
 * the per-view roster, independently of the original AMP allocator.  The
 * unchanged single-player path still uses the original AMP-only scanner. */
u32 avp_gpu_tracker_nearest_contact_for_view(const AvpAvpGpuState *state,
    u32 xpos,u32 ypos,u32 angle)
{
    double nearest=(double)avp_gpu_tracker_nearest_contact(xpos,ypos,angle)/65536.0;
    const double px=(double)(s32)xpos/65536.0,py=(double)(s32)ypos/65536.0;
    const double radians=-(double)((u16)(angle>>16))*(2.0*M_PI/65536.0);
    const double fx=cos(radians),fy=sin(radians),rx=-fy,ry=fx;
    if(state)for(unsigned i=0;i<state->map_teammate_count;i++){
        const double dx=(double)(s32)state->map_teammates[i].x/65536.0-px;
        const double dy=(double)(s32)state->map_teammates[i].y/65536.0-py;
        const double d=avp_gpu_tracker_contact_metres(dx*rx+dy*ry,dx*fx+dy*fy);
        if(d<nearest)nearest=d;
    }
    return (u32)lrint(nearest*65536.0);
}

static int overlay_motion_tracker_r848(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,double px,double py,
                                   double fx,double fy,double rx,double ry,u32 *packet)
{
    const double max_m=15.0;
    /* MAZE4.GAS assembles MT_RESCALE with integer division: (35*256)/15.
     * The preceding double expression rounded 35.5/15 and shifted blips. */
    const double rescale=(double)(((79-8)/2)*256/15)/256.0;
    const int xc=64,yc=154;
    const int native_camera=tracker_native_camera(state);
    const u16 heading=tracker_camera_heading(fx,fy);
    const s32 cs=cos_d0(heading),sn=sin_d0(heading);
    const u32 camera_x=tracker_camera_position(px),camera_y=tracker_camera_position(py);
    double nearest=max_m;
    AvpTrackerCanvas canvas={{0}},upper={{0}};
    const int hires=state&&state->host_hires_motion_tracker&&state->host_hud_full_resolution&&fb->width>320u&&fb->height>228u;
    u32 *owned=NULL;
    if(hires&&!packet){owned=calloc(avp_tracker_words_r848(fb->width,fb->height),sizeof(u32));packet=owned;}
    const int geometry=hires&&packet;
    unsigned i;
    if(player_type!=PT_HUMAN||!show_mt){free(owned);return 0;}

    /* FILES 192 is copied BEFORE the compass/sweep/contacts. */
    if(geometry)tracker_restore_upper(state,&upper);
    else{tracker_restore_upper(state,&canvas);tracker_draw_compass(state,&canvas,fx,fy);}

    /* MAZE4.GAS draws the allscope ring *before* creature dots, so the
       latter stay visible when the two brushes overlap. */
    tracker_draw_ring(state,&canvas); /* R849: retain the original sweep texture. */

    /* All native AMPs first, then the multiplayer host's filtered roster.
     * The latter contains only living same-level participants (co-op AND
     * Deathmatch), not the visual corpse sprites or a different level's
     * actors. Both use the original BLIPS brush and the same 15-m range. */
    for(i=0;i<AVP_NUM_AMPS+(state?state->map_teammate_count:0u);i++){
        double dx,dy,lat,fwd,mx,my,len;
        int sx,sy;
        unsigned phase;
        if(i<AVP_NUM_AMPS){
            const AvpAmp *a=&level1amps[i];
            if(!(a->mode||a->host_static)||!(a->flags&(1u<<AMP_MOTION)))continue;
            if(native_camera){
                AvpTrackerContactQ8 contact;
                if(!avp_tracker_project_world((u32)a->xpos,(u32)a->ypos,camera_x,camera_y,cs,sn,&contact))continue;
                len=(double)contact.distance/65536.0;
                sx=contact.x+4;sy=contact.y+3;phase=contact.phase;
                goto draw_contact;
            }
            dx=(double)a->xpos/65536.0-px;dy=(double)a->ypos/65536.0-py;
        }else{
            const AvpGpuMapTeammate *a=&state->map_teammates[i-AVP_NUM_AMPS];
            dx=(double)(s32)a->x/65536.0-px;
            dy=(double)(s32)a->y/65536.0-py;
        }
        lat=dx*rx+dy*ry; fwd=dx*fx+dy*fy;
        mx=lat*3.0; my=fwd*3.0;
        len=avp_gpu_tracker_contact_metres(lat,fwd);
        if(len>=max_m)continue;
        sx=xc+(int)lrint(mx*rescale);sy=yc-(int)lrint(my*rescale);
        phase=avp_gpu_tracker_blip_index((s16)(s32)lrint(lat*256.0),
                                         (s16)(s32)lrint(fwd*256.0));
      draw_contact:
        if(len<nearest)nearest=len;
        {
         if(!(state&&state->host_hires_tracker_blips_active)){
         if(state&&state->tracker_blips&&state->tracker_blips_size>=56u){
             for(int yy=0;yy<7;yy++)for(int xx=0;xx<8;xx++)
                 if(tracker_bit(state->tracker_blips,state->tracker_blips_size,8,(int)phase*8+xx,yy))
                     if(sx-4+xx>=16&&sx-4+xx<112&&sy-3+yy>=111&&sy-3+yy<200)
                         tracker_put(&canvas,sx-4+xx,sy-3+yy,0xecu);
         }else{
             for(int yy=0;yy<7;yy++)for(int xx=0;xx<8;xx++)
                 if((((xx+yy+(int)phase)&3)==0)||((xx==3||xx==4)&&(yy>=2&&yy<=4)))
                     if(sx-4+xx>=16&&sx-4+xx<112&&sy-3+yy>=111&&sy-3+yy<200)
                         tracker_put(&canvas,sx-4+xx,sy-3+yy,0xecu);
         }
         }
        }
    }
    /* The nearest-contact handoff for tracker SFX happens at the original
       HUD_EV_TRACKER/TC simulation event, not in this presentation function. */

    /* Retail late blits: FILES 193, 196, then selective FILES 194. */
    tracker_restore_lower(state,&canvas);

    /* MAZE4 prints the nearest contact in two 8x9 main digits at local (48,184)
       followed by two 4x5 hundredths at local (70,188).  The main digits use the
       Marine score font; the small digits use OVERS.DB::tinyfont.  The GPU
       uses $EB as background and $E3 as foreground, whose low five bits are
       the HUD CLUT/RMW indices consumed by the hosted Jaguar compositor. */
    if(state&&state->hud_score_font[0]&&state->hud_score_font_size[0]>=90u){
        u32 nd=(u32)lrint(nearest*65536.0);unsigned whole=(nd>>16)&0xffffu;
        unsigned hundredths=(unsigned)((((u64)(nd&0xffffu))*100u)>>16);
        tracker_draw_whole(state,&canvas,whole,48,184);
        tracker_draw_hundredths(state,&canvas,hundredths,70,188);
    }
    /* One RMW pass, just as with the original Jaguar HUD bitmap/OP layer. */
    if(geometry){
        const unsigned w=fb->width,h=fb->height;
        u8 blocked[TRACKER_TILE_W*TRACKER_TILE_H];
        avp_tracker_packet_init_r848(packet,w,h,state->hud_active_pal[0][0xeau&31u],0u);
        for(unsigned y=0;y<TRACKER_TILE_H;y++)for(unsigned x=0;x<TRACKER_TILE_W;x++){
            unsigned j=y*TRACKER_TILE_W+x;
            blocked[j]=(u8)(canvas.pixel[j]!=0||tracker_foreground_blocks(state,x+16,y+111));
            u8 pi=blocked[j]?canvas.pixel[j]:upper.pixel[j];
            packet[AVP_TRACKER_R848_HEADER+j]=pi?state->hud_active_pal[0][pi&31u]:0u;
        }
        s32 cs,sn;tracker_heading_q15(state,fx,fy,&sn,&cs);
        for(unsigned j=0;j<sizeof tracker_compass_lines/sizeof tracker_compass_lines[0];j++){
            const int *v=tracker_compass_lines[j];
            double x0=64.5+2.0*(-v[0]*cs-v[1]*sn)/65536.0,y0=168.5+2.0*(v[1]*cs-v[0]*sn)/65536.0;
            double x1=64.5+2.0*(-v[2]*cs-v[3]*sn)/65536.0,y1=168.5+2.0*(v[3]*cs-v[2]*sn)/65536.0;
            avp_tracker_line_r848(packet,w,h,blocked,x0,y0,x1,y1,1);
        }
        if(fb->pixels){
            const int linear=state->host_filter_mode==AVP_TEXFILTER_BILINEAR && (state->host_filter_mask&(1u<<AVP_FILTER_HUD));
            unsigned x0=avp_tracker_edge_r848(15,w,320),y0=avp_tracker_edge_r848(124,h,228);
            unsigned x1=avp_tracker_edge_r848(129,w,320),y1=avp_tracker_edge_r848(215,h,228);
            for(unsigned y=y0;y<y1;y++)for(unsigned x=x0;x<x1;x++){
                size_t at=(size_t)y*w+x;
                fb->pixels[at]=avp_tracker_composite_r849(packet,x,y,w,h,linear,fb->pixels[at],hud_rmw_host_callback,state);
            }
        }
    }else if(hires){ /* Allocation failure: do not write native coordinates into a host viewport. */
        return 0;
    }else tracker_composite(state,fb,&canvas);
    free(owned);return 1;
}
static void overlay_motion_tracker(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,double px,double py,
                                   double fx,double fy,double rx,double ry){
    (void)overlay_motion_tracker_r848(state,fb,px,py,fx,fy,rx,ry,NULL);
}

/* All HUD positions in HUD.S/MAZE4.GAS are authored for 320x228.  Draw
 * against one native surface, not partly in host pixels and partly native. */
/* The tracker is a separate overlay over the Marine's native HUD bitmap.
 * Retail HUD record 185 has the x=78..79 divider through local y=111..197;
 * the original tracker occupies that area using the separate FILES 192/193
 * brushes.  Its transparent pixels cannot erase the main HUD divider.
 *
 * NOTE: overlay_hud_native() supplies *screen-space* Y (the loop begins at
 * y=14), while the retail HUD and tracker coordinates are HUD-LOCAL.  R108
 * compared those screen coordinates directly against 111..197, leaving the
 * last 14 rows of the unwanted line visible across the meter readout.
 * Convert the bounds once; retain the bottom border at local y=198..199. */
/* In retail MAZE4 the scanner brushes replace a rectangle of the 320x200
 * indexed Marine HUD picture before the single Jaguar OP RMW composite.
 * The PC port must therefore omit ALL original HUD pixels inside that
 * rectangle, not merely the x=78..79 divider. Otherwise every pixel where
 * the base HUD border and the scanner overlap is blended twice, making the
 * left circular outline and lower frame unnaturally bright. The C4 scbasex
 * strip adds the final 16x2 pixels at HUD-local x=112..127, y=198..199.
 * Screen coordinates are exactly HUD-local Y + the OP's 14-pixel offset.
 * Tracker-off and other species HUDs must be byte-for-byte unaffected. */
static int tracker_replaces_main_hud_pixel(unsigned species,int tracker_visible,
                                           int x,int screen_y)
{
    const int y=screen_y-TRACKER_HUD_SCREEN_Y;
    if(species!=0u||!tracker_visible)return 0;
    return (x>=16&&x<112&&y>=111&&y<200) ||
           (x>=112&&x<128&&y>=198&&y<200);
}

static void overlay_hud_native(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                        const u8 *maze,u16 mw,u16 mh,double px,double py,
                        double fx,double fy,double rx,double ry,unsigned logical_level,
                        int defer_map_and_tracker)
{
    (void)logical_level; /* Rendering now reads the per-level explored bitmap. */
    unsigned sp=(unsigned)player_type>>2;
    const u8 *base;
    size_t n;
    u16 rmwpal[32];
    if(sp>2u)sp=0u;
    for(unsigned species=0;species<3u;species++)
        avp_jaguar_build_hud_rmw_palette(state->hud_pal_cry[species],(int)hud_bright,state->hud_active_pal[species]);
    memcpy(rmwpal,state->hud_active_pal[sp],sizeof(rmwpal));
    base=state->hud_base[sp];n=state->hud_base_size[sp];
    if(base&&n>=320u*200u){
#if defined(__linux__)
        if(state->host_game_micro_optimization){
            u8 excluded[320u*200u];
            avp_micro_hud_exclusions(excluded,sp,show_mt!=0,state->predator_scope_valid,
                nrg_x,nrg_y,nrg_barwidth,nrg_height,ammo_info,num_weps);
            for(int y=14;y<214;y++)for(int x=0;x<320;x++){
                size_t i=(size_t)(y-14)*320u+(size_t)x;
                u8 pi=base[i];
                if(!pi||excluded[i])continue;
                if(state->host_replace_hud_static&&!hud_selected_dynamic_pixel_r850(state,sp,x,y))continue;
                pi=avp_gpu_weapon_icon_pixel(pi,sp,x,y-14,cur_weps,
                    inwep_no,inwep_bright,outwep_no,outwep_bright);
                if(sp==2u)pi=avp_gpu_predator_faded_icon(pi,x,y-14,invis_bright,medpak_bright);
                if(pi)hud_rmw_apply_native(state,fb,(size_t)y*320u+(size_t)x,rmwpal[pi&31u]);
            }
        }else
#endif
        for(int y=14;y<214;y++)for(int x=0;x<320;x++){
            u8 pi=base[(size_t)(y-14)*320u+(size_t)x];
            /* The retail HUD brushes contain demonstration numerals in
               their score/security fields.  HUD.S::print_18/print_88
               overwrites those pixels *in the HUD bitmap*, not directly
               at screen origin.  Leave their pixels transparent here and
               draw the current values at HUD-local Y plus the +14 OP Y. */
            int value_cell=(sp==0u && ((x>=151&&x<231&&y>=22&&y<31) ||
                                        (x>=43&&x<59&&y>=104&&y<113))) ||
                           (sp==1u && x>=148&&x<228&&y>=24&&y<34) ||
                           (sp==2u && x>=111&&x<221&&y>=24&&y<36);
            /* UpdtNrg clears the entire former energy strip in hud_pic
             * before copying the visible part of its animated frame.  An
             * unmodified FILES HUD brush must not restore old bar pixels. */
            int energy_cell=(x>=nrg_x&&x<nrg_x+nrg_barwidth&&
                             y>=nrg_y+14&&y<nrg_y+14+nrg_height);
            /* HP2 also clears both 43-pixel acoustic scan rows before
             * drawing the two short spans between successive samples. */
            /* The authored Predator sound trace is a retained 43x45 raster,
             * not a static illustration with only its last two rows erased. */
            int meter_cell=(sp==2u&&state->predator_scope_valid&&
                            x>=AVP_PRED_SCOPE_X&&x<AVP_PRED_SCOPE_X+AVP_PRED_SCOPE_W&&
                            y>=AVP_PRED_SCOPE_Y+14&&y<AVP_PRED_SCOPE_Y+14+AVP_PRED_SCOPE_H);
            int ammo_cell=0;
            for(int wi=0;wi<num_weps&&wi<6;wi++){
                const AvpAmmoInfo *a=&ammo_info[wi];
                if(x>=a->x&&x<a->x+44&&y>=a->y+14&&y<a->y+22){
                    ammo_cell=1;break;
                }
            }
            /* PX HUD icons are sourced from the cartridge HUD picture and
             * shaded in-place by MAZESCRN.S::PXFades/x_fade. Do not show both
             * eyes/medpak at permanent full brightness. */
            /* Original ROM MAZESCRN Blitter: $EAC4 restores/shades each
             * weapon icon from the untouched HUD source; $EB52 applies
             * the alternating-pixel unavailable-weapon mask.  Use the
             * ROM-defined rectangle, never the ammo-bar bounding box. */
            pi=avp_gpu_weapon_icon_pixel(pi,sp,x,y-14,cur_weps,
                                          inwep_no,inwep_bright,
                                          outwep_no,outwep_bright);
            if(sp==2u)pi=avp_gpu_predator_faded_icon(pi,x,y-14,
                                                      invis_bright,medpak_bright);
            /* The original indexed HUD picture is overwritten by the
             * scanner brushes before the OP composites it. Suppress the
             * underlying HUD only inside those original brush footprints. */
            if(pi&&(!state->host_replace_hud_static||hud_selected_dynamic_pixel_r850(state,sp,x,y))&&
               !tracker_replaces_main_hud_pixel(sp,show_mt!=0,x,y)&&
               !value_cell&&!energy_cell&&!meter_cell&&!ammo_cell){size_t di=(size_t)y*320u+(size_t)x;
                hud_rmw_apply_native(state,fb,di,rmwpal[pi&31u]);}
        }
    }
    if(state->hud_energy[sp]&&nrg_width>0&&nrg_height>0&&nrg_nframes>0){
        size_t frame_sz=(size_t)nrg_width*(size_t)nrg_height;
        size_t off=(size_t)(avp_hud_energy_frame()%(unsigned)nrg_nframes)*frame_sz;
        if(off+frame_sz<=state->hud_energy_size[sp]){
            const u8 *e=state->hud_energy[sp]+off;
            unsigned visible=avp_hud_energy_pixels();
            if(visible>(unsigned)nrg_barwidth)visible=(unsigned)nrg_barwidth;
            for(int y=0;y<nrg_height;y++)for(unsigned x=0;x<visible;x++){
                int dx=nrg_x+(int)x,dy=nrg_y+14+y;
                if(dx<0||dx>=320||dy<0||dy>=228)continue;
                {u8 pi=e[(size_t)y*(size_t)nrg_width+x];
                 if(pi){size_t di=(size_t)dy*320u+(unsigned)dx;
                     hud_rmw_apply_native(state,fb,di,rmwpal[pi&31u]);}}
            }
        }
    }
    /* MAZESCRN.S::wep_bars clears 44x8 pixels per weapon before copying
       the active span from wepbar_j8. Source PIXEL8|WIDTH48 starts at (0,0),
       and uses the species HUD's palette/RMW blending. */
    if(state->hud_weapon_bar&&state->hud_weapon_bar_size>=48u*8u){
        for(int wi=0;wi<num_weps&&wi<6;wi++){
            const AvpAmmoInfo *a=&ammo_info[wi];
            unsigned count=0;
            if(a->cur>0&&a->max>0){
                count=(unsigned)((((u32)a->cur*(u32)a->rescale)>>16)+1u);
                if(count>44u)count=44u;
            }
            for(unsigned row=0;row<8u;row++)for(unsigned col=0;col<count;col++){
                int dx=a->x+(int)col,dy=a->y+14+(int)row;
                u8 pi=state->hud_weapon_bar[row*48u+col];
                if(pi&&dx>=0&&dx<320&&dy>=0&&dy<228){
                    size_t di=(size_t)dy*320u+(unsigned)dx;
                    hud_rmw_apply_native(state,fb,di,rmwpal[pi&31u]);
                }
            }
        }
    }
    /* The original Alien HUD animates three 32x32 egg/cocoon indicators at
       the fixed positions in HUD.S::cocoon_pos and COCOON_X. */
    if(sp==1u&&state->hud_cocoon&&state->hud_cocoon_size>=18u*1024u){
        static const int ys[3]={90,130,170};
        for(unsigned k=0;k<3u;k++){
            int f=cocoon_data[k].frame;
            if(f<0||f>=18)continue;
            const u8 *frame=state->hud_cocoon+(size_t)f*1024u;
            for(int y=0;y<32;y++)for(int x=0;x<32;x++){
                u8 pi=frame[(size_t)y*32u+(size_t)x];
                if(pi){size_t di=(size_t)(ys[k]+y)*320u+(size_t)(44+x);
                    hud_rmw_apply_native(state,fb,di,rmwpal[pi&31u]);}
            }
        }
    }
    if(state->hud_score_font[sp]){
        unsigned shown=(unsigned)(score<0?0:score);
        if(sp==0u){
            if(show_coords)shown=(unsigned)(u16)player_energy;
            hud_draw_decimal_1bpp(state,fb,sp,state->hud_score_font[sp],state->hud_score_font_size[sp],10,
                                  shown,10u,151,22,8,9,0,1,0,0,0xebu);
            hud_draw_decimal_1bpp(state,fb,sp,state->hud_score_font[sp],state->hud_score_font_size[sp],10,
                                  (unsigned)acs_level,2u,43,104,8,9,0,0,0,0,0xebu);
        }else if(sp==1u){
            hud_draw_decimal_8bpp(state,fb,sp,state->hud_score_font[sp],state->hud_score_font_size[sp],80,
                                  shown,10u,148,24,8,10,1);
        }else{
            hud_draw_decimal_8bpp(state,fb,sp,state->hud_score_font[sp],state->hud_score_font_size[sp],112,
                                  shown,10u,111,24,11,12,1);
        }
    }
    /* Show the retained Jaguar sound trace. HP2 advances its last two rows
     * at the original simulation rate via the platform Object Processor
     * event, never from a potentially 60+ FPS host presentation callback. */
    if(avp_mp_scope_visible(sp) && state->predator_scope_valid &&
       !state->host_hires_predator_awa_active){
        /* The Jaguar sound analyzer belongs to the Predator HUD only.
         * Never paint it into a Marine or Alien HUD, even when a nearby
         * Predator can hear that player's actual synthesized sounds. */
        const int scope_x=avp_mp_scope_origin_x(sp);
        for(unsigned row=0;row<AVP_PRED_SCOPE_H;row++)
            for(unsigned col=0;col<AVP_PRED_SCOPE_W;col++){
                u8 pi=state->predator_scope[row*AVP_PRED_SCOPE_W+col];
                if(pi)hud_put_palette_index(state,fb,sp,
                    scope_x+(int)col,
                    AVP_PRED_SCOPE_Y+14+(int)row,pi);
            }
    }
    if(!defer_map_and_tracker){
        overlay_automap(state,fb,maze,mw,mh,px,py,fx,fy,rx,ry,NULL,0u,NULL);
        overlay_motion_tracker(state,fb,px,py,fx,fy,rx,ry);
    }
}

static int hmsg_glyph_index(unsigned char c)
{
    if(c>='A'&&c<='Z')return (int)(c-'A');
    if(c=='#')return 26;
    if(c>='0'&&c<='9')return 27+(int)(c-'0');
    if(c==':')return 37;
    return -1;
}
static int hmsg_font_bit(const AvpAvpGpuState*state,int x,int y)
{
    size_t off;unsigned char b;
    if(!state->hmsg_font||state->hmsg_font_size<64u*19u||x<0||x>=512||y<0||y>=19)return 0;
    off=(size_t)y*64u+(unsigned)x/8u;b=state->hmsg_font[off];
    return (b&(0x80u>>((unsigned)x&7u)))!=0;
}
/* CLUT 241 is HUD palette index 17: the retail 1bpp message objects
 * are TRANS+RMW, not opaque RGB. Keep R42's solid species colors in the
 * existing optional Fixed HUD Hue mode (and in ROM-free fixtures). */
static int hud_messages_use_retail_ink(const AvpAvpGpuState *state)
{
    return !state->hud_fixed_hue && state->qconv && state->qconv_size>=131072u;
}
static void draw_hud_messages_native(AvpAvpGpuState*state,AvpJaguarFramebuffer*fb)
{
    static const int line_y[3]={64,87,110};
    unsigned i;int base_x=(player_type==PT_HUMAN)?64:70;
    /* Original HUD_MSG.S still controls the on/off phases.  Colour on the
       PC presentation follows the VIEWER, not the pickup or another player. */
    const u32 message_control=avp_hudmsg_rgb24();
    const u32 message_rgb=avp_pc_popup_ink_for_step(
        player_type,message_control);
    const int retail= hud_messages_use_retail_ink(state);
    unsigned sp=(unsigned)player_type>>2;
    if(sp>2u)sp=0u;
    const u16 message_ink=state->hud_active_pal[sp][17];
    if(!state->hud_msg_valid||!state->hmsg_font)return;
    /* Between illuminated warnings the Jaguar sends colour-zero timer
       records. Its HUD message pixels become invisible during those phases. */
    if(message_rgb==0u || (retail && !message_ink))return;
    for(i=0;i<3u;i++)if(avp_pc_popup_line_visible(message_control,i)&&
        (state->hud_msg_valid&(1u<<i))&&state->hud_msg[i][0]){
        const unsigned char *p=(const unsigned char*)state->hud_msg[i];int pen=base_x+(int)state->hud_msg_x[i];
        while(*p){int g=hmsg_glyph_index(*p++);if(g>=0){int gx=g*13;for(int yy=0;yy<19;yy++)for(int xx=0;xx<12;xx++)if(hmsg_font_bit(state,gx+xx,yy)){
            const int x=pen+xx,y=line_y[i]+yy;
            if(retail){
                if(x>=0 && y>=0 && (unsigned)x<fb->width && (unsigned)y<fb->height)
                    hud_rmw_apply_native(state,fb,(size_t)y*fb->width+(unsigned)x,message_ink);
            }else put(fb,x,y,message_rgb);
        }}pen+=13;}
    }
}


/* Replay original HUD ink on each actual destination word, in order. */
static void r558_overlay_hud(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,const u8 *maze,u16 mw,u16 mh,double px,double py,double fx,double fy,double rx,double ry,unsigned level,int wide){
    AvpJaguarFramebuffer scratch={0};scratch.width=320;scratch.height=228;scratch.pixels=state->hud_native_tiles;
    R558HudMap m={0};m.scratch=&scratch;m.surface=r557_for(fb);m.stride=fb->width;
    unsigned cw=wide?avp_host_wide_center_width(fb->height):fb->width;if(!cw||cw>fb->width)cw=fb->width;
    const unsigned left=(fb->width-cw)/2u;
    for(unsigned x=0;x<=320;x++)m.xe[x]=left+(unsigned)(((uint64_t)x*cw+319u)/320u);
    for(unsigned y=0;y<=228;y++)m.ye[y]=(unsigned)(((uint64_t)y*fb->height+227u)/228u);
    memset(scratch.pixels,0,320u*228u*sizeof(u32));
    state->host_replace_hud_static=0;state->host_hires_tracker_blips_active=0;state->host_hires_predator_awa_active=0;
    r558_hud_map=&m;overlay_hud_native(state,&scratch,maze,mw,mh,px,py,fx,fy,rx,ry,level,0);
    draw_hud_messages_native(state,&scratch);r558_hud_map=NULL;
}

/* Each of the 320 native HUD columns samples the same host column on
 * every native row. Keep the original centre-of-pixel integer formula,
 * including its last-pixel clamp, but compute these indices only once per
 * presentation frame rather than 228 times per column. */
static void avp_gpu_hud_sample_native(u32 *before,const AvpJaguarFramebuffer *fb)
{
    unsigned host_x[320];
    for(unsigned x=0;x<320u;x++){
        unsigned fx0=(unsigned)(((unsigned long long)(2u*x+1u)*fb->width)/(2u*320u));
        if(fx0>=fb->width)fx0=fb->width-1u;
        host_x[x]=fx0;
    }
    for(unsigned y=0;y<228u;y++){
        unsigned fy0=(unsigned)(((unsigned long long)(2u*y+1u)*fb->height)/(2u*228u));
        if(fy0>=fb->height)fy0=fb->height-1u;
        const u32 *src=fb->pixels+(size_t)fy0*fb->width;
        u32 *row=before+(size_t)y*320u;
        for(unsigned x=0;x<320u;x++)row[x]=src[host_x[x]];
    }
}

/* PC-only local Deathmatch announcement, using the cartridge's real HUD
 * message glyphs. This is drawn AFTER the player's independent death fade,
 * rather than being queued into original HUD_MSG.S (whose state/timing is
 * shared with campaign notices). The two lines never modify gameplay HUD
 * state, and rendering an already-notified frame does not advance its timer. */
static void draw_dm_notice_native(const AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,unsigned kind,unsigned other_player,
    int viewing_type)
{
    const char *title=kind==1u?"KILLED":"KILLED BY";
    const u32 ink=avp_pc_popup_ink_for_species(viewing_type);
    char player_label[16];
    const char *lines[2]={title,player_label};
    const int line_y[2]={64,87};
    const int base_x=(viewing_type==PT_HUMAN)?64:70;
    if(!state||!state->hmsg_font||!fb||!fb->pixels||
       (kind!=1u&&kind!=2u)||other_player<1u||other_player>AVP_GPU_DM_NOTICE_MAX_PLAYERS)return;
    snprintf(player_label,sizeof player_label,"PLAYER %u",other_player);
    for(unsigned i=0;i<2u;i++){
        const char *p=lines[i];
        const unsigned len=(unsigned)strlen(p);
        int pen=base_x+(192-(int)(len*13u))/2;
        while(*p){
            const int g=hmsg_glyph_index((unsigned char)*p++);
            if(g>=0){
                const int gx=g*13;
                for(int y=0;y<19;y++)for(int x=0;x<12;x++)
                    if(hmsg_font_bit(state,gx+x,y))
                        put(fb,pen+x,line_y[i]+y,ink);
            }
            pen+=13;
        }
    }
}

void avp_gpu_draw_dm_kill_notice(AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,unsigned kind,unsigned other_player,
    int viewing_type)
{
    const size_t count=320u*228u;
    AvpJaguarFramebuffer native;
    u32 *before,*after;
    if(!state||!fb||!fb->pixels||!fb->width||!fb->height||
       (kind!=1u&&kind!=2u)||other_player<1u||other_player>AVP_GPU_DM_NOTICE_MAX_PLAYERS||
       !state->hmsg_font)return;
    if(fb->width==320u&&fb->height==228u){
        draw_dm_notice_native(state,fb,kind,other_player,viewing_type);
        return;
    }
    if(!state->hud_native_tiles){
        state->hud_native_tiles=(u32*)malloc(2u*count*sizeof(u32));
        if(!state->hud_native_tiles)return;
    }
    before=state->hud_native_tiles;
    after=before+count;
    avp_gpu_hud_sample_native(before,fb);
    memcpy(after,before,count*sizeof(u32));
    native.width=320u;native.height=228u;native.pixels=after;
    draw_dm_notice_native(state,&native,kind,other_player,viewing_type);
    avp_gpu_overlay_scaled_composite(fb->pixels,fb->width,fb->height,before,after);
}

/* R304 independently selectable Marine tracker contact enhancement.
 * Only the dots use floating sub-HUD-pixel positions. The ring, brush and
 * numbers remain source Jaguar artwork, and gameplay range is unchanged.
 * Coverage of four fixed supersamples anti-aliases original 8x7 BLIPS ink. */
static int hires_tracker_brush_at(const AvpAvpGpuState *state,unsigned phase,
                                  int x,int y)
{
    if(x<0||x>=8||y<0||y>=7)return 0;
    if(state->tracker_blips&&state->tracker_blips_size>=56u)
        return tracker_bit(state->tracker_blips,state->tracker_blips_size,8,
                           (int)phase*8+x,y);
    return (((x+y+(int)phase)&3)==0)||((x==3||x==4)&&(y>=2&&y<=4));
}
static void overlay_tracker_blips_hires(AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,double px,double py,double fx,double fy,
    double rx,double ry,u32 *mask,unsigned stride,AvpTrackerTapeR824 *tape)
{
    const double sxscale=(double)fb->width/320.0,syscale=(double)fb->height/228.0;
    const u16 ink=state->hud_active_pal[0][0xecu&31u];
    if(player_type!=PT_HUMAN||!show_mt||fb->width<=320u||fb->height<=228u)return;
    const int native_camera=tracker_native_camera(state);
    const u16 heading=tracker_camera_heading(fx,fy);
    const s32 cs=cos_d0(heading),sn=sin_d0(heading);
    const u32 camera_x=tracker_camera_position(px),camera_y=tracker_camera_position(py);
    for(unsigned i=0;i<AVP_NUM_AMPS+state->map_teammate_count;i++){
        double dx,dy,lat,forward,cx,cy;
        unsigned phase;
        if(i<AVP_NUM_AMPS){
            const AvpAmp *a=&level1amps[i];
            if(!(a->mode||a->host_static)||!(a->flags&(1u<<AMP_MOTION)))continue;
            if(native_camera){
                const u32 packed=avp_tracker_camera_q8((u32)a->xpos,(u32)a->ypos,camera_x,camera_y,cs,sn);
                const s16 x=avp_tracker_signed16(packed>>16),z=avp_tracker_signed16(packed);
                AvpTrackerContactQ8 contact;
                if(!avp_tracker_project_q8(x,z,&contact))continue;
                lat=(double)x/256.0;forward=(double)z/256.0;phase=contact.phase;
                goto project_contact;
            }
            dx=(double)a->xpos/65536.0-px;dy=(double)a->ypos/65536.0-py;
        }else{
            const AvpGpuMapTeammate *a=&state->map_teammates[i-AVP_NUM_AMPS];
            dx=(double)(s32)a->x/65536.0-px;
            dy=(double)(s32)a->y/65536.0-py;
        }
        lat=dx*rx+dy*ry;forward=dx*fx+dy*fy;
        if(avp_gpu_tracker_contact_metres(lat,forward)>=15.0)continue;
        phase=avp_gpu_tracker_blip_index(
            (s16)(s32)lrint(lat*256.0),(s16)(s32)lrint(forward*256.0));
      project_contact:
        avp_gpu_hires_tracker_xy(lat,forward,&cx,&cy);
        cy+=TRACKER_HUD_SCREEN_Y;
        int x0=(int)floor((cx-4.0)*sxscale)-1;
        int x1=(int)ceil((cx+4.0)*sxscale)+1;
        int y0=(int)floor((cy-3.0)*syscale)-1;
        int y1=(int)ceil((cy+4.0)*syscale)+1;
        /* The original radar clipping box is in HUD-local pixels. */
        const int clipx0=(int)ceil(16.0*sxscale),clipx1=(int)floor(112.0*sxscale);
        const int clipy0=(int)ceil((111.0+TRACKER_HUD_SCREEN_Y)*syscale);
        const int clipy1=(int)floor((200.0+TRACKER_HUD_SCREEN_Y)*syscale);
        if(x0<clipx0)x0=clipx0;
        if(x1>clipx1)x1=clipx1;
        if(y0<clipy0)y0=clipy0;
        if(y1>clipy1)y1=clipy1;
        if(x1<0||y1<0||x0>=(int)fb->width||y0>=(int)fb->height)continue;
        if(x0<0)x0=0;
        if(y0<0)y0=0;
        if(x1>(int)fb->width)x1=(int)fb->width;
        if(y1>(int)fb->height)y1=(int)fb->height;
        for(int hy=y0;hy<y1;hy++)for(int hx=x0;hx<x1;hx++){
            /* Match the native replay's floor mapping before considering
               subpixel ink, so an enhanced contact cannot paint over a
               foreground texel already composited at host resolution. */
            if(tracker_foreground_blocks(state,
                (int)((uint64_t)(unsigned)hx*320u/fb->width),
                (int)((uint64_t)(unsigned)hy*228u/fb->height)-TRACKER_HUD_SCREEN_Y))continue;
            unsigned covered=0;
            for(unsigned yy=0;yy<2u;yy++)for(unsigned xx=0;xx<2u;xx++){
                double nx=((double)hx+((double)xx+0.5)/2.0)/sxscale;
                double ny=((double)hy+((double)yy+0.5)/2.0)/syscale;
                int bx=(int)floor(nx-(cx-4.0)),by=(int)floor(ny-(cy-3.0));
                if(!tracker_foreground_blocks(state,(int)floor(nx),
                       (int)floor(ny)-TRACKER_HUD_SCREEN_Y) &&
                   hires_tracker_brush_at(state,phase,bx,by))covered++;
            }
            if(covered){
                if(tape){
                    if((unsigned)hx<tape->x||(unsigned)hy<tape->y||(unsigned)hx-tape->x>=tape->w||(unsigned)hy-tape->y>=tape->h){tape->overflow=1;return;}
                    u32 *v=tape->words+((unsigned)hy-tape->y)*tape->w+(unsigned)hx-tape->x;
                    unsigned shift=0;while(shift<30u&&((*v>>shift)&7u))shift+=3u;
                    if(shift==30u){tape->overflow=1;return;}
                    *v|=(u32)covered<<shift;continue;
                }
                size_t di=(size_t)hy*fb->width+(unsigned)hx;
                u32 old=fb->pixels[di],full=hud_rmw_pixel(state,old,ink);
                if(covered==4u)fb->pixels[di]=full;
                else{
                    unsigned a=covered,b=4u-a;
                    unsigned r=(((old>>16)&255u)*b+((full>>16)&255u)*a+2u)/4u;
                    unsigned g=(((old>>8)&255u)*b+((full>>8)&255u)*a+2u)/4u;
                    unsigned blue=((old&255u)*b+(full&255u)*a+2u)/4u;
                    fb->pixels[di]=rgb(r,g,blue);
                }
                if(mask)mask[(size_t)hy*stride+(unsigned)hx]=1u;
            }
        }
    }
}
/* High-resolution Predator audio waveform raster. With detail disabled,
 * retain every original 43x45 occupied texel but anti-alias edges at output
 * resolution. Detail 2x/4x/8x uses additional DISPLAY positions between
 * the same three original HP2 samples per 10-Hz update, not new sound data. */
static void overlay_predator_awa_hires(AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,u32 *mask,unsigned stride,AvpTrackerTapeR824 *tape)
{
    const double sx=(double)fb->width/320.0,sy=(double)fb->height/228.0;
    const double basey=(double)AVP_PRED_SCOPE_Y+14.0;
    const unsigned detail=state->host_predator_awa_detail<=3u?
        state->host_predator_awa_detail:0u;
    const u16 ink=state->hud_active_pal[2][AVP_PRED_SCOPE_INK&31u];
    if(player_type!=PT_PREDATOR||!state->predator_scope_valid)return;
    unsigned beginx=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_X,fb->width,320u);
    unsigned endx=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_X+AVP_PRED_SCOPE_W,fb->width,320u);
    unsigned beginy=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_Y+14u,fb->height,228u);
    unsigned endy=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_Y+14u+AVP_PRED_SCOPE_H,fb->height,228u);
    for(unsigned y=beginy;y<endy;y++){
        double ny=((double)y+0.5)/sy-basey;
        int row=(int)floor(ny);
        if(row<0||row>=AVP_PRED_SCOPE_H)continue;
        for(unsigned x=beginx;x<endx;x++){
            double nx=((double)x+0.5)/sx-(double)AVP_PRED_SCOPE_X;
            double coverage=0.0;
            if(detail&&state->predator_scope_seg_valid[row]){
                /* The original HP2 inputs are exactly the row's endpoints.
                 * Quantization sublevels increase only VISUAL amplitude
                 * resolution, and keep the trace within its authored area. */
                double t=ny-(double)row;
                double a=(double)state->predator_scope_seg_a[row];
                double b=(double)state->predator_scope_seg_b[row];
                double position=(double)(AVP_PRED_SCOPE_W/2)+
                    avp_gpu_awa_detail_position((int)a,(int)b,t,detail);
                double d=fabs(nx-position);
                coverage=d<=0.30?1.0:(d<0.90?(0.90-d)/0.60:0.0);
            }else{
                /* Piecewise-linear source-bit coverage, not stretching a
                 * pre-blended low-resolution HUD image. */
                const double fx=nx-0.5,fy=ny-0.5;
                const int ix=(int)floor(fx),iy=(int)floor(fy);
                double tx=fx-ix,ty=fy-iy;
                for(int yy=0;yy<2;yy++)for(int xx=0;xx<2;xx++){
                    int ox=ix+xx,oy=iy+yy;
                    if(ox>=0&&ox<AVP_PRED_SCOPE_W&&oy>=0&&oy<AVP_PRED_SCOPE_H &&
                       state->predator_scope[(size_t)oy*AVP_PRED_SCOPE_W+(unsigned)ox])
                        coverage+=(xx?tx:1.0-tx)*(yy?ty:1.0-ty);
                }
            }
            if(coverage>0.0){
                if(tape){
                    if(x<tape->x||y<tape->y||2u*(x-tape->x)>=tape->w||y-tape->y>=tape->h){tape->overflow=1;return;}
                    uint64_t bits;double a=coverage>=1.0?1.0:coverage;memcpy(&bits,&a,sizeof(bits));
                    size_t j=(size_t)(y-tape->y)*tape->w+2u*(x-tape->x);
                    tape->words[j]=(u32)bits;tape->words[j+1]=(u32)(bits>>32u);continue;
                }
                size_t i=(size_t)y*fb->width+x;
                u32 old=fb->pixels[i],col=hud_rmw_pixel(state,old,ink);
                if(coverage>=1.0)fb->pixels[i]=col;
                else{
                    double inv=1.0-coverage;
                    fb->pixels[i]=rgb((unsigned)lrint(((old>>16)&255u)*inv+((col>>16)&255u)*coverage),
                        (unsigned)lrint(((old>>8)&255u)*inv+((col>>8)&255u)*coverage),
                        (unsigned)lrint((old&255u)*inv+(col&255u)*coverage));
                }
                if(mask)mask[(size_t)y*stride+x]=1u;
            }
        }
    }
}

/* Enhanced contacts are drawn at output resolution, so warning glyphs
 * must be composited AFTER them. A non-RGB sentinel records glyph coverage
 * even when the underlying native sample happens to equal the text colour. */
static void overlay_hud_messages_last(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    u32 *before,u32 *after,AvpHudRmwOps *replay,u32 *mask,unsigned stride)
{
    const size_t count=320u*228u;
    if(!state->hud_msg_valid||!state->hmsg_font||!avp_hudmsg_rgb24())return;
    const int retail=hud_messages_use_retail_ink(state);
    if(retail){
        avp_gpu_hud_sample_native(before,fb);
#ifdef AVP_HUD_SPARSE_GCC
        replay=avp_hud_replay_begin(state->host_hud_replay_storage,count,state->host_game_micro_optimization);
        state->host_hud_replay_active=state->host_hud_replay_storage;
#else
        memset(replay,0,count*sizeof(*replay));
        state->host_hud_replay_active=replay;
#endif
    }else memset(before,0xff,count*sizeof(*before));
    memcpy(after,before,count*sizeof(*after));
    AvpJaguarFramebuffer native={320u,228u,after};
    draw_hud_messages_native(state,&native);
    state->host_hud_replay_active=NULL;
    if(retail){
        if(state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
           (state->host_filter_mask&(1u<<AVP_FILTER_HUD)))
            hud_filter_replay_r598(state,fb->pixels,fb->width,fb->height,before,after,replay,
                mask,stride);
        else avp_gpu_hud_replay_scaled_composite(fb->pixels,fb->width,fb->height,
                before,after,replay,hud_rmw_host_callback,state,mask,stride);
        return;
    }
    if(state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
       (state->host_filter_mask&(1u<<AVP_FILTER_HUD))){
#ifdef AVP_HUD_SPARSE_GCC
        replay=avp_hud_replay_begin(state->host_hud_replay_storage,count,state->host_game_micro_optimization);
#else
        memset(replay,0,count*sizeof(*replay));
#endif
        hud_filter_replay_r598(state,fb->pixels,fb->width,fb->height,before,after,replay,
            mask,stride);
    }else{
        avp_gpu_overlay_scaled_composite(fb->pixels,fb->width,fb->height,before,after);
        if(mask)avp_predator_background_mark_scaled_overlay(mask,stride,fb->width,fb->height,before,after);
    }
}

/* One native HUD image drives all scaled output.  Keep original world
 * pixels in the before tile: only pixels modified by the HUD are projected
 * back into the full-resolution framebuffer, so the rest of the scene is
 * never downsampled or overwritten by the overlay. */

static void avp_native_raster_spans(AvpRasterSpanFn fn,void *context,const AvpJaguarFramebuffer *fb,int columns);
static void avp_micro_hud_composite(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u32 *before,const u32 *after,const AvpHudRmwOps *replay,u32 *mask,unsigned stride)
{
    AvpMicroHudReplay pass={0};
    pass.host=fb->pixels;pass.mask=mask;pass.before=before;pass.after=after;
    pass.rgb=k_cry_rgb;pass.ops=replay;pass.q=state->qconv;pass.qsize=state->qconv_size;
    pass.width=fb->width;pass.stride=stride;
    avp_micro_hud_replay_init(&pass,fb->height);
    avp_raster_spans(avp_micro_hud_replay_rows,&pass,228u,fb->width*fb->height);
}

/* R850: isolated widescreen HUD. A single destination-to-art mapping is
 * authoritative for artwork, exclusion, and live Jaguar ink. R849 and the
 * frontend remain untouched when this optional mode is not active. */
#include "wide_hud_geometry_r850.h"
#define AVP_WIDE_MASK_R850 0x08000000u
int avp_gpu_wide_hud_active_r850(const AvpAvpGpuState *state,unsigned width,unsigned height)
{
    unsigned sp=(unsigned)player_type>>2;
    if(sp>2u)sp=0u;
    if(!state||!state->host_widescreen_hud||!state->host_widescreen_fov||
       !state->host_external_sprites||!width||!height||
       !avp_host_has_extra_columns(width,height))return 0;
    const AvpGpuRgbImage *im=state->host_external_sprites->wide_hud[sp];
    return im&&im->width==427&&im->height==200&&im->rgb&&im->alpha&&
           state->host_external_sprites->wide_hud_rgba[sp]!=NULL;
}
/* One native HUD command capture is shared by standard and widescreen.
 * Only the presentation layout and authored static art differ. */
static int capture_hud_r824(AvpAvpGpuState *,const AvpWorldScenePacket *,
    int,u32 *,size_t,unsigned *,unsigned *,const char **,int);
int avp_gpu_capture_wide_hud_r850(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t count,unsigned *left,unsigned *width)
{
    if(!state||!scene||!avp_gpu_wide_hud_active_r850(state,scene->width,scene->height))return 0;
    return capture_hud_r824(state,scene,smooth,words,count,left,width,NULL,0);
}
/* The authored widescreen PNG is an ink brush, not an opaque RGB panel.
 * Use the same Jaguar signed CRY/RMW transformation as the standard HUD
 * (and the direct OpenGL R854 compositor). PNG alpha is coverage only. */
static u32 avp_wide_overlay_color_r850(const AvpAvpGpuState *state,u32 backdrop,u32 index_alpha,unsigned sp){
    const unsigned a=index_alpha>>24u,index=index_alpha&255u;
    if(!a||!index||index>32u||hud_bright<=-96||sp>=3u)return backdrop;
    const u32 full=hud_rmw_pixel(state,backdrop,state->hud_active_pal[sp][index-1u]);
    return a==255u?full:avp_gpu_hires_alpha_blend(backdrop,full,a);
}
/* This is the Software and OpenGL compatibility fallback. The normal
 * OpenGL path consumes the exact same native commands on the GPU instead. */
static int avp_gpu_overlay_wide_hud_r850(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u8 *maze,u16 mw,u16 mh,double px,double py,double fx,double fy,double rx,double ry,
    unsigned level,u32 *coverage,unsigned stride)
{
    if(!state||!fb||!fb->pixels||!avp_gpu_wide_hud_active_r850(state,fb->width,fb->height))return 0;
    unsigned sp=(unsigned)player_type>>2;if(sp>2u)sp=0u;
    const u32 *rgba=state->host_external_sprites->wide_hud_rgba[sp];
    u32 *commands=malloc(AVP_DIRECT_HUD_WORDS_R794*sizeof(u32));
    if(!commands)return 0;
    if(!state->hud_native_tiles){
        state->hud_native_tiles=calloc(320u*228u*2u,sizeof(u32));
        if(!state->hud_native_tiles){free(commands);return 0;}
    }
    AvpJaguarFramebuffer native={.width=320u,.height=228u,.pixels=state->hud_native_tiles};
    AvpDirectHudCaptureR794 c={.target=&native,.words=commands};
    memset(commands,0,AVP_DIRECT_HUD_WORDS_R794*sizeof(u32));
    const unsigned char saved=state->host_replace_hud_static;
    state->host_replace_hud_static=2u;
    direct_hud_r794=&c;
    overlay_hud_native(state,&native,maze,mw,mh,px,py,fx,fy,rx,ry,level,0);
    /* Popup ink must not enter the panel-seam command stream. The same
     * native glyph callback is replayed LAST at centered 4:3 coordinates,
     * matching the shared OpenGL post-message tape. */
    direct_hud_r794=NULL;state->host_replace_hud_static=saved;
    if(c.failed){free(commands);return 0;}
    for(unsigned y=0;y<fb->height;y++){
        unsigned ny=avp_wide_hud_native_y_r850(y,fb->height);
        if(ny<14u||ny>=214u)continue;
        u32 *row=fb->pixels+(size_t)y*fb->width;
        for(unsigned x=0;x<fb->width;x++){
            unsigned ax=avp_wide_hud_art_x_r850(x,fb->width);
            const int oldnx=avp_wide_hud_native_x_r850(sp,ax,ny);
            int nx=avp_wide_hud_screen_native_x_r857(sp,x,fb->width,fb->height,ny);
            unsigned mask=avp_wide_hud_score_cell_r857(sp,oldnx,ny)||
                (nx>=0&&hud_wide_dynamic_pixel_r850(sp,nx,(int)ny));
            size_t at=(size_t)y*fb->width+x;
            u32 result=row[x],original=result;
            if(!mask)result=avp_wide_overlay_color_r850(state,result,rgba[(ny-14u)*427u+ax],sp);
            if(nx>=0){
                const u32 *op=commands+((size_t)ny*320u+(unsigned)nx)*4u;
                if(op[0]&0x80000000u)result=op[0]&0xffffffu;
                unsigned n=(op[0]>>24u)&7u;
                for(unsigned i=0;i<n;i++){
                    u16 ink=(u16)(op[1u+i/2u]>>((i&1u)*16u));
                    if(ink)result=hud_rmw_pixel(state,result,ink);
                }
            }
            if(result!=original){row[x]=result;
                if(coverage)coverage[(size_t)y*stride+x]=1u;
                AvpNativeCrySurface *ns=r557_for(fb);
                if(ns)avp_native_cry_set_valid(ns,at,0);
            }
        }
    }
    /* Native popup glyphs keep their original centered position. Drawing
     * them through 427-wide art seams split COMBI STICK and DOOR JAMMED.
     * Reuse this frame's native command allocation, but capture a single
     * late ink per pixel after the HUD artwork/geometry pass. */
    if(state->hud_msg_valid&&state->hmsg_font&&avp_hudmsg_rgb24()){
        memset(commands,0,320u*228u*sizeof(*commands));
        AvpDirectHudCaptureR794 msg={.target=&native,.words=commands,.single_ink_r841=1};
        direct_hud_r794=&msg;
        draw_hud_messages_native(state,&native);
        direct_hud_r794=NULL;
        if(msg.failed){free(commands);return 0;}
        const unsigned center0=(unsigned)(((uint64_t)fb->height*4u+1u)/3u);
        const unsigned center=center0>fb->width?fb->width:center0;
        const unsigned left=(fb->width-center)/2u;
        const unsigned y0=(unsigned)(((uint64_t)64u*fb->height+227u)/228u);
        const unsigned y1=(unsigned)(((uint64_t)129u*fb->height+227u)/228u);
        for(unsigned yy=y0;yy<y1&&yy<fb->height;yy++){
            const unsigned ny=avp_wide_hud_native_y_r850(yy,fb->height);
            if(ny>=228u)continue;
            u32 *row=fb->pixels+(size_t)yy*fb->width;
            for(unsigned xx=left;xx<left+center;xx++){
                const int nx=avp_wide_hud_popup_x_r865(xx,fb->width,fb->height);
                if(nx<0||nx>=320)continue;
                const u32 op=commands[(size_t)ny*320u+(unsigned)nx];
                if(!op)continue;
                const size_t at=(size_t)yy*fb->width+xx;
                row[xx]=(op&0x80000000u)?op&0xffffffu:
                    hud_rmw_pixel(state,row[xx],(u16)op);
                if(coverage)coverage[(size_t)yy*stride+xx]=1u;
                AvpNativeCrySurface *ns=r557_for(fb);
                if(ns)avp_native_cry_set_valid(ns,at,0);
            }
        }
    }
    free(commands);return 1;
}

static void overlay_hud(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
                        const u8 *maze,u16 mw,u16 mh,double px,double py,
                        double fx,double fy,double rx,double ry,unsigned logical_level,
                        u32 *background_mask,unsigned background_stride)
{
    const size_t count=320u*228u;
    AvpJaguarFramebuffer native;
    u32 *before,*after;
    AvpHudRmwOps *replay=NULL;
    if(!state||!fb||!fb->pixels||!fb->width||!fb->height)return;
    if(avp_gpu_overlay_wide_hud_r850(state,fb,maze,mw,mh,px,py,fx,fy,rx,ry,logical_level,background_mask,background_stride))return;
    state->host_replace_hud_static=(unsigned char)
        draw_hud_static_png(state,fb,background_mask,background_stride);
    state->host_hires_tracker_blips_active=0u;
    state->host_hires_predator_awa_active=0u;
    if(fb->width==320u&&fb->height==228u){
        if(background_mask)avp_vision_coverage_begin(fb->pixels,count);
        overlay_hud_native(state,fb,maze,mw,mh,px,py,fx,fy,rx,ry,logical_level,0);
        draw_hud_messages_native(state,fb);
        if(background_mask)avp_hud_coverage_native_finish(fb->pixels,background_mask,background_stride);
        state->host_replace_hud_static=0u;
        return;
    }
    if(!state->hud_native_tiles){
        state->hud_native_tiles=(u32*)malloc(2u*count*sizeof(u32));
        if(!state->hud_native_tiles)return;
    }
    before=state->hud_native_tiles;
    after=before+count;
    avp_gpu_hud_sample_native(before,fb);
    if(background_mask && state->qconv && state->qconv_size>=131072u)avp_vision_coverage_begin(before,count);
    memcpy(after,before,count*sizeof(u32));
    native.width=320u;native.height=228u;native.pixels=after;
    if(state->host_hud_full_resolution){
        if(!state->host_hud_replay_storage)
#ifdef AVP_HUD_SPARSE_GCC
            state->host_hud_replay_storage=avp_hud_replay_allocate(count);
        replay=avp_hud_replay_begin(state->host_hud_replay_storage,count,state->host_game_micro_optimization);
#else
            state->host_hud_replay_storage=malloc(count*sizeof(AvpHudRmwOps));
        replay=(AvpHudRmwOps*)state->host_hud_replay_storage;
#endif
        if(replay){
#ifdef AVP_HUD_SPARSE_GCC
            state->host_hud_replay_active=state->host_hud_replay_storage;
#else
            memset(replay,0,count*sizeof(*replay));
            state->host_hud_replay_active=replay;
#endif
        }
    }
    /* Only an actual high-resolution viewport with a visible map can defer
     * the native map + scanner. At other sizes, retain R302 unchanged. */
    const int hires_output=replay && state->host_hud_full_resolution &&
                           fb->width>320u && fb->height>228u;
    const int hires_map=hires_output && state->host_hires_automap && map_on && maze && mw && mh;
    const int hires_scope=hires_output && player_type==PT_PREDATOR &&
        state->predator_scope_valid &&
        (state->host_hires_predator_awa||state->host_predator_awa_detail);
    const int hires_blips=hires_output && state->host_hires_tracker_blips &&
                          player_type==PT_HUMAN && show_mt;
    const int hires_tracker=hires_output && state->host_hires_motion_tracker && player_type==PT_HUMAN && show_mt;
    const int defer=hires_map||hires_scope||hires_tracker;
    state->host_hires_tracker_blips_active=(unsigned char)!!hires_blips;
    state->host_hires_predator_awa_active=(unsigned char)!!hires_scope;
    overlay_hud_native(state,&native,maze,mw,mh,px,py,fx,fy,rx,ry,
                       logical_level,defer);
    if(!defer&&!hires_blips)draw_hud_messages_native(state,&native);
    state->host_hud_replay_active=NULL;
    /* Invert the same native sampling map and visit only changed OP texels.
     * Sparse first-person sprites no longer require a full high-res screen
     * comparison or a width/height division for each destination pixel. */
    if(replay){
        if(state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
           (state->host_filter_mask & (1u<<AVP_FILTER_HUD)))
            hud_filter_replay_r598(state,fb->pixels,fb->width,fb->height,
                before,after,replay,
                background_mask,background_stride);
        else if(state->host_game_micro_optimization && !state->hud_fixed_hue && k_cry_rgb_ready)
            avp_micro_hud_composite(state,fb,before,after,replay,background_mask,background_stride);
        else avp_gpu_hud_replay_scaled_composite(fb->pixels,fb->width,fb->height,
            before,after,replay,hud_rmw_host_callback,state,
            background_mask,background_stride);
    }else{
        /* Jaguar-native and allocation-failure paths retain original output. */
        avp_gpu_overlay_scaled_composite(fb->pixels,fb->width,fb->height,before,after);
        if(background_mask)
            avp_predator_background_mark_scaled_overlay(background_mask,background_stride,
                                                         fb->width,fb->height,before,after);
    }
    if(hires_scope)overlay_predator_awa_hires(state,fb,background_mask,background_stride,NULL);
    if(defer){
        /* Native HUD -> Predator AWA -> map -> Marine radar -> text. If only
         * AWA is enhanced, the ORIGINAL map still overlays the analyzer. */
        if(hires_map)overlay_automap(state,fb,maze,mw,mh,px,py,fx,fy,rx,ry,
                                      background_mask,background_stride,NULL);
        avp_gpu_hud_sample_native(before,fb);
        if(background_mask && state->qconv && state->qconv_size>=131072u)avp_vision_coverage_begin(before,count);
        memcpy(after,before,count*sizeof(u32));
#ifdef AVP_HUD_SPARSE_GCC
        replay=avp_hud_replay_begin(state->host_hud_replay_storage,count,state->host_game_micro_optimization);
        state->host_hud_replay_active=state->host_hud_replay_storage;
#else
        memset(replay,0,count*sizeof(*replay));
        state->host_hud_replay_active=replay;
#endif
        if(!hires_map)overlay_automap(state,&native,maze,mw,mh,px,py,fx,fy,rx,ry,NULL,0u,NULL);
        if(!hires_tracker)overlay_motion_tracker(state,&native,px,py,fx,fy,rx,ry);
        if(!hires_blips&&!hires_tracker)draw_hud_messages_native(state,&native);
        state->host_hud_replay_active=NULL;
        if(state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
           (state->host_filter_mask & (1u<<AVP_FILTER_HUD)))
            hud_filter_replay_r598(state,fb->pixels,fb->width,fb->height,
                before,after,replay,
                background_mask,background_stride);
        else if(state->host_game_micro_optimization && !state->hud_fixed_hue && k_cry_rgb_ready)
            avp_micro_hud_composite(state,fb,before,after,replay,background_mask,background_stride);
        else avp_gpu_hud_replay_scaled_composite(fb->pixels,fb->width,fb->height,
            before,after,replay,hud_rmw_host_callback,state,
            background_mask,background_stride);
    }
    if(hires_tracker)overlay_motion_tracker(state,fb,px,py,fx,fy,rx,ry);
    if(hires_blips){
        overlay_tracker_blips_hires(state,fb,px,py,fx,fy,rx,ry,
                                   background_mask,background_stride,NULL);
    }
    if(hires_blips||hires_tracker)overlay_hud_messages_last(state,fb,before,after,replay,background_mask,background_stride);
    state->host_hires_tracker_blips_active=0u;
    state->host_hires_predator_awa_active=0u;
    state->host_replace_hud_static=0u;
}

/* Record the shared native HUD brush operations, not an image of the
 * backdrop. GPU applies the original signed CRY ink to actual scene pixels
 * after damage CLUT. Restrict to modes with exact native replay semantics. */
/* R821: the layout is also used by the compatibility compositor. Keep
 * vision/terminal/fade rejection independent of native-command eligibility. */
/* R833: RGB-derived enhanced modes use the optional GPU coverage/depth
 * sidecar and explicit HUD write coverage. The native-word experiment
 * remains on its authoritative software path. */
int avp_gpu_direct_vision_r829(const AvpAvpGpuState *state){
    if(player_type!=PT_PREDATOR||!invis_stat||!pred_vision_vmode)return 0;
    unsigned mode=pred_vision_vmode&6u;
    if(!state||!state->qconv||state->qconv_size<131072u)return -1;
    if(mode!=2u&&mode!=6u)return -1;
    const char *native=getenv("AVP_NATIVE_CRY_EXPERIMENT");
    if(native&&(!strcmp(native,"1")||!strcmp(native,"auto")))return -1;

    return (int)mode;
}
void avp_gpu_direct_vision_styles_r833(const AvpAvpGpuState *state,unsigned *background,unsigned *heat){
    *background=state?(unsigned)avp_predator_background_style(state->host_enhanced_predator_background,
        player_type,invis_stat,pred_vision_vmode,xtra_c):0u;
    *heat=state?(unsigned)avp_predator_vision_style_ex(state->host_enhanced_predator_thermal,
        state->host_enhanced_predator_electromagnetic,state->host_enhanced_predator_infrared,
        player_type,invis_stat,pred_vision_vmode,xtra_c):0u;
}
int avp_gpu_hud_layout_r821(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    unsigned *left,unsigned *center_width){
    if(!state||!scene||!left||!center_width||direct_hud_r794||r558_hud_map||
       state->host_hud_replay_active||state->computer_active||state->map_editor_world_only||
       !avp_world_scene_complete(scene)||!state->qconv||state->qconv_size<131072u||
       avp_gpu_direct_vision_r829(state)<0||
       (fade_level>=0x80&&!avp_gpu_wide_hud_active_r850(state,scene->width,scene->height)))return 0;
    if(avp_gpu_wide_hud_active_r850(state,scene->width,scene->height)){
        *left=0u;*center_width=scene->width;return 1;
    }
    const unsigned cw=state->host_widescreen_fov&&avp_host_has_extra_columns(scene->width,scene->height)?
        avp_host_wide_center_width(scene->height):scene->width;
    if(!cw||cw>scene->width)return 0;
    *left=(scene->width-cw)/2u;*center_width=cw;return 1;
}
static int capture_hud_r824(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,u32 *words,size_t word_count,unsigned *left,unsigned *center_width,const char **reason,int tracker){
    if(reason)*reason="invalid command surface or unsupported vision/fade/state";
    if(!words||word_count!=AVP_DIRECT_HUD_WORDS_R794||!avp_gpu_hud_layout_r821(state,scene,left,center_width))return 0;
    unsigned sp=(unsigned)player_type>>2;if(sp>2u)sp=0;
    const int wide=avp_gpu_wide_hud_active_r850(state,scene->width,scene->height);
    const unsigned cw=*center_width;
    if(!wide&&!state->host_hud_full_resolution&&(cw!=320u||scene->height!=228u)){
        if(reason)*reason="scaled non-replay HUD";
        return 0;
    }
    if(!wide&&host_hud_static_image(state,sp)){if(reason)*reason="replacement HUD artwork";return 0;}
    if(!wide&&state->host_hud_full_resolution&&scene->height>228u&&cw>320u){
        if(map_on&&state->host_hires_automap&&tracker!=2&&tracker!=4){if(reason)*reason="high-resolution automap";return 0;}
        if(sp==0&&show_mt&&state->host_hires_motion_tracker&&tracker!=4&&tracker!=5){if(reason)*reason="high-resolution compass lines";return 0;}
        if(sp==0&&show_mt&&state->host_hires_tracker_blips&&tracker!=1&&tracker!=4&&tracker!=5){if(reason)*reason="high-resolution motion tracker";return 0;}
        if(sp==2&&state->predator_scope_valid&&(state->host_hires_predator_awa||state->host_predator_awa_detail)&&tracker!=3&&tracker!=2&&tracker!=5){
            if(reason)*reason="high-resolution Predator acoustic analyzer";
            return 0;
        }
    }
    memset(words,0,word_count*sizeof(*words));
    AvpJaguarFramebuffer native={0};native.width=320;native.height=228;
    /* Native HUD helpers issue only put() and hud_rmw_apply_native() writes.
     * Use no backdrop; any future uncaptured pixel access must fail tests. */
    AvpDirectHudCaptureR794 c={&native,words,0,state->host_filter_mode==AVP_TEXFILTER_BILINEAR&&(state->host_filter_mask&(1u<<AVP_FILTER_HUD))&&(cw!=320u||scene->height!=228u),0};direct_hud_r794=&c;
    unsigned char replace=state->host_replace_hud_static,blips=state->host_hires_tracker_blips_active,awa=state->host_hires_predator_awa_active;
    state->host_replace_hud_static=(unsigned char)(wide?2u:0u);state->host_hires_predator_awa_active=(unsigned char)(tracker==3||((tracker==2||tracker==5)&&sp==2u&&state->predator_scope_valid&&(state->host_hires_predator_awa||state->host_predator_awa_detail)));
    state->host_hires_tracker_blips_active=(unsigned char)(tracker==1||(tracker==4&&state->host_hires_tracker_blips));
    state->map_smooth_camera=smooth_presentation&&state->have_prev_sim;
    overlay_hud_native(state,&native,scene->maze,scene->map_width,scene->map_height,
        scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,scene->right_x,scene->right_y,scene->logical_level,tracker==2||tracker==4||tracker==5);
    if(tracker==5)overlay_automap(state,&native,scene->maze,scene->map_width,scene->map_height,scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,scene->right_x,scene->right_y,NULL,0,NULL);
    if(tracker!=2&&tracker!=4&&tracker!=5)draw_hud_messages_native(state,&native);
    direct_hud_r794=NULL;state->host_replace_hud_static=replace;state->host_hires_tracker_blips_active=blips;state->host_hires_predator_awa_active=awa;
    if(c.failed){if(reason)*reason="native HUD command overlap/ink capacity";return 0;}
    if(wide){
        /* Static PNG gives up ownership to every live native HUD cell.
         * The same exclusion bit is understood by both GPU and CPU paths. */
        for(unsigned y=14u;y<214u;y++)for(unsigned x=0u;x<320u;x++)
            if(hud_wide_dynamic_pixel_r850(sp,(int)x,(int)y))
                words[((size_t)y*320u+x)*4u]|=AVP_WIDE_MASK_R850;
    }
    if(reason)*reason=NULL;
    return 1;
}
int avp_gpu_capture_hud_reason_r821(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t count,unsigned *left,unsigned *cw,const char **reason){
    return capture_hud_r824(state,scene,smooth,words,count,left,cw,reason,0);
}
int avp_gpu_capture_tracker_r824(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t count,unsigned *left,unsigned *cw,AvpTrackerTapeR824 *t){
    if(t)t->map_words_r834=0;
    /* Messages must be drawn after contacts; leave that case and the
     * enhanced automap/scope on the existing exact compatibility path. */
    if(!t||!state||player_type!=PT_HUMAN||!show_mt||
       (map_on&&state->host_hires_automap)||state->host_hires_motion_tracker||
       !state->host_hires_tracker_blips||
       !state->host_hud_full_resolution||(state->hud_msg_valid&&state->hmsg_font&&avp_hudmsg_rgb24())||
       !avp_gpu_hud_layout_r821(state,scene,left,cw)||*cw<=320u||scene->height<=228u)return 0;
    if(!capture_hud_r824(state,scene,smooth,words,count,left,cw,NULL,1))return 0;
    const double sx=(double)*cw/320.0,sy=(double)scene->height/228.0;
    t->x=(unsigned)ceil(16.0*sx);t->y=(unsigned)ceil((111.0+TRACKER_HUD_SCREEN_Y)*sy);
    t->w=(unsigned)floor(112.0*sx)-t->x;t->h=(unsigned)floor((200.0+TRACKER_HUD_SCREEN_Y)*sy)-t->y;
    if(!t->w||!t->h||t->x+t->w>*cw||t->y+t->h>scene->height)return 0;
    const size_t n=(size_t)t->w*t->h;
    if(n>t->capacity){u32 *p=realloc(t->words,n*sizeof(*p));if(!p)return 0;t->words=p;t->capacity=n;}
    memset(t->words,0,n*sizeof(*t->words));t->ink=state->hud_active_pal[0][0xecu&31u];t->overflow=0;
    AvpJaguarFramebuffer fb={0};fb.width=*cw;fb.height=scene->height;
    overlay_tracker_blips_hires(state,&fb,scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,
        scene->right_x,scene->right_y,NULL,0,t);
    return !t->overflow;
}
int avp_gpu_capture_automap_r826(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t count,unsigned *left,unsigned *cw,AvpTrackerTapeR824 *t){
    if(t)t->map_words_r834=0;
    /* Base HUD -> enhanced map -> scanner -> messages. The latter two
     * cannot be skipped or reordered, so retain compatibility if present. */
    const int combined=state&&player_type==PT_HUMAN&&show_mt;
    const int messages=state&&state->hud_msg_valid&&state->hmsg_font&&avp_hudmsg_rgb24();
    const int enhanced_map=state&&map_on&&state->host_hires_automap;
    const int full_tracker=combined&&state->host_hires_motion_tracker;
    /* A popup must never disqualify direct GPU gameplay. Reuse the existing
     * ordered R841 command packet even when no enhanced automap or radar is
     * enabled: native HUD -> AWA -> map/scanner -> popup. This also avoids
     * packing late text over already occupied base-HUD ink cells. */
    if(!t||!state||(!enhanced_map&&!full_tracker&&!messages)||
       (!state->host_hud_full_resolution&&!avp_gpu_wide_hud_active_r850(state,scene->width,scene->height))||
       /* Any species or fixed-hue messages are supported by one native
        * single-cell ink/opaque-RGB tail after the enhanced map. */
       !avp_gpu_hud_layout_r821(state,scene,left,cw)||*cw<=320u||scene->height<=228u)return 0;
    const int x=enhanced_map?map_info.x:0,y=enhanced_map?map_info.y+14:0,w=enhanced_map?map_info.w:1,h=enhanced_map?map_info.h:1;
    if(x<0||y<0||w<=0||h<=0||x+w>320||y+h>228)return 0;
    if(!capture_hud_r824(state,scene,smooth,words,count,left,cw,NULL,enhanced_map?(combined?4:2):5))return 0;
    t->x=avp_gpu_hires_automap_edge((unsigned)x,*cw,320u);
    t->y=avp_gpu_hires_automap_edge((unsigned)y,scene->height,228u);
    t->w=avp_gpu_hires_automap_edge((unsigned)(x+w),*cw,320u)-t->x;
    t->h=avp_gpu_hires_automap_edge((unsigned)(y+h),scene->height,228u)-t->y;
    if(!t->w||!t->h)return 0;
    const size_t base=MAP_ROWS_R834+4u*(size_t)t->h;
    const size_t n=((base+2u*(((unsigned)w+7u)/8u)*(((unsigned)h+7u)/8u)+4u*MAP_GLYPH_MAX_R839+511u)/512u)*512u;
    if(n>t->capacity){u32 *p=realloc(t->words,n*sizeof(*p));if(!p)return 0;t->words=p;t->capacity=n;}
    unsigned sp=(unsigned)player_type>>2;if(sp>2u)sp=0;
    memset(t->words,0,base*sizeof(*t->words));t->map_words_r834=n;t->ink=state->hud_active_pal[sp][0xecu&31u];t->overflow=0;
    AvpJaguarFramebuffer fb={0};fb.width=*cw;fb.height=scene->height;
    if(enhanced_map)overlay_automap(state,&fb,scene->maze,scene->map_width,scene->map_height,
        scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,
        scene->right_x,scene->right_y,NULL,0,t);
    else t->words[8]=0x846u;
    if(t->overflow)return 0;
    /* Explicit diagnostic only: compare the captured ink tape to the exact
     * existing high-resolution map on a deterministic nonuniform backdrop. */
    static _Thread_local int checked;
    if(enhanced_map&&!checked&&getenv("AVP_OPENGL_MAP_PARITY_R826")){
        const size_t pixels=(size_t)fb.width*fb.height;
        u32 *reference=malloc(pixels*sizeof(*reference));if(!reference)return 0;
        for(size_t i=0;i<pixels;i++)reference[i]=(u32)((i*UINT64_C(2654435761))&0xffffffu);
        fb.pixels=reference;
        overlay_automap(state,&fb,scene->maze,scene->map_width,scene->map_height,
            scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,
            scene->right_x,scene->right_y,NULL,0,NULL);
        size_t differences=0;
        for(unsigned yy=0;yy<fb.height;yy++)for(unsigned xx=0;xx<fb.width;xx++){
            size_t i=(size_t)yy*fb.width+xx;u32 c=(u32)((i*UINT64_C(2654435761))&0xffffffu);
            if(xx>=t->x&&xx-t->x<t->w&&yy>=t->y&&yy-t->y<t->h){
                const u32 *row=t->words+MAP_ROWS_R834+4u*(yy-t->y);
                uint64_t sx=((uint64_t)row[1]<<32)|row[0],sy=((uint64_t)row[3]<<32)|row[2];
                uint64_t dx=((uint64_t)t->words[5]<<32)|t->words[4],dy=((uint64_t)t->words[7]<<32)|t->words[6];
                int ix=(int32_t)((sx+dx*(xx-t->x))>>32),iy=(int32_t)((sy+dy*(xx-t->x))>>32);
                unsigned nink=0;
                if(ix>=0&&ix<512&&iy>=0&&iy<512){
                    unsigned bi=(unsigned)iy*64u+(unsigned)ix/8u,hi=(unsigned)(iy>>3)*64u+(unsigned)(ix>>3);
                    unsigned bits=(t->words[MAP_BITS_R834+bi/4u]>>((bi&3u)*8u))&255u;
                    unsigned hatch=(t->words[MAP_HATCH_R834+hi/4u]>>((hi&3u)*8u))&255u;
                    nink=((bits|(hatch?(0x11u<<(iy&3)):0u))&(128u>>(ix&7)))!=0;
                }
                unsigned gx=xx*320u/fb.width-(unsigned)x,gy=yy*228u/fb.height-(unsigned)y;
                nink+=avp_map_glyph_count_r839(t->words,MAP_ROWS_R834+4u*t->h,gx,gy);
                for(unsigned j=0;j<nink;j++)c=hud_rmw_pixel(state,c,(u16)t->ink);
            }
            differences+=c!=reference[i];
        }
        free(reference);fprintf(stderr,"[R834 compact automap parity] %zu pixels, %zu differences.\n",pixels,differences);
        if(differences)return 0;
        checked=1;
    }
    /* R864: message-only packets use the original 1-cell map sentinel;
     * only the final native text tail is active, with no synthetic map. */
    /* R841 map packet tail: native scanner ink, high-resolution contact
     * tape, final warning ink. All offsets are absolute R32UI words.
     * The reference order is base -> map -> native scanner -> contacts ->
     * messages. Never put scanner ink into the earlier native base. */
    if(combined||messages){
        const size_t native=320u*228u,base=t->map_words_r834;
        AvpTrackerTapeR824 contacts={0};
        if(combined&&state->host_hires_tracker_blips){
            const double sx=(double)*cw/320.0,sy=(double)scene->height/228.0;
            contacts.x=(unsigned)ceil(16.0*sx);contacts.y=(unsigned)ceil((111.0+TRACKER_HUD_SCREEN_Y)*sy);
            contacts.w=(unsigned)floor(112.0*sx)-contacts.x;contacts.h=(unsigned)floor((200.0+TRACKER_HUD_SCREEN_Y)*sy)-contacts.y;
            if(!contacts.w||!contacts.h)return 0;
        }
        const size_t cn=(size_t)contacts.w*contacts.h;
        const size_t scanner=combined?(full_tracker?avp_tracker_words_r848(*cw,scene->height):native):0u;
        const size_t total=(base+scanner+cn+(messages?native:0u)+511u)/512u*512u;
        if(total>512u*8192u)return 0;
        if(total>t->capacity){u32 *p=realloc(t->words,total*sizeof(*p));if(!p)return 0;t->words=p;t->capacity=total;}
        memset(t->words+base,0,(total-base)*sizeof(*t->words));
        size_t at=base;
        AvpJaguarFramebuffer native_fb={0};native_fb.width=320;native_fb.height=228;
        if(combined){
            t->words[10]=(u32)at|(full_tracker?0x80000000u:0u);
            unsigned char old=state->host_hires_tracker_blips_active;
            state->host_hires_tracker_blips_active=(unsigned char)!!cn;
            int ok;
            if(full_tracker)ok=overlay_motion_tracker_r848(state,&fb,scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,scene->right_x,scene->right_y,t->words+at);
            else{
                AvpDirectHudCaptureR794 c={&native_fb,t->words+at,0,0,1};direct_hud_r794=&c;
                overlay_motion_tracker(state,&native_fb,scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,scene->right_x,scene->right_y);
                direct_hud_r794=NULL;ok=!c.failed;
            }
            state->host_hires_tracker_blips_active=old;if(!ok)return 0;
            at+=scanner;
            if(cn){
                contacts.words=t->words+at;contacts.capacity=cn;contacts.ink=state->hud_active_pal[0][0xecu&31u];
                t->words[11]=(u32)at;t->words[12]=contacts.x|(contacts.y<<16);t->words[13]=contacts.w|(contacts.h<<16);t->words[14]=contacts.ink;
                overlay_tracker_blips_hires(state,&fb,scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,scene->right_x,scene->right_y,NULL,0,&contacts);
                if(contacts.overflow)return 0;
                at+=cn;
            }
        }
        if(messages){
            t->words[15]=(u32)at;
            AvpDirectHudCaptureR794 c={&native_fb,t->words+at,0,0,1};direct_hud_r794=&c;
            draw_hud_messages_native(state,&native_fb);direct_hud_r794=NULL;
            if(c.failed)return 0;
        }
        t->map_words_r834=total;
    }
    /* R858: The shared map packet also carries the *existing* high-resolution
     * Predator AWA raster. The regular HUD compositor renders AWA first,
     * then map, then scanner/message ink. This is an extra payload in the
     * original map command stream, not a second HUD renderer or CPU pass.
     * Store the self-describing trailer in the last five padded words; map
     * bitmap begins at offset 16 so it cannot hold more header fields. */
    if(player_type==PT_PREDATOR&&state->predator_scope_valid&&
       (state->host_hires_predator_awa||state->host_predator_awa_detail)){
        AvpTrackerTapeR824 awa={0};
        awa.x=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_X,*cw,320u);
        awa.y=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_Y+14u,scene->height,228u);
        const unsigned end_x=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_X+AVP_PRED_SCOPE_W,*cw,320u);
        const unsigned end_y=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_Y+14u+AVP_PRED_SCOPE_H,scene->height,228u);
        if(end_x<=awa.x||end_y<=awa.y)return 0;
        awa.w=2u*(end_x-awa.x);awa.h=end_y-awa.y;
        awa.ink=state->hud_active_pal[2][AVP_PRED_SCOPE_INK&31u];
        const size_t pixels=(size_t)awa.w*awa.h,offset=t->map_words_r834;
        if(offset>512u*8192u-5u||pixels>512u*8192u-offset-5u)return 0;
        const size_t total=(offset+pixels+5u+511u)/512u*512u;
        if(total>512u*8192u)return 0;
        if(total>t->capacity){u32 *p=realloc(t->words,total*sizeof(*p));if(!p)return 0;t->words=p;t->capacity=total;}
        memset(t->words+offset,0,(total-offset)*sizeof(*t->words));
        awa.words=t->words+offset;awa.capacity=pixels;
        overlay_predator_awa_hires(state,&fb,NULL,0,&awa);
        if(awa.overflow)return 0;
        t->words[total-5u]=0x8580aafa;
        t->words[total-4u]=(u32)offset;
        t->words[total-3u]=awa.x|(awa.y<<16u);
        t->words[total-2u]=awa.w|(awa.h<<16u);
        t->words[total-1u]=awa.ink;
        t->map_words_r834=total;
    }
    return 1;
}
/* Enhanced Predator AWA: exact double coverage, two R32UI texels per
 * destination pixel. The shader uses the actual post-HUD scene as backdrop.
 * Map and messages must follow the scope; retain compatibility if present. */
int avp_gpu_capture_scope_r827(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,u32 *words,size_t count,unsigned *left,unsigned *cw,AvpTrackerTapeR824 *t){
    if(t)t->map_words_r834=0;
    if(!t||!state||player_type!=PT_PREDATOR||!state->predator_scope_valid||
       !(state->host_hires_predator_awa||state->host_predator_awa_detail)||!state->host_hud_full_resolution||
       (map_on&&state->host_hires_automap)||
       !avp_gpu_hud_layout_r821(state,scene,left,cw)||*cw<=320u||scene->height<=228u)return 0;
    if(!capture_hud_r824(state,scene,smooth,words,count,left,cw,NULL,3))return 0;
    t->x=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_X,*cw,320u);
    t->y=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_Y+14u,scene->height,228u);
    t->w=2u*(avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_X+AVP_PRED_SCOPE_W,*cw,320u)-t->x);
    t->h=avp_gpu_hires_automap_edge(AVP_PRED_SCOPE_Y+14u+AVP_PRED_SCOPE_H,scene->height,228u)-t->y;
    if(!t->w||!t->h)return 0;
    const size_t n=(size_t)t->w*t->h;
    if(n>t->capacity){u32 *p=realloc(t->words,n*sizeof(*p));if(!p)return 0;t->words=p;t->capacity=n;}
    memset(t->words,0,n*sizeof(*t->words));t->ink=0x10000u|state->hud_active_pal[2][AVP_PRED_SCOPE_INK&31u];t->overflow=0;
    AvpJaguarFramebuffer fb={0};fb.width=*cw;fb.height=scene->height;
    overlay_predator_awa_hires(state,&fb,NULL,0,t);
    return !t->overflow;
}
int avp_gpu_capture_hud_r794(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth_presentation,u32 *words,size_t word_count,unsigned *left,unsigned *center_width){
    return avp_gpu_capture_hud_reason_r821(state,scene,smooth_presentation,words,word_count,left,center_width,NULL);
}

/* R421: avoid the two widescreen crop transfers for the ordinary point HUD.
 * All other HUD modes retain the existing crop compositor. Allocate before
 * modifying any state, so allocation failure can take the original path. */
static int avp_micro_direct_wide_hud(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    unsigned width,unsigned left,const u8 *maze,u16 mw,u16 mh,
    double px,double py,double fx,double fy,double rx,double ry,
    unsigned level,u32 *mask)
{
    const size_t count=320u*228u;
    unsigned sp=(unsigned)player_type>>2;
    if(sp>2u)sp=0u;
    if(!state->host_game_micro_optimization || !state->host_hud_full_resolution ||
       state->hud_fixed_hue || !k_cry_rgb_ready ||
       (state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
        (state->host_filter_mask&(1u<<AVP_FILTER_HUD))) ||
       state->host_hires_automap || state->host_hires_tracker_blips || state->host_hires_motion_tracker ||
       state->host_hires_predator_awa || state->host_predator_awa_detail ||
       host_hud_static_image(state,sp) || width<=320u || fb->height<=228u ||
       (uint64_t)width*fb->height<1920u*1080u)return 0;
    if(!state->hud_native_tiles)state->hud_native_tiles=malloc(2u*count*sizeof(u32));
#ifdef AVP_HUD_SPARSE_GCC
    if(!state->host_hud_replay_storage)state->host_hud_replay_storage=avp_hud_replay_allocate(count);
#else
    if(!state->host_hud_replay_storage)state->host_hud_replay_storage=malloc(count*sizeof(AvpHudRmwOps));
#endif
    if(!state->hud_native_tiles||!state->host_hud_replay_storage)return 0;
    u32 *before=state->hud_native_tiles,*after=before+count;
#ifdef AVP_HUD_SPARSE_GCC
    AvpHudRmwOps *ops=avp_hud_replay_begin(state->host_hud_replay_storage,count,state->host_game_micro_optimization);
#else
    AvpHudRmwOps *ops=state->host_hud_replay_storage;
#endif
    AvpJaguarFramebuffer native={0};
    native.width=320u;native.height=228u;native.pixels=after;
    avp_micro_hud_sample_strided(before,fb->pixels+left,width,fb->height,fb->width);
    if(mask && state->qconv && state->qconv_size>=131072u)avp_vision_coverage_begin(before,count);
    memcpy(after,before,count*sizeof(u32));
#ifdef AVP_HUD_SPARSE_GCC
#else
    memset(ops,0,count*sizeof(*ops));
#endif
    state->host_replace_hud_static=0u;
    state->host_hires_tracker_blips_active=0u;
    state->host_hires_predator_awa_active=0u;
#ifdef AVP_HUD_SPARSE_GCC
    state->host_hud_replay_active=state->host_hud_replay_storage;
#else
    state->host_hud_replay_active=ops;
#endif
    overlay_hud_native(state,&native,maze,mw,mh,px,py,fx,fy,rx,ry,level,0);
    draw_hud_messages_native(state,&native);
    state->host_hud_replay_active=NULL;
    AvpMicroHudReplay pass={0};
    pass.host=fb->pixels+left;pass.mask=mask?mask+left:NULL;
    pass.before=before;pass.after=after;pass.rgb=k_cry_rgb;pass.ops=ops;
    pass.q=state->qconv;pass.qsize=state->qconv_size;
    pass.width=width;pass.stride=fb->width;pass.host_stride=fb->width;
    avp_micro_hud_replay_init(&pass,fb->height);
    avp_raster_spans(avp_micro_hud_replay_rows,&pass,228u,width*fb->height);
    return 1;
}

/* The cartridge's MazeList combines the pain ramp, temporary fades,
 * and Predator vision modifier into one Jaguar CLUT entry. Apply that
 * hardware-space RMW modifier to the scene, not to individual HUD glyphs.
 * Normal gameplay takes the zero-cost neutral path. */

typedef struct AvpClutPass {AvpJaguarFramebuffer *fb;AvpDamagePresentationBlend blend;const u8 *q;size_t n;int micro;const AvpR578Clut *fast;} AvpClutPass;
static void avp_clut_rows(void *arg,unsigned first,unsigned last)
{
    const AvpClutPass *p=(const AvpClutPass*)arg;
    u32 *px=p->fb->pixels+(size_t)first*p->fb->width;
    const size_t count=(size_t)(last-first)*p->fb->width;
    if(p->fast){
        avp_r578_rgb_span(px,count,p->fast,p->q,k_cry_rgb);
        return;
    }
    if(p->blend.weight==256u || p->blend.previous==p->blend.current){
        if(p->blend.current){
            if(p->micro)for(size_t i=0;i<count;i++)
                px[i]=avp_micro_cry_rmw(px[i],p->blend.current,p->q,p->n,k_cry_rgb);
            else for(size_t i=0;i<count;i++)
                px[i]=avp_jaguar_rmw_xrgb8888(px[i],p->blend.current,p->q,p->n);
        }
    }else if(p->micro){
        for(size_t i=0;i<count;i++)
            px[i]=avp_micro_damage_blend(px[i],p->blend,p->q,p->n,k_cry_rgb);
    }else for(size_t i=0;i<count;i++)
        px[i]=avp_damage_blend_pixel(px[i],p->blend,p->q,p->n);
}
/* R579: split the native steady CLUT pass over the established synchronous
 * raster pool. Small frames, odd widths and explicit serial mode keep the
 * existing serial dispatcher. The map and validity bytes are read-only. */
typedef struct AvpR579NativeClutPass {
    AvpNativeCrySurface *surface;
    const u8 *q;
    unsigned width;
    AvpR577Clut map;
} AvpR579NativeClutPass;
static void avp_r579_native_clut_rows(void *arg,unsigned first,unsigned last)
{
    AvpR579NativeClutPass *p=(AvpR579NativeClutPass*)arg;
    avp_r579_native_clut_span(p->surface,(size_t)first*p->width,
        (size_t)last*p->width,&p->map,p->q,k_cry_rgb);
}
static void apply_game_clut(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,int smooth)
{
    AvpClutPass pass;
    if(!state||!fb||!fb->pixels||!state->qconv||state->qconv_size<131072u)return;
    const AvpDamagePresentationSample current=avp_damage_sample(fade_c,xtra_c,
        player_type,cur_level,fade_level==0 && !destruct_flag && !player_dead && player_energy>0);
    pass.blend=avp_damage_blend(state->prev_damage,current,fade_level,
        smooth && state->have_prev_sim,state->render_alpha);
    if(!pass.blend.current && (!pass.blend.previous || pass.blend.weight==256u))return;
    /* Per-pixel pure CRY read-modify-write: rows split across the host
     * raster workers give identical output (native size stays inline). */
    AvpNativeCrySurface *native=r557_for(fb);
    if(native && (pass.blend.weight==256u || pass.blend.previous==pass.blend.current)){
        if(state->host_game_micro_optimization && k_cry_rgb_ready && native->count>=4096u){
            if(pass.blend.current){
                AvpR579NativeClutPass job;
                job.surface=native;job.q=state->qconv;job.width=fb->width;
                avp_r577_clut_init(&job.map,pass.blend.current);
                avp_native_raster_spans(avp_r579_native_clut_rows,&job,fb,0);
            }
            return;
        }
        for(size_t i=0;i<native->count;i++){
            if(avp_native_cry_valid(native,i))avp_r557_blend(native,i,pass.blend.current,k_cry_rgb);
            else if(pass.blend.current)fb->pixels[i]=state->host_game_micro_optimization && k_cry_rgb_ready ?
                avp_micro_cry_rmw(fb->pixels[i],pass.blend.current,state->qconv,state->qconv_size,k_cry_rgb) :
                avp_jaguar_rmw_xrgb8888(fb->pixels[i],pass.blend.current,state->qconv,state->qconv_size);
        }
        return;
    }
    pass.fb=fb;pass.q=state->qconv;pass.n=state->qconv_size;
    pass.micro=state->host_game_micro_optimization && k_cry_rgb_ready;
    AvpR578Clut fast;
    pass.fast=NULL;
    if(pass.micro && (size_t)fb->width*fb->height>=4096u){
        avp_r578_init(&fast,pass.blend);
        pass.fast=&fast;
    }
    avp_raster_spans(avp_clut_rows,&pass,fb->height,fb->width*fb->height);
}

/* The crop contains the actual GPU world + actor + weapon RGB pixels,
 * before CLUT, HUD or host effects. Use the existing Software HUD routines
 * only on that crop; never retrace or rerasterize the world. */
int avp_gpu_compose_hud_compat_r821(AvpAvpGpuState *state,const AvpWorldScenePacket *scene,
    int smooth,AvpJaguarFramebuffer *crop){
    unsigned left,cw;
    if(!crop||!crop->pixels||!avp_gpu_hud_layout_r821(state,scene,&left,&cw)||
       crop->width!=cw||crop->height!=scene->height)return 0;
    state->map_smooth_camera=smooth&&state->have_prev_sim;
    apply_game_clut(state,crop,smooth);
    overlay_hud(state,crop,scene->maze,scene->map_width,scene->map_height,
        scene->camera_x,scene->camera_y,scene->forward_x,scene->forward_y,
        scene->right_x,scene->right_y,scene->logical_level,NULL,0);
    return 1;
}

/* Predator multispectrum output stage: the original $44C8 RDB.DTA
 * table changes TOM VMODE as well as X_FADE.  RGB24 draws one output pixel
 * from a pair of 16-bit screen words and doubles PWIDTH; its 320-pixel
 * display therefore uses 160 source-word pairs.  The host has already
 * converted its scene to RGB; QCONV restores line-buffer words at this
 * final video-output boundary.  The original game state and normal CRY16
 * path are left untouched. */
/* A native TOM line-buffer word expands to a contiguous, possibly empty,
 * output span.  The old pixel loop used floor(x * native_words / width) for
 * every output pixel.  The inverse boundaries are ceil(i * width / words),
 * calculated once for the entire video frame.  This retains the exact
 * nearest-neighbour mapping for narrow, native, and nonintegral host widths. */
static void avp_pred_vmode_span_bounds(unsigned bounds[321],unsigned width,
                                        unsigned words)
{
    for(unsigned i=0;i<=words;i++)
        bounds[i]=(unsigned)(((uint64_t)i*width+words-1u)/words);
}

static void avp_pred_vmode_expand_row(u32 *row,const u32 *native,
                                      unsigned words,const unsigned bounds[321])
{
    for(unsigned i=0;i<words;i++)
        for(unsigned x=bounds[i];x<bounds[i+1u];x++)row[x]=native[i];
}

/* The native TOM input sample column depends only on output width and VMODE,
 * never on the output row.  Keep R128's exact 64-bit sample-index formulas
 * and clamping, but do their divisions once per video frame.  RGB24 uses
 * two consecutive word samples per native displayed pixel. */
static void avp_pred_vmode_sample_columns(unsigned columns[320],unsigned width,
                                          unsigned mode)
{
    if(mode==6u){
        for(unsigned i=0;i<320u;i++){
            unsigned sx=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
            columns[i]=sx<width?sx:width-1u;
        }
    }else{
        for(unsigned i=0;i<160u;i++){
            unsigned x0=(unsigned)(((uint64_t)(4u*i+1u)*width)/640u);
            unsigned x1=(unsigned)(((uint64_t)(4u*i+3u)*width)/640u);
            columns[i*2u]=x0<width?x0:width-1u;
            columns[i*2u+1u]=x1<width?x1:width-1u;
        }
    }
}

typedef struct AvpVmodePass {
    AvpJaguarFramebuffer *fb;unsigned mode;const u8 *q;size_t n;
    unsigned bounds[321],sample_columns[320];
    int full_resolution,micro;
} AvpVmodePass;
/* R576: packed validity spans. Handle partial bytes at worker boundaries;
 * native words and validity stay intact during terminal RGB presentation. */
static inline u32 avp_r576_vmode_pack(u32 v,unsigned mode)
{
    return mode==6u ? ((v&0xf800u)<<8)|((v&63u)<<10)|((v&0x7c0u)>>3)
                    : ((v&255u)<<16)|(v&0xff00u)|(v&255u);
}
static inline void avp_r576_native_vmode_span(AvpNativeCrySurface *s,
    size_t i,size_t end,const u8 *q,unsigned mode)
{
    u32 *rgb=s->rgb;
    const u16 *words=s->words;
    for(;i<end && (i&7u);i++){
        const u32 v=avp_native_cry_valid(s,i)?words[i]:avp_micro_damage_base(rgb[i],q);
        rgb[i]=avp_r576_vmode_pack(v,mode);
    }
    for(;end-i>=8u;i+=8u){
        const unsigned mask=s->valid[i/8u];
        if(mask==255u){
            for(unsigned j=0;j<8u;j++)rgb[i+j]=avp_r576_vmode_pack(words[i+j],mode);
        }else if(!mask){
            for(unsigned j=0;j<8u;j++)rgb[i+j]=avp_r576_vmode_pack(avp_micro_damage_base(rgb[i+j],q),mode);
        }else{
            for(unsigned j=0;j<8u;j++){
                const u32 v=(mask&(1u<<j))?words[i+j]:avp_micro_damage_base(rgb[i+j],q);
                rgb[i+j]=avp_r576_vmode_pack(v,mode);
            }
        }
    }
    for(;i<end;i++){
        const u32 v=avp_native_cry_valid(s,i)?words[i]:avp_micro_damage_base(rgb[i],q);
        rgb[i]=avp_r576_vmode_pack(v,mode);
    }
}
/* R581: uniform integral scaling at common display widths. Fixed-size
 * stores let the compiler vectorize without a variable inner loop. Keep
 * the old exact span expansion for all other widths. */
static inline void avp_r581_expand_row(u32 *row,const u32 *samples,
    unsigned spans,unsigned width,const unsigned bounds[321])
{
#define AVP_R581_EXPAND(N) case N: \
    for(unsigned i=0;i<spans;i++){ \
        const u32 c=samples[i]; \
        for(unsigned j=0;j<N;j++)row[(size_t)i*N+j]=c; \
    } return
    if(width%spans==0u){
        switch(width/spans){
            AVP_R581_EXPAND(4);
            AVP_R581_EXPAND(6);
            AVP_R581_EXPAND(8);
            AVP_R581_EXPAND(12);
            AVP_R581_EXPAND(16);
        }
    }
#undef AVP_R581_EXPAND
    avp_pred_vmode_expand_row(row,samples,spans,bounds);
}
/* R580: RGB-only original-width TOM presentation uses the exact
 * reciprocal conversion. Preserve two source words for RGB24 and gather
 * all samples before writing any destination pixel. Native-word surfaces
 * retain their existing path (Clang benchmark regression with shared helper). */
static void avp_r580_sampled_vmode_rows(const AvpVmodePass *p,
    unsigned first,unsigned last)
{
    const unsigned w=p->fb->width;
    const unsigned spans=p->mode==6u?320u:160u;
    const unsigned scale=w%spans==0u?w/spans:0u;
    const int fixed=scale==4u||scale==6u||scale==8u||scale==12u||scale==16u;
    for(unsigned y=first;y<last;y++){
        u32 *row=p->fb->pixels+(size_t)y*w;
        u32 samples[320];
        if(p->mode==6u){
            for(unsigned i=0;i<320u;i++){
                if(p->bounds[i]==p->bounds[i+1u])continue;
                const u32 v=avp_micro_damage_base(row[p->sample_columns[i]],p->q);
                samples[i]=((v&0xf800u)<<8)|((v&63u)<<10)|((v&0x7c0u)>>3);
            }
        }else{
            for(unsigned i=0;i<160u;i++){
                if(p->bounds[i]==p->bounds[i+1u])continue;
                const u32 a=avp_micro_damage_base(row[p->sample_columns[2u*i]],p->q);
                const u32 b=avp_micro_damage_base(row[p->sample_columns[2u*i+1u]],p->q);
                samples[i]=((a&255u)<<16)|(a&0xff00u)|(b&255u);
            }
        }
        if(fixed)avp_r581_expand_row(row,samples,spans,w,p->bounds);
        else avp_pred_vmode_expand_row(row,samples,spans,p->bounds);
    }
}
static void avp_vmode_rows(void *arg,unsigned first,unsigned last)
{
    const AvpVmodePass *p=(const AvpVmodePass*)arg;
    AvpJaguarFramebuffer *fb=p->fb;
    const unsigned w=fb->width;
    AvpNativeCrySurface *surface=r557_for(fb);
    if(p->full_resolution && p->micro && surface){
        if(p->mode==6u)avp_r576_native_vmode_span(surface,(size_t)first*w,(size_t)last*w,p->q,6u);
        else avp_r576_native_vmode_span(surface,(size_t)first*w,(size_t)last*w,p->q,2u);
        return;
    }
    if(p->full_resolution && p->micro && !surface){
        /* R575: QCONV's exact reciprocal table avoids division and the
         * co-sited VMODE packing is inlined. The native-word path below
         * remains authoritative whenever its surface is bound. */
        u32 *row=fb->pixels+(size_t)first*w;
        const size_t count=(size_t)(last-first)*w;
        if(p->mode==6u){
            for(size_t i=0;i<count;i++){
                const u32 v=avp_micro_damage_base(row[i],p->q);
                row[i]=((v&0xf800u)<<8)|((v&63u)<<10)|((v&0x7c0u)>>3);
            }
        }else{
            for(size_t i=0;i<count;i++){
                const u32 v=avp_micro_damage_base(row[i],p->q);
                row[i]=((v&255u)<<16)|(v&0xff00u)|(v&255u);
            }
        }
        return;
    }
    if(p->full_resolution){
        /* PC enhancement: each destination pixel is its own virtual TOM
         * sample. RGB24 uses two co-sited virtual words instead of
         * combining widely separated scene samples (which loses detail).
         * The hardware-native packed output remains available below. */
        for(unsigned y=first;y<last;y++){
            u32 *row=fb->pixels+(size_t)y*w;
            for(unsigned x=0;x<w;x++){
                const u32 c=row[x];
                const u16 word=surface?avp_native_vmode_word(surface,(size_t)y*w+x,p->q,p->n):avp_jaguar_rgb_to_cry_qconv((u8)(c>>16),(u8)(c>>8),(u8)c,p->q,p->n);
                row[x]=p->mode==6u?avp_jaguar_vmode_rgb16(word):avp_jaguar_vmode_rgb24(word,word);
            }
        }
        return;
    }
    if(p->micro && !surface && p->q && p->n>=131072u){
        avp_r580_sampled_vmode_rows(p,first,last);
        return;
    }
    if(p->mode==6u){
        /* The physical TOM line buffer is 320 words wide even when the
         * optional PC world renderer uses a higher host resolution. */
        for(unsigned y=first;y<last;y++){
            u32 native[320];
            for(unsigned i=0;i<320u;i++){
                u32 c=fb->pixels[(size_t)y*w+p->sample_columns[i]];
                u16 word=surface?avp_native_vmode_word(surface,(size_t)y*w+p->sample_columns[i],p->q,p->n):avp_jaguar_rgb_to_cry_qconv((u8)(c>>16),(u8)(c>>8),(u8)c,p->q,p->n);
                native[i]=avp_jaguar_vmode_rgb16(word);
            }
            avp_pred_vmode_expand_row(fb->pixels+(size_t)y*w,native,320u,p->bounds);
        }
    }else{
        /* Original RGB24 video uses 2 original line-buffer words per
         * picture element.  Sample at the native 320-word resolution;
         * host output resolution must not change the channel packing. */
        for(unsigned y=first;y<last;y++){
            u32 pairs[160];
            for(unsigned i=0;i<160u;i++){
                u32 c0=fb->pixels[(size_t)y*w+p->sample_columns[i*2u]];
                u32 c1=fb->pixels[(size_t)y*w+p->sample_columns[i*2u+1u]];
                u16 first_word=surface?avp_native_vmode_word(surface,(size_t)y*w+p->sample_columns[i*2u],p->q,p->n):avp_jaguar_rgb_to_cry_qconv((u8)(c0>>16),(u8)(c0>>8),(u8)c0,p->q,p->n);
                u16 second_word=surface?avp_native_vmode_word(surface,(size_t)y*w+p->sample_columns[i*2u+1u],p->q,p->n):avp_jaguar_rgb_to_cry_qconv((u8)(c1>>16),(u8)(c1>>8),(u8)c1,p->q,p->n);
                pairs[i]=avp_jaguar_vmode_rgb24(first_word,second_word);
            }
            avp_pred_vmode_expand_row(fb->pixels+(size_t)y*w,pairs,160u,p->bounds);
        }
    }
}
/* The same option is used by normal, split-screen and stereo viewports.
 * Preserve the exact native-width output, including the RGB24 word pairs. */
static int avp_predator_full_resolution(const AvpAvpGpuState *state,const AvpJaguarFramebuffer *fb)
{
    return state && state->host_hud_full_resolution && fb && fb->width>320u;
}
static void present_predator_vmode(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb)
{
    AvpVmodePass pass;
    unsigned mode=(unsigned)(pred_vision_vmode&6u);
    if(!state||!fb||!fb->pixels||player_type!=PT_PREDATOR||
       invis_stat==0||!pred_vision_vmode)return;
    if(mode!=6u && mode!=2u)return;
    if(!state->qconv||state->qconv_size<131072u)return;
    if(!fb->width || !fb->height)return;
    /* Both the destination spans and the 320 native source-word sample
     * columns are invariant across rows for this host frame; each row is
     * read and rewritten only by itself, so host workers may split rows. */
    pass.fb=fb;pass.mode=mode;pass.q=state->qconv;pass.n=state->qconv_size;
    pass.full_resolution=avp_predator_full_resolution(state,fb);
    pass.micro=state->host_game_micro_optimization;
    avp_pred_vmode_span_bounds(pass.bounds,fb->width,mode==6u?320u:160u);
    avp_pred_vmode_sample_columns(pass.sample_columns,fb->width,mode);
    avp_native_raster_spans(avp_vmode_rows,&pass,fb,0);
}


/* R383: Window-resolution 3D and the Software fallback share this raster
 * dispatcher. Previously every floor/wall/CLUT/VMODE pass created and joined
 * up to fifteen kernel threads. That is costly and can cause scheduler spikes
 * in Software *and* in Vulkan's Software-reference pass.
 *
 * On POSIX, keep one small pool per calling render thread (pthread TLS), so
 * simultaneous multiplayer viewports remain independent. Every dispatch is
 * synchronous: workers own disjoint row/column spans, and all are complete
 * before the caller returns. No Jaguar simulation state is accessed by the
 * pool itself. The old direct invocation remains the failure fallback.
 */
typedef struct AvpRasterSpan {
    AvpRasterSpanFn fn;
    void *context;
    unsigned first,last;
} AvpRasterSpan;
#ifndef _WIN32
enum { AVP_RASTER_MAX_THREADS = 8 };
typedef struct AvpRasterPool AvpRasterPool;
typedef struct AvpRasterWorker {
    AvpRasterPool *pool;
    unsigned index;
} AvpRasterWorker;
struct AvpRasterPool {
    pthread_mutex_t mutex;
    pthread_cond_t start;
    pthread_cond_t finished;
    pthread_t threads[AVP_RASTER_MAX_THREADS-1u];
    AvpRasterWorker workers[AVP_RASTER_MAX_THREADS-1u];
    AvpRasterSpan jobs[AVP_RASTER_MAX_THREADS];
    unsigned worker_count;
    unsigned done;
    unsigned generation;
    int stop;
};
static pthread_key_t avp_raster_pool_key;
static pthread_once_t avp_raster_pool_once=PTHREAD_ONCE_INIT;
static int avp_raster_pool_key_valid;
static void *avp_raster_worker_thread(void *arg)
{
    AvpRasterWorker *w=(AvpRasterWorker*)arg;
    AvpRasterPool *p=w->pool;
    unsigned seen=0;
    pthread_mutex_lock(&p->mutex);
    for(;;){
        AvpRasterSpan job;
        while(!p->stop && p->generation==seen)
            pthread_cond_wait(&p->start,&p->mutex);
        if(p->stop)break;
        seen=p->generation;
        job=p->jobs[w->index];
        pthread_mutex_unlock(&p->mutex);
        job.fn(job.context,job.first,job.last);
        pthread_mutex_lock(&p->mutex);
        p->done++;
        if(p->done==p->worker_count)
            pthread_cond_signal(&p->finished);
    }
    pthread_mutex_unlock(&p->mutex);
    return NULL;
}
static void avp_raster_pool_destroy(void *ptr)
{
    AvpRasterPool *p=(AvpRasterPool*)ptr;
    if(!p)return;
    pthread_mutex_lock(&p->mutex);
    p->stop=1;
    pthread_cond_broadcast(&p->start);
    pthread_mutex_unlock(&p->mutex);
    for(unsigned i=0;i<p->worker_count;i++)
        (void)pthread_join(p->threads[i],NULL);
    pthread_cond_destroy(&p->finished);
    pthread_cond_destroy(&p->start);
    pthread_mutex_destroy(&p->mutex);
    free(p);
}
static void avp_raster_pool_make_key(void)
{
    avp_raster_pool_key_valid=
        pthread_key_create(&avp_raster_pool_key,avp_raster_pool_destroy)==0;
}
static AvpRasterPool *avp_raster_pool_get(unsigned desired)
{
    AvpRasterPool *p;
    if(pthread_once(&avp_raster_pool_once,avp_raster_pool_make_key)!=0 ||
       !avp_raster_pool_key_valid)return NULL;
    p=(AvpRasterPool*)pthread_getspecific(avp_raster_pool_key);
    if(p)return p;
    p=(AvpRasterPool*)calloc(1,sizeof(*p));
    if(!p)return NULL;
    if(pthread_mutex_init(&p->mutex,NULL)!=0){free(p);return NULL;}
    if(pthread_cond_init(&p->start,NULL)!=0){
        pthread_mutex_destroy(&p->mutex);free(p);return NULL;
    }
    if(pthread_cond_init(&p->finished,NULL)!=0){
        pthread_cond_destroy(&p->start);
        pthread_mutex_destroy(&p->mutex);free(p);return NULL;
    }
    /* Workers may begin waiting as soon as they are created. Generation 0
     * represents no dispatched job; partial thread creation is safe. */
    for(unsigned i=0;i+1u<desired;i++){
        p->workers[i].pool=p;
        p->workers[i].index=i;
        if(pthread_create(&p->threads[i],NULL,avp_raster_worker_thread,
                          &p->workers[i])!=0)break;
        p->worker_count++;
    }
    if(!p->worker_count || pthread_setspecific(avp_raster_pool_key,p)!=0){
        avp_raster_pool_destroy(p);
        return NULL;
    }
    return p;
}
static void avp_raster_spans(AvpRasterSpanFn fn,void *context,
                             unsigned total,unsigned pixels)
{
    AvpRasterPool *p;
    unsigned n;
    long available;
    if(r557_surface || pixels<640u*480u || total<4u){fn(context,0,total);return;}
    available=sysconf(_SC_NPROCESSORS_ONLN);
    if(available<2){fn(context,0,total);return;}
    n=(unsigned long)available<AVP_RASTER_MAX_THREADS ?
        (unsigned)available:AVP_RASTER_MAX_THREADS;
    if(n>total)n=total;
    p=avp_raster_pool_get(n);
    if(!p){fn(context,0,total);return;}
    n=p->worker_count+1u;
    /* One TLS pool is owned by this caller, so there is no cross-viewport
     * contention and no need to allocate or create threads per pass. */
    pthread_mutex_lock(&p->mutex);
    p->done=0u;
    for(unsigned i=0;i<n;i++){
        p->jobs[i].fn=fn;
        p->jobs[i].context=context;
        p->jobs[i].first=(unsigned)((uint64_t)total*i/n);
        p->jobs[i].last=(unsigned)((uint64_t)total*(i+1u)/n);
    }
    p->generation++;
    pthread_cond_broadcast(&p->start);
    pthread_mutex_unlock(&p->mutex);
    fn(context,p->jobs[n-1u].first,p->jobs[n-1u].last);
    pthread_mutex_lock(&p->mutex);
    while(p->done<p->worker_count)
        pthread_cond_wait(&p->finished,&p->mutex);
    pthread_mutex_unlock(&p->mutex);
}
#else
/* Original Win32 threading path preserved pending a separate native pool
 * implementation and platform-side verification. */
static DWORD WINAPI avp_raster_thread(LPVOID arg)
{
    AvpRasterSpan *s=(AvpRasterSpan*)arg;
    s->fn(s->context,s->first,s->last);
    return 0;
}
static void avp_raster_spans(AvpRasterSpanFn fn,void *context,
                             unsigned total,unsigned pixels)
{
    HANDLE threads[15];
    AvpRasterSpan span[16];
    unsigned n=16,launched=0,i;
    SYSTEM_INFO si;
    if(r557_surface || pixels<640u*480u || total<4u){fn(context,0,total);return;}
    GetSystemInfo(&si);
    if(si.dwNumberOfProcessors<2u){fn(context,0,total);return;}
    if(si.dwNumberOfProcessors<n)n=(unsigned)si.dwNumberOfProcessors;
    for(i=0;i<n;i++){
        span[i].fn=fn;
        span[i].context=context;
        span[i].first=(unsigned)((uint64_t)total*i/n);
        span[i].last=(unsigned)((uint64_t)total*(i+1u)/n);
    }
    for(i=0;i<n-1u;i++){
        HANDLE h=CreateThread(NULL,0,avp_raster_thread,&span[i],0,NULL);
        if(h)threads[launched++]=h;
        else fn(context,span[i].first,span[i].last);
    }
    fn(context,span[n-1u].first,span[n-1u].last);
    if(launched)(void)WaitForMultipleObjects((DWORD)launched,threads,TRUE,INFINITE);
    for(i=0;i<launched;i++)CloseHandle(threads[i]);
}
#endif

/* R607: reuse the synchronous POSIX raster pool for expensive full-resolution
 * Infrared scenery. Small views and Win32 retain the serial compositor. */
static void avp_infrared_full_dispatch_r607(u32 *scene,const u32 *mask,const float *depth,
                                           unsigned width,unsigned height,int mode)
{
#ifndef _WIN32
    const uint64_t pixels=(uint64_t)width*height;
    if(scene&&mask&&width>=320u&&height>=64u&&pixels>=1920u*1080u&&pixels<=UINT_MAX){
        AvpInfraredPassR607 pass={.scene=scene,.mask=mask,.wall_depth=depth,
            .width=width,.height=height,.draw_distance_mode=mode};
        avp_predator_infrared_prepare_r607(&pass);
        avp_raster_spans(avp_predator_infrared_rows_r608,&pass,height,(unsigned)pixels);
        return;
    }
#endif
    avp_predator_infrared_full_r588(scene,mask,depth,width,height,mode);
}

/* R609: sampled Infrared has independent output rows too. Keep the
 * proven serial path for smaller views, native surfaces and Win32. */
static void avp_infrared_sampled_dispatch_r609(u32 *scene,const u32 *mask,const float *depth,
                                              unsigned width,unsigned height,int mode)
{
#ifndef _WIN32
    const uint64_t pixels=(uint64_t)width*height;
    if(!r557_surface&&scene&&mask&&(width==2560u||width==3840u)&&height>=64u&&
       pixels>=2560u*1440u&&pixels<=UINT_MAX){
        AvpInfraredPassR607 pass={.scene=scene,.mask=mask,.wall_depth=depth,
            .width=width,.height=height,.draw_distance_mode=mode};
        avp_predator_infrared_prepare_r607(&pass);
        avp_raster_spans(avp_predator_infrared_sampled_rows_r611,&pass,height,(unsigned)pixels);
        return;
    }
#endif
    avp_predator_infrared_fixed_r596(scene,mask,depth,width,height,mode);
}

/* R559: bind native color plane in worker TLS, partition on complete
 * validity bytes. Odd-width surfaces keep the established serial path. */
typedef struct AvpNativeRasterJob {
    AvpRasterSpanFn fn; void *context; AvpNativeCrySurface *surface; unsigned grain; int wall_enabled;
} AvpNativeRasterJob;
static void avp_native_raster_job(void *arg,unsigned first,unsigned last)
{
    const AvpNativeRasterJob *j=(const AvpNativeRasterJob *)arg;
    AvpNativeCrySurface *previous=r557_surface;
    const int previous_wall=r563_wall_enabled;
    r557_surface=j->surface;r563_wall_enabled=j->wall_enabled;
    j->fn(j->context,first*j->grain,last*j->grain);
    r557_surface=previous;r563_wall_enabled=previous_wall;
}
static void avp_native_raster_spans(AvpRasterSpanFn fn,void *context,
    const AvpJaguarFramebuffer *fb,int columns)
{
    AvpNativeCrySurface *surface=r557_for(fb);
    const unsigned total=columns?fb->width:fb->height;
    const unsigned grain=columns?8u:1u;
    const char *serial=getenv("AVP_NATIVE_CRY_SERIAL");
    if(!surface || (fb->width&7u) || (serial&&serial[0]=='1'&&!serial[1])){
        avp_raster_spans(fn,context,total,fb->width*fb->height);return;
    }
    AvpNativeRasterJob job={fn,context,surface,grain,r563_wall_enabled};
    r557_surface=NULL;
    avp_raster_spans(avp_native_raster_job,&job,total/grain,fb->width*fb->height);
    r557_surface=surface;
}

#ifndef _WIN32
int avp_fullscreen_scale_parallel_r613(const uint32_t *src,unsigned sw,unsigned sh,
    unsigned stride,uint32_t *dst,unsigned dw,unsigned dh,unsigned x,unsigned y,unsigned w,unsigned h)
{
    AvpFullscreenScaleR613 pass;
    if(!avp_fullscreen_scale_init_r613(&pass,src,sw,sh,stride,dst,dw,dh,x,y,w,h))return 0;
    const uint64_t pixels=(uint64_t)dw*dh;
    avp_raster_spans(avp_fullscreen_scale_rows_r613,&pass,dh,
        pixels>UINT32_MAX?UINT32_MAX:(unsigned)pixels);
    return 1;
}
#if defined(__linux__) && defined(__SSE2__) && defined(__x86_64__)
void avp_vignette_dispatch_r615(AvpVignetteRowsFn fn,void *context,unsigned rows,unsigned pixels)
{
    avp_raster_spans(fn,context,rows,pixels);
}
typedef struct AvpScanlinePassR614 {
    AvpPcScanlines settings; uint32_t *pixels;
    unsigned pitch,width,height; int sparse;
} AvpScanlinePassR614;
static void avp_scanline_rows_r614(void *context,unsigned first,unsigned last)
{
    const AvpScanlinePassR614 *p=context;
    avp_micro_scanline_apply_cycle_rows_r614(&p->settings,p->pixels,p->pitch,
        p->width,p->height,p->sparse,first,last);
}
void avp_micro_scanline_parallel_r614(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height)
{
    if(!avp_scanline_active(s)||!pixels||!width||!height||pitch<width||
       (size_t)height>SIZE_MAX/sizeof(*pixels)/pitch)return;
    const uint64_t count=(uint64_t)width*height;
    if(width<1920u||height<1080u||count>UINT32_MAX||
       ((s->style==AVP_SCAN_HORIZONTAL||s->style==AVP_SCAN_HORIZONTAL_SOFT) &&
        s->thickness*2u<=s->spacing)){
        avp_micro_scanline_apply(s,pixels,pitch,width,height);return;
    }
    AvpScanlinePassR614 pass={*s,pixels,pitch,width,height,
        s->style>=AVP_SCAN_VERTICAL && s->thickness<=s->spacing/2u};
    avp_raster_spans(avp_scanline_rows_r614,&pass,height,(unsigned)count);
}
#endif
#if defined(__linux__)
void avp_coverage_dispatch_r618(AvpCoveragePassR618 *p,unsigned height,int enabled)
{
    const uint64_t count=(uint64_t)p->width*height;
    if(enabled && p->width>=2560u && height>=1440u && count<=UINT_MAX){
        avp_raster_spans(avp_coverage_rows_r618,p,height,(unsigned)count);
    }else avp_coverage_rows_r618(p,0,height);
}
void avp_vision_init_dispatch_r620(AvpVisionInitR620 *p,unsigned h)
{
    avp_raster_spans(avp_vision_init_rows_r620,p,h,p->width*h);
}
static void avp_static_black_rows_r617(void *context,unsigned first,unsigned last)
{
    const AvpMicroFrameCopy *p=context;
    memset(p->dst+(size_t)first*p->width,0,(size_t)(last-first)*p->width*sizeof(uint32_t));
}
/* R623: snapshot is immutable until all workers finish. Do not copy before
 * a complete overwrite; preserve original CRY arithmetic and high-byte
 * semantics in the no-modifier and missing-QCONV cases. */
typedef struct AvpGameplayFadeR623 {
    const uint32_t *src;
    uint32_t *dst;
    unsigned width;
    const uint8_t *q;
    AvpR577Clut map;
    const u32 *lut;
} AvpGameplayFadeR623;
static void avp_gameplay_fade_rows_r623(void *context,unsigned first,unsigned last)
{
    const AvpGameplayFadeR623 *p=context;
    const size_t start=(size_t)first*p->width;
    avp_gameplay_fade_span_r751(p->src+start,p->dst+start,(size_t)(last-first)*p->width,p->q,&p->map,p->lut);
}
void avp_gameplay_fade_parallel_r623(const uint32_t *snapshot,uint32_t *dst,
    unsigned width,unsigned height,uint16_t mod,const uint8_t *q,size_t qsize,int black)
{
    if(!snapshot||!dst||!width||!height||(uint64_t)width*height>UINT_MAX ||
       (size_t)height>SIZE_MAX/sizeof(*dst)/width)return;
    if(black || !mod || !q || qsize<131072u){
        AvpMicroFrameCopy pass={snapshot,dst,width};
        avp_raster_spans(black?avp_static_black_rows_r617:avp_micro_frame_copy_rows,
                         &pass,height,width*height);
    }else{
        AvpGameplayFadeR623 pass={.src=snapshot,.dst=dst,.width=width,.q=q};
        avp_r577_clut_init(&pass.map,mod);
        u32 *lut=avp_gameplay_fade_lut_r753((size_t)width*height,&pass.map);
        pass.lut=lut;
        avp_raster_spans(avp_gameplay_fade_rows_r623,&pass,height,width*height);
        free(lut);
    }
}

/* R622: only RGB snapshots in the existing large-view cache range.
 * Probe the prefix serially to avoid waking workers for ordinary nonblack
 * scenery. The exact black check includes all 32 bits of every word. */
typedef struct AvpWorldZeroR622 {
    const uint32_t *pixels;
    unsigned width;
    atomic_uint nonzero;
} AvpWorldZeroR622;
static int avp_world_zero_r622(const uint32_t *p,size_t n)
{
    static const uint32_t zero[256]={0};
    while(n){
        const size_t k=n<256u?n:256u;
        if(memcmp(p,zero,k*sizeof(*p)))return 0;
        p+=k;n-=k;
    }
    return 1;
}
static void avp_world_zero_rows_r622(void *arg,unsigned first,unsigned last)
{
    AvpWorldZeroR622 *p=arg;
    if(!atomic_load_explicit(&p->nonzero,memory_order_relaxed) &&
       !avp_world_zero_r622(p->pixels+(size_t)first*p->width,
                         (size_t)(last-first)*p->width))
        atomic_store_explicit(&p->nonzero,1u,memory_order_relaxed);
}
int avp_static_world_save_parallel_r622(AvpStaticWorldReuse *c,
    const uint32_t *pixels,size_t count,const uint16_t *words,const unsigned char *valid)
{
    if(!c || c->native_mode || c->black_only_filter || words || valid || c->key.width<1920u ||
       c->key.height<1080u || c->key.width>2560u || c->key.height>1440u ||
       !c->observed || !pixels || count!=(size_t)c->key.width*c->key.height)
        return avp_static_world_save_planes(c,pixels,count,words,valid);
    c->valid=0;c->rgb_black=0;
    if(avp_world_zero_r622(pixels,8192u)){
        AvpWorldZeroR622 scan={pixels,c->key.width,ATOMIC_VAR_INIT(0u)};
        avp_raster_spans(avp_world_zero_rows_r622,&scan,c->key.height,(unsigned)count);
        if(!atomic_load_explicit(&scan.nonzero,memory_order_relaxed)){
            c->rgb_black=1;c->valid=1;return 1;
        }
    }
    if(c->capacity<count){
        uint32_t *p=realloc(c->pixels,count*sizeof(*p));
        if(!p)return 0;
        c->pixels=p;c->capacity=count;
    }
    AvpMicroFrameCopy pass={pixels,c->pixels,c->key.width};
    avp_raster_spans(avp_micro_frame_copy_rows,&pass,c->key.height,(unsigned)count);
    c->valid=1;return 1;
}
int avp_static_world_restore_parallel_r617(AvpStaticWorldReuse *c,
    uint32_t *pixels,size_t count,uint16_t *words,unsigned char *valid)
{
    if(!c || c->native_mode || words || c->key.width<1920u || c->key.height<1080u ||
       c->key.width>2560u || c->key.height>1440u)
        return avp_static_world_restore(c,pixels,count,words,valid);
    /* Exactly the existing RGB validation, before any destination write. */
    if(!c->valid || !pixels || !count || count!=(size_t)c->key.width*c->key.height ||
       (!c->rgb_black && (!c->pixels || c->capacity<count)))return 0;
    AvpMicroFrameCopy pass={c->pixels,pixels,c->key.width};
    /* Keep temporal stores: sprites and CLUT processing consume this surface
     * immediately. Disjoint rows and synchronous dispatch preserve ownership. */
    avp_raster_spans(c->rgb_black?avp_static_black_rows_r617:avp_micro_frame_copy_rows,
                     &pass,c->key.height,(unsigned)count);
    return 1;
}
#endif
#if defined(__linux__) && defined(__SSE2__) && defined(__x86_64__)
void avp_micro_frame_copy_cached_r621(const uint32_t *src,uint32_t *dst,unsigned w,unsigned h)
{
    AvpMicroFrameCopy pass={src,dst,w};
    avp_raster_spans(avp_micro_frame_copy_rows,&pass,h,w*h);
}
#endif
void avp_micro_frame_copy_parallel(const uint32_t *src,uint32_t *dst,unsigned w,unsigned h)
{
    AvpMicroFrameCopy pass={src,dst,w};
#if defined(__linux__) && defined(__SSE2__)
    /* R448/R449: the 1440p full-frame transfer is the measured Linux hot path.
     * The caller already checks Game Micro-Optimization and resolution. */
    if(w>=1920u && h>=1080u){
        avp_raster_spans(avp_r448_copy_stream,&pass,h,w*h);return;
    }
#endif
    avp_raster_spans(avp_micro_frame_copy_rows,&pass,h,w*h);
}
#endif

/* RGB coverage is independent per pixel. Keep native provenance work and
 * non-Linux targets on the existing serial kernels. */
static void avp_coverage_run_r618(AvpCoverageOpR618 op,const AvpJaguarFramebuffer *fb,
    u32 *background,u32 *heat,int enabled)
{
    AvpCoveragePassR618 p={fb->pixels,background,heat,fb->width,op};
#if defined(__linux__)
    avp_coverage_dispatch_r618(&p,fb->height,enabled && !r557_for(fb));
#else
    (void)enabled;
    avp_coverage_rows_r618(&p,0,fb->height);
#endif
}

typedef struct AvpFloorPass {
    AvpAvpGpuState *state;
    AvpJaguarFramebuffer *fb;
    const u8 *maze;
    u16 mw,mh;
    double px,py,fx,fy,rx,ry,focal;
    const AvpGpuRgbImage *flat_tex[256];
    const AvpFilterImage *flat_mip[256];
    unsigned flat_rotation[256];
    AvpMaze2Occlusion *clear_depth;
    int clear_color_holes;
    unsigned quad_cache_enabled;
} AvpFloorPass;
static void avp_floor_rows(void *arg,unsigned first,unsigned last)
{
    const AvpFloorPass *p=(const AvpFloorPass*)arg;
    AvpJaguarFramebuffer *fb=p->fb;
    AvpNativeCrySurface *native=r557_for(fb);
    unsigned x,y;
    if(p->clear_depth)avp_micro_depth_clear_rows(p->clear_depth,first,last);
    for(y=first;y<last;y++){
        double retail_row=((double)y+0.5)*228.0/(double)fb->height -
            (p->state && p->state->map_editor_world_only
                ?p->state->map_editor_pitch*228.0*0.52:0.0);
        int ceiling=retail_row<114.0;
        double perp,lefttan,step,wx,wy,wxstep,wystep;
        int floor_shade;
        if(!avp_host_flat_row_depth(retail_row,
               p->state ? p->state->host_extend_draw_distance : 0,&perp)){
            if(p->clear_color_holes)memset(fb->pixels+(size_t)y*fb->width,0,
                                         (size_t)fb->width*sizeof(*fb->pixels));
            continue;
        }
        floor_shade=avp_host_fog_shade_delta(avp_gpu_retail_flat_intensity_delta(
            avp_host_fog_distance(perp,p->state ? p->state->host_extend_fog_distance : 0)),
            p->state && p->state->host_disable_fog);
        /* R389: floor rows and successive frames often share the exact
         * signed fog delta. Reuse the 256-byte CRY Y lookup within each
         * raster worker, just as R388 already does for wall columns. */
#if defined(_MSC_VER)
        static __declspec(thread) AvpWallShadeCache flat_shade_cache;
        const u8 *row_shades=avp_wall_shade_cache_get(&flat_shade_cache,floor_shade);
#elif defined(__GNUC__) || defined(__clang__)
        static __thread AvpWallShadeCache flat_shade_cache;
        const u8 *row_shades=avp_wall_shade_cache_get(&flat_shade_cache,floor_shade);
#else
        u8 row_shades_storage[256];
        avp_gpu_host_flat_row_shades(row_shades_storage,floor_shade);
        const u8 *row_shades=row_shades_storage;
#endif
        lefttan=(0.5-(double)fb->width*0.5)/p->focal+
            (p->state?p->state->host_stereo_projection_shift:0.0);step=1.0/p->focal;
        wx=p->px+(p->fx+p->rx*lefttan)*perp;
        wy=p->py+(p->fy+p->ry*lefttan)*perp;
        wxstep=p->rx*step*perp;wystep=p->ry*step*perp;
        /* Next-row depth depends on the output ROW, not column or texture.
         * R308 recalculated it for every single filtered floor pixel. */
        double row_depth_delta=0.0;
        if(p->state &&
           (p->state->host_filter_mask & (1u<<AVP_FILTER_GEOMETRY)) &&
           (p->state->host_filter_mode||p->state->host_aniso>1u)){
            double next_perp=perp;
            if(avp_host_flat_row_depth(retail_row+228.0/(double)fb->height,
                p->state->host_extend_draw_distance,&next_perp))
                row_depth_delta=next_perp-perp;
        }
        /* A bilinear-only pass never needs derivatives, and a mip/AF
         * footprint changes smoothly across a floor scanline. Cache its
         * plan for up to four adjacent screen pixels on one flat texture;
         * do not perform hypot/log2 for every rendered pixel. The sample UV
         * remains exact for each pixel. This is display-only filtering. */
        const unsigned filter_active=p->state &&
            (p->state->host_filter_mask & (1u<<AVP_FILTER_GEOMETRY)) &&
            (p->state->host_filter_mode||p->state->host_aniso>1u);
        if(!filter_active && p->state && p->state->host_game_micro_optimization && native && !p->clear_color_holes){
            avp_r562_native_floor_span(native,(size_t)y*fb->width,fb->width,p->maze,p->mw,p->mh,
                (unsigned)ceiling,wx,wy,wxstep,wystep,p->flat_tex,p->flat_rotation,row_shades,k_cry_rgb);
            continue;
        }
        if(!filter_active && p->state && p->state->host_game_micro_optimization && !native){
            avp_micro_point_floor_row_impl(fb->pixels+(size_t)y*fb->width,fb->width,
                p->maze,p->mw,p->mh,(unsigned)ceiling,wx,wy,wxstep,wystep,
                p->flat_tex,p->flat_rotation,row_shades,k_cry_rgb,p->clear_color_holes);
            continue;
        }
        /* R315: the original nearest-row shading LUT already has precisely
         * the same saturating CRY-intensity mapping as the filtered LUT.
         * Reuse it instead of constructing a duplicate per scanline. */
        const uint8_t *shade_lut=row_shades;
        const unsigned filter_bilinear_only=filter_active &&
            p->state->host_filter_mode==AVP_TEXFILTER_BILINEAR &&
            p->state->host_aniso<=1u;
        AvpFilterPlan cached_plan={0u,1u,0u,0.0,0.0};
        const AvpGpuRgbImage *cached_texture=NULL;
        int cached_block=-1;
        u8 cached_flat=0xffu;
        /* No heap/cache mutation in workers. Bound filter data belongs to
         * this one scanline and is replaced only as its plan changes. */
        AvpFilterCryFloorBlock floor_block;
        const AvpGpuRgbImage *floor_bound_texture=NULL;
        unsigned floor_block_ready=0u;
        unsigned floor_quad_ready=0u;
        unsigned floor_r625_ready=0u;
        unsigned floor_r627_ready=0u;
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
        unsigned floor_r629_cry_ready=0u,floor_r629_rgb_ready=0u;
        unsigned floor_r629_rgb_lut_ready=0u,floor_r632_rgb_af_ready=0u;
        AvpRgbFloorBlockR632 floor_r632_rgb_af;
        uint8_t floor_r629_rgb_lut[256];
#endif
        AvpFloorMagnifiedCache floor_r627={0};
#if !defined(_WIN32) && UINTPTR_MAX > UINT32_MAX
        const int floor_r627_magnified=(fabs(wxstep)+fabs(wystep))*128.0<=0.25;
#endif
        AvpFilterFloorQuadR566 floor_quad={0};
        /* R389: avoid repeatedly indexing maze cells and flat bindings
         * while several adjacent output pixels occupy the same cell. */
        AvpFloorRowCellCache cell;
        avp_floor_row_cell_cache_init(&cell,p->maze,p->mw,(unsigned)ceiling);
        const AvpGpuRgbImage *t=NULL;
        const AvpFilterImage *flat_mip=NULL;
        unsigned flat_rotation=0u;
        /* R573: with finite increments, repeated binary64 addition is
         * monotone along each axis. Once outside in the direction of
         * travel, no later sample can re-enter the rectangular maze.
         * The general/filtered path already leaves invalid pixels intact.
         * Depth is cleared above, independently of this early exit. */
        const int skip_outside=p->state && p->state->host_game_micro_optimization &&
            isfinite(wxstep) && isfinite(wystep);
        for(x=0;x<fb->width;x++,wx+=wxstep,wy+=wystep){
            int cx,cy;u8 flat;
            if(!avp_gpu_floor_valid_cell(wx,wy,p->mw,p->mh,&cx,&cy)){
                if(skip_outside && ((wx<0.0 && wxstep<=0.0) ||
                   (wx>=(double)p->mw && wxstep>=0.0) ||
                   (wy<0.0 && wystep<=0.0) ||
                   (wy>=(double)p->mh && wystep>=0.0)))break;
                continue;
            }
            if(avp_floor_row_cell_cache_update(&cell,cx,cy)){
                const u8 id=cell.flat;
                t=p->flat_tex[id];
                flat_mip=p->flat_mip[id];
                flat_rotation=p->flat_rotation[id];
            }
            flat=cell.flat;
            if(t){
                /* The cell indices above are precisely floor(wx/wy).
                 * Reuse those results to compute the same fractional
                 * coordinates, avoiding two more libm floor operations for
                 * every high-resolution flat pixel. */
                double ux=wx-(double)cx,uy=wy-(double)cy;
                /* The fraction within this validated cell is [0,1), so
                 * inbounds sample coordinates need no per-pixel modulus.
                 * Malformed zero-sized textures preserve the old fallback. */
                if(filter_active){
                    double u=ux,v=uy;
                    switch(t->width==t->height?(flat_rotation&3u):0u){
                    case 1u:u=uy;v=1.0-ux;break;
                    case 2u:u=1.0-ux;v=1.0-uy;break;
                    case 3u:u=1.0-uy;v=ux;break;
                    default:break;
                    }
                    AvpFilterPlan plan={0u,1u,1u,0.0,0.0};
                    unsigned new_plan=0u;
                    if(!filter_bilinear_only){
                        const int block=(int)(x>>2);
                        if(cached_texture!=t || cached_flat!=flat || cached_block!=block){
                            new_plan=1u;
                            /* Derivative footprints are sampled once per
                             * four pixels; original UVs are not quantized. */
                            double tan=lefttan+((double)x+1.5)*step;
                            double d_yx=(p->fx+p->rx*tan)*row_depth_delta;
                            double d_yy=(p->fy+p->ry*tan)*row_depth_delta;
                            AvpFilterDerivatives dd={wxstep,wystep,d_yx,d_yy};
                            switch(t->width==t->height?(flat_rotation&3u):0u){
                            case 1u:dd=(AvpFilterDerivatives){wystep,-wxstep,d_yy,-d_yx};break;
                            case 2u:dd=(AvpFilterDerivatives){-wxstep,-wystep,-d_yx,-d_yy};break;
                            case 3u:dd=(AvpFilterDerivatives){-wystep,wxstep,-d_yy,d_yx};break;
                            default:break;
                            }
                            const AvpFilterPlan next_plan=
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
                                p->state->host_game_micro_optimization && fb->width>=1920u && fb->height>=1080u && p->state->host_aniso>1u ?
                                    avp_filter_plan_r631(t,flat_mip,dd,p->state->host_filter_mode,p->state->host_aniso) :
#endif
                                    avp_filter_plan(t,flat_mip,dd,p->state->host_filter_mode,p->state->host_aniso);
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
                            /* A single-tap plan has no directional offsets. If
                             * the bound texture, flat and LOD are identical,
                             * the existing worker-local preparation is valid. */
                            if(p->state->host_game_micro_optimization && fb->width>=1920u && fb->height>=1080u &&
                               cached_texture==t && cached_flat==flat && cached_plan.taps==1u && next_plan.taps==1u &&
                               cached_plan.level==next_plan.level && cached_plan.bilinear==next_plan.bilinear)
                                new_plan=0u;
#endif
                            cached_plan=next_plan;
                            cached_flat=flat;cached_texture=t;cached_block=block;
                        }
                        plan=cached_plan;
                    }
                    /* Bilinear-only has a constant plan for the full row;
                     * mip/AF mode changes at most once per 4-pixel block
                     * while the same flat texture remains bound. */
                    if(new_plan || floor_bound_texture!=t){
                        floor_block_ready=(unsigned)avp_filter_cry_floor_block_prepare(
                            &floor_block,t,flat_mip,plan,1,k_cry_rgb,shade_lut);
                        floor_bound_texture=t;
                        floor_quad.valid=0u;
                        floor_r627.valid=0u;
                        /* Only substantial magnification of an opaque
                         * single-tap bilinear source can reuse neighbors. */
                        floor_quad_ready=p->quad_cache_enabled && floor_block_ready && p->state->host_game_micro_optimization &&
                            filter_bilinear_only && (t->width>128||t->height>128) &&
                            fabs(wxstep)*floor_block.width<=0.25 && fabs(wystep)*floor_block.height<=0.25;
#if !defined(_WIN32) && UINTPTR_MAX > UINT32_MAX
                        floor_r625_ready= floor_block_ready && filter_bilinear_only &&
                            p->state->host_game_micro_optimization && fb->width>=1280u && fb->height>=720u &&
                            floor_block.width==128u && floor_block.height==128u;
                        floor_r627_ready=floor_r625_ready && floor_r627_magnified;
#if defined(__linux__)
                        /* R629: preserve the existing fine-sample and quad caches.
                         * CRY fallback taps use packed channel arithmetic on GCC.
                         * RGB base-level opaque bilinear textures use a row shade LUT. */
                        if(p->state->host_game_micro_optimization && fb->width>=1280u && fb->height>=720u){
#if (defined(__GNUC__) && !defined(__clang__)) || (defined(__clang__) && defined(__x86_64__) && defined(__SSE2__))
                            floor_r629_cry_ready=floor_block_ready && !floor_r625_ready && !floor_quad_ready &&
                                floor_block.width<=4096u && floor_block.height<=4096u;
#if defined(__clang__)
                            /* R632: fixed-camera AF8 regressed despite faster isolated taps.
                             * Keep the SIMD sampler only at the highest AF setting. */
                            floor_r629_cry_ready= floor_r629_cry_ready && p->state->host_aniso>=16u;
#endif
                            if(floor_r629_cry_ready){
                                for(unsigned tap=0;tap<floor_block.taps;tap++){
                                    if(!isfinite(floor_block.u_offset[tap]) || !isfinite(floor_block.v_offset[tap]) ||
                                       fabs(floor_block.u_offset[tap])>1024.0 || fabs(floor_block.v_offset[tap])>1024.0){
                                        floor_r629_cry_ready=0u;break;
                                    }
                                }
                            }
#endif
                            floor_r629_rgb_ready=filter_bilinear_only && !t->cry16 && !t->alpha && t->rgb &&
                                t->width>=128 && t->height>=128 && t->width<=4096 && t->height<=4096;
                            /* R632: the general opaque RGB AF path has the same
                             * row-invariant fog as the existing bilinear fast path.
                             * CRY mips and alpha textures stay with their own sampler. */
                            floor_r632_rgb_af_ready=!floor_block_ready && !filter_bilinear_only &&
                                p->state->host_aniso>1u &&
                                avp_filter_rgb_floor_prepare_r632(&floor_r632_rgb_af,t,flat_mip,plan) &&
                                floor_r632_rgb_af.width>=128u && floor_r632_rgb_af.height>=128u;
                            if((floor_r629_rgb_ready || floor_r632_rgb_af_ready) && !floor_r629_rgb_lut_ready){
                                avp_r629_rgb_shade(floor_r629_rgb_lut,floor_shade);
                                floor_r629_rgb_lut_ready=1u;
                            }
                        }
#endif
#endif
                    }
                    unsigned alpha=255u;
                    uint32_t c=floor_r627_ready ? avp_floor_magnified_sample(&floor_block,&floor_r627,u,v) : floor_r625_ready ? avp_r625_floor_bilinear_128(&floor_block,u,v) : floor_quad_ready ? avp_filter_floor_quad_r566(&floor_block,&floor_quad,u,v) :
#if defined(__linux__) && UINTPTR_MAX > UINT32_MAX
                        floor_r629_cry_ready ? avp_floor_opaque_filter(&floor_block,u,v) :
                        floor_r629_rgb_ready ? avp_r629_rgb_floor(t,floor_r629_rgb_lut,u,v) :
                        #if defined(__GNUC__) && !defined(__clang__)
                        floor_r632_rgb_af_ready && floor_r632_rgb_af.stride==3u && floor_r632_rgb_af.width>=512u && floor_r632_rgb_af.height>=512u ?
                            avp_r633_rgb_floor(&floor_r632_rgb_af,floor_r629_rgb_lut,u,v) :
#endif
                        floor_r632_rgb_af_ready ? avp_r632_rgb_floor(&floor_r632_rgb_af,floor_r629_rgb_lut,u,v) :
#endif
                        floor_block_ready ?
                        avp_filter_cry_floor_block_sample(&floor_block,u,v) :
                        avp_filter_sample_prepared_shaded(t,flat_mip,u,v,plan,
                            1,floor_shade,k_cry_rgb,&alpha,shade_lut);
                    size_t off=(size_t)y*fb->width+x;
                    if(alpha==255u)fb->pixels[off]=c;
                    else if(alpha)fb->pixels[off]=avp_gpu_hires_alpha_blend(fb->pixels[off],c,alpha);
                }else{
                    /* R315: integer texel coordinates and Jaguar rotation
                     * are needed only by the unfiltered point sampler. The
                     * filtered path works in exact fractional UVs above. */
                    int tx=(int)(ux*t->width),ty=(int)(uy*t->height);
                    if(flat_rotation && t->width==t->height){
                        const int oldx=tx,oldy=ty;
                        switch(flat_rotation){
                        case 1u:tx=oldy;ty=t->height-1-oldx;break;
                        case 2u:tx=t->width-1-oldx;ty=t->height-1-oldy;break;
                        case 3u:tx=t->width-1-oldy;ty=oldx;break;
                        default:break;
                        }
                    }
                    if(native && t->cry16 && !t->alpha && t->width>0 && t->height>0){
                        const u16 word=t->cry16[(size_t)ty*(unsigned)t->width+(unsigned)tx];
                        avp_r557_store(native,(size_t)y*fb->width+x,
                            (u16)((word&0xff00u)|row_shades[word&255u]),k_cry_rgb);
                        continue;
                    }
                    if(native)avp_native_cry_set_valid(native,(size_t)y*fb->width+x,0);
                    fb->pixels[(size_t)y*fb->width+x]=
                        t->width>0 && t->height>0
                        ? avp_gpu_host_flat_sample_inbounds(t,(unsigned)tx,(unsigned)ty,
                                                            row_shades,k_cry_rgb)
                        : sample_tex_shaded(t,tx,ty,floor_shade);
                }
            }
        }
    }
}

typedef struct AvpWallPass {
    AvpAvpGpuState *state;
    AvpJaguarFramebuffer *fb;
    const u8 *maze;
    u16 mw,mh;
    double px,py,fx,fy,rx,ry,focal;
    unsigned logical_level;
    double *zbuf;
    AvpMaze2Occlusion *occlusion;
    AvpWorldScenePacket *capture; /* NULL for all production Software frames */
} AvpWallPass;
static void avp_wall_columns(void *arg,unsigned first,unsigned last)
{
    const AvpWallPass *p=(const AvpWallPass*)arg;
    unsigned x;
    for(x=first;x<last;x++){
        double tanoff=((double)x+0.5-(double)p->fb->width*0.5)/p->focal+
            (p->state?p->state->host_stereo_projection_shift:0.0);
        double dx=p->fx+p->rx*tanoff,dy=p->fy+p->ry*tanoff;
        PcRayHit portals[AVP_MAZE2_MAX_RAY_PORTALS];unsigned pc=0,k;
        PcRayHit hit=cast_ray_hit(p->state,p->logical_level,p->maze,
                                 p->mw,p->mh,p->px,p->py,dx,dy,
                                 portals,&pc,AVP_MAZE2_MAX_RAY_PORTALS);
        pc_portal_clip_column(p->state,p->logical_level,portals,pc,&hit,p->fb->height);
        const double depth=hit.hit?hit.d:avp_host_ray_limit(
            p->state ? p->state->host_extend_draw_distance : 0);
        if(p->zbuf)p->zbuf[x]=depth;
        if(p->capture){
            /* Write only this worker-owned column. Portal aperture clipping
             * comes from the SAME native-visible ray sequence as Software;
             * no second raycast, no completed framebuffer transfer. */
            for(k=0;k<pc;k++){
                const PcRayHit *q=&portals[k];
                (void)avp_world_scene_hit(p->capture,x,q->d,q->tc,q->wall,
                    q->open,q->vertical,0u,q->clip_lo,q->clip_hi);
            }
            if(hit.hit)
                (void)avp_world_scene_hit(p->capture,x,hit.d,hit.tc,hit.wall,
                    hit.open,hit.vertical,1u,hit.clip_lo,hit.clip_hi);
            avp_world_scene_end_column(p->capture,x,depth);
        }
        /* R334: ray-only preparation for Vulkan. When pixels is NULL, this
         * worker runs the identical portal/solid-wall raycaster and capture
         * callbacks WITHOUT rasterizing a single CPU framebuffer pixel. */
        if (!p->fb->pixels) continue;
#if defined(__clang__) && !defined(_WIN32)
        /* No portal or overlapping door/window segment may take the fresh
         * depth shortcut. Set flags here, after visibility/capture work. */
        hit.fresh_depth=0u;
        for(k=0;k<pc;k++)portals[k].fresh_depth=0u;
#endif
        if(p->occlusion){
#if defined(__clang__) && !defined(_WIN32)
            const unsigned wall_type=(hit.wall>>3)&15u;
            hit.fresh_depth=hit.hit && pc==0u &&
                (wall_type<=2u || wall_type==12u);
#endif
            for(k=0;k<pc;k++)draw_hit_column(p->state,p->fb,x,&portals[k],
                                             p->logical_level,1,p->occlusion);
            if(hit.hit)draw_hit_column(p->state,p->fb,x,&hit,p->logical_level,0,p->occlusion);
        }else{
            if(hit.hit)draw_hit_column(p->state,p->fb,x,&hit,p->logical_level,0,NULL);
            for(k=pc;k>0;k--)draw_hit_column(p->state,p->fb,x,&portals[k-1u],
                                              p->logical_level,1,NULL);
        }
    }
}

/* R312: The host raster dispatches wall COLUMNS concurrently. A cold
 * avp_filter_cache_lookup() allocates and builds mip levels; if two wall
 * workers encounter the same texture together, they can otherwise write the
 * same mip chain or destroy an in-progress build (a real data race).
 * Resolve every wall source ID represented by this immutable frame's maze
 * on the owning thread BEFORE launching any parallel raster workers. Do not
 * prebuild the whole 92-texture catalog: that would waste memory and startup
 * time on high-resolution packs containing assets this level never uses.
 * All visible wall codes come from maze cell wall bytes 0..3; door motion
 * alters open bytes 6..7 only. Source notices share the same 18-item cache.
 */
static void avp_filter_preheat_wall_mips(AvpAvpGpuState *state,const u8 *maze,
                                        u16 mw,u16 mh,unsigned logical_level)
{
    if(!state || !state->host_filter_cache || !maze || !mw || !mh ||
       logical_level<1u || logical_level>15u)return;
    if(!(state->host_filter_mask & (1u<<AVP_FILTER_GEOMETRY)) ||
       (state->host_filter_mode!=AVP_TEXFILTER_NEAREST_MIP &&
        state->host_aniso<=1u))return;
    u8 seen_wall[256]={0};
    u8 seen_image[74u+18u]={0};
    const size_t cells=(size_t)mw*(size_t)mh;
    for(size_t i=0;i<cells;i++){
        const u8 *c=maze+i*8u;
        seen_wall[c[0]]=seen_wall[c[1]]=seen_wall[c[2]]=seen_wall[c[3]]=1u;
    }
    seen_wall[1]=1u; /* Outer map edge is an implicit solid wall. */
    for(unsigned code=0;code<256u;code++){
        unsigned fid=0;
        const AvpGpuRgbImage *t=NULL;
        unsigned slot;
        if(!seen_wall[code] || !avp_material_wall_texture_file_r874(state,logical_level,(u8)code,&fid) ||
           fid>=74u || !state->panel_tex[fid].rgb)continue;
        slot=fid;
        t=&state->panel_tex[fid];
        if(fid!=16u && state->host_world_tex && state->host_world_tex_enabled &&
           *state->host_world_tex_enabled && state->host_world_tex[fid].rgb)
            t=&state->host_world_tex[fid];
        if(fid==16u){
            unsigned ni=0;
            if(avp_material_wall_notice_index_r874(state,logical_level,(u8)code,&ni) && ni<18u){
                slot=74u+ni;
                if(state->host_world_tex_enabled && *state->host_world_tex_enabled &&
                   state->host_notice_tex && state->host_notice_tex[ni].rgb)
                    t=&state->host_notice_tex[ni];
                else if(state->notice_tex[ni].rgb)t=&state->notice_tex[ni];
                else slot=16u; /* Keep original panel fallback identity. */
            }else if(state->host_world_tex_enabled && *state->host_world_tex_enabled &&
                     state->host_world_tex && state->host_world_tex[16u].rgb)
                t=&state->host_world_tex[16u];
        }
        if(!seen_image[slot]){
            /* Serialized build: all subsequent wall-worker lookups for this
             * source are read-only. Shared local-MP viewports reuse it. */
            (void)avp_filter_cache_lookup(state->host_filter_cache,t);
            seen_image[slot]=1u;
        }
    }
}

/* R383: opt-in Software-stage spike attribution. The Vulkan hybrid invokes
 * this same path, so its report also detects shared CPU-side stalls.
 * Timers are read only when AVP_SOFTWARE_TIMINGS=1; no per-frame printing
 * unless the full Software render exceeds 100ms. */
static double avp_render_clock_ms(void)
{
#ifdef _WIN32
    LARGE_INTEGER frequency,ticks;
    if(!QueryPerformanceFrequency(&frequency)||!frequency.QuadPart||
       !QueryPerformanceCounter(&ticks))return 0.0;
    return (double)ticks.QuadPart*1000.0/(double)frequency.QuadPart;
#else
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return 0.0;
    return (double)t.tv_sec*1000.0+(double)t.tv_nsec/1000000.0;
#endif
}

static void avp_gpu_render_maze_impl(AvpAvpGpuState*state,AvpJaguarFramebuffer*fb,const u8*maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,int rom_ok,unsigned logical_level,u64 vblank_counter,int smooth_presentation,int debug_immediate,AvpWorldScenePacket *capture
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
    ,uint32_t *hybrid_world_snapshot,size_t hybrid_world_capacity,
    AvpHybridRasterRestore hybrid_restore,void *hybrid_opaque,int *hybrid_result
#endif
)
{
    const char *software_timing=getenv("AVP_SOFTWARE_TIMINGS");
    const char *void_timing=getenv("AVP_VOID_TRACE");
    const int void_trace=void_timing && !strcmp(void_timing,"1");
    const char *stage_timing=getenv("AVP_RENDER_STAGE_TRACE");
    const int stage_trace=stage_timing && !strcmp(stage_timing,"1");
    const int profile=stage_trace || void_trace || (software_timing && software_timing[0]=='1' &&
                      software_timing[1]=='\0');
    double stages[7]={0};
    int report_void=0;
    if(profile)stages[0]=avp_render_clock_ms();
    u8 interp_maze[64u*64u*8u];size_t maze_bytes=(size_t)mw*(size_t)mh*8u;
    if(state)state->map_smooth_camera=smooth_presentation&&state->have_prev_sim;
    unsigned x,y;double px=(double)xpos/65536.0,py=(double)ypos/65536.0;
    const int capture_requested=capture!=NULL;
    if(state && !++state->host_world_render_serial)++state->host_world_render_serial;
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
    if(hybrid_result)*hybrid_result=0;
#endif
    if(capture)avp_world_scene_invalidate(capture);
    if(state&&state->computer_active){avp_static_world_invalidate(state->host_static_world);avp_gpu_computer_present(state,fb);return;}
    ensure_cry_rgb_table();
    if(state && state->host_filter_cache &&
       (state->host_filter_mode==AVP_TEXFILTER_NEAREST_MIP||state->host_aniso>1u) &&
       (state->host_filter_mask & (1u<<AVP_FILTER_GEOMETRY))){
        avp_filter_cache_prepare(state->host_filter_cache,
            state->host_world_tex,state->host_notice_tex,
            state->panel_tex,state->notice_tex,
            state->host_world_tex_enabled&&*state->host_world_tex_enabled,
            state->qconv,state->qconv_size);
    }
    if(smooth_presentation&&state->have_prev_sim&&maze&&maze_bytes<=sizeof(interp_maze)&&state->prev_maze_size==maze_bytes){
#ifndef _WIN32 /* R569: sparse block interpolation, Linux GCC and Clang */
        if(state->host_game_micro_optimization && isfinite(state->render_alpha))
            maze=avp_micro_maze_view(interp_maze,maze,state->prev_maze,maze_bytes,state->render_alpha);
        else
#endif
        {
            memcpy(interp_maze,maze,maze_bytes);
            for(size_t ci=0;ci<(size_t)mw*(size_t)mh;ci++){
                size_t o=ci*8u;
                for(unsigned k=6;k<=7;k++){
                    double q=(double)state->prev_maze[o+k]+((double)maze[o+k]-(double)state->prev_maze[o+k])*state->render_alpha;
                    if(q<0)q=0;
                    if(q>255)q=255;
                    interp_maze[o+k]=(u8)(q+0.5);
                }
            }
            maze=interp_maze;
        }
    }
    avp_filter_preheat_wall_mips(state,maze,mw,mh,logical_level);
    if(profile)stages[1]=avp_render_clock_ms();
    double a=avp_gpu_heading_radians(angle,state&&state->host_continuous_heading);
    double fx=cos(a),fy=sin(a),rx=-fy,ry=fx;
    /* At the original size the image-plane distance is exactly 160 pixels.
     * A wider HOST viewport preserves the 4:3 picture-plane FOV (including
     * original non-square Jaguar display pixels), and adds
     * extra rays on both sides; it does not magnify the Jaguar 320 columns.
     * Leave the byte-for-byte legacy path alone for a 4:3 screen. */
    const int host_wide=state && state->host_widescreen_fov &&
        avp_host_has_extra_columns(fb->width,fb->height);
    const double focal=host_wide ? avp_host_wide_focal(fb->height) :
                                    (double)fb->width*0.5;
    if(capture && (!avp_world_scene_begin(capture,state,maze,mw,mh,
        logical_level,px,py,fx,fy,rx,ry,focal) ||
        capture->width!=fb->width || capture->height!=fb->height)){
        avp_world_scene_invalidate(capture);
        capture=NULL; /* never leak a stale/partial world packet */
    }
    /* RE39 R164: preserve the screenshot-verified RGB16 selectors for Thermal
     * and Electromagnetic; optionally enhance the separate retail Infrared
     * pair {RGB16,8880}. RGB24 Night Vision and all unselected modes remain
     * untouched, including original rendering when every toggle is off. */
    u32 *thermal_pixels=NULL;
    u32 *background_mask=NULL;
    const unsigned background_style=state ? (unsigned)avp_predator_background_style(
        state->host_enhanced_predator_background,player_type,invis_stat,
        pred_vision_vmode,xtra_c) : 0u;
    const unsigned heat_style=state ? (unsigned)avp_predator_vision_style_ex(
        state->host_enhanced_predator_thermal,state->host_enhanced_predator_electromagnetic,
        state->host_enhanced_predator_infrared,
        player_type,invis_stat,pred_vision_vmode,xtra_c) : 0u;
    const size_t frame_pixels=(size_t)fb->width*(size_t)fb->height;
    if(state && !state->map_editor_world_only && frame_pixels &&
       frame_pixels<=SIZE_MAX/sizeof(u32) &&
       heat_style){
        if(state->host_thermal_capacity<frame_pixels){
            u32 *resized=(u32*)realloc(state->host_thermal_pixels,
                                       frame_pixels*sizeof(u32));
            if(resized){
                state->host_thermal_pixels=resized;
                state->host_thermal_capacity=frame_pixels;
            }
        }
        if(state->host_thermal_capacity>=frame_pixels){
            thermal_pixels=state->host_thermal_pixels;
        }
    }
    if(state && !state->map_editor_world_only && frame_pixels &&
       frame_pixels<=SIZE_MAX/sizeof(u32) && background_style){
        if(state->host_predator_background_capacity<frame_pixels){
            u32 *resized=(u32*)realloc(state->host_predator_background_mask,
                                       frame_pixels*sizeof(u32));
            if(resized){
                state->host_predator_background_mask=resized;
                state->host_predator_background_capacity=frame_pixels;
            }
        }
        if(state->host_predator_background_capacity>=frame_pixels)
            background_mask=state->host_predator_background_mask;
    }
    const int defer_heat_clear_r620=avp_vision_init_eligible_r620(fb->width,fb->height,
        state->host_game_micro_optimization,r557_for(fb)!=NULL,background_mask,thermal_pixels);
    if(thermal_pixels && !defer_heat_clear_r620)
        memset(thermal_pixels,0,frame_pixels*sizeof(u32));
    /* rgb(0,0,0) is the all-zero XRGB word: one memset instead of a
     * per-pixel loop over the (possibly window-sized) frame. */
    const int textured_floor=state->textures_loaded>0 && logical_level>=1u && logical_level<=15u;
    const int filtered_floor=(state->host_filter_mask & (1u<<AVP_FILTER_GEOMETRY)) &&
        (state->host_filter_mode || state->host_aniso>1u);
    const int defer_color_clear=!r557_for(fb) && avp_micro_floor_defer_color_clear(fb->width,fb->height,
        state->host_game_micro_optimization,textured_floor,filtered_floor);
    /* Pre-actor, pre-CLUT, pre-HUD snapshot. Exact interpolated maze bytes
     * include door motion; retail asset reload invalidates explicitly. */
    int world_action=AVP_WORLD_MISS;
    double *zbuf=NULL;AvpMaze2Occlusion *occlusion=NULL;
    AvpNativeCrySurface *world_native=r557_for(fb);
    const char *native_cache_off=world_native?getenv("AVP_NATIVE_CRY_NO_WORLD_CACHE"):NULL;
    /* R598: bilinear retail geometry uses deterministic sampling without
     * mutable mip-chain dependencies. Cache ONLY exact zero RGB worlds in
     * this mode; nonblack filtered worlds retain their original raster path. */
    const int black_only_filter=filtered_floor && !world_native &&
        state->host_filter_mode==AVP_TEXFILTER_BILINEAR && state->host_aniso<=1u;
    if(!(native_cache_off && !strcmp(native_cache_off,"1")) &&
       state->host_static_world_allowed && state->host_game_micro_optimization &&
       !capture_requested && rom_ok && !state->map_editor_world_only &&
       state->host_stereo_projection_shift==0.0 && (!filtered_floor || black_only_filter) && textured_floor &&
       (!state->host_world_tex_enabled || !*state->host_world_tex_enabled) &&
       maze && mw && mh && mw<=64u && mh<=64u && fb->pixels &&
       fb->width>=1280u && fb->height>=720u && fb->width<=2560u && fb->height<=1440u){
        const AvpStaticWorldKey key={fb->width,fb->height,mw,mh,xpos,ypos,angle,
            logical_level,(u32)state->host_continuous_heading,(u32)host_wide,
            (u32)state->host_extend_draw_distance,(u32)state->host_extend_fog_distance,
            (u32)state->host_disable_fog};
        if(!state->host_static_world)
            state->host_static_world=calloc(1,sizeof(*state->host_static_world));
        avp_static_world_set_black_only_filter(state->host_static_world,black_only_filter);
        world_action=avp_static_world_observe_mode(state->host_static_world,&key,maze,maze_bytes,world_native!=NULL);
        if(world_action==AVP_WORLD_REUSE){
            if(state->host_wall_depth && state->host_wall_depth_capacity>=fb->width &&
               state->maze_occlusion.depth && state->maze_occlusion.width==fb->width &&
               state->maze_occlusion.height==fb->height &&
#if defined(__linux__)
               avp_static_world_restore_parallel_r617(state->host_static_world,fb->pixels,frame_pixels,
#else
               avp_static_world_restore(state->host_static_world,fb->pixels,frame_pixels,
#endif
                   world_native?world_native->words:NULL,world_native?world_native->valid:NULL)){
                zbuf=state->host_wall_depth;occlusion=&state->maze_occlusion;
            }else{
                state->host_static_world->valid=0;world_action=AVP_WORLD_SAVE;
            }
        }
    }else avp_static_world_invalidate(state->host_static_world);
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
    float *audit_depth=NULL;
    double *audit_columns=NULL;
    if(hybrid_restore && hybrid_result && capture && hybrid_world_snapshot &&
       hybrid_world_capacity>=frame_pixels && !world_native && rom_ok &&
       textured_floor && (!filtered_floor || black_only_filter) && !state->map_editor_world_only &&
       state->host_wall_depth && state->host_wall_depth_capacity>=fb->width &&
       state->maze_occlusion.depth && state->maze_occlusion.width==fb->width &&
       state->maze_occlusion.height==fb->height){
        const int restored=hybrid_restore(hybrid_opaque,capture,fb,state);
        if(restored==1){
            world_action=AVP_WORLD_REUSE;
            zbuf=state->host_wall_depth;occlusion=&state->maze_occlusion;
            *hybrid_result=1;
        }else if(restored==2){
            /* Audit only: keep all prior CPU depth/color bytes, then run the
             * independent original rasterizer before drawing any actors. */
            audit_depth=malloc(frame_pixels*sizeof(*audit_depth));
            audit_columns=malloc((size_t)fb->width*sizeof(*audit_columns));
            if(audit_depth && audit_columns){
                memcpy(audit_depth,state->maze_occlusion.depth,frame_pixels*sizeof(*audit_depth));
                memcpy(audit_columns,state->host_wall_depth,(size_t)fb->width*sizeof(*audit_columns));
                memcpy(hybrid_world_snapshot,fb->pixels,frame_pixels*sizeof(*fb->pixels));
            }else{free(audit_depth);free(audit_columns);audit_depth=NULL;audit_columns=NULL;}
            memset(capture->columns,0,(size_t)capture->width*sizeof(*capture->columns));
            capture->occlusion_enabled=0u;
        }
    }
#endif
    if(world_action!=AVP_WORLD_REUSE){
    if(!defer_color_clear){
        memset(fb->pixels,0,(size_t)fb->width*(size_t)fb->height*sizeof(*fb->pixels));
        AvpNativeCrySurface *clear=r557_for(fb);
        if(clear){memset(clear->words,0,clear->count*sizeof(u16));memset(clear->valid,255,(clear->count+7u)/8u);}
    }

    /* Retail-style floor/ceiling projection.  The presentation surface keeps
       the original 320:228 ratio; host resolution only increases sampling. */
    /* Optional: initialize depth in the existing synchronous floor job,
     * avoiding a serial full-resolution clear or a second worker wakeup. */
    AvpMaze2Occlusion *prepared_depth=NULL;
    if(textured_floor){
        AvpFloorPass pass;
        const char *floor_quad_opt=getenv("AVP_FLOOR_QUAD_R566");
        pass.quad_cache_enabled=floor_quad_opt && !strcmp(floor_quad_opt,"1");
        pass.clear_color_holes=defer_color_clear;
        if(state->host_game_micro_optimization && fb->width>=1280u && fb->height>=720u &&
            avp_gpu_maze2_occlusion_ensure(&state->maze_occlusion,fb->width,fb->height))
            prepared_depth=&state->maze_occlusion;
        pass.clear_depth=prepared_depth;
        pass.state=state;pass.fb=fb;pass.maze=maze;pass.mw=mw;pass.mh=mh;
        pass.px=px;pass.py=py;pass.fx=fx;pass.fy=fy;pass.rx=rx;pass.ry=ry;pass.focal=focal;
        /* R386: only maze flat IDs used on this level may cause mip builds.
         * The original renderer allocated mips for all 256 flat codes,
         * even those absent from the loaded maze. Both ceiling and floor
         * bytes must be included, including tiles outside the current view. */
        unsigned char used_flats[256];
        avp_gpu_collect_used_flats(maze,mw,mh,used_flats);
        /* Explicit NULL for unused entries; workers never see an
         * uninitialized binding. The point/filtered sampling code is
         * untouched and sees the same binding for every reachable cell. */
        memset(pass.flat_tex,0,sizeof(pass.flat_tex));
        memset(pass.flat_mip,0,sizeof(pass.flat_mip));
        memset(pass.flat_rotation,0,sizeof(pass.flat_rotation));
        for(unsigned f=0;f<256u;f++){
            if(!used_flats[f])continue;
            unsigned id=0;
            /* The panel image set is immutable during the raster workers.
             * A missing/unloaded flat remains transparent to this pass. */
            pass.flat_tex[f]=avp_material_flat_texture_file_r874(state,logical_level,(u8)f,&id)&&
                             id<74u&&state->panel_tex[id].rgb
                             ?(state->host_world_tex && state->host_world_tex_enabled &&
                               *state->host_world_tex_enabled && state->host_world_tex[id].rgb
                               ?&state->host_world_tex[id]:&state->panel_tex[id]):NULL;
            pass.flat_rotation[f]=avp_material_flat_texture_rotation_r874(state,logical_level,(u8)f);
            pass.flat_mip[f]=(state->host_filter_mode==AVP_TEXFILTER_NEAREST_MIP ||
                              state->host_aniso>1u) ?
                avp_filter_cache_lookup(state->host_filter_cache,pass.flat_tex[f]):NULL;
        }
        if(r557_for(fb))avp_native_raster_spans(avp_floor_rows,&pass,fb,0);
        else {
#if defined(__linux__) || (!defined(_WIN32) && defined(__GNUC__) && !defined(__clang__))
        /* R435: combine oblique scaled sampling with dynamic floor bands.
         * Smaller bands on Linux GCC reduce the remaining tail imbalance;
         * Clang uses the earlier 32-row scheduling. */
#if defined(__linux__) && defined(__GNUC__) && !defined(__clang__)
        const unsigned floor_band=16u;
#else
        const unsigned floor_band=32u;
#endif
        if(state->host_game_micro_optimization && fb->height>=720u && fb->width>=1280u){
            AvpRasterRowQueue queue={avp_floor_rows,&pass,fb->height,floor_band,ATOMIC_VAR_INIT(0u)};
            avp_raster_spans(avp_raster_row_queue_run,&queue,fb->height,fb->width*fb->height);
        }else
#endif
        avp_raster_spans(avp_floor_rows,&pass,fb->height,fb->width*fb->height);
        }
    }else{
        for(y=0;y<fb->height;y++){uint32_t c=y<fb->height/2?rgb(20,22,24):rgb(38,36,32);for(x=0;x<fb->width;x++)fb->pixels[(size_t)y*fb->width+x]=c;}
    }

    if(profile)stages[2]=avp_render_clock_ms();
    /* Source-backed wall/door presentation.  Door state bytes are mutated by
       translated MoveDoors at 10 Hz; this renderer only visualizes them. */
    /* Same logical depth buffer as before; grow only on window resize. */
    if(state->host_wall_depth_capacity<fb->width){
        double *newbuf=(double*)realloc(state->host_wall_depth,
                                       (size_t)fb->width*sizeof(double));
        if(newbuf){state->host_wall_depth=newbuf;
                   state->host_wall_depth_capacity=fb->width;}
    }
    if(state->host_wall_depth_capacity>=fb->width)
        zbuf=state->host_wall_depth;
    if(!zbuf){avp_static_world_invalidate(state->host_static_world);
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
        free(audit_depth);free(audit_columns);
#endif
        return;}
    if(prepared_depth){occlusion=prepared_depth;}
    else if(avp_gpu_maze2_occlusion_ensure(&state->maze_occlusion,fb->width,fb->height)){
        avp_gpu_maze2_occlusion_clear(&state->maze_occlusion);
        occlusion=&state->maze_occlusion;
    }
    {
        AvpWallPass pass;
        pass.state=state;pass.fb=fb;pass.maze=maze;pass.mw=mw;pass.mh=mh;
        pass.px=px;pass.py=py;pass.fx=fx;pass.fy=fy;pass.rx=rx;pass.ry=ry;
        pass.focal=focal;pass.logical_level=logical_level;
        pass.zbuf=zbuf;pass.occlusion=occlusion;
        pass.capture=capture;
        if(capture)capture->occlusion_enabled=(unsigned)(occlusion!=NULL);
        if(r557_for(fb))avp_native_raster_spans(avp_wall_columns,&pass,fb,1);
        else {
#ifndef _WIN32
        /* Disjoint 64-column bands limit cache-line boundary sharing while
         * balancing ray lengths and wall heights. Capture-only and hybrid
         * scene-packet paths retain their original fixed partition. */
        if(state->host_game_micro_optimization && !capture &&
           fb->width>=1280u && fb->height>=720u){
            AvpRasterRowQueue queue={avp_wall_columns,&pass,fb->width,64u,ATOMIC_VAR_INIT(0u)};
            avp_raster_spans(avp_raster_row_queue_run,&queue,fb->width,fb->width*fb->height);
        }else
#endif
        avp_raster_spans(avp_wall_columns,&pass,fb->width,fb->width*fb->height);
        }
    }
    if(world_action==AVP_WORLD_SAVE && occlusion)
#if defined(__linux__)
        (void)avp_static_world_save_parallel_r622(
#else
        (void)avp_static_world_save_planes(
#endif
            state->host_static_world,fb->pixels,frame_pixels,
            world_native?world_native->words:NULL,world_native?world_native->valid:NULL);
    }
    if(world_native && getenv("AVP_NATIVE_CRY_TRACE"))
        fprintf(stderr,"[R560 world cache] action=%d valid=%d\n",world_action,
            state->host_static_world?state->host_static_world->valid:0);
    /* R598 diagnostic: measure the actual world before actors, CLUT and HUD.
     * No sampled pixel or final composited black percentage is used as proof.
     * Opt-in only, at most once per second per rendering thread. */
#ifndef _WIN32
    if(void_trace){
        static _Thread_local double last_void_report;
        const double now=avp_render_clock_ms();
        if(now-last_void_report>=1000.0){
            size_t nonblack=0;
            for(size_t i=0;i<frame_pixels;i++)
                nonblack+=(fb->pixels[i]&0xffffffu)!=0u;
            fprintf(stderr,"[Void world] %.0fms level=%u pose=%u,%u,%u size=%ux%u nonblack=%zu/%zu cache=%d native=%d\n",
                now,logical_level,xpos,ypos,angle,fb->width,fb->height,
                nonblack,frame_pixels,world_action,world_native!=NULL);
            last_void_report=now;report_void=1;
        }
    }
#endif
    if(profile && world_action==AVP_WORLD_REUSE)stages[2]=stages[1];
    if(profile)stages[3]=avp_render_clock_ms();
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
    if(audit_depth){
        *hybrid_result=occlusion &&
            !memcmp(audit_depth,occlusion->depth,frame_pixels*sizeof(*audit_depth)) &&
            !memcmp(audit_columns,zbuf,(size_t)fb->width*sizeof(*audit_columns)) &&
            !memcmp(hybrid_world_snapshot,fb->pixels,frame_pixels*sizeof(*fb->pixels)) ? 2 : -1;
        free(audit_depth);free(audit_columns);
    }
    /* R360: same original CPU world pass, BEFORE any actors/effects/HUD.
     * Opt-in only: the normal Software entry point provides no destination.
     * The GPU uses its own scene source tape, NOT these world RGB pixels. */
    if(hybrid_world_snapshot && frame_pixels &&
       hybrid_world_capacity>=frame_pixels)
        memcpy(hybrid_world_snapshot,fb->pixels,frame_pixels*sizeof(uint32_t));
#endif
    /* XRGB high byte is unused by world and OP color writers. Tag scenery
     * before actors; opaque or blended actor writes replace the tag even
     * when the resulting RGB is identical. Never expose tags to CLUT/VMODE. */
    AvpNativeCrySurface *native=r557_for(fb);
    if(native){
        if(getenv("AVP_NATIVE_CRY_TRACE")){
            size_t valid=0,invalid_nonblack=0;
            for(size_t i=0;i<native->count;i++){
                if(avp_native_cry_valid(native,i))valid++;
                else if(native->rgb[i]&0xffffffu)invalid_nonblack++;
            }
            fprintf(stderr,"[R558 native CRY] world valid=%zu RGB-only nonblack=%zu\n",valid,invalid_nonblack);
        }
        avp_vision_coverage_begin(fb->pixels,frame_pixels);
    }
    if(background_mask){
#if defined(__linux__)
        if(defer_heat_clear_r620){
            AvpVisionInitR620 init={fb->pixels,thermal_pixels,fb->width};
            avp_vision_init_dispatch_r620(&init,fb->height);
        }else
#endif
        if(state->host_game_micro_optimization)
            avp_coverage_run_r618(AVP_COV_TAG_R618,fb,NULL,NULL,1);
        else avp_vision_coverage_begin(fb->pixels,frame_pixels);
    }
    if(!state->map_editor_world_only)
        draw_amp_layer(state,fb,px,py,fx,fy,rx,ry,focal,zbuf,occlusion,smooth_presentation,thermal_pixels,heat_style,NULL);
    /* zbuf belongs to the viewport and is reused on subsequent frames. */

    if(state->map_editor_world_only)return; /* The same wall/flat raster, without active game entities or HUD. */

    if(background_mask && state->host_game_micro_optimization){
        avp_coverage_run_r618(AVP_COV_RETAG_R618,fb,background_mask,NULL,1);
    }else{
        if(background_mask)
            avp_vision_coverage_finish(fb->pixels,background_mask,NULL,frame_pixels,0);
        if(background_mask||thermal_pixels){
            if(state->host_game_micro_optimization)
                avp_coverage_run_r618(AVP_COV_TAG_R618,fb,NULL,NULL,1);
            else avp_vision_coverage_begin(fb->pixels,frame_pixels);
        }
    }
    /* Widescreen: a first-person sprite may protrude beyond the original
     * centered 320 columns.  Paint it over the whole host world at the
     * identical Jaguar-native texel scale; HUD remains 4:3 below. */
    if(host_wide || fp_has_active_replacement(state))
        overlay_first_person_wide(state,fb,vblank_counter,smooth_presentation);
    else
        overlay_first_person_scaled(state,fb,vblank_counter,smooth_presentation);
    /* Every actual OP write clears the tag, even for identical RGB.
     * Filtered sprite alpha and coverage have already been decided by their
     * rasterizers. Clear heat and protect scenery before the retail CLUT. */
    if(background_mask||thermal_pixels){
        if(state->host_game_micro_optimization)
            avp_coverage_run_r618(AVP_COV_FINISH_R618,fb,background_mask,thermal_pixels,1);
        else avp_vision_coverage_finish(fb->pixels,background_mask,thermal_pixels,frame_pixels,1);
    }
    if(native){
        if(getenv("AVP_NATIVE_CRY_TRACE")){
            size_t covered=0;
            for(size_t i=0;i<native->count;i++)covered+=(native->rgb[i]>>24)==254u;
            fprintf(stderr,"[R558 native CRY] actor/weapon authoritative writes=%zu\n",covered);
        }
        avp_r557_resolve_rgb_writes(native);
    }
    apply_game_clut(state,fb,smooth_presentation);
    if(profile)stages[4]=avp_render_clock_ms();
    /* False-color compositing comes after the original blue scene filter,
     * but before the HUD, so only living character pixels become hot and
     * original HUD colors remain unchanged. The native TOM VMODE mapping
     * still processes the final image exactly as it did before. */
    /* Keep the heat mask, but composite its false colors AFTER TOM VMODE.
     * Converting already-red RGB pixels back to CRY and through RGB16
     * would modify their red/yellow appearance. Protect the HUD below. */
    if(thermal_pixels){
        if(state->host_game_micro_optimization)
            avp_coverage_run_r618(AVP_COV_HEAT_R618,fb,NULL,thermal_pixels,1);
        else avp_vision_heat_refresh(thermal_pixels,fb->pixels,frame_pixels);
    }
    /* Presentation-only stereo camera rotation and offsets must not shift
     * the scanner/automap: those belong to the authoritative player camera.
     * Neither side can influence gameplay or exploration state. */
    double hud_px=px,hud_py=py,hud_fx=fx,hud_fy=fy,hud_rx=rx,hud_ry=ry;
    if(state && state->host_vr_hud_anchor_enabled){
        double ha=avp_gpu_heading_radians(state->host_vr_hud_anchor_angle,
                                         state->host_continuous_heading);
        hud_px=(double)state->host_vr_hud_anchor_x/65536.0;
        hud_py=(double)state->host_vr_hud_anchor_y/65536.0;
        hud_fx=cos(ha);hud_fy=sin(ha);hud_rx=-hud_fy;hud_ry=hud_fx;
    }
    /* The retail HUD itself stays centered and 4:3 on a wide host view.
     * Allocate this crop only for the HUD, AFTER the full-width weapon pass. */
    u32 *hud_coverage=thermal_pixels?thermal_pixels:background_mask;
    if(avp_gpu_overlay_wide_hud_r850(state,fb,maze,mw,mh,hud_px,hud_py,hud_fx,hud_fy,hud_rx,hud_ry,logical_level,hud_coverage,fb->width)){
        /* Widescreen artwork and native live ink composed together. */
    }else if(native && (fb->width!=320u || fb->height!=228u)){
        r558_overlay_hud(state,fb,maze,mw,mh,hud_px,hud_py,hud_fx,hud_fy,hud_rx,hud_ry,logical_level,host_wide);
    }else{
    AvpJaguarFramebuffer op_view={0};
    unsigned op_left=0;
    int direct_hud=0;
    if(host_wide){
        unsigned center_w=avp_host_wide_center_width(fb->height);
        if(center_w && center_w<fb->width &&
           (size_t)center_w<=SIZE_MAX/sizeof(u32)/fb->height){
            op_view.width=center_w;op_view.height=fb->height;
            op_left=(fb->width-center_w)/2u;
            direct_hud=avp_micro_direct_wide_hud(state,fb,center_w,op_left,maze,mw,mh,
                hud_px,hud_py,hud_fx,hud_fy,hud_rx,hud_ry,logical_level,hud_coverage);
            const size_t count=(size_t)center_w*fb->height;
            if(!direct_hud && state->host_hud_crop_capacity<count){
                u32 *newbuf=(u32*)realloc(state->host_hud_crop_pixels,
                                          count*sizeof(u32));
                if(newbuf){state->host_hud_crop_pixels=newbuf;
                           state->host_hud_crop_capacity=count;}
            }
            if(!direct_hud && state->host_hud_crop_capacity>=count)
                op_view.pixels=state->host_hud_crop_pixels;
        }
    }
    if(direct_hud){ /* HUD already composited in place. */ }
    else if(op_view.pixels){
        const int parallel_crop=state->host_game_micro_optimization &&
            (uint64_t)op_view.width*op_view.height>=1920u*1080u;
        if(parallel_crop){
            AvpMicroStridedCopy pass={fb->pixels+op_left,op_view.pixels,
                op_view.width,fb->width,op_view.width};
            avp_raster_spans(avp_micro_strided_copy_rows,&pass,op_view.height,
                             op_view.width*op_view.height);
        }else for(unsigned row=0;row<fb->height;row++)
            memcpy(op_view.pixels+(size_t)row*op_view.width,
                   fb->pixels+(size_t)row*fb->width+op_left,
                   (size_t)op_view.width*sizeof(u32));
        overlay_hud(state,&op_view,maze,mw,mh,hud_px,hud_py,hud_fx,hud_fy,hud_rx,hud_ry,
                    logical_level,hud_coverage?hud_coverage+op_left:NULL,fb->width);
        if(parallel_crop){
            AvpMicroStridedCopy pass={op_view.pixels,fb->pixels+op_left,
                op_view.width,op_view.width,fb->width};
            avp_raster_spans(avp_micro_strided_copy_rows,&pass,op_view.height,
                             op_view.width*op_view.height);
        }else for(unsigned row=0;row<fb->height;row++)
            memcpy(fb->pixels+(size_t)row*fb->width+op_left,
                   op_view.pixels+(size_t)row*op_view.width,
                   (size_t)op_view.width*sizeof(u32));
        /* Viewport owns the crop scratch; no per-frame heap free. */
    }else overlay_hud(state,fb,maze,mw,mh,hud_px,hud_py,hud_fx,hud_fy,hud_rx,hud_ry,
                      logical_level,hud_coverage,fb->width);
    }
    if(profile)stages[5]=avp_render_clock_ms();
    /* Every HUD path writes the same coverage sentinel; resolve before VMODE.
     * No RGB-equality test can distinguish a saturated RMW write from a hole. */
    if(state->host_game_micro_optimization){
        if(thermal_pixels)
            avp_coverage_run_r618(AVP_COV_HUD_R618,fb,background_mask,thermal_pixels,1);
    }else avp_hud_coverage_resolve(thermal_pixels,background_mask,frame_pixels);
    present_predator_vmode(state,fb);
    /* Native RGB16 video line-buffer output has finished. Recolor ONLY
     * scenery samples, leaving HUD, weapon, pickups and all sprites protected.
     * The independent living-character compositor remains last and unchanged. */
    const int full_vision=avp_predator_full_resolution(state,fb);
    if(background_mask){
        if(background_style==AVP_VISION_ENHANCED_INFRARED){
            /* RE39 R175: wall depth is already cached by the normal renderer;
             * untouched flat pixels use their projected row depth. Never infer
             * geometry proximity from texture brightness again. */
            const AvpMaze2Occlusion *o=state?&state->maze_occlusion:NULL;
            const float *wall_depth=o&&o->depth&&o->width==fb->width&&
                 o->height==fb->height?o->depth:NULL;
            if(full_vision && state->host_game_micro_optimization)
                avp_infrared_full_dispatch_r607(fb->pixels,background_mask,wall_depth,
                    fb->width,fb->height,state->host_extend_draw_distance);
            else if(full_vision)
                avp_predator_background_composite_full(fb->pixels,background_mask,wall_depth,
                    fb->width,fb->height,background_style,state->host_extend_draw_distance);
            else if(state && state->host_game_micro_optimization)
                avp_infrared_sampled_dispatch_r609(fb->pixels,background_mask,wall_depth,
                    fb->width,fb->height,state->host_extend_draw_distance);
            else avp_predator_infrared_background_composite_depth_rgb16(
                fb->pixels,background_mask,wall_depth,fb->width,fb->height,
                state?state->host_extend_draw_distance:0);
        }else if(full_vision && state->host_game_micro_optimization &&
                 (background_style==AVP_VISION_ENHANCED_ELECTROMAGNETIC||
                  background_style==AVP_VISION_ENHANCED_THERMAL)){
            avp_predator_background_blocks_r596(fb->pixels,background_mask,
                fb->width,fb->height,background_style);
        }else if(full_vision){
            avp_predator_background_composite_full(fb->pixels,background_mask,NULL,
                fb->width,fb->height,background_style,state->host_extend_draw_distance);
        }else if(state->host_game_micro_optimization &&
                 (background_style==AVP_VISION_ENHANCED_ELECTROMAGNETIC||
                  background_style==AVP_VISION_ENHANCED_THERMAL)){
            avp_predator_background_fixed_r596(fb->pixels,background_mask,
                fb->width,fb->height,background_style);
        }else{
            avp_predator_background_composite_rgb16(fb->pixels,background_mask,
                fb->width,fb->height,background_style);
        }
    }
    if(thermal_pixels){
        if(full_vision && state->host_game_micro_optimization)
            avp_thermal_composite_blocks_r595(thermal_pixels,fb->pixels,frame_pixels,heat_style);
        else if(full_vision)avp_thermal_composite_full(thermal_pixels,fb->pixels,frame_pixels,heat_style);
        else if(state->host_game_micro_optimization)
            avp_thermal_composite_fixed_r596(thermal_pixels,fb->pixels,fb->width,fb->height,
                                    (unsigned)(pred_vision_vmode&6u),heat_style);
        else avp_thermal_composite_vmode(thermal_pixels,fb->pixels,fb->width,fb->height,
                                    (unsigned)(pred_vision_vmode&6u),heat_style);
    }
    /* The translated MAZESCRN fade is owned by the 68000, but the PC
     * renderer composites the HUD after the 3D CLUT pass.  At the completed
     * fade-to-black endpoint the final video signal must be black, including
     * the separately composited HUD.  Do not alter the original fade timer,
     * rate or intermediate Jaguar color-modifier behavior. */
    if(fade_level>=0x80 && fb->pixels)
        memset(fb->pixels,0,(size_t)fb->width*(size_t)fb->height*sizeof(*fb->pixels));
    if(profile){
        stages[6]=avp_render_clock_ms();
#ifndef _WIN32
        /* R624: stage attribution without the full-frame black-pixel scan
         * performed by AVP_VOID_TRACE. TLS keeps independent views separate. */
        if(stage_trace){
            static _Thread_local double sums[6],maxima[6];
            static _Thread_local unsigned frames,w,h,level,reuses;
            if(w!=fb->width || h!=fb->height || level!=logical_level){
                w=fb->width;h=fb->height;level=logical_level;frames=reuses=0;
                memset(sums,0,sizeof sums);memset(maxima,0,sizeof maxima);
            }
            for(unsigned i=0;i<6;i++){
                const double d=stages[i+1]-stages[i];
                sums[i]+=d;if(d>maxima[i])maxima[i]=d;
            }
            reuses+=(world_action==AVP_WORLD_REUSE);
            if(++frames==120u){
                fprintf(stderr,"[Render stage trace] level=%u %ux%u frames=%u cached=%u mean_ms preheat=%.3f flats=%.3f walls_or_cache=%.3f actors_clut=%.3f hud=%.3f post=%.3f max_ms=%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                    level,w,h,frames,reuses,sums[0]/frames,sums[1]/frames,sums[2]/frames,
                    sums[3]/frames,sums[4]/frames,sums[5]/frames,
                    maxima[0],maxima[1],maxima[2],maxima[3],maxima[4],maxima[5]);
                frames=reuses=0;memset(sums,0,sizeof sums);memset(maxima,0,sizeof maxima);
            }
        }
        if(void_trace){
            static _Thread_local double sums[6],maxima[6];
            static _Thread_local unsigned frames;
            for(unsigned i=0;i<6;i++){
                const double d=stages[i+1]-stages[i];
                sums[i]+=d;if(d>maxima[i])maxima[i]=d;
            }
            frames++;
            if(report_void){
                fprintf(stderr,"[Void stages] frames=%u mean_ms preheat=%.3f flats=%.3f walls_or_cache=%.3f actors_clut=%.3f hud=%.3f post=%.3f max_ms=%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                    frames,sums[0]/frames,sums[1]/frames,sums[2]/frames,
                    sums[3]/frames,sums[4]/frames,sums[5]/frames,
                    maxima[0],maxima[1],maxima[2],maxima[3],maxima[4],maxima[5]);
                memset(sums,0,sizeof sums);memset(maxima,0,sizeof maxima);frames=0;
            }
        }
#else
        (void)report_void;
#endif
        if(stages[6]-stages[0]>=100.0){
            fprintf(stderr,"[Software frame spike] %ux%u total=%.1fms "
                "preheat=%.1f flats=%.1f walls=%.1f "
                "actors+CLUT=%.1f HUD=%.1f post=%.1f\n",
                fb->width,fb->height,stages[6]-stages[0],
                stages[1]-stages[0],stages[2]-stages[1],
                stages[3]-stages[2],stages[4]-stages[3],
                stages[5]-stages[4],stages[6]-stages[5]);
        }
    }
    /* Developer diagnostics are never drawn during the normal retail path. */
    if(debug_immediate){int ox=8,oy=8,cy,cx;int maxw=(int)(fb->width/3u);int maxh=(int)(fb->height/3u);int msx=mw?maxw/(int)mw:1,msy=mh?maxh/(int)mh:1;int ms=msx<msy?msx:msy;if(ms<1)ms=1;for(cy=0;cy<(int)mh;cy++)for(cx=0;cx<(int)mw;cx++){const u8*c=maze+((size_t)cy*mw+(size_t)cx)*8u;int xx=ox+cx*ms,yy=oy+cy*ms;if(c[0])line(fb,xx,yy,xx,yy+ms,rgb(100,100,100));if(c[1])line(fb,xx,yy,xx+ms,yy,rgb(100,100,100));if(c[2])line(fb,xx+ms,yy,xx+ms,yy+ms,rgb(100,100,100));if(c[3])line(fb,xx,yy+ms,xx+ms,yy+ms,rgb(100,100,100));}put(fb,ox+(int)px*ms,oy+(int)py*ms,rom_ok?rgb(80,255,100):rgb(255,190,60));}
}


/* R334 Vulkan preparation: cast only CPU-authored visibility rays, not the
 * Software framebuffer.  Unlike avp_gpu_render_maze_capture(), this function
 * does NOT run floor/ceiling, walls, actors, HUD, CLUT or presentation.
 * It is a source-geometry producer, NOT an active Vulkan renderer.
 * It intentionally uses the same original cast_ray_hit and portal-clipping
 * code that the normal Software wall worker uses. */
int avp_gpu_trace_world_rays(AvpAvpGpuState *state,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    unsigned logical_level,int smooth_presentation,
    uint32_t width,uint32_t height,AvpWorldScenePacket *packet)
{
    AvpJaguarFramebuffer virtual_fb={0};
    AvpWallPass pass={0};
    u8 interp_maze[64u*64u*8u];
    const size_t maze_bytes=(size_t)mw*(size_t)mh*8u;
    const double px=(double)xpos/65536.0,py=(double)ypos/65536.0;
    double a,fx,fy,rx,ry,focal;
    int wide;
    if (!packet)return 0;
    avp_world_scene_invalidate(packet);
    if (!state || !maze || !mw || !mh || mw>64u || mh>64u ||
        !width || !height || width>AVP_WORLD_SCENE_MAX_WIDTH ||
        height>AVP_WORLD_SCENE_MAX_HEIGHT ||
        packet->width!=width || packet->height!=height ||
        logical_level<1u || logical_level>15u || state->computer_active)
        return 0;
    if(smooth_presentation && state->have_prev_sim &&
       maze_bytes<=sizeof(interp_maze) && state->prev_maze_size==maze_bytes){
#ifndef _WIN32 /* R569: same interpolation as software rendering */
        if(state->host_game_micro_optimization && isfinite(state->render_alpha))
            maze=avp_micro_maze_view(interp_maze,maze,state->prev_maze,maze_bytes,state->render_alpha);
        else
#endif
        {
            memcpy(interp_maze,maze,maze_bytes);
            for(size_t ci=0;ci<(size_t)mw*mh;ci++) {
                const size_t o=ci*8u;
                for(unsigned k=6u;k<=7u;k++) {
                    double q=(double)state->prev_maze[o+k]+
                        ((double)maze[o+k]-(double)state->prev_maze[o+k])*state->render_alpha;
                    if(q<0.0)q=0.0;
                    if(q>255.0)q=255.0;
                    interp_maze[o+k]=(u8)(q+0.5);
                }
            }
            maze=interp_maze;
        }
    }
    a=avp_gpu_heading_radians(angle,state->host_continuous_heading);
    fx=cos(a);fy=sin(a);rx=-fy;ry=fx;
    wide=state->host_widescreen_fov && avp_host_has_extra_columns(width,height);
    focal=wide?avp_host_wide_focal(height):(double)width*0.5;
    if (!avp_world_scene_begin(packet,state,maze,mw,mh,logical_level,
        px,py,fx,fy,rx,ry,focal))return 0;
    /* Correct portal-clipped ray endpoints need only dimensions. No pixels,
     * occlusion surface, texture filtering or framebuffer allocation. */
    virtual_fb.width=width;virtual_fb.height=height;
    pass.state=state;pass.fb=&virtual_fb;pass.maze=maze;
    pass.mw=mw;pass.mh=mh;pass.px=px;pass.py=py;
    pass.fx=fx;pass.fy=fy;pass.rx=rx;pass.ry=ry;pass.focal=focal;
    pass.logical_level=logical_level;pass.zbuf=NULL;
    pass.occlusion=NULL;pass.capture=packet;
    packet->occlusion_enabled=0u; /* No CPU occlusion raster is constructed. */
    avp_raster_spans(avp_wall_columns,&pass,width,width*height);
    if(!avp_world_scene_complete(packet)){
        avp_world_scene_invalidate(packet);return 0;
    }
    return 1;
}

int avp_gpu_trace_world_wire(AvpAvpGpuState *state,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    unsigned logical_level,int smooth_presentation,
    uint32_t width,uint32_t height,AvpWorldScenePacket *packet,
    AvpWorldGpuWire *wire)
{
    if (!wire)return 0;
    avp_world_gpu_wire_invalidate(wire);
    if (!avp_gpu_trace_world_rays(state,maze,mw,mh,xpos,ypos,angle,
            logical_level,smooth_presentation,width,height,packet))return 0;
    if (!avp_world_gpu_wire_pack(wire,packet)){
        avp_world_scene_invalidate(packet);
        return 0;
    }
    return 1;
}

/* The public Software entry point remains unchanged, with NO allocated
 * capture or GPU work. An opt-in caller can request the same scene ray data
 * alongside software output for a future pixel-parity harness. */
/* R559: preserve the existing default until the native path is performance
 * qualified. Optional auto mode selects the original render size only,
 * without replacing the established micro-optimized path. */
static int avp_r559_native_requested(const char *opt,const AvpAvpGpuState *state,
    const AvpJaguarFramebuffer *fb)
{
    if(!opt)return 0;
    if(strcmp(opt,"auto"))return opt[0]=='1' && !opt[1];
    return state && fb && fb->width==320u && fb->height==228u &&
        !state->host_game_micro_optimization;
}

void avp_gpu_render_maze_native_experiment(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    int rom_ok,unsigned logical_level,u64 vblank_counter,
    int smooth_presentation,int debug_immediate)
{
    const char *opt=getenv("AVP_NATIVE_CRY_EXPERIMENT");
    const char *bench=getenv("AVP_NATIVE_CRY_BENCH");
    const int measure=bench && bench[0]=='1' && !bench[1];
    const double start=measure?avp_render_clock_ms():0.0;
    static _Thread_local double sum_ms[2];
    static _Thread_local unsigned frames[2];
    u16 *owned=NULL;AvpNativeCrySurface surface={0};
    AvpNativeCrySurface *previous=r557_surface;
    const int previous_wall=r563_wall_enabled;
    const char *wall_opt=getenv("AVP_NATIVE_CRY_WALL_R563");
    r563_wall_enabled=wall_opt && !strcmp(wall_opt,"1");
    r557_surface=NULL;
    if(avp_r559_native_requested(opt,state,fb) && state && fb && fb->pixels &&
       fb->width>=320u && fb->height>=228u && fb->width<=4096u && fb->height<=2160u &&
       ((fb->width==320u&&fb->height==228u)||state->host_hud_full_resolution) && rom_ok &&
       !smooth_presentation && !debug_immediate && !state->computer_active &&
       !state->map_editor_world_only && !state->host_stereo_projection_shift &&
       !state->host_vr_hud_anchor_enabled && !state->other_player_count &&
       !state->hud_fixed_hue && !state->host_filter_mode && state->host_aniso<=1u &&
       (!state->host_world_tex_enabled || !*state->host_world_tex_enabled) &&
       !state->host_hires_automap && !state->host_hires_tracker_blips && !state->host_hires_motion_tracker &&
       !state->host_hires_predator_awa && !state->host_predator_awa_detail &&
       !avp_predator_background_style(state->host_enhanced_predator_background,player_type,invis_stat,pred_vision_vmode,xtra_c) &&
       !avp_predator_vision_style_ex(state->host_enhanced_predator_thermal,state->host_enhanced_predator_electromagnetic,
          state->host_enhanced_predator_infrared,player_type,invis_stat,pred_vision_vmode,xtra_c) && state->textures_loaded &&
       state->qconv && state->qconv_size>=131072u){
        const size_t count=(size_t)fb->width*fb->height;
        if((fb->width!=320u||fb->height!=228u)&&!state->hud_native_tiles)
            state->hud_native_tiles=malloc(2u*320u*228u*sizeof(u32));
        if((fb->width==320u&&fb->height==228u)||state->hud_native_tiles){
            owned=malloc(count*sizeof(u16)+(count+7u)/8u);
            if(owned){surface=(AvpNativeCrySurface){fb->pixels,owned,(u8*)(owned+count),count};avp_native_cry_begin(&surface);r557_surface=&surface;}
        }
    }
    avp_gpu_render_maze_impl(state,fb,maze,mw,mh,xpos,ypos,angle,
        rom_ok,logical_level,vblank_counter,smooth_presentation,debug_immediate,NULL
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
        ,NULL,0u,NULL,NULL,NULL
#endif
        );
    if(owned && getenv("AVP_NATIVE_CRY_TRACE")){
        size_t valid=0;
        for(size_t i=0;i<surface.count;i++)valid+=(size_t)avp_native_cry_valid(&surface,i);
        fprintf(stderr,"[R558 native CRY] final valid=%zu/%zu\n",valid,surface.count);
    }
    if(measure){
        unsigned kind=owned!=NULL;
        sum_ms[kind]+=avp_render_clock_ms()-start;
        if(++frames[kind]==120u){
            fprintf(stderr,"[R559 bench] %s 120 frames mean=%.6fms\n",kind?"native":"RGB",sum_ms[kind]/120.0);
            frames[kind]=0;sum_ms[kind]=0.0;
        }
    }
    r557_surface=previous;r563_wall_enabled=previous_wall;
    free(owned);
}

/* Existing entry point retains the original renderer for all other callers. */
void avp_gpu_render_maze(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    int rom_ok,unsigned logical_level,u64 vblank_counter,
    int smooth_presentation,int debug_immediate)
{
    AvpNativeCrySurface *previous=r557_surface;
    r557_surface=NULL;
    avp_gpu_render_maze_impl(state,fb,maze,mw,mh,xpos,ypos,angle,
        rom_ok,logical_level,vblank_counter,smooth_presentation,debug_immediate,NULL
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
        ,NULL,0u,NULL,NULL,NULL
#endif
        );
    r557_surface=previous;
}

int avp_gpu_render_maze_capture(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,
    const u8 *maze,u16 mw,u16 mh,u32 xpos,u32 ypos,u32 angle,
    int rom_ok,unsigned logical_level,u64 vblank_counter,
    int smooth_presentation,int debug_immediate,AvpWorldScenePacket *packet)
{
    if(!packet || !state || !fb)return 0;
    avp_gpu_render_maze_impl(state,fb,maze,mw,mh,xpos,ypos,angle,
        rom_ok,logical_level,vblank_counter,smooth_presentation,debug_immediate,packet
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
        ,NULL,0u,NULL,NULL,NULL
#endif
        );
    return avp_world_scene_complete(packet);
}
#if defined(AVP_VK_GAMEPLAY_WALL_PROBE_BUILD) || defined(AVP_GL_GAMEPLAY_BUILD)
/* Two exact captures from ONE Software render: the original ray packet and
 * the world XRGB pixels at the actor/weapon boundary. The latter is solely an
 * overlay-difference reference: the Vulkan world NEVER samples this image. */
int avp_gpu_render_maze_capture_hybrid(AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,const u8 *maze,u16 mw,u16 mh,
    u32 xpos,u32 ypos,u32 angle,int rom_ok,unsigned logical_level,
    u64 vblank_counter,int smooth_presentation,int debug_immediate,
    AvpWorldScenePacket *packet,uint32_t *world,size_t world_pixels)
{
    if(!packet||!state||!fb||!world||!fb->width||!fb->height||
       fb->height>SIZE_MAX/sizeof(uint32_t)/fb->width||
       world_pixels<(size_t)fb->width*fb->height)return 0;
    avp_gpu_render_maze_impl(state,fb,maze,mw,mh,xpos,ypos,angle,
        rom_ok,logical_level,vblank_counter,smooth_presentation,
        debug_immediate,packet,world,world_pixels,NULL,NULL,NULL);
    return avp_world_scene_complete(packet);
}
int avp_gpu_render_maze_capture_hybrid_reuse(AvpAvpGpuState *state,
    AvpJaguarFramebuffer *fb,const u8 *maze,u16 mw,u16 mh,
    u32 xpos,u32 ypos,u32 angle,int rom_ok,unsigned logical_level,
    u64 vblank_counter,int smooth_presentation,int debug_immediate,
    AvpWorldScenePacket *packet,uint32_t *world,size_t world_pixels,
    AvpHybridRasterRestore restore,void *opaque,int *result)
{
    if(result)*result=0;
    if(!packet||!state||!fb||!world||!result||!fb->width||!fb->height||
       fb->height>SIZE_MAX/sizeof(uint32_t)/fb->width||
       world_pixels<(size_t)fb->width*fb->height)return 0;
    avp_gpu_render_maze_impl(state,fb,maze,mw,mh,xpos,ypos,angle,
        rom_ok,logical_level,vblank_counter,smooth_presentation,
        debug_immediate,packet,world,world_pixels,restore,opaque,result);
    return avp_world_scene_complete(packet);
}
#endif
