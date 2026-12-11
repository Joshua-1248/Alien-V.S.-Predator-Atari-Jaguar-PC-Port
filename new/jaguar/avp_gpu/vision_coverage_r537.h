#ifndef AVP_VISION_COVERAGE_R537_H
#define AVP_VISION_COVERAGE_R537_H
#include <stdint.h>
#include <stddef.h>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif
/* During actor/first-person painting only, the unused X byte marks an
 * untouched pixel. All participating rasterizers write XRGB (X=0) and
 * blends read only RGB channels. Never send tagged data into CLUT or VMODE.
 * The actor pass initializes the scenery mask, the OP pass accumulates it. */
static inline void avp_vision_coverage_begin(uint32_t *scene,size_t count)
{
    for(size_t i=0;i<count;i++)scene[i]|=0xff000000u;
}
static inline void avp_vision_coverage_finish(uint32_t *scene,uint32_t *background,
    uint32_t *heat,size_t count,int accumulate)
{
    for(size_t i=0;i<count;i++){
        const unsigned covered=(scene[i]>>24)!=255u;
        if(background){
            if(!accumulate)background[i]=covered;
            else if(covered)background[i]=1u;
        }
        if(heat&&covered)heat[i]=0;
        scene[i]&=0xffffffu;
    }
}
/* R594: initialize actor coverage and retag RGB for the immediately
 * following first-person pass. Production surfaces are disjoint.
 * Equivalent to finish(scene,background,NULL,count,0) then begin(scene,count). */
static inline void avp_vision_actor_finish_retag_r594(uint32_t *scene,
    uint32_t *background,size_t count)
{
    for(size_t i=0;i<count;i++){
        const uint32_t pixel=scene[i];
        background[i]=(pixel>>24)!=255u;
        scene[i]=pixel|0xff000000u;
    }
}
/* R593: disjoint production surfaces; preserve arbitrary old mask values.
 * Only accumulation needs this path; initialization stays compiler-vectorized. */
#if defined(__SSE2__)
static inline void avp_vision_accumulate_blocks_r593(uint32_t *scene,uint32_t *background,
    uint32_t *heat,size_t count)
{
    size_t i=0;
    const __m128i rgb=_mm_set1_epi32(0x00ffffff),tag=_mm_set1_epi32((int)0xff000000u);
    const __m128i one=_mm_set1_epi32(1);
    for(;count-i>=4u;i+=4u){
        const __m128i pixel=_mm_loadu_si128((const __m128i *)(const void *)(scene+i));
        const __m128i untouched=_mm_cmpeq_epi32(_mm_and_si128(pixel,tag),tag);
        const unsigned hit=15u^(unsigned)_mm_movemask_ps(_mm_castsi128_ps(untouched));
        _mm_storeu_si128((__m128i *)(void *)(scene+i),_mm_and_si128(pixel,rgb));
        if(!hit)continue;
        if(hit==15u){
            if(background)_mm_storeu_si128((__m128i *)(void *)(background+i),one);
            if(heat)_mm_storeu_si128((__m128i *)(void *)(heat+i),_mm_setzero_si128());
            continue;
        }
        if((hit&(hit-1u))==0){
            const size_t k=i+(hit==1u?0u:hit==2u?1u:hit==4u?2u:3u);
            if(background)background[k]=1u;
            if(heat)heat[k]=0u;
            continue;
        }
        if(background){
            const __m128i old=_mm_loadu_si128((const __m128i *)(const void *)(background+i));
            _mm_storeu_si128((__m128i *)(void *)(background+i),
                _mm_or_si128(_mm_and_si128(old,untouched),_mm_andnot_si128(untouched,one)));
        }
        if(heat){
            const __m128i old=_mm_loadu_si128((const __m128i *)(const void *)(heat+i));
            _mm_storeu_si128((__m128i *)(void *)(heat+i),_mm_and_si128(old,untouched));
        }
    }
    if(i<count)avp_vision_coverage_finish(scene+i,background?background+i:NULL,
        heat?heat+i:NULL,count-i,1);
}
#endif
static inline void avp_vision_coverage_finish_r593(uint32_t *scene,uint32_t *background,
    uint32_t *heat,size_t count,int accumulate)
{
#if defined(__SSE2__)
    if(background&&heat&&accumulate)
        avp_vision_accumulate_blocks_r593(scene,background,heat,count);
    else if(!background&&heat&&accumulate)
        avp_vision_accumulate_blocks_r593(scene,NULL,heat,count);
    else if(background&&!heat&&accumulate)
        avp_vision_accumulate_blocks_r593(scene,background,NULL,count);
    else
#endif
        avp_vision_coverage_finish(scene,background,heat,count,accumulate);
}
/* R592: refresh stored RGB after the retail CLUT, preserving intensity and
 * exact zero records. The production record and scene surfaces are disjoint. */
static inline void avp_vision_heat_refresh(uint32_t *heat,const uint32_t *scene,size_t count)
{
    for(size_t k=0;k<count;k++)if(heat[k])
        heat[k]=(heat[k]&0xff000000u)|(scene[k]&0x00ffffffu);
}
static inline void avp_vision_heat_refresh_r592(uint32_t *heat,const uint32_t *scene,size_t count)
{
#if defined(__SSE2__)
    size_t k=0;
    const __m128i zero=_mm_setzero_si128(),rgb=_mm_set1_epi32(0x00ffffff);
    for(;count-k>=4u;k+=4u){
        const __m128i h=_mm_loadu_si128((const __m128i *)(const void *)(heat+k));
        const __m128i empty=_mm_cmpeq_epi32(h,zero);
        if(_mm_movemask_ps(_mm_castsi128_ps(empty))==15)continue;
        const __m128i c=_mm_loadu_si128((const __m128i *)(const void *)(scene+k));
        const __m128i updated=_mm_or_si128(_mm_andnot_si128(rgb,h),_mm_and_si128(rgb,c));
        _mm_storeu_si128((__m128i *)(void *)(heat+k),_mm_andnot_si128(empty,updated));
    }
    avp_vision_heat_refresh(heat+k,scene+k,count-k);
#else
    avp_vision_heat_refresh(heat,scene,count);
#endif
}
#endif
