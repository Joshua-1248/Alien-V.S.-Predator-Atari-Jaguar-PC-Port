#ifndef AVP_GL_SPAN_COMMANDS_R792_H
#define AVP_GL_SPAN_COMMANDS_R792_H
#include "jaguar/avp_gpu/world_scene_packet.h"
#include "jaguar/avp_gpu/texture_filter.h"
/* -1: unsupported geometry filter; 0: original point; 1: exact bilinear. */
static inline int avp_gl_native_filter_r803(const AvpWorldScenePacket *s){return s&&(s->filter_mask&(1u<<AVP_FILTER_GEOMETRY))&&(s->filter_mode==AVP_TEXFILTER_NEAREST_MIP||s->anisotropic_taps>1u);}
static inline int avp_gl_direct_filter_r795(const AvpWorldScenePacket *s){
    if(!s)return -1;
    if(!(s->filter_mask&(1u<<AVP_FILTER_GEOMETRY)))return 0;
    if(s->filter_mode>2u||s->anisotropic_taps>16u)return -1;
    if(avp_gl_native_filter_r803(s))return s->occlusion_enabled?1:-1;
    if(s->filter_mode==AVP_TEXFILTER_NEAREST)return 0;
    return s->filter_mode==AVP_TEXFILTER_BILINEAR?1:-1;
}
/* R813: rank the column once, not once for every emitted door/window
 * segment. Match the original float conversion, near clamp and strict-less
 * relation exactly, including float ties. The ray traversal normally emits
 * increasing depths; retain the exact fallback for arbitrary hit ordering. */
static inline void avp_gl_column_depth_ranks_r813(const AvpWorldRayHit *hits,
        uint32_t count,uint32_t ranks[AVP_WORLD_SCENE_MAX_HITS]){
    if(!count)return;
    float depths[AVP_WORLD_SCENE_MAX_HITS];
    for(uint32_t i=0;i<count;i++)depths[i]=(float)(hits[i].distance<0.001?0.001:hits[i].distance);
    ranks[0]=1u;
    for(uint32_t i=1;i<count;i++){
        if(!(depths[i]>=depths[i-1]))goto unordered;
        ranks[i]=depths[i]>depths[i-1]?i+1u:ranks[i-1];
    }
    return;
unordered:
    for(uint32_t i=0;i<count;i++){
        uint32_t rank=1u;
        for(uint32_t j=0;j<count;j++)rank+=(depths[j]<depths[i]);
        ranks[i]=rank;
    }
}
/* Explicit uint32 wire; signed values in two's complement. X footprint is
 * exactly prepared once per span; shader computes Y footprint from span. */
typedef struct AvpGLSpanR792 {uint32_t column,slot,top,bottom,base,height,shift,shade,xpair,xweight,depth_rank,u_bits,du_bits,tie,distance_bits_r832;} AvpGLSpanR792;
typedef struct AvpGLSpanCommandsR792 {AvpGLSpanR792 *spans;size_t count,capacity;uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS];} AvpGLSpanCommandsR792;
#ifdef __cplusplus
extern "C" {
#endif
int avp_gl_span_commands_r792(const AvpWorldScenePacket *,AvpGLSpanCommandsR792 *);
/* Exact GL bilinear only: carry binary64 U in xpair/xweight. */
int avp_gl_span_commands_uv_r819(const AvpWorldScenePacket *,AvpGLSpanCommandsR792 *,int gpu_wall_x);
void avp_gl_span_commands_dispose_r792(AvpGLSpanCommandsR792 *);
#ifdef __cplusplus
}
#endif
#endif
