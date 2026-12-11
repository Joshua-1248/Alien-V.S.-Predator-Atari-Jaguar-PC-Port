#ifndef AVP_PC_SCALE_INTEGER_R749_H
#define AVP_PC_SCALE_INTEGER_R749_H
#include <stdint.h>
#include <stddef.h>
#if defined(__SSE2__) && (defined(__i386__) || defined(__x86_64__)) && !defined(AVP_SCALE_FORCE_SCALAR_R749)
#include <emmintrin.h>
/* Exact integer horizontal expansion. All 32 bits, including alpha, are
 * copied; unaligned rows and scalar tails are supported. Independent rows. */
static inline unsigned avp_scale_integer_factor_r749(unsigned sw,unsigned dw){
    if(!sw || dw%sw) return 0;
    unsigned f=dw/sw;
    return f==2u||f==3u||f==4u||f==6u||f==8u ? f : 0;
}
static inline void avp_scale_integer_row_r749(const uint32_t *in,uint32_t *out,unsigned sw,unsigned f){
    unsigned i=0;
#define AVP_S749(v,j) _mm_shuffle_epi32((v),_MM_SHUFFLE(j,j,j,j))
#define AVP_W749(off,v) _mm_storeu_si128((__m128i *)(void *)(out+(off)),(v))
    switch(f){
    case 2:
        for(;sw-i>=4u;i+=4u,out+=8u){
            __m128i v=_mm_loadu_si128((const __m128i *)(const void *)(in+i));
            AVP_W749(0,_mm_unpacklo_epi32(v,v)); AVP_W749(4,_mm_unpackhi_epi32(v,v));
        }break;
    case 3:
        for(;sw-i>=4u;i+=4u,out+=12u){
            __m128i v=_mm_loadu_si128((const __m128i *)(const void *)(in+i));
            AVP_W749(0,_mm_shuffle_epi32(v,_MM_SHUFFLE(1,0,0,0)));
            AVP_W749(4,_mm_shuffle_epi32(v,_MM_SHUFFLE(2,2,1,1)));
            AVP_W749(8,_mm_shuffle_epi32(v,_MM_SHUFFLE(3,3,3,2)));
        }break;
    case 4:
        for(;sw-i>=4u;i+=4u,out+=16u){
            __m128i v=_mm_loadu_si128((const __m128i *)(const void *)(in+i));
            AVP_W749(0,AVP_S749(v,0)); AVP_W749(4,AVP_S749(v,1));
            AVP_W749(8,AVP_S749(v,2)); AVP_W749(12,AVP_S749(v,3));
        }break;
    case 6:
        for(;sw-i>=4u;i+=4u,out+=24u){
            __m128i v=_mm_loadu_si128((const __m128i *)(const void *)(in+i));
            AVP_W749(0,AVP_S749(v,0)); AVP_W749(4,_mm_shuffle_epi32(v,_MM_SHUFFLE(1,1,0,0))); AVP_W749(8,AVP_S749(v,1));
            AVP_W749(12,AVP_S749(v,2)); AVP_W749(16,_mm_shuffle_epi32(v,_MM_SHUFFLE(3,3,2,2))); AVP_W749(20,AVP_S749(v,3));
        }break;
    case 8:
        for(;sw-i>=4u;i+=4u,out+=32u){
            __m128i v=_mm_loadu_si128((const __m128i *)(const void *)(in+i));
            AVP_W749(0,AVP_S749(v,0)); AVP_W749(4,AVP_S749(v,0)); AVP_W749(8,AVP_S749(v,1)); AVP_W749(12,AVP_S749(v,1));
            AVP_W749(16,AVP_S749(v,2)); AVP_W749(20,AVP_S749(v,2)); AVP_W749(24,AVP_S749(v,3)); AVP_W749(28,AVP_S749(v,3));
        }break;
    }
#undef AVP_W749
#undef AVP_S749
    for(;i<sw;i++)for(unsigned j=0;j<f;j++)*out++=in[i];
}
#else
static inline unsigned avp_scale_integer_factor_r749(unsigned sw,unsigned dw){(void)sw;(void)dw;return 0;}
static inline void avp_scale_integer_row_r749(const uint32_t *in,uint32_t *out,unsigned sw,unsigned f){
    for(unsigned i=0;i<sw;i++)for(unsigned j=0;j<f;j++)*out++=in[i];
}
#endif
#endif
