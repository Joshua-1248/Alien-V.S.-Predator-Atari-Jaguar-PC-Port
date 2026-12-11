#ifndef AVP_FLOOR_FILTER_R632_H
#define AVP_FLOOR_FILTER_R632_H
#include "floor_bilinear_r625.h"
#include <math.h>
#include <emmintrin.h>
/* Same tap locations, wrapping, 20-bit weights, per-tap rounding and
 * final average as the prepared CRY block path. Only opaque CRY blocks.
 * Coordinates must have the same representable int floor as the reference. */
static inline uint32_t avp_r632_cry_tap(const AvpFilterCryFloorBlock *b,double u,double v)
{
    const __m128d f=_mm_sub_pd(_mm_mul_pd(_mm_set_pd(v,u),_mm_set_pd((double)b->height,(double)b->width)),_mm_set1_pd(0.5));
    __m128i xy=_mm_cvttpd_epi32(f);
    const __m128d truncated=_mm_cvtepi32_pd(xy);
    const __m128i correction=_mm_shuffle_epi32(_mm_castpd_si128(_mm_cmplt_pd(f,truncated)),_MM_SHUFFLE(2,0,2,0));
    xy=_mm_add_epi32(xy,correction);
    const __m128i weights=_mm_cvttpd_epi32(_mm_add_pd(_mm_mul_pd(_mm_sub_pd(f,_mm_cvtepi32_pd(xy)),_mm_set1_pd(1024.0)),_mm_set1_pd(0.5)));
    const int x=_mm_cvtsi128_si32(xy),y=_mm_cvtsi128_si32(_mm_srli_si128(xy,4));
    unsigned ax=(unsigned)_mm_cvtsi128_si32(weights),ay=(unsigned)_mm_cvtsi128_si32(_mm_srli_si128(weights,4));
    if(ax>1024u)ax=1024u;
    if(ay>1024u)ay=1024u;
    const unsigned w=b->width,h=b->height;
    unsigned x0,y0;
    if(b->power_of_two){x0=(unsigned)x&(w-1u);y0=(unsigned)y&(h-1u);}
    else{
        if(x>=0&&(unsigned)x<w)x0=(unsigned)x;else {int k=x%(int)w;x0=(unsigned)(k<0?k+(int)w:k);}
        if(y>=0&&(unsigned)y<h)y0=(unsigned)y;else {int k=y%(int)h;y0=(unsigned)(k<0?k+(int)h:k);}
    }
    const unsigned x1=x0+1u==w?0u:x0+1u,y1=y0+1u==h?0u:y0+1u;
    const size_t a=(size_t)y0*w,d=(size_t)y1*w;
    const uint16_t t00=b->cry[a+x0],t10=b->cry[a+x1],t01=b->cry[d+x0],t11=b->cry[d+x1];
    const uint32_t c00=b->cry_rgb[(t00&0xff00u)|b->shade_lut[t00&255u]],c10=b->cry_rgb[(t10&0xff00u)|b->shade_lut[t10&255u]],c01=b->cry_rgb[(t01&0xff00u)|b->shade_lut[t01&255u]],c11=b->cry_rgb[(t11&0xff00u)|b->shade_lut[t11&255u]];
    const unsigned w00=(1024u-ax)*(1024u-ay),w10=ax*(1024u-ay),w01=(1024u-ax)*ay,w11=ax*ay;
    uint64_t rb=(UINT64_C(524288)<<32u)|UINT64_C(524288);
    unsigned g=524288u;
    g+=avp_r625_flat_rgb_pair(c00,w00,&rb);g+=avp_r625_flat_rgb_pair(c10,w10,&rb);
    g+=avp_r625_flat_rgb_pair(c01,w01,&rb);g+=avp_r625_flat_rgb_pair(c11,w11,&rb);
    return (uint32_t)((rb>>36u)&0xff0000u)|((g>>20u)<<8u)|(uint32_t)((rb>>20u)&255u);
}
static inline uint32_t avp_r632_floor_filter(const AvpFilterCryFloorBlock *b,double u,double v)
{
    const unsigned taps=b->taps;
    if(taps<=1u)return avp_r632_cry_tap(b,u,v);
    unsigned rr=0,gg=0,bb=0;
    for(unsigned i=0;i<taps;i++){
        const uint32_t c=avp_r632_cry_tap(b,u+b->u_offset[i],v+b->v_offset[i]);
        rr+=c>>16u;gg+=(c>>8u)&255u;bb+=c&255u;
    }
    return (((rr+taps/2u)/taps)<<16u)|(((gg+taps/2u)/taps)<<8u)|((bb+taps/2u)/taps);
}
#endif
