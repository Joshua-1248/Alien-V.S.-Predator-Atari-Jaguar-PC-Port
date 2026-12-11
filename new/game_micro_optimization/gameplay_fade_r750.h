#ifndef AVP_GAMEPLAY_FADE_R750_H
#define AVP_GAMEPLAY_FADE_R750_H
#include <string.h>
#include <stdlib.h>
#if defined(__SSE2__) && defined(__x86_64__) && !defined(AVP_FADE_R752_FORCE_SCALAR)
#include <emmintrin.h>
#endif
#include "../jaguar/avp_gpu/native_cry_clut_r577.h"
/* The snapshot is immutable and separate from the destination. QCONV is
 * read live; the frame-local modifier map is derived from the Jaguar adapter.
 * No cached ROM pointers or persistent color state. */
static inline void avp_gameplay_fade_span_r750(const u32 *src,u32 *dst,size_t n,
    const u8 *q,const AvpR577Clut *map){
    for(size_t i=0;i<n;i++){
        const u16 word=avp_r577_clut_word(map,avp_micro_damage_base(src[i],q));
        u8 r,g,b;avp_jaguar_cry16_to_rgb(word,&r,&g,&b);
        dst[i]=((u32)r<<16)|((u32)g<<8)|b;
    }
}
/* R751: index the original CRY word directly into a frame-local RGB map.
 * No QCONV bytes are cached; the table depends only on the current modifier.
 * Large frames amortize the 256 KiB allocation and table construction. */
static inline u32 *avp_gameplay_fade_lut_r751(size_t n,const AvpR577Clut *map){
    if(n<262144u)return NULL;
    u32 *lut=malloc(65536u*sizeof(*lut));
    if(!lut)return NULL;
    for(unsigned i=0;i<65536u;i++){
        u8 r,g,b;
        avp_jaguar_cry16_to_rgb(avp_r577_clut_word(map,(u16)i),&r,&g,&b);
        lut[i]=((u32)r<<16)|((u32)g<<8)|b;
    }
    return lut;
}
/* R753: SSE2 changes the table construction crossover. The native
 * 320x228 gameplay snapshot now amortizes the table; small and portable
 * scalar paths retain their previous allocation cutoff. */
static inline u32 *avp_gameplay_fade_lut_r753(size_t n,const AvpR577Clut *map){
#if defined(__SSE2__) && defined(__x86_64__) && !defined(AVP_FADE_R752_FORCE_SCALAR)
    if(n>=65536u && n<262144u)n=262144u;
#endif
    return avp_gameplay_fade_lut_r751(n,map);
}
/* R752: normalize eight RGB pixels at once. Reciprocal and QCONV
 * lookups remain scalar and use the original tie order (R, G, B). */
