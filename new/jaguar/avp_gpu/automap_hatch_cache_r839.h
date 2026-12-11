#ifndef AVP_AUTOMAP_HATCH_CACHE_R839_H
#define AVP_AUTOMAP_HATCH_CACHE_R839_H
#include "jaguar/avp_gpu/state.h"
#include <string.h>
/* Hatch completion is an explored-map topology operation, not a screen
 * raster. Exact content keys avoid a flood scan for every presentation
 * frame (including camera rotation). Four entries support split screen.
 * No pointer identity or hash collision can make an old result look valid. */
typedef struct AvpMapHatchEntryR839 {
    u16 w,h;
    u8 bits[AVP_AUTOMAP_RASTER_BYTES],seen[64u*64u],maze[64u*64u*8u],completed[64u*64u];
} AvpMapHatchEntryR839;
typedef struct AvpMapHatchCacheR839 {
    AvpMapHatchEntryR839 entry[4];
    unsigned next;
} AvpMapHatchCacheR839;
/* 1 = exact reuse, 0 = rebuilt (or invalid input, original zero mask). */
static inline int avp_map_hatch_cached_r839(AvpMapHatchCacheR839 *c,const AvpAvpGpuState *s,
    const u8 *maze,u16 w,u16 h,u8 completed[64u*64u]){
    if(!completed)return 0;
    if(!c||!s||!maze||!w||!h||w>64u||h>64u){avp_gpu_automap_hatch_completion(s,maze,w,h,completed);return 0;}
    const size_t n=(size_t)w*h*8u;
    for(unsigned i=0;i<4;i++){
        const AvpMapHatchEntryR839 *e=&c->entry[i];
        if(e->w==w&&e->h==h&&!memcmp(e->bits,s->automap_bits,sizeof e->bits)&&
           !memcmp(e->seen,s->automap_seen,sizeof e->seen)&&!memcmp(e->maze,maze,n)){
            memcpy(completed,e->completed,sizeof e->completed);return 1;
        }
    }
    AvpMapHatchEntryR839 *e=&c->entry[c->next++&3u];
    e->w=w;e->h=h;memcpy(e->bits,s->automap_bits,sizeof e->bits);
    memcpy(e->seen,s->automap_seen,sizeof e->seen);memcpy(e->maze,maze,n);
    avp_gpu_automap_hatch_completion(s,maze,w,h,e->completed);
    memcpy(completed,e->completed,sizeof e->completed);return 0;
}
#endif
