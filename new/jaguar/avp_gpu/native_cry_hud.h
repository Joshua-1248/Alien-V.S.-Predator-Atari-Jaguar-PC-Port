#ifndef AVP_NATIVE_CRY_HUD_H
#define AVP_NATIVE_CRY_HUD_H
#include "native_cry_compositor.h"

/* R554 staged OP compositor. The producer must supply the completed 320x200
 * indexed HUD bitmap (dynamic cells already replaced/cleared, NOT a stack of
 * brushes) and the final packed 1-bit warning objects. Do not blend individual
 * HUD brushes over the world: the original GPU edits one retained bitmap.
 * Native and full-viewport nearest sampling only; no production dispatch. */
typedef struct AvpNativeHudBits {
    const u8 *data;
    size_t bytes,stride;
    unsigned width,height;
    int x,y; /* native screen position, not HUD-local */
} AvpNativeHudBits;

static inline int avp_native_hud_surface_ok(const AvpNativeCrySurface *s,unsigned w,unsigned h){
    return s&&s->rgb&&s->words&&s->valid&&w&&h&&w<=65536u&&h<=65536u&&s->count/w>=h;
}
static inline unsigned avp_native_hud_edge(int64_t v,unsigned extent,unsigned base){
    if(v<=0)return 0;
    if(v>=base)return extent;
    return (unsigned)((v*extent+base-1u)/base);
}
/* Raw index zero is transparent. The 32-entry HUD CLUT is at 224..255.
 * Reject other source indices (out of contract) rather than alias their colors.
 * Coverage means a nontransparent object pixel, even when its ink is zero.
 * RGB fallback uses R549's adapter only for invalid pixels or Fixed HUD Hue. */
static inline size_t avp_native_hud_bitmap(AvpNativeCrySurface *s,unsigned w,unsigned h,
    const u8 *bitmap,size_t bytes,const u16 ink[32],const u8 *q,size_t qsize,int fixed_hue,u8 *coverage){
    if(!avp_native_hud_surface_ok(s,w,h)||!bitmap||bytes<320u*200u||!ink)return 0;
    const unsigned y0=avp_native_hud_edge(14,h,228),y1=avp_native_hud_edge(214,h,228);
    size_t writes=0;
    for(unsigned y=y0;y<y1;y++){
        const u8 *row=bitmap+((size_t)((uint64_t)y*228u/h)-14u)*320u;
        for(unsigned x=0;x<w;x++){
            const unsigned pi=row[(uint64_t)x*320u/w];
            if(pi<224u)continue;
            size_t at=(size_t)y*w+x;
            avp_native_cry_rmw(s,at,ink[pi-224u],q,qsize,fixed_hue);
            if(coverage)coverage[at]=1;
            writes++;
        }
    }
    return writes;
}
static inline size_t avp_native_hud_message(AvpNativeCrySurface *s,unsigned w,unsigned h,
    const AvpNativeHudBits *a,u16 ink,const u8 *q,size_t qsize,int solid,u32 solid_rgb,u8 *coverage){
    if(!avp_native_hud_surface_ok(s,w,h)||!a||!a->data||!a->width||!a->height||
        a->width>320u||a->height>228u||a->stride<(a->width+7u)/8u||a->bytes/a->stride<a->height)return 0;
    unsigned x0=avp_native_hud_edge(a->x,w,320),x1=avp_native_hud_edge((int64_t)a->x+a->width,w,320);
    unsigned y0=avp_native_hud_edge(a->y,h,228),y1=avp_native_hud_edge((int64_t)a->y+a->height,h,228);
    size_t writes=0;
    for(unsigned y=y0;y<y1;y++){
        size_t sy=(size_t)((int64_t)((uint64_t)y*228u/h)-a->y);
        const u8 *row=a->data+sy*a->stride;
        for(unsigned x=x0;x<x1;x++){
            size_t sx=(size_t)((int64_t)((uint64_t)x*320u/w)-a->x);
            if(!(row[sx/8u]&(0x80u>>(sx%8u))))continue;
            size_t at=(size_t)y*w+x;
            if(solid)avp_native_cry_store_rgb(s,at,solid_rgb);
            else avp_native_cry_rmw(s,at,ink,q,qsize,0);
            if(coverage)coverage[at]=1;
            writes++;
        }
    }
    return writes;
}
/* Control is the RGB24 visibility triplet already normalized by host HUD_MSG.
 * Preserve order: main bitmap first, then line 0,1,2. Zero bit never writes. */
static inline size_t avp_native_hud_messages(AvpNativeCrySurface *s,unsigned w,unsigned h,
    const AvpNativeHudBits lines[3],u32 control,u16 ink,const u8 *q,size_t qsize,int solid,u32 solid_rgb,u8 *coverage){
    size_t n=0;
    if(!lines)return 0;
    for(unsigned l=0;l<3u;l++)if((control>>(16u-8u*l))&255u)
        n+=avp_native_hud_message(s,w,h,&lines[l],ink,q,qsize,solid,solid_rgb,coverage);
    return n;
}
#endif