#if defined(__SSE2__) && defined(__x86_64__) && !defined(AVP_FADE_R752_FORCE_SCALAR)
static inline __m128i avp_fade_select_r752(__m128i mask,__m128i a,__m128i b){
    return _mm_or_si128(_mm_and_si128(mask,a),_mm_andnot_si128(mask,b));
}
static inline void avp_fade_rgb8_r752(const u32 *src,u32 *dst,const u8 *q,const u32 *lut){
    const __m128i mask=_mm_set1_epi32(255);
    const __m128i a=_mm_loadu_si128((const __m128i*)src),b=_mm_loadu_si128((const __m128i*)(src+4));
    /* R754: exact RGB equality, ignoring the discarded high byte. */
    const __m128i first=_mm_shuffle_epi32(a,_MM_SHUFFLE(0,0,0,0));
    const __m128i diff=_mm_and_si128(_mm_or_si128(_mm_xor_si128(a,first),_mm_xor_si128(b,first)),_mm_set1_epi32(0x00ffffff));
    if(_mm_movemask_epi8(_mm_cmpeq_epi32(diff,_mm_setzero_si128()))==0xffff){
        const __m128i out=_mm_set1_epi32((int)lut[avp_micro_damage_base(src[0],q)]);
        _mm_storeu_si128((__m128i*)dst,out);_mm_storeu_si128((__m128i*)(dst+4),out);
        return;
    }
    const __m128i r=_mm_packs_epi32(_mm_and_si128(_mm_srli_epi32(a,16),mask),_mm_and_si128(_mm_srli_epi32(b,16),mask));
    const __m128i g=_mm_packs_epi32(_mm_and_si128(_mm_srli_epi32(a,8),mask),_mm_and_si128(_mm_srli_epi32(b,8),mask));
    const __m128i bl=_mm_packs_epi32(_mm_and_si128(a,mask),_mm_and_si128(b,mask));
    const __m128i y=_mm_max_epi16(r,_mm_max_epi16(g,bl));
    const __m128i red=_mm_cmpeq_epi16(r,y),green=_mm_andnot_si128(red,_mm_cmpeq_epi16(g,y));
    const __m128i blue=_mm_andnot_si128(_mm_or_si128(red,green),_mm_set1_epi16(-1));
    u16 ys[8],recip[8],idx[8],bank[8],flip[8];
    _mm_storeu_si128((__m128i*)ys,y);
    for(unsigned j=0;j<8;j++)recip[j]=avp_micro_qconv_recip[ys[j]];
    const __m128i scale=_mm_loadu_si128((const __m128i*)recip);
    /* x*scale >> 8 = unsigned high half of (x<<8)*scale. */
    const __m128i nr=_mm_mulhi_epu16(_mm_slli_epi16(r,8),scale);
    const __m128i ng=_mm_mulhi_epu16(_mm_slli_epi16(g,8),scale);
    const __m128i nb=_mm_mulhi_epu16(_mm_slli_epi16(bl,8),scale);
    const __m128i hi=avp_fade_select_r752(green,nb,ng),lo=avp_fade_select_r752(red,nb,nr);
    _mm_storeu_si128((__m128i*)idx,_mm_or_si128(_mm_slli_epi16(hi,8),lo));
    _mm_storeu_si128((__m128i*)bank,_mm_srli_epi16(green,15));
    _mm_storeu_si128((__m128i*)flip,_mm_and_si128(blue,_mm_set1_epi16(0xf0)));
    for(unsigned j=0;j<8;j++){
        const unsigned c=ys[j]?(q[((unsigned)bank[j]<<16)|idx[j]]^flip[j]):0;
        dst[j]=lut[(c<<8)|ys[j]];
    }
}
#endif
static inline void avp_gameplay_fade_span_r751(const u32 *src,u32 *dst,size_t n,
    const u8 *q,const AvpR577Clut *map,const u32 *lut){
    if(!lut){avp_gameplay_fade_span_r750(src,dst,n,q,map);return;}
    size_t i=0;
#if defined(__SSE2__) && defined(__x86_64__) && !defined(AVP_FADE_R752_FORCE_SCALAR)
    for(;n-i>=8;i+=8)avp_fade_rgb8_r752(src+i,dst+i,q,lut);
#endif
    for(;i<n;i++)dst[i]=lut[avp_micro_damage_base(src[i],q)];
}
static inline void avp_gameplay_fade_serial_r750(const u32 *src,u32 *dst,size_t n,
    u16 mod,const u8 *q,size_t qsize,int black){
    if(black){memset(dst,0,n*sizeof(*dst));return;}
    if(!mod||!q||qsize<131072u){memcpy(dst,src,n*sizeof(*dst));return;}
    if(n<1024u){for(size_t i=0;i<n;i++)dst[i]=avp_jaguar_rmw_xrgb8888(src[i],mod,q,qsize);return;}
    AvpR577Clut map;avp_r577_clut_init(&map,mod);
    u32 *lut=avp_gameplay_fade_lut_r753(n,&map);
    avp_gameplay_fade_span_r751(src,dst,n,q,&map,lut);
    free(lut);
}
#endif
