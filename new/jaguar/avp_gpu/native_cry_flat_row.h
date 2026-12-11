#ifndef AVP_NATIVE_CRY_FLAT_ROW_H
#define AVP_NATIVE_CRY_FLAT_ROW_H
#include "native_cry_compositor.h"
#include "jaguar/avp_gpu/host_flat_shading.h"
#include "jaguar/avp_gpu/floor_cell_sampling.h"

/* R550 staging only: point-sampled host projection. This does NOT implement
 * the original GPU's fixed-point floor geometry. Supply the exact native
 * source words separately from the legacy RGB-derived texture. A non-NULL
 * legacy cry16 alone is NOT evidence of original decoder equivalence.
 * A binding's native_words, when present, must have the same dimensions and
 * orientation as image, and must come from a verified original decode.
 * The caller owns the arrays and must serialize writes to shared validity
 * bytes (e.g. 320-pixel rows are byte-disjoint). No filter or alpha path here.
 */
typedef struct AvpNativeFlatBinding {
    const AvpGpuRgbImage *image;
    const u16 *native_words;
    unsigned rotation;
} AvpNativeFlatBinding;

/* Returns 0 for invalid span; leaves destination untouched. Missing flat
 * holes are RGB-only zero when clear_missing, or retain both planes when
 * not clearing. This matches the host policy without asserting Jaguar
 * background word provenance. Replacement art stays RGB-authoritative. */
static inline int avp_native_cry_flat_row(AvpNativeCrySurface *s,size_t first,unsigned width,
    const u8 *maze,unsigned mw,unsigned mh,unsigned ceiling,
    double wx,double wy,double dx,double dy,const AvpNativeFlatBinding bindings[256],
    const u8 shades[256],const u32 cry_rgb[65536],int clear_missing)
{
    if(!s||!maze||!bindings||!shades||!cry_rgb||first>s->count||width>s->count-first)return 0;
    for(unsigned x=0;x<width;x++,wx+=dx,wy+=dy){
        const size_t off=first+x;
        int cx,cy;
        if(!avp_gpu_floor_valid_cell(wx,wy,mw,mh,&cx,&cy)){
            if(clear_missing)avp_native_cry_store_rgb(s,off,0);
            continue;
        }
        const unsigned id=maze[((size_t)cy*mw+(unsigned)cx)*8u+(ceiling?4u:5u)];
        const AvpNativeFlatBinding *b=&bindings[id];
        const AvpGpuRgbImage *t=b->image;
        if(!t){if(clear_missing)avp_native_cry_store_rgb(s,off,0);continue;}
        if(t->width<=0||t->height<=0||!t->rgb){avp_native_cry_store_rgb(s,off,0x005a462du);continue;}
        const unsigned u=(unsigned)((wx-cx)*t->width),v=(unsigned)((wy-cy)*t->height);
        unsigned tx=u,ty=v;
        if(t->width==t->height)switch(b->rotation){
        case 1u:tx=v;ty=(unsigned)t->height-1u-u;break;
        case 2u:tx=(unsigned)t->width-1u-u;ty=(unsigned)t->height-1u-v;break;
        case 3u:tx=(unsigned)t->width-1u-v;ty=u;break;
        default:break;
        }
        if(b->native_words && !t->alpha){
            const u16 word=b->native_words[(size_t)ty*(unsigned)t->width+tx];
            const u16 shaded=(u16)((word&0xff00u)|shades[word&255u]);
            avp_native_cry_store(s,off,shaded);
        }else{
            avp_native_cry_store_rgb(s,off,avp_gpu_host_flat_sample_inbounds(t,tx,ty,shades,cry_rgb));
        }
    }
    return 1;
}
#endif
