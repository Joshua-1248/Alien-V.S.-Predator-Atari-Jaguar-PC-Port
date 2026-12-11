#ifndef AVP_MICRO_VIGNETTE_FAST_H
#define AVP_MICRO_VIGNETTE_FAST_H
#include <stdint.h>
#if defined(__linux__) && defined(__SSE2__) && defined(__x86_64__)
#include <emmintrin.h>
/* Call only for cached nonzero-opacity spans. For n=0..25550,
 * floor(n/100) == floor(n*5243/524288). All products fit unsigned 16 bits
 * before division (and after multiplication by RGB coefficients).
 * Unlike scanlines, the original vignette clears alpha for affected pixels. */
static inline unsigned avp_micro_vignette_span(uint32_t *out,const uint8_t *mask,
    unsigned begin,unsigned end,unsigned strength)
{
    const __m128i zero=_mm_setzero_si128(),s=_mm_set1_epi16((short)strength),
        round=_mm_set1_epi16(50),divisor=_mm_set1_epi16(5243),full=_mm_set1_epi16(256),
        rgb=_mm_set1_epi32(0x00ffffff);
    unsigned col=begin;
    for(;end-col>=8u;col+=8u){
        __m128i m=_mm_loadl_epi64((const __m128i *)(const void *)(mask+col));
        __m128i n=_mm_add_epi16(_mm_mullo_epi16(_mm_unpacklo_epi8(m,zero),s),round);
        __m128i b=_mm_sub_epi16(full,_mm_srli_epi16(_mm_mulhi_epu16(n,divisor),3));
        __m128i lo=_mm_unpacklo_epi16(b,b),hi=_mm_unpackhi_epi16(b,b);
        __m128i p=_mm_loadu_si128((const __m128i *)(const void *)(out+col));
        __m128i q=_mm_loadu_si128((const __m128i *)(const void *)(out+col+4u));
#define AVP_VIGNETTE_PAIR(p,c) _mm_srli_epi16(_mm_mullo_epi16(p,c),8)
        __m128i a=AVP_VIGNETTE_PAIR(_mm_unpacklo_epi8(p,zero),_mm_unpacklo_epi32(lo,lo));
        __m128i d=AVP_VIGNETTE_PAIR(_mm_unpackhi_epi8(p,zero),_mm_unpackhi_epi32(lo,lo));
        __m128i e=AVP_VIGNETTE_PAIR(_mm_unpacklo_epi8(q,zero),_mm_unpacklo_epi32(hi,hi));
        __m128i f=AVP_VIGNETTE_PAIR(_mm_unpackhi_epi8(q,zero),_mm_unpackhi_epi32(hi,hi));
#undef AVP_VIGNETTE_PAIR
        _mm_storeu_si128((__m128i *)(void *)(out+col),_mm_and_si128(_mm_packus_epi16(a,d),rgb));
        _mm_storeu_si128((__m128i *)(void *)(out+col+4u),_mm_and_si128(_mm_packus_epi16(e,f),rgb));
    }
    return col;
}
#endif
#endif
