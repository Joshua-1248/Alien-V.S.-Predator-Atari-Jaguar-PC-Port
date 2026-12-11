#ifndef AVP_NATIVE_CRY_FP_OVERLAY_H
#define AVP_NATIVE_CRY_FP_OVERLAY_H
#include "native_cry_compositor.h"
#include "jaguar/avp_gpu/host_widescreen.h"
#include "jaguar/avp_gpu/hires_alpha_blend.h"

/* R553 staged indexed OP producer. Raw index zero is transparent, not
 * palette word zero. The latter can be an opaque black pixel. Source words
 * are big-endian and must be loaded without conversion. No production dispatch. */
typedef struct AvpNativeFpImage {
    const u8 *pixels;
    size_t bytes;
    unsigned width,height,colors,four_bit;
    u16 palette[208];
} AvpNativeFpImage;
static inline int avp_native_fp_init(AvpNativeFpImage *a,const u8 *pixels,size_t bytes,
    unsigned w,unsigned h,unsigned four,const u8 *palette,size_t palette_bytes){
    if(!a)return 0;
    memset(a,0,sizeof(*a));
    if(!pixels||!palette||!w||!h||w>320||h>240||four>1||palette_bytes!=(four?32u:416u))return 0;
    size_t stride=four?(w+1u)/2u:w;
    if(bytes<stride*h)return 0;
    a->pixels=pixels;a->bytes=bytes;a->width=w;a->height=h;a->four_bit=four;a->colors=four?16u:208u;
    for(unsigned i=0;i<a->colors;i++)a->palette[i]=(u16)(((unsigned)palette[2*i]<<8)|palette[2*i+1]);
    return 1;
}
static inline unsigned avp_native_fp_edge(int64_t n,unsigned scale,unsigned base,int64_t offset,unsigned limit){
    int64_t p=n*scale; /* dimensions restricted by caller */
    p=(p>=0?(p+base-1)/base:p/(int64_t)base)+offset;
    return p<=0?0:p>=(int64_t)limit?limit:(unsigned)p;
}
/* Normal path clips to the authored 320x228 raster before nearest scaling;
 * wide path extends the same authored sprite beyond the central 4:3 region.
 * Coverage is a caller-owned byte plane; OR semantics for multiple layers. */
static inline size_t avp_native_fp_draw(AvpNativeCrySurface *s,unsigned w,unsigned h,
    const AvpNativeFpImage *a,int x,int y,int wide,u8 *coverage){
    if(!s||!s->rgb||!s->words||!s->valid||!w||!h||w>65536u||h>65536u||s->count/(size_t)w<h||!a||!a->pixels||!a->width||!a->height||a->width>320||a->height>240||a->four_bit>1||a->colors!=(a->four_bit?16u:208u))return 0;
    size_t stride=a->four_bit?(a->width+1u)/2u:a->width;
    if(a->bytes<stride*a->height)return 0;
    unsigned cw=wide?avp_host_wide_center_width(h):w;
    if(cw>w||!cw)return 0;
    int64_t left=((int64_t)w-cw)/2;
    unsigned xe[321],ye[241];
    for(unsigned i=0;i<=a->width;i++)xe[i]=avp_native_fp_edge((int64_t)x+i,cw,320,left,w);
    for(unsigned i=0;i<=a->height;i++)ye[i]=avp_native_fp_edge((int64_t)y+i,h,228,0,h);
    size_t writes=0;
    for(unsigned sy=0;sy<a->height;sy++){
        if(ye[sy]==ye[sy+1])continue;
        const u8 *row=a->pixels+(size_t)sy*stride;
        for(unsigned sx=0;sx<a->width;sx++){
            if(xe[sx]==xe[sx+1])continue;
            unsigned pi=a->four_bit?((row[sx/2u]>>((sx&1u)?0:4))&15u):row[sx];
            if(!pi||pi>=a->colors)continue;
            for(unsigned dy=ye[sy];dy<ye[sy+1];dy++)for(unsigned dx=xe[sx];dx<xe[sx+1];dx++){
                size_t at=(size_t)dy*w+dx;
                avp_native_cry_store(s,at,a->palette[pi]);
                if(coverage)coverage[at]=1;
                writes++;
            }
        }
    }
    return writes;
}
/* RGB replacement or filtered pixel: only nonzero alpha invalidates native
 * provenance, even if the visible RGB value is unchanged. */
static inline int avp_native_fp_rgb(AvpNativeCrySurface *s,size_t at,u32 rgb,unsigned alpha,u8 *coverage){
    if(!s||at>=s->count||!alpha)return 0;
    avp_native_cry_store_rgb(s,at,avp_gpu_hires_alpha_blend(avp_native_cry_get_rgb(s,at),rgb,alpha));
    if(coverage)coverage[at]=1;
    return 1;
}
#endif
