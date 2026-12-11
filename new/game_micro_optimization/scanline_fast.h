#ifndef AVP_MICRO_SCANLINE_FAST_H
#define AVP_MICRO_SCANLINE_FAST_H
#include "../pc_host/include/pc/pc_scanlines.h"
/* SSE2 is part of the x86-64 ABI. Other targets retain the scalar renderer.
 * All coefficients are exact integers in [0,256]; unsigned 16-bit products
 * fit without overflow. Alpha is copied verbatim, including transparent RGB. */
#if defined(__SSE2__) && (defined(__x86_64__) || defined(_M_X64))
#include <emmintrin.h>
static inline void avp_micro_scanline_apply_small(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height)
{
    if(!avp_scanline_active(s)||!pixels||!width||!height||pitch<width||
       (size_t)height>SIZE_MAX/sizeof(*pixels)/pitch)return;
    if(s->style==AVP_SCAN_HORIZONTAL||s->style==AVP_SCAN_HORIZONTAL_SOFT||width<4u){
        avp_scanline_apply(s,pixels,pitch,width,height);return;
    }
    const unsigned period=s->thickness+s->spacing;
    unsigned weights[32][32];
    __m128i pair[32][32];
    unsigned next[32];
    /* Every output row/column repeats within this period. Prepare a pair
     * of pixel coefficients for every phase. Reuse them across the frame. */
    for(unsigned x=0;x<period;x++)next[x]=(x+4u)%period;
    for(unsigned y=0;y<period;y++){
        for(unsigned x=0;x<period;x++)weights[y][x]=avp_scanline_weight(s,x,y);
        for(unsigned x=0;x<period;x++){
            short a=(short)weights[y][x],b=(short)weights[y][(x+1u)%period];
            pair[y][x]=_mm_set_epi16(256,b,b,b,256,a,a,a);
        }
    }
    const __m128i zero=_mm_setzero_si128();
    unsigned yp=0;
    for(unsigned y=0;y<height;y++){
        uint32_t *row=pixels+(size_t)y*pitch;
        const __m128i *p=pair[yp];
        const unsigned *w=weights[yp];
        unsigned xp=0,x=0;
        for(;x<=width-4u;x+=4u){
            __m128i v=_mm_loadu_si128((const __m128i*)(const void*)(row+x));
            __m128i lo=_mm_mullo_epi16(_mm_unpacklo_epi8(v,zero),p[xp]);
            unsigned hi=xp+2u;if(hi>=period)hi-=period;
            __m128i up=_mm_mullo_epi16(_mm_unpackhi_epi8(v,zero),p[hi]);
            __m128i out=_mm_packus_epi16(_mm_srli_epi16(lo,8),_mm_srli_epi16(up,8));
            _mm_storeu_si128((__m128i*)(void*)(row+x),out);
            xp=next[xp];
        }
        for(;x<width;x++){
            row[x]=avp_scanline_darken(row[x],w[xp]);
            if(++xp==period)xp=0;
        }
        if(++yp==period)yp=0;
    }
}

