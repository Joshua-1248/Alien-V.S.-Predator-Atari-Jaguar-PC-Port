#ifndef AVP_HUD_COVERAGE_R541_H
#define AVP_HUD_COVERAGE_R541_H
#include <stdint.h>
#include <stddef.h>
#include "vision_coverage_r537.h"
#if defined(__SSE2__)
#include <emmintrin.h>
#endif
/* HUD mask writers store 1. Live heat records always have a nonzero high
 * byte, so reuse the heat surface as the HUD mask without another allocation.
 * Never expose the sentinel to the thermal palette compositor. */
static inline void avp_hud_coverage_resolve(uint32_t *heat,uint32_t *background,size_t count)
{
    if(!heat)return;
    for(size_t i=0;i<count;i++)if(heat[i]==1u){
        heat[i]=0;
        if(background)background[i]=1u;
    }
}
/* R591: the HUD heat sentinel is exactly 1, not any nonzero record.
 * Use the compiler target's existing SSE2 support, never require it on
 * other targets. Production heat and background surfaces are disjoint.
 * Skip stores for blocks without HUD coverage, including live heat records. */
static inline void avp_hud_coverage_resolve_r591(uint32_t *heat,uint32_t *background,size_t count)
{
#if defined(__SSE2__)
    if(!heat)return;
    size_t i=0;
    const __m128i one=_mm_set1_epi32(1);
    for(;count-i>=4u;i+=4u){
        const __m128i h=_mm_loadu_si128((const __m128i *)(const void *)(heat+i));
        const __m128i hit=_mm_cmpeq_epi32(h,one);
        const unsigned bits=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(hit));
        if(!bits)continue;
        if(background && !(bits&(bits-1u))){
            const unsigned lane=bits==1u?0u:bits==2u?1u:bits==4u?2u:3u;
            heat[i+lane]=0;
            background[i+lane]=1u;
            continue;
        }
        _mm_storeu_si128((__m128i *)(void *)(heat+i),_mm_andnot_si128(hit,h));
        if(background){
            const __m128i b=_mm_loadu_si128((const __m128i *)(const void *)(background+i));
            _mm_storeu_si128((__m128i *)(void *)(background+i),
                _mm_or_si128(_mm_andnot_si128(hit,b),_mm_and_si128(hit,one)));
        }
    }
    avp_hud_coverage_resolve(heat+i,background?background+i:NULL,count-i);
#else
    avp_hud_coverage_resolve(heat,background,count);
#endif
}
/* The native HUD uses XRGB writes, including CRY conversion. Tag the
 * backdrop rather than comparing RGB; preserve the actual mask pitch. */
static inline void avp_hud_coverage_native_finish(uint32_t *scene,uint32_t *mask,unsigned stride)
{
    for(unsigned y=0;y<228u;y++)for(unsigned x=0;x<320u;x++){
        const size_t i=(size_t)y*320u+x;
        if((scene[i]>>24)!=255u)mask[(size_t)y*stride+x]=1u;
        scene[i]&=0xffffffu;
    }
}
#endif
