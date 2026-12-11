#ifndef AVP_FP_REPLACEMENT_CACHE_R564_H
#define AVP_FP_REPLACEMENT_CACHE_R564_H
#include "jaguar/avp_gpu/texture_filter.h"
#include "jaguar/avp_gpu/hires_alpha_blend.h"
#include <stdlib.h>
#include "fp_replay_r600.h"
/* Owned by immutable replacement sprite pack. Two slots; admit only repeated
 * projections. Store straight RGB and alpha, never the background. */
typedef struct AvpFpReplacementKey {
    const AvpGpuRgbImage *image;
    unsigned width,height,cw,mode;
    int sw,sh,nx,ny,x0,x1,y0,y1;
} AvpFpReplacementKey;
typedef struct AvpFpReplacementEntry {
    AvpFpReplacementKey key;
    uint32_t *samples;
    size_t capacity;
    int seen,ready;
} AvpFpReplacementEntry;
typedef struct AvpFpReplacementCache {
    AvpFpReplacementEntry slots[2];
    unsigned recent;
} AvpFpReplacementCache;
static inline void avp_fp_replacement_cache_destroy(AvpFpReplacementCache *c)
{
    if(c){free(c->slots[0].samples);free(c->slots[1].samples);free(c);}
}
static inline int avp_fp_replacement_key_equal(const AvpFpReplacementKey *a,const AvpFpReplacementKey *b)
{
    return a->image==b->image&&a->width==b->width&&a->height==b->height&&a->cw==b->cw&&a->mode==b->mode&&
        a->sw==b->sw&&a->sh==b->sh&&a->nx==b->nx&&a->ny==b->ny&&a->x0==b->x0&&a->x1==b->x1&&a->y0==b->y0&&a->y1==b->y1;
}
static inline int avp_fp_replacement_cached_draw(AvpFpReplacementCache *c,const AvpFpReplacementKey *k,
    uint32_t *pixels,AvpFilterPlan plan,const uint32_t *cry_rgb)
{
    if(!c||!k||!pixels||!k->image||k->image->cry16||k->x0<0||k->y0<0||k->x1<=k->x0||k->y1<=k->y0||
       (unsigned)k->x1>k->width||(unsigned)k->y1>k->height)return 0;
    const size_t w=(size_t)(k->x1-k->x0),h=(size_t)(k->y1-k->y0);
    /* 4 MiB per slot. Oversized footprints use the established sampler. */
    if(w>1048576u/h)return 0;
    const size_t count=w*h;
    unsigned i;
    for(i=0;i<2;i++)if(c->slots[i].seen&&avp_fp_replacement_key_equal(&c->slots[i].key,k))break;
    if(i==2){i=c->slots[0].seen?(c->slots[1].seen?(c->recent^1u):1u):0u;
        c->slots[i].key=*k;c->slots[i].seen=1;c->slots[i].ready=0;c->recent=i;return 0;}
    c->recent=i;
    AvpFpReplacementEntry *e=&c->slots[i];
    if(!e->ready){
        if(e->capacity<count){uint32_t *p=(uint32_t*)realloc(e->samples,count*sizeof(*p));if(!p)return 0;e->samples=p;e->capacity=count;}
        const double left=((double)k->width-(double)k->cw)*0.5;
        const double sx=(double)k->cw/320.0,sy=(double)k->height/228.0;
        for(int y=k->y0;y<k->y1;y++){
            const double v=(((double)y+0.5)/sy-k->ny)/k->sh;
            for(int x=k->x0;x<k->x1;x++){
                const double u=(((double)x+0.5-left)/sx-k->nx)/k->sw;
                unsigned a=0;
                uint32_t rgb=avp_filter_sample_prepared(k->image,NULL,u,v,plan,0,0,cry_rgb,&a);
                e->samples[(size_t)(y-k->y0)*w+(size_t)(x-k->x0)]=(rgb&0xffffffu)|(a<<24);
            }
        }
        e->ready=1;
    }
    for(size_t y=0;y<h;y++){
        uint32_t *dst=pixels+(y+(size_t)k->y0)*k->width+(size_t)k->x0;
        const uint32_t *src=e->samples+y*w;
        avp_r600_fp_replay(dst,src,w);
    }
    return 1;
}
#endif