static inline void avp_micro_scanline_apply_cycle_rows_r614(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height,int sparse,unsigned first,unsigned last)
{
    if(!avp_scanline_active(s)||!pixels||!width||!height||pitch<width||
       (size_t)height>SIZE_MAX/sizeof(*pixels)/pitch)return;
    if(first>last||last>height)return;
    if(width<4u){
        for(unsigned y=first;y<last;y++)for(unsigned x=0;x<width;x++)
            pixels[(size_t)y*pitch+x]=avp_scanline_darken(pixels[(size_t)y*pitch+x],avp_scanline_weight(s,x,y));
        return;
    }
    const unsigned period=s->thickness+s->spacing;
    const __m128i zero=_mm_setzero_si128();
    /* A whole SIMD cycle ends at the original phase. Build both coefficient
     * vectors in traversal order so no phase arithmetic is needed per block. */
    unsigned blocks=period;
    if(period%4u==0u)blocks/=4u;else if(period%2u==0u)blocks/=2u;
    const unsigned cycle=blocks*4u;
    unsigned weights[32][32];
    struct {__m128i lo,hi;} coeff[32][32];
    unsigned active[32][32],used[32]={0};
    const int horizontal=s->style==AVP_SCAN_HORIZONTAL||s->style==AVP_SCAN_HORIZONTAL_SOFT;
    const unsigned rows=(s->style==AVP_SCAN_VERTICAL||s->style==AVP_SCAN_VERTICAL_SOFT)?1u:period;
    for(unsigned y=0;y<rows;y++){
        if(horizontal){
            short a=(short)avp_scanline_weight(s,0,y);
            weights[y][0]=(unsigned)a;
            coeff[y][0].lo=_mm_set_epi16(256,a,a,a,256,a,a,a);
            continue;
        }
        for(unsigned x=0;x<period;x++)weights[y][x]=avp_scanline_weight(s,x,y);
        for(unsigned j=0;j<blocks;j++){
            unsigned x=j*4u;
            short a=(short)weights[y][x%period],b=(short)weights[y][(x+1u)%period];
            short c=(short)weights[y][(x+2u)%period],d=(short)weights[y][(x+3u)%period];
            coeff[y][j].lo=_mm_set_epi16(256,b,b,b,256,a,a,a);
            coeff[y][j].hi=_mm_set_epi16(256,d,d,d,256,c,c,c);
            if(sparse&&(a!=256||b!=256||c!=256||d!=256))active[y][used[y]++]=j;
        }
    }
    unsigned yp=first%rows;
    for(unsigned y=first;y<last;y++){
        uint32_t *row=pixels+(size_t)y*pitch;
        const unsigned *w=weights[yp];
        unsigned x=0;
        if(horizontal){
            if(w[0]!=256u){
                const __m128i c=coeff[yp][0].lo;
                for(;x<=width-4u;x+=4u){
                    __m128i v=_mm_loadu_si128((const __m128i*)(const void*)(row+x));
                    __m128i lo=_mm_mullo_epi16(_mm_unpacklo_epi8(v,zero),c);
                    __m128i hi=_mm_mullo_epi16(_mm_unpackhi_epi8(v,zero),c);
                    _mm_storeu_si128((__m128i*)(void*)(row+x),_mm_packus_epi16(_mm_srli_epi16(lo,8),_mm_srli_epi16(hi,8)));
                }
                for(;x<width;x++)row[x]=avp_scanline_darken(row[x],w[0]);
            }
        }else{
            /* R596: skip identity blocks only for sparse cycles. All other
             * cycles retain the established contiguous vector traversal. */
            if(sparse && used[yp]*2u<=blocks){
                for(;width-x>=cycle;x+=cycle){
                    for(unsigned k=0;k<used[yp];k++){
                        const unsigned j=active[yp][k];uint32_t *p=row+x+j*4u;
                        __m128i v=_mm_loadu_si128((const __m128i*)(const void*)p);
                        __m128i lo=_mm_mullo_epi16(_mm_unpacklo_epi8(v,zero),coeff[yp][j].lo);
                        __m128i hi=_mm_mullo_epi16(_mm_unpackhi_epi8(v,zero),coeff[yp][j].hi);
                        _mm_storeu_si128((__m128i*)(void*)p,_mm_packus_epi16(_mm_srli_epi16(lo,8),_mm_srli_epi16(hi,8)));
                    }
                }
            }else for(;width-x>=cycle;x+=cycle){
                for(unsigned j=0;j<blocks;j++){
                    uint32_t *p=row+x+j*4u;
                    __m128i v=_mm_loadu_si128((const __m128i*)(const void*)p);
                    __m128i lo=_mm_mullo_epi16(_mm_unpacklo_epi8(v,zero),coeff[yp][j].lo);
                    __m128i hi=_mm_mullo_epi16(_mm_unpackhi_epi8(v,zero),coeff[yp][j].hi);
                    _mm_storeu_si128((__m128i*)(void*)p,_mm_packus_epi16(_mm_srli_epi16(lo,8),_mm_srli_epi16(hi,8)));
                }
            }
            unsigned xp=0;
            for(;x<width;x++){
                row[x]=avp_scanline_darken(row[x],w[xp]);
                if(++xp==period)xp=0;
            }
        }
        if(++yp==rows)yp=0;
    }
}
static inline void avp_micro_scanline_apply_cycle_impl(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height,int sparse)
{ avp_micro_scanline_apply_cycle_rows_r614(s,pixels,pitch,width,height,sparse,0,height); }
static inline void avp_micro_scanline_apply_cycle(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height)
{ avp_micro_scanline_apply_cycle_impl(s,pixels,pitch,width,height,0); }
static inline void avp_micro_scanline_apply_sparse_r596(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height)
{ avp_micro_scanline_apply_cycle_impl(s,pixels,pitch,width,height,1); }
/* Keep the established low-resolution path; the new cycle is measured on
 * high-resolution presentation, where the setup cost is amortized. */
static inline void avp_micro_scanline_apply(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height)
{
    if(width>=1280u&&height>=720u){
        if(s && s->style>=AVP_SCAN_VERTICAL && s->thickness<=s->spacing/2u)
            avp_micro_scanline_apply_sparse_r596(s,pixels,pitch,width,height);
        else avp_micro_scanline_apply_cycle(s,pixels,pitch,width,height);
    }
    else avp_micro_scanline_apply_small(s,pixels,pitch,width,height);
}
#else
#define avp_micro_scanline_apply_cycle avp_scanline_apply
#define avp_micro_scanline_apply_sparse_r596 avp_scanline_apply
#define avp_micro_scanline_apply avp_scanline_apply
#endif
#if defined(__linux__) && defined(__SSE2__) && defined(__x86_64__)
void avp_micro_scanline_parallel_r614(const AvpPcScanlines *s,uint32_t *pixels,
    unsigned pitch,unsigned width,unsigned height);
#endif
#endif
