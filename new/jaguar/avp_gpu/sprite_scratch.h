#ifndef AVP_GPU_SPRITE_SCRATCH_H
#define AVP_GPU_SPRITE_SCRATCH_H

#include "jaguar/avp_gpu/texture_filter.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* R389: viewport-owned, reusable decode memory for filtered original AAF
 * sprites. On a decode miss, all RGB/CRY/alpha pixels are cleared to
 * preserve transparent-column and mipmap semantics. R570 may reuse one
 * complete decoded frame and mip chain after exact input validation.
 * Three replacement allocations commit atomically, so allocation failures
 * retain any previously valid workspace. */
typedef struct AvpGpuSpriteScratch {
    uint8_t *rgb;
    uint16_t *cry16;
    uint8_t *alpha;
    size_t capacity;
    /* Owned by this viewport; not shared across local-MP or map-maker copies.
     * On a cache miss, RGB/CRY/alpha are overwritten and each mip texel
     * is recomputed while allocated mip storage persists. */
    AvpFilterImage mip_chain;
    /* Exact per-row V samples for tall projected sprites. */
    double *sample_v;
    size_t sample_capacity;
    /* R570: optional last-frame cache, privately owned by this viewport.
     * Exact input snapshots avoid pointer-reuse and mutable-data aliasing. */
    uint8_t *cached_input;
    size_t cached_capacity,cached_aaf_size,cached_qconv_size;
    size_t cached_sheet_size;
    uintptr_t candidate_address;
    size_t candidate_span,candidate_sheet_size;
    unsigned candidate_mirror;
    unsigned cached_mirror;

} AvpGpuSpriteScratch;

static inline void avp_gpu_sprite_scratch_detach(AvpGpuSpriteScratch *s)
{
    memset(s,0,sizeof(*s));
}
static inline void avp_gpu_sprite_scratch_destroy(AvpGpuSpriteScratch *s)
{
    /* Inline ownership teardown keeps the scratch contract independent of
     * whether a particular standalone tool links texture_filter.c. */
    for(unsigned l=1u;l<AVP_FILTER_MIP_MAX;l++){
        free(s->mip_chain.mip[l].rgba);
        free(s->mip_chain.mip[l].cry);
    }
    free(s->rgb);free(s->cry16);free(s->alpha);
    free(s->sample_v);
    free(s->cached_input);
    avp_gpu_sprite_scratch_detach(s);
}
/* Optional cache; on OOM the raster retains its exact per-pixel formula. */
static inline double *avp_gpu_sprite_scratch_rows(AvpGpuSpriteScratch *s,
    size_t count)
{
    if(!s||!count||count>32768u)return NULL;
    if(s->sample_capacity<count){
        double *rows=(double*)malloc(count*sizeof(double));
        if(!rows)return NULL;
        free(s->sample_v);
        s->sample_v=rows;
        s->sample_capacity=count;
    }
    return s->sample_v;
}
static inline int avp_gpu_sprite_scratch_prepare(AvpGpuSpriteScratch *s,
    size_t count)
{
    if(!s || !count || count>256u*256u)return 0;
    s->cached_aaf_size=0; /* decode overwrites the cached pixels */
    if(s->capacity<count){
        uint8_t *rgb=(uint8_t*)malloc(count*3u);
        uint16_t *cry=(uint16_t*)malloc(count*sizeof(*cry));
        uint8_t *alpha=(uint8_t*)malloc(count);
        if(!rgb||!cry||!alpha){
            free(rgb);free(cry);free(alpha);return 0;
        }
        free(s->rgb);free(s->cry16);free(s->alpha);
        s->rgb=rgb;s->cry16=cry;s->alpha=alpha;s->capacity=count;
    }
    memset(s->rgb,0,count*3u);
    memset(s->cry16,0,count*sizeof(*s->cry16));
    memset(s->alpha,0,count);
    return 1;
}
/* Limit snapshot overhead; only cache sufficiently large mipmapped frames.
 * AAF bytes may alias across columns, so compare the entire relevant frame
 * span, including its offset table. QCONV consumes exactly 128 KiB. */
#define AVP_AAF_CACHE_MAX_SOURCE (512u*1024u)
#define AVP_AAF_CACHE_QCONV (128u*1024u)
/* Admission is only a performance hint; it cannot authorize a hit.
 * Do not copy input snapshots for alternating animation frames. */
static inline int avp_gpu_sprite_cache_admit(AvpGpuSpriteScratch *s,
    const uint8_t *data,size_t n,size_t sheet_size,unsigned mirror)
{
    const uintptr_t addr=(uintptr_t)data;
    const int repeat=s->candidate_address==addr&&s->candidate_span==n&&
        s->candidate_sheet_size==sheet_size&&s->candidate_mirror==mirror;
    s->candidate_address=addr;s->candidate_span=n;
    s->candidate_sheet_size=sheet_size;s->candidate_mirror=mirror;
    return n&&repeat;
}
static inline int avp_gpu_sprite_cache_hit(const AvpGpuSpriteScratch *s,
    const uint8_t *data,size_t n,size_t sheet_size,unsigned mirror,
    const uint8_t *qconv,size_t qn)
{
    qn=qconv&&qn>=AVP_AAF_CACHE_QCONV?AVP_AAF_CACHE_QCONV:0u;
    return s->cached_input&&n&&s->cached_aaf_size==n&&
        s->cached_qconv_size==qn&&s->cached_sheet_size==sheet_size&&
        s->cached_mirror==mirror&&!memcmp(s->cached_input,data,n)&&
        (!qn||!memcmp(s->cached_input+n,qconv,qn));
}
static inline void avp_gpu_sprite_cache_store(AvpGpuSpriteScratch *s,
    const uint8_t *data,size_t n,size_t sheet_size,unsigned mirror,
    const uint8_t *qconv,size_t qn)
{
    s->cached_aaf_size=0;
    if(!n||n>AVP_AAF_CACHE_MAX_SOURCE)return;
    qn=qconv&&qn>=AVP_AAF_CACHE_QCONV?AVP_AAF_CACHE_QCONV:0u;
    const AvpFilterImage *m=&s->mip_chain;
    /* Never cache an incomplete chain produced by an allocation failure. */
    if(!m->levels||m->mip[m->levels-1u].width!=1u||
       m->mip[m->levels-1u].height!=1u)return;
    for(unsigned l=1;l<m->levels;l++)
        if(!m->mip[l].rgba||(qn&&!m->mip[l].cry))return;
    if(s->cached_capacity<n+qn){
        uint8_t *p=(uint8_t*)malloc(n+qn);
        if(!p)return;
        free(s->cached_input);s->cached_input=p;s->cached_capacity=n+qn;
    }
    memcpy(s->cached_input,data,n);
    if(qn)memcpy(s->cached_input+n,qconv,qn);
    s->cached_sheet_size=sheet_size;s->cached_mirror=mirror;
    s->cached_qconv_size=qn;s->cached_aaf_size=n;
}
#endif
