/* R742: exact RGB readback proof, independent of GL and presentation state.
 * Readback is bottom-up, expected is top-down. Alpha remains ignored. */
#ifndef AVP_GL_READBACK_R742_H
#define AVP_GL_READBACK_R742_H
#include <stddef.h>
#include <stdint.h>
#if defined(__SSE2__) && !defined(AVP_GL_READBACK_FORCE_SCALAR)
#include <emmintrin.h>
#endif
static inline int avp_gl_readback_rgb_equal_r742(const uint32_t *rb,
    const uint32_t *expected,unsigned w,unsigned h)
{
    for(unsigned j=0;j<h;j++){
        const uint32_t *a=rb+(size_t)(h-1u-j)*w;
        const uint32_t *b=expected+(size_t)j*w;
        unsigned i=0;
#if defined(__SSE2__) && !defined(AVP_GL_READBACK_FORCE_SCALAR)
        const __m128i mask=_mm_set1_epi32(0x00ffffff);
        const __m128i zero=_mm_setzero_si128();
        for(;w-i>=16u;i+=16u){
            __m128i d0=_mm_xor_si128(_mm_loadu_si128((const __m128i*)(a+i)),_mm_loadu_si128((const __m128i*)(b+i)));
            __m128i d1=_mm_xor_si128(_mm_loadu_si128((const __m128i*)(a+i+4)),_mm_loadu_si128((const __m128i*)(b+i+4)));
            __m128i d2=_mm_xor_si128(_mm_loadu_si128((const __m128i*)(a+i+8)),_mm_loadu_si128((const __m128i*)(b+i+8)));
            __m128i d3=_mm_xor_si128(_mm_loadu_si128((const __m128i*)(a+i+12)),_mm_loadu_si128((const __m128i*)(b+i+12)));
            __m128i d=_mm_and_si128(_mm_or_si128(_mm_or_si128(d0,d1),_mm_or_si128(d2,d3)),mask);
            if(_mm_movemask_epi8(_mm_cmpeq_epi32(d,zero))!=0xffff)return 0;
        }
#endif
        for(;i<w;i++)if(((a[i]^b[i])&0x00ffffffu)!=0u)return 0;
    }
    return 1;
}
#endif
