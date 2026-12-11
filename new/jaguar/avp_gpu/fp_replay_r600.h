#ifndef AVP_FP_REPLAY_R600_H
#define AVP_FP_REPLAY_R600_H
#include "hires_alpha_blend.h"
#include <stddef.h>
#if defined(__SSE2__) && (defined(__x86_64__) || defined(_M_X64)) && !defined(AVP_R600_SCALAR)
#include <emmintrin.h>
/* Each lane holds one channel; the rounded numerator is <=65152.
 * floor(n/255) = (n+1+(n>>8))>>8 for this range. */
static inline __m128i avp_r600_blend_pair(__m128i fg,__m128i bg,__m128i a)
{
    const __m128i full=_mm_set1_epi16(255),one=_mm_set1_epi16(1);
    __m128i n=_mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(fg,a),
        _mm_mullo_epi16(bg,_mm_sub_epi16(full,a))),_mm_set1_epi16(127));
    return _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(n,one),_mm_srli_epi16(n,8)),8);
}
#endif
/* Called only from the existing opt-in replacement cache. The source and
 * destination are disjoint. Transparent pixels retain even their high byte. */
static inline void avp_r600_fp_replay(uint32_t *dst,const uint32_t *src,size_t w)
{
    size_t x=0;
#if defined(__SSE2__) && (defined(__x86_64__) || defined(_M_X64)) && !defined(AVP_R600_SCALAR)
    const __m128i zero=_mm_setzero_si128(),rgb=_mm_set1_epi32(0xffffff),full=_mm_set1_epi32(255);
    for(;w-x>=4;x+=4){
        const __m128i fg=_mm_loadu_si128((const __m128i *)(const void *)(src+x));
        const __m128i a=_mm_srli_epi32(fg,24),empty=_mm_cmpeq_epi32(a,zero);
        if(_mm_movemask_epi8(empty)==0xffff)continue;
        if(_mm_movemask_epi8(_mm_cmpeq_epi32(a,full))==0xffff){
            _mm_storeu_si128((__m128i *)(void *)(dst+x),_mm_and_si128(fg,rgb));continue;
        }
        const __m128i bg=_mm_loadu_si128((const __m128i *)(const void *)(dst+x));
        const __m128i al=_mm_shufflelo_epi16(_mm_shufflehi_epi16(_mm_unpacklo_epi32(a,a),0),0);
        const __m128i ah=_mm_shufflelo_epi16(_mm_shufflehi_epi16(_mm_unpackhi_epi32(a,a),0),0);
        __m128i result=_mm_and_si128(_mm_packus_epi16(
            avp_r600_blend_pair(_mm_unpacklo_epi8(fg,zero),_mm_unpacklo_epi8(bg,zero),al),
            avp_r600_blend_pair(_mm_unpackhi_epi8(fg,zero),_mm_unpackhi_epi8(bg,zero),ah)),rgb);
        result=_mm_or_si128(_mm_and_si128(empty,bg),_mm_andnot_si128(empty,result));
        _mm_storeu_si128((__m128i *)(void *)(dst+x),result);
    }
#endif
    for(;x<w;x++){
        const uint32_t p=src[x];const unsigned a=p>>24;
        if(a)dst[x]=a==255u?(p&0xffffffu):avp_gpu_hires_alpha_blend(dst[x],p&0xffffffu,a);
    }
}
#endif
