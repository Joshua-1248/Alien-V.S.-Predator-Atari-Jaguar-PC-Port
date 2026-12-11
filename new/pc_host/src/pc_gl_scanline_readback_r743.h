#ifndef AVP_GL_SCANLINE_READBACK_R743_H
#define AVP_GL_SCANLINE_READBACK_R743_H
#include "../include/pc/pc_scanlines.h"
#include "pc_gl_readback_r742.h"
/* Exact RGB proof with periodic scanline coefficients, no frame mutation.
 * Caller supplies tightly packed bottom-up readback and top-down reference. */
static inline int avp_gl_readback_scanline_equal_r743(const uint32_t *rb,
    const uint32_t *expected,unsigned w,unsigned h,const AvpPcScanlines *s)
{
    if(!avp_scanline_active(s))return avp_gl_readback_rgb_equal_r742(rb,expected,w,h);
    if((size_t)w*h<4096u){
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)
            if(((rb[(size_t)(h-1u-y)*w+x]^avp_scanline_darken(expected[(size_t)y*w+x],avp_scanline_weight(s,x,y)))&0xffffffu)!=0)return 0;
        return 1;
    }
    const unsigned period=s->thickness+s->spacing;
    const unsigned rows=(s->style==AVP_SCAN_VERTICAL||s->style==AVP_SCAN_VERTICAL_SOFT)?1u:period;
    unsigned weights[32][32];
#if defined(__SSE2__) && !defined(AVP_GL_READBACK_FORCE_SCALAR)
    struct { __m128i lo,hi; } coeff[32][32];
    unsigned blocks=period;
    if(period%4u==0u)blocks/=4u;else if(period%2u==0u)blocks/=2u;
    const unsigned cycle=blocks*4u;
    const __m128i zero=_mm_setzero_si128(),mask=_mm_set1_epi32(0xffffff);
#endif
    for(unsigned y=0;y<rows;y++){
        for(unsigned x=0;x<period;x++)weights[y][x]=avp_scanline_weight(s,x,y);
#if defined(__SSE2__) && !defined(AVP_GL_READBACK_FORCE_SCALAR)
        for(unsigned j=0;j<blocks;j++){
            unsigned x=j*4u;
            short a=(short)weights[y][x%period],b=(short)weights[y][(x+1u)%period],c=(short)weights[y][(x+2u)%period],d=(short)weights[y][(x+3u)%period];
            coeff[y][j].lo=_mm_set_epi16(256,b,b,b,256,a,a,a);
            coeff[y][j].hi=_mm_set_epi16(256,d,d,d,256,c,c,c);
        }
#endif
    }
    unsigned yp=0;
    for(unsigned y=0;y<h;y++){
        const uint32_t *a=rb+(size_t)(h-1u-y)*w,*b=expected+(size_t)y*w;
        unsigned x=0,xp=0;
#if defined(__SSE2__) && !defined(AVP_GL_READBACK_FORCE_SCALAR)
        for(;w-x>=cycle;x+=cycle)for(unsigned j=0;j<blocks;j++){
            unsigned i=x+4u*j;
            __m128i v=_mm_loadu_si128((const __m128i*)(const void*)(b+i));
            __m128i lo=_mm_mullo_epi16(_mm_unpacklo_epi8(v,zero),coeff[yp][j].lo);
            __m128i hi=_mm_mullo_epi16(_mm_unpackhi_epi8(v,zero),coeff[yp][j].hi);
            __m128i out=_mm_packus_epi16(_mm_srli_epi16(lo,8),_mm_srli_epi16(hi,8));
            __m128i delta=_mm_and_si128(_mm_xor_si128(out,_mm_loadu_si128((const __m128i*)(const void*)(a+i))),mask);
            if(_mm_movemask_epi8(_mm_cmpeq_epi32(delta,zero))!=0xffff)return 0;
        }
#endif
        for(;x<w;x++){
            if(((a[x]^avp_scanline_darken(b[x],weights[yp][xp]))&0xffffffu)!=0)return 0;
            if(++xp==period)xp=0;
        }
        if(++yp==rows)yp=0;
    }
    return 1;
}
#endif
