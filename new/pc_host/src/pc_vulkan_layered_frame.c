/* RE47/R358: binary-alpha source visibility, exact original MAZE2 layer order.
 * This SDK-independent host code NEVER constructs or uploads a Software
 * framebuffer: AVFL records contain only slot/source-x/source-y/CRY shade. */
#include "pc/pc_vulkan_layered_frame.h"
#include "pc_gl_bilinear_r785.h"
#include <limits.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <pthread.h>
#endif

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0]|((uint32_t)p[1]<<8u)|
           ((uint32_t)p[2]<<16u)|((uint32_t)p[3]<<24u);
}
static void put32(uint8_t *p,uint32_t v)
{
    for(unsigned i=0;i<4u;i++)p[i]=(uint8_t)(v>>(i*8u));
}
static const uint8_t *pixel_at(const AvpVkFlatProjection *p,uint32_t width,
                               uint32_t x,uint32_t y)
{
    return p->data+AVP_VK_FLAT_HEADER_BYTES+((size_t)y*width+x)*16u;
}
static int source_ref(const AvpVkLayeredFrame *f,uint32_t slot,
                      uint32_t sx,uint32_t sy,int32_t shade,
                      uint32_t *rgb,uint8_t *alpha)
{
    const AvpVkWallPixelSource *src;
    uint32_t raw;
    if(slot>=AVP_WORLD_SCENE_IMAGE_SLOTS || !rgb || !alpha ||
       shade< -255 || shade>255)return 0;
    src=&f->pixels[slot];
    if(!src->words||sx>=src->width||sy>=src->height)return 0;
    raw=src->words[(size_t)sy*src->width+sx];
    if(src->encoding==AVP_WORLD_IMAGE_CRY16_ALPHA8){
        int brightness=(int)(raw&255u)+shade;
        if(!f->cry_lut)return 0;
        if(brightness<0)brightness=0;
        if(brightness>255)brightness=255;
        *rgb=f->cry_lut[(raw&0xff00u)|(uint32_t)brightness]&0xffffffu;
        *alpha=(uint8_t)((raw>>16u)&255u);
    }else if(src->encoding==AVP_WORLD_IMAGE_RGB8_ALPHA8){
        /* Matches original host replacement wall+flat path: no CRY shade. */
        *rgb=raw&0xffffffu;
        *alpha=(uint8_t)(raw>>24u);
    }else return 0;
    return 1;
}
static int read_ref(const AvpVkLayeredFrame *f,const uint8_t *p,
                    uint32_t *rgb,uint8_t *alpha)
{
    uint32_t slot=get32(p);
    if(slot==AVP_VK_FLAT_NO_IMAGE){*rgb=0u;*alpha=0u;return 1;}
    return source_ref(f,slot,get32(p+4u),get32(p+8u),
                      (int32_t)get32(p+12u),rgb,alpha);
}
/* R379: The geometry resolver chooses source coordinates and verifies binary
 * coverage, but never consumes RGB. Avoid a CRY lookup and shade arithmetic
 * per candidate texel. The independent Software-world oracle still calls
 * read_ref() and performs the FULL original CRY/RGB color conversion. */
static int source_alpha_only(const AvpVkLayeredFrame *f,uint32_t slot,
                             uint32_t sx,uint32_t sy,int32_t shade,
                             uint8_t *alpha)
{
    const AvpVkWallPixelSource *src;
    uint32_t raw;
    if(!f||!alpha||slot>=AVP_WORLD_SCENE_IMAGE_SLOTS||
       shade< -255||shade>255)return 0;
    src=&f->pixels[slot];
    if(!src->words||sx>=src->width||sy>=src->height)return 0;
    raw=src->words[(size_t)sy*src->width+sx];
    if(src->encoding==AVP_WORLD_IMAGE_CRY16_ALPHA8){
        if(!f->cry_lut)return 0;
        *alpha=(uint8_t)((raw>>16u)&255u);
    }else if(src->encoding==AVP_WORLD_IMAGE_RGB8_ALPHA8){
        *alpha=(uint8_t)(raw>>24u);
    }else return 0;
    return 1;
}
static int replay_pixel(const AvpVkLayeredFrame *f,uint32_t x,uint32_t y,
                        AvpVkFlatTexel *out,uint32_t *masked,uint32_t *covered)
{
    const uint8_t *base=pixel_at(&f->flats,f->layers.width,x,y);
    AvpVkFlatTexel ref={get32(base),get32(base+4u),get32(base+8u),
                         (int32_t)get32(base+12u)};
    uint32_t rgb=0u;uint8_t alpha=0u;
    if(!read_ref(f,base,&rgb,&alpha))return 0;
    if(alpha!=0u&&alpha!=255u)return 0;
    if(alpha==0u){
        if(ref.slot!=AVP_VK_FLAT_NO_IMAGE && masked)(*masked)++;
        ref=(AvpVkFlatTexel){AVP_VK_FLAT_NO_IMAGE,0u,0u,0};
    }
    /* Source order is FAR -> NEAR, including portals with no final wall. */
    for(uint32_t i=f->layers.column_start[x];
        i<f->layers.column_start[x+1u];i++){
        const AvpVkWallLayerSpan *span=&f->layers.spans[i];
        if(y<span->top||y>=span->bottom)continue;
        uint32_t sy=f->layers.rows[span->row_offset+y-span->top];
        if(!source_ref(f,span->source_slot,span->source_x,sy,
                       span->cry_shade,&rgb,&alpha))return 0;
        if(alpha!=0u && alpha!=255u)return 0;
        if(alpha==0u){if(masked)(*masked)++;continue;}
        ref=(AvpVkFlatTexel){span->source_slot,span->source_x,sy,span->cry_shade};
        if(covered)(*covered)++;
    }
    *out=ref;
    return 1;
}
/* R376: each pixel's original flat + far-to-near wall/portal replay is
 * independent once the scene tapes and packed source texels are complete.
 * Split only the already captured, immutable scene across row bands. Each
 * worker owns disjoint geometry bytes and local counters/bounds: no races,
 * no changes to the Jaguar Software renderer or visibility algorithm. */
typedef struct AvpLayerResolveBand {
    AvpVkLayeredFrame *frame;
    uint32_t y0,y1;
    uint32_t masked,covered,active;
    uint8_t visible[AVP_WORLD_SCENE_IMAGE_SLOTS];
    AvpVkSourceBounds bounds[AVP_WORLD_SCENE_IMAGE_SLOTS];
    int ok;
    int legacy_replay; /* R378 developer differential oracle */
} AvpLayerResolveBand;
static void avp_layer_resolve_rows_legacy(AvpLayerResolveBand *job)
{
    AvpVkLayeredFrame *f=job->frame;
    job->ok=0;
    for(uint32_t y=job->y0;y<job->y1;y++){
        for(uint32_t x=0u;x<f->layers.width;x++){
            AvpVkFlatTexel ref;
            uint8_t *p=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES+
                           ((size_t)y*f->layers.width+x)*16u;
            if(!replay_pixel(f,x,y,&ref,&job->masked,&job->covered))return;
            put32(p,ref.slot);put32(p+4u,ref.source_x);
            put32(p+8u,ref.source_y);put32(p+12u,(uint32_t)ref.cry_shade);
            if(ref.slot!=AVP_VK_FLAT_NO_IMAGE){
                AvpVkSourceBounds *b=&job->bounds[ref.slot];
                if(!job->visible[ref.slot]){
                    b->x0=x;b->y0=y;b->x1=x+1u;b->y1=y+1u;
                }else{
                    if(x<b->x0)b->x0=x;
                    if(y<b->y0)b->y0=y;
                    if(x+1u>b->x1)b->x1=x+1u;
                    if(y+1u>b->y1)b->y1=y+1u;
                }
                job->active++;
                job->visible[ref.slot]=1u;
            }
        }
    }
    job->ok=1;
}
/* R378: identical far->near composition, O(visible span rows) rather than
 * O(pixels * total spans in column). Tiles preserve row-major writes and
 * prevent extra 31.6-MiB allocations. Each worker owns disjoint Y bands. */
static void avp_layer_resolve_rows(AvpLayerResolveBand *job)
{
    enum { TILE_WIDTH=32u };
    AvpVkLayeredFrame *f=job->frame;
    AvpVkFlatTexel *tile=NULL;
    uint32_t band_h=job->y1-job->y0;
    job->ok=0;
    if(job->legacy_replay){
        avp_layer_resolve_rows_legacy(job);
        return;
    }
    if(!band_h||band_h>AVP_VK_FLAT_MAX_BYTES/16u/TILE_WIDTH)return;
    tile=(AvpVkFlatTexel*)malloc((size_t)band_h*TILE_WIDTH*sizeof(*tile));
    if(!tile)return;
    for(uint32_t slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        job->bounds[slot].x0=UINT32_MAX;job->bounds[slot].y0=UINT32_MAX;
    }
    for(uint32_t x0=0u;x0<f->layers.width;x0+=TILE_WIDTH){
        const uint32_t tw=f->layers.width-x0<TILE_WIDTH?
                          f->layers.width-x0:TILE_WIDTH;
        /* First resolve the native flat for each destination pixel. */
        for(uint32_t y=job->y0;y<job->y1;y++){
            const uint32_t off=y-job->y0;
            for(uint32_t dx=0u;dx<tw;dx++){
                const uint8_t *base=pixel_at(&f->flats,f->layers.width,x0+dx,y);
                AvpVkFlatTexel ref={get32(base),get32(base+4u),
                                   get32(base+8u),(int32_t)get32(base+12u)};
                uint8_t alpha=0u;
                if(ref.slot!=AVP_VK_FLAT_NO_IMAGE &&
                   (!source_alpha_only(f,ref.slot,ref.source_x,ref.source_y,
                                       ref.cry_shade,&alpha)||
                    (alpha!=0u&&alpha!=255u)))goto done;
                if(alpha==0u){
                    if(ref.slot!=AVP_VK_FLAT_NO_IMAGE)job->masked++;
                    ref=(AvpVkFlatTexel){AVP_VK_FLAT_NO_IMAGE,0u,0u,0};
                }
                tile[(size_t)off*tw+dx]=ref;
            }
        }
        /* Replay only source rows that a wall/window/door actually touches,
         * in the original source's far-to-near order. Transparent texels
         * count as masked but never overwrite a previously resolved texel. */
        for(uint32_t dx=0u;dx<tw;dx++){
            const uint32_t x=x0+dx;
            for(uint32_t si=f->layers.column_start[x];
                si<f->layers.column_start[x+1u];si++){
                const AvpVkWallLayerSpan *span=&f->layers.spans[si];
                const uint32_t lo=span->top>job->y0?span->top:job->y0;
                const uint32_t hi=span->bottom<job->y1?span->bottom:job->y1;
                /* R741: source identity, shade, column and encoding are
                 * invariant across this span. Empty intersections must not
                 * validate unused source metadata. Keep per-row bounds and
                 * binary alpha checks, including fully occluded texels. */
                if(lo>=hi)continue;
                if(span->source_slot>=AVP_WORLD_SCENE_IMAGE_SLOTS||
                   span->cry_shade< -255||span->cry_shade>255)goto done;
                const AvpVkWallPixelSource *art=&f->pixels[span->source_slot];
                if(!art->words||!art->height||span->source_x>=art->width)goto done;
                unsigned shift;
                if(art->encoding==AVP_WORLD_IMAGE_CRY16_ALPHA8){
                    if(!f->cry_lut)goto done;
                    shift=16u;
                }else if(art->encoding==AVP_WORLD_IMAGE_RGB8_ALPHA8)shift=24u;
                else goto done;
                const uint32_t *column=art->words+span->source_x;
                const uint16_t *rows=f->layers.rows+span->row_offset+(lo-span->top);
                AvpVkFlatTexel *dst=tile+(size_t)(lo-job->y0)*tw+dx;
                for(uint32_t y=lo;y<hi;y++){
                    const uint32_t sy=*rows++;
                    if(sy>=art->height)goto done;
                    const unsigned alpha=(column[(size_t)sy*art->width]>>shift)&255u;
                    if(alpha!=0u&&alpha!=255u)goto done;
                    if(!alpha)job->masked++;
                    else{
                        *dst=(AvpVkFlatTexel){span->source_slot,span->source_x,sy,span->cry_shade};
                        job->covered++;
                    }
                    /* Avoid forming a pointer beyond the allocation at the
                     * last row of a nonzero tile column. */
                    if(y+1u<hi)dst+=tw;
                }
            }
        }
        /* Write the authoritative final AVFL reference exactly once per
         * destination pixel, in row-major tile order for good locality. */
        for(uint32_t y=job->y0;y<job->y1;y++){
            uint8_t *p=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES+
                       ((size_t)y*f->layers.width+x0)*16u;
            const AvpVkFlatTexel *src=&tile[(size_t)(y-job->y0)*tw];
#if !defined(AVP_LAYER_FORCE_PORTABLE_WIRE) && defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            /* AVFL is little-endian; copy the already resolved row in bulk.
             * Keep the portable byte writer for other targets/layouts. */
            const int native_wire=sizeof(*src)==16u &&
                offsetof(AvpVkFlatTexel,slot)==0u &&
                offsetof(AvpVkFlatTexel,source_x)==4u &&
                offsetof(AvpVkFlatTexel,source_y)==8u &&
                offsetof(AvpVkFlatTexel,cry_shade)==12u;
            if(native_wire)memcpy(p,src,(size_t)tw*16u);
#endif
            for(uint32_t dx=0u;dx<tw;dx++,p+=16u){
                const AvpVkFlatTexel *ref=&src[dx];
                const uint32_t x=x0+dx;
#if !defined(AVP_LAYER_FORCE_PORTABLE_WIRE) && defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
                if(!native_wire)
#endif
                {
                    put32(p,ref->slot);put32(p+4u,ref->source_x);
                    put32(p+8u,ref->source_y);
                    put32(p+12u,(uint32_t)ref->cry_shade);
                }
                if(ref->slot!=AVP_VK_FLAT_NO_IMAGE){
                    AvpVkSourceBounds *b=&job->bounds[ref->slot];
                    if(x<b->x0)b->x0=x;
                    if(y<b->y0)b->y0=y;
                    if(x+1u>b->x1)b->x1=x+1u;
                    if(y+1u>b->y1)b->y1=y+1u;
                    job->active++;
                }
            }
        }
    }
    /* A slot is visible iff at least one pixel lowered its x minimum.
     * Derive the flags once per slot, rather than once per pixel. */
    for(uint32_t slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        job->visible[slot]=(uint8_t)(job->bounds[slot].x0!=UINT32_MAX);
        if(!job->visible[slot])job->bounds[slot]=(AvpVkSourceBounds){0};
    }
    job->ok=1;
done:
    free(tile);
}

#if !defined(_WIN32)
static void *avp_layer_resolve_thread(void *opaque)
{
    avp_layer_resolve_rows((AvpLayerResolveBand*)opaque);
    return NULL;
}
#endif
static int avp_layer_resolve_all(AvpVkLayeredFrame *f,
                                 uint8_t visible[AVP_WORLD_SCENE_IMAGE_SLOTS],
                                 uint32_t *active)
{
    AvpLayerResolveBand jobs[4]={{0}};
    unsigned n=1u;
#if !defined(_WIN32)
    pthread_t threads[4];
    int started[4]={0};
    /* Small native frames have less work than thread creation overhead. */
    if((uint64_t)f->layers.width*f->layers.height>=262144u)n=4u;
    /* Developer-only deterministic A/B; the ordinary game auto-selects
     * four workers for high-resolution source-layer frames. */
    {const char *override=getenv("AVP_HYBRID_SOURCE_THREADS");
     if(override&&strcmp(override,"1")==0)n=1u;
     else if(override&&strcmp(override,"4")==0)n=4u;}
    if(f->layers.height<n)n=1u;
#endif
    {const char *legacy=getenv("AVP_HYBRID_SOURCE_REPLAY");
     if(legacy&&strcmp(legacy,"1")==0)
         for(unsigned i=0u;i<n;i++)jobs[i].legacy_replay=1;}
    for(unsigned i=0u;i<n;i++){
        jobs[i].frame=f;
        jobs[i].y0=(uint32_t)((uint64_t)i*f->layers.height/n);
        jobs[i].y1=(uint32_t)((uint64_t)(i+1u)*f->layers.height/n);
    }
#if !defined(_WIN32)
    for(unsigned i=1u;i<n;i++){
        if(pthread_create(&threads[i],NULL,avp_layer_resolve_thread,&jobs[i])==0)
            started[i]=1;
        else avp_layer_resolve_rows(&jobs[i]);
    }
#endif
    avp_layer_resolve_rows(&jobs[0]);
#if !defined(_WIN32)
    for(unsigned i=1u;i<n;i++)if(started[i])
        (void)pthread_join(threads[i],NULL);
#endif
    for(unsigned i=0u;i<n;i++){
        AvpLayerResolveBand *j=&jobs[i];
        if(!j->ok)return 0;
        *active+=j->active;
        f->masked_pixels+=j->masked;
        f->wall_coverage_pixels+=j->covered;
        for(uint32_t slot=0u;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
            const AvpVkSourceBounds *b=&j->bounds[slot];
            AvpVkSourceBounds *dst=&f->visible_bounds[slot];
            if(!j->visible[slot])continue;
            if(!visible[slot]){
                *dst=*b;
            }else{
                if(b->x0<dst->x0)dst->x0=b->x0;
                if(b->y0<dst->y0)dst->y0=b->y0;
                if(b->x1>dst->x1)dst->x1=b->x1;
                if(b->y1>dst->y1)dst->y1=b->y1;
            }
            visible[slot]=1u;
        }
    }
    return 1;
}
/* R718: avoid per-frame conversion/allocation of unchanged source art.
 * Cache identity is exact dimensions, encoding, alpha presence and relevant
 * source bytes; pointer identity or hashes alone are never trusted. This is
 * render-thread-only, with immutable references held by each live frame. */
#define AVP_PACKED_ART_CAP (64u*1024u*1024u)
/* Direct scenes accept up to 128 MiB of packed source words. Their exact
 * raw snapshots add up to another 128 MiB plus small entry headers. Keep
 * this budget isolated from the legacy hybrid cache. */
#define AVP_DIRECT_PACKED_ART_CAP_R820 (257u*1024u*1024u)
struct AvpVkPackedArtEntry {
    uint32_t *words;
    size_t bytes;
    unsigned refs,width,height,encoding,has_alpha;
    uint32_t id;
    uint8_t raw[];
};
/* A process-wide non-recycling ID avoids pinning old art in the GL cache.
 * Saturate permanently rather than allow an ABA collision after wrap. */
static atomic_uint_least32_t avp_art_next_id_r775;
static uint32_t avp_art_allocate_id_r775(void)
{
    uint_least32_t old=atomic_load_explicit(&avp_art_next_id_r775,memory_order_relaxed);
    while(old<UINT32_MAX){
        if(atomic_compare_exchange_weak_explicit(&avp_art_next_id_r775,&old,old+1u,
                memory_order_relaxed,memory_order_relaxed))return (uint32_t)(old+1u);
    }
    return 0;
}
uint32_t avp_vk_layered_frame_art_id_r775(const AvpVkLayeredFrame *f,uint32_t slot)
{
    if(!f||(!f->validated_build&&!avp_gl_filtered_frame_ready_r787(f)))return 0;
    return avp_gl_direct_art_id_r798(f,slot);
}
uint32_t avp_gl_direct_art_id_r798(const AvpVkLayeredFrame *f,uint32_t slot)
{
    if(!f||slot>=AVP_WORLD_SCENE_IMAGE_SLOTS)return 0;
    const AvpVkPackedArtEntry *e=f->shared_art[slot];
    const AvpVkWallPixelSource *a=&f->pixels[slot];
    if(!e||e->words!=a->words||e->width!=a->width||e->height!=a->height||e->encoding!=a->encoding)return 0;
    return e->id;
}
static void avp_packed_art_release(AvpVkPackedArtEntry *e)
{
    if(e&&!--e->refs){free(e->words);free(e);}
}
static void avp_packed_art_evict(AvpVkPackedArtCache *c,unsigned slot)
{
    AvpVkPackedArtEntry *e=c->entries[slot];
    if(e){c->retained_bytes-=e->bytes;c->entries[slot]=NULL;c->hidden_age[slot]=0;avp_packed_art_release(e);}
}
void avp_vk_packed_art_cache_dispose(AvpVkPackedArtCache *c)
{
    if(!c)return;
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)avp_packed_art_evict(c,i);
    memset(c,0,sizeof(*c));
}
/* R776: age hidden entries once per projection build. Saturation is safe:
 * ties have deterministic slot order, and current-scene entries are pinned. */
static void avp_packed_art_age_r776(AvpVkPackedArtCache *c,const uint8_t *used)
{
    if(!c||!used)return;
    for(unsigned slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        if(used[slot]||!c->entries[slot])c->hidden_age[slot]=0;
        else if(c->hidden_age[slot]<UINT32_MAX)c->hidden_age[slot]++;
    }
}
/* Admission is non-destructive unless all required bytes can be reclaimed.
 * No hidden eviction for an impossible admission or a failed allocation. */
static int avp_packed_art_can_fit_r776(const AvpVkPackedArtCache *c,
    const uint8_t *used,size_t need,size_t cap)
{
    if(!c||need>cap||c->retained_bytes>cap)return 0;
    size_t deficit=need>cap-c->retained_bytes?need-(cap-c->retained_bytes):0;
    if(!deficit)return 1;
    if(!used)return 0;
    for(unsigned slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        if(used[slot]||!c->entries[slot])continue;
        const size_t bytes=c->entries[slot]->bytes;
        if(bytes>=deficit)return 1;
        deficit-=bytes;
    }
    return 0;
}
static int avp_packed_art_make_room_r775(AvpVkPackedArtCache *c,
    const uint8_t *used,size_t need,size_t cap)
{
    if(!avp_packed_art_can_fit_r776(c,used,need,cap))return 0;
    while(c->retained_bytes>cap-need){
        unsigned oldest=AVP_WORLD_SCENE_IMAGE_SLOTS;
        for(unsigned slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
            if(used[slot]||!c->entries[slot])continue;
            if(oldest==AVP_WORLD_SCENE_IMAGE_SLOTS||c->hidden_age[slot]>c->hidden_age[oldest])oldest=slot;
        }
        /* can_fit proved enough reclaimable entries before any eviction. */
        if(oldest==AVP_WORLD_SCENE_IMAGE_SLOTS)return 0;
        avp_packed_art_evict(c,oldest);c->hidden_evictions++;
    }
    return 1;
}
/* Caller has validated image dimensions, format and byte limits. On a cache
 * allocation failure, retain ordinary frame-owned staging and render normally. */
static int avp_layer_pack_art(AvpVkLayeredFrame *f,AvpWorldGpuStaging *staging,
    AvpVkPackedArtCache *c,unsigned slot,const AvpGpuRgbImage *image,size_t n,const uint8_t *used,size_t cap)
{
    const unsigned encoding=image->cry16?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8;
    const size_t count=n/4u,raw_bytes=count*(image->cry16?2u:3u);
    const uint8_t *raw=image->cry16?(const uint8_t*)image->cry16:image->rgb;
    const size_t alpha_bytes=image->alpha?count:0u;
    AvpVkPackedArtEntry *e=c?c->entries[slot]:NULL;
    if(e&&e->width==(unsigned)image->width&&e->height==(unsigned)image->height&&
       e->encoding==encoding&&e->has_alpha==(unsigned)!!image->alpha&&
       !memcmp(e->raw,raw,raw_bytes)&&
       (!alpha_bytes||!memcmp(e->raw+raw_bytes,image->alpha,alpha_bytes))){
        e->refs++;f->shared_art[slot]=e;
        f->pixels[slot]=(AvpVkWallPixelSource){e->words,e->width,e->height,e->encoding};
        c->hidden_age[slot]=0;c->hits++;c->packed_bytes_avoided+=n;return 1;
    }
    if(c){c->misses++;avp_packed_art_evict(c,slot);}
    if(!avp_world_gpu_stage_image(staging,image,64u*1024u*1024u)||staging->byte_count!=n)return 0;
    f->owned_words[slot]=staging->words;
    f->pixels[slot]=(AvpVkWallPixelSource){staging->words,staging->width,staging->height,staging->encoding};
    staging->words=NULL;staging->word_capacity=0u;avp_world_gpu_staging_invalidate(staging);
    const size_t retained=sizeof(*e)+raw_bytes+alpha_bytes+n;
    if(c&&!avp_packed_art_can_fit_r776(c,used,retained,cap))c->pressure_bypasses++;
    else if(c){
        e=malloc(sizeof(*e)+raw_bytes+alpha_bytes);
        if(e&&!avp_packed_art_make_room_r775(c,used,retained,cap)){free(e);e=NULL;}
        if(e){
            e->words=f->owned_words[slot];e->bytes=retained;e->refs=2u;e->id=avp_art_allocate_id_r775();
            e->width=(unsigned)image->width;e->height=(unsigned)image->height;
            e->encoding=encoding;e->has_alpha=(unsigned)!!image->alpha;
            memcpy(e->raw,raw,raw_bytes);
            if(alpha_bytes)memcpy(e->raw+raw_bytes,image->alpha,alpha_bytes);
            c->entries[slot]=e;c->hidden_age[slot]=0;c->retained_bytes+=retained;
            f->shared_art[slot]=e;f->owned_words[slot]=NULL;
        }
    }
    return 1;
}
/* R737: shared artwork proof. Do not publish any borrowed pointers until
 * every source has passed, including fully masked source slots. */
static int avp_layered_reuse_art_exact(AvpVkLayeredFrame *f,
    const struct AvpAvpGpuState *state)
{
    const AvpGpuRgbImage *images[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    for(unsigned slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        const AvpVkPackedArtEntry *e=f->shared_art[slot];
        if(!f->pixels[slot].words)continue;
        /* No retained raw snapshot, no proof. Includes fully masked art. */
        if(!e)return 0;
        const AvpGpuRgbImage *im=avp_world_scene_source(state,slot);
        if(!im||e->width!=(unsigned)im->width||e->height!=(unsigned)im->height||
           e->encoding!=(im->cry16?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8)||
           e->has_alpha!=(unsigned)!!im->alpha)return 0;
        const size_t count=(size_t)e->width*e->height;
        const size_t raw_bytes=count*(im->cry16?2u:3u);
        const uint8_t *raw=im->cry16?(const uint8_t*)im->cry16:im->rgb;
        if(memcmp(e->raw,raw,raw_bytes)||
           (im->alpha&&memcmp(e->raw+raw_bytes,im->alpha,count)))return 0;
        images[slot]=im;
    }
    for(unsigned slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++)if(images[slot]){
        f->images[slot]=images[slot];
        if(f->slots.slots[slot].used){
            f->upload_images[slot]=*images[slot];f->upload_images[slot].alpha=NULL;
        }
    }
    return 1;
}
/* R732: conservative exact reuse. Compare captured inputs, not hashes or
 * pointer identity. Unused hit storage is excluded; padding differences may
 * cause a harmless miss. The frame retains immutable packed-art snapshots. */
static int layered_reuse_exact_r788(AvpVkLayeredFrame *f,
    const AvpWorldScenePacket *a,const AvpWorldScenePacket *b,
    const struct AvpAvpGpuState *state)
{
    if(!f||!a||!b||!state||
       !a->width||a->width>AVP_WORLD_SCENE_MAX_WIDTH||
       !a->height||a->height>AVP_WORLD_SCENE_MAX_HEIGHT||
       !a->map_width||a->map_width>AVP_WORLD_SCENE_MAX_MAP_DIM||
       !a->map_height||a->map_height>AVP_WORLD_SCENE_MAX_MAP_DIM||
       !a->hit_capacity_per_column||a->hit_capacity_per_column>AVP_WORLD_SCENE_MAX_HITS||
       f->layers.width!=a->width||f->layers.height!=a->height||
       memcmp(a,b,offsetof(AvpWorldScenePacket,maze))||
       !avp_world_scene_complete(a)||!avp_world_scene_complete(b))return 0;
    const size_t map_bytes=(size_t)a->map_width*a->map_height*8u;
    if(a->maze_capacity<map_bytes||b->maze_capacity<map_bytes||
       memcmp(a->maze,b->maze,map_bytes))return 0;
    for(uint32_t x=0;x<a->width;x++){
        const AvpWorldRayColumn *c=&a->columns[x];
        const size_t off=(size_t)x*a->hit_capacity_per_column;
        if(memcmp(c,&b->columns[x],sizeof(*c))||
           memcmp(a->hits+off,b->hits+off,(size_t)c->count*sizeof(*a->hits)))return 0;
    }
    return avp_layered_reuse_art_exact(f,state);
}

static int layered_restore_exact_r788(AvpVkLayeredFrame *f,
    const AvpWorldScenePacket *a,AvpWorldScenePacket *b,
    const struct AvpAvpGpuState *state,uint32_t *world,size_t world_pixels)
{
    if(!f||!a||!b||a==b||!state||!world||!f->verified_world||
       !a->width||a->width>AVP_WORLD_SCENE_MAX_WIDTH||
       !a->height||a->height>AVP_WORLD_SCENE_MAX_HEIGHT||
       !a->map_width||a->map_width>AVP_WORLD_SCENE_MAX_MAP_DIM||
       !a->map_height||a->map_height>AVP_WORLD_SCENE_MAX_MAP_DIM||
       a->hit_capacity_per_column!=AVP_WORLD_SCENE_MAX_HITS||
       !a->occlusion_enabled||b->occlusion_enabled||!b->columns||!b->hits||
       f->layers.width!=a->width||f->layers.height!=a->height||
       a->width!=b->width||a->height!=b->height||!a->maze||!b->maze||
       !avp_world_scene_complete(a))return 0;
    const size_t n=(size_t)a->width*a->height;
    const size_t map_bytes=(size_t)a->map_width*a->map_height*8u;
    if(n>world_pixels||f->verified_world_bytes!=n*sizeof(*world)||
       a->maze_capacity<map_bytes||b->maze_capacity<map_bytes)return 0;
    /* Compare finalized interpolated pose/maze and metadata before borrowing
     * rays. scene_begin has not yet populated occlusion_enabled. */
    b->occlusion_enabled=a->occlusion_enabled;
    if(memcmp(a,b,offsetof(AvpWorldScenePacket,maze))||
       memcmp(a->maze,b->maze,map_bytes))goto reject;
    /* The previous packet is complete and the destination metadata and
     * maze already match. Prove artwork before copying rays; comparing those
     * freshly copied bytes to their own source would add no evidence. */
    if(!avp_layered_reuse_art_exact(f,state))goto reject;
    for(uint32_t x=0;x<a->width;x++){
        const size_t off=(size_t)x*a->hit_capacity_per_column;
        memcpy(b->hits+off,a->hits+off,(size_t)a->columns[x].count*sizeof(*a->hits));
    }
    memcpy(b->columns,a->columns,(size_t)a->width*sizeof(*a->columns));
    memcpy(world,f->verified_world,n*sizeof(*world));
    return 1;
reject:
    memset(b->columns,0,(size_t)b->width*sizeof(*b->columns));
    b->occlusion_enabled=0u;
    return 0;
}
int avp_vk_layered_frame_reuse_exact(AvpVkLayeredFrame *f,
    const AvpWorldScenePacket *a,const AvpWorldScenePacket *b,const struct AvpAvpGpuState *state){
    return f&&f->validated_build&&layered_reuse_exact_r788(f,a,b,state);
}
int avp_gl_filtered_frame_reuse_r788(AvpVkLayeredFrame *f,
    const AvpWorldScenePacket *a,const AvpWorldScenePacket *b,const struct AvpAvpGpuState *state){
    return avp_gl_filtered_frame_ready_r787(f)&&layered_reuse_exact_r788(f,a,b,state);
}
int avp_vk_layered_frame_restore_world_exact(AvpVkLayeredFrame *f,
    const AvpWorldScenePacket *a,AvpWorldScenePacket *b,const struct AvpAvpGpuState *state,uint32_t *world,size_t n){
    return f&&f->validated_build&&avp_vk_layered_frame_ready_for_present(f)&&layered_restore_exact_r788(f,a,b,state,world,n);
}
int avp_gl_filtered_frame_restore_r788(AvpVkLayeredFrame *f,
    const AvpWorldScenePacket *a,AvpWorldScenePacket *b,const struct AvpAvpGpuState *state,uint32_t *world,size_t n){
    return avp_gl_filtered_frame_ready_r787(f)&&layered_restore_exact_r788(f,a,b,state,world,n);
}
void avp_vk_layered_frame_dispose(AvpVkLayeredFrame *f)
{
    if(!f)return;
    free(f->filtered_records);
    free(f->filtered_compact);
    avp_vk_flat_projection_dispose(&f->geometry);
    avp_vk_flat_projection_dispose(&f->flats);
    avp_vk_wall_layers_dispose(&f->layers);
    for(uint32_t i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++){free(f->owned_words[i]);avp_packed_art_release(f->shared_art[i]);}
    free(f->owned_cry_lut);
    free(f->verified_world);
    memset(f,0,sizeof(*f));
}
int avp_vk_layered_frame_validate(const AvpVkLayeredFrame *f)
{
    uint32_t active=0u,seen[AVP_WORLD_SCENE_IMAGE_SLOTS]={0},unique=0u;
    if(!f||!f->geometry.data||!f->flats.data||!f->layers.column_start||
       !f->cry_lut||f->geometry.bytes!=f->flats.bytes||
       f->geometry.bytes!=AVP_VK_FLAT_HEADER_BYTES+
            (size_t)f->layers.width*f->layers.height*16u||
       f->geometry.bytes>AVP_VK_FLAT_MAX_BYTES||
       get32(f->geometry.data)!=AVP_VK_FLAT_MAGIC||
       get32(f->geometry.data+4u)!=AVP_VK_FLAT_VERSION||
       get32(f->geometry.data+8u)!=f->layers.width||
       get32(f->geometry.data+12u)!=f->layers.height||
       get32(f->geometry.data+16u)!=16u||
       get32(f->geometry.data+20u)!=32u||
       get32(f->geometry.data+28u)!=0u)return 0;
    for(uint32_t y=0u;y<f->layers.height;y++){
        for(uint32_t x=0u;x<f->layers.width;x++){
            AvpVkFlatTexel ref;
            const uint8_t *p=pixel_at(&f->geometry,f->layers.width,x,y);
            if(!replay_pixel(f,x,y,&ref,NULL,NULL)||
               get32(p)!=ref.slot||get32(p+4u)!=ref.source_x||
               get32(p+8u)!=ref.source_y||
               (int32_t)get32(p+12u)!=ref.cry_shade)return 0;
            if(ref.slot!=AVP_VK_FLAT_NO_IMAGE){active++;
                if(!seen[ref.slot]){seen[ref.slot]=1u;unique++;}}
        }
    }
    if(active!=f->geometry.source_pixels || unique!=f->geometry.source_slots ||
       active!=get32(f->geometry.data+24u)||
       unique!=f->slots.used_count||
       f->slots.active_columns!=unique)return 0;
    uint32_t index=0u;
    for(uint32_t i=0u;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++){
        if(!seen[i]){
            if(f->slots.slots[i].used)return 0;
        }else if(index>=f->slots.used_count || f->slots.order[index++]!=i ||
                !f->slots.slots[i].used || !f->images[i] ||
                f->slots.slots[i].width!=f->pixels[i].width ||
                f->slots.slots[i].height!=f->pixels[i].height ||
                f->slots.slots[i].encoding!=f->pixels[i].encoding ||
                f->upload_images[i].alpha!=NULL)return 0;
    }
    return 1;
}
/* R377: the builder has just resolved each source pixel (with exact far-to-near
 * alpha validation) into disjoint rows, so a second *serial* replay over every
 * pixel is unnecessary for the ordinary gameplay path. Validate the builder's
 * complete slot/geometry metadata in O(slots) instead. The public exhaustive
 * validator remains available for fixture/diagnostic testing. Gameplay also
 * independently checks every reconstructed source pixel against the Software
 * world and proves the first GPU-rendered frame via readback. */
static int avp_vk_layered_builder_metadata_valid(const AvpVkLayeredFrame *f,
    const uint8_t visible[AVP_WORLD_SCENE_IMAGE_SLOTS],
    uint32_t active,uint32_t unique)
{
    uint32_t index=0u;
    if(!f||!visible||!f->geometry.data||!f->flats.data||
       !f->layers.column_start||!f->cry_lut||!f->layers.width||
       !f->layers.height||f->geometry.bytes!=f->flats.bytes||
       (uint64_t)f->layers.width*f->layers.height>
           (SIZE_MAX-AVP_VK_FLAT_HEADER_BYTES)/16u||
       f->geometry.bytes!=AVP_VK_FLAT_HEADER_BYTES+
            (size_t)f->layers.width*f->layers.height*16u||
       f->geometry.bytes>AVP_VK_FLAT_MAX_BYTES||
       get32(f->geometry.data)!=AVP_VK_FLAT_MAGIC||
       get32(f->geometry.data+4u)!=AVP_VK_FLAT_VERSION||
       get32(f->geometry.data+8u)!=f->layers.width||
       get32(f->geometry.data+12u)!=f->layers.height||
       get32(f->geometry.data+16u)!=16u||
       get32(f->geometry.data+20u)!=32u||
       get32(f->geometry.data+24u)!=active||
       get32(f->geometry.data+28u)!=0u||
       active!=f->geometry.source_pixels||
       unique!=f->geometry.source_slots||
       unique!=f->slots.used_count||
       f->slots.active_columns!=unique)return 0;
    for(uint32_t slot=0u;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        if(!visible[slot]){
            if(f->slots.slots[slot].used)return 0;
            continue;
        }
        if(index>=unique||f->slots.order[index++]!=slot||
           !f->slots.slots[slot].used||!f->images[slot]||
           !f->pixels[slot].words||
           f->slots.slots[slot].width!=f->pixels[slot].width||
           f->slots.slots[slot].height!=f->pixels[slot].height||
           f->slots.slots[slot].encoding!=f->pixels[slot].encoding||
           f->upload_images[slot].alpha!=NULL||
           f->visible_bounds[slot].x1>f->layers.width||
           f->visible_bounds[slot].y1>f->layers.height||
           f->visible_bounds[slot].x0>=f->visible_bounds[slot].x1||
           f->visible_bounds[slot].y0>=f->visible_bounds[slot].y1)return 0;
    }
    return index==unique;
}
int avp_vk_layered_frame_build(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpVkLayeredFrame *out)
{
    return avp_vk_layered_frame_build_cached(scene,state,out,NULL);
}
int avp_vk_layered_frame_build_cached(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpVkLayeredFrame *out,AvpVkPackedArtCache *cache)
{
    AvpVkLayeredFrame *f=NULL;
    AvpWorldGpuStaging staging={0};
    uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    uint8_t visible[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    uint32_t active=0u,unique=0u;
    uint64_t total=0u;
    int ok=0;
    if(!scene||!state||!out||out->filtered_records||out->geometry.data||out->flats.data||
       out->layers.column_start||out->slots.used_count||out->cry_lut)return 0;
    f=(AvpVkLayeredFrame*)calloc(1u,sizeof(*f));
    if(!f)return 0;
    if(!avp_vk_flat_projection_build_with_slots(scene,&f->flats,used) ||
       !avp_vk_wall_layers_build(scene,&f->layers))goto done;
    if(f->flats.bytes>AVP_VK_FLAT_MAX_BYTES)goto done;
    f->geometry.data=(uint8_t*)malloc(f->flats.bytes);
    if(!f->geometry.data)goto done;
    /* R378: the row-band resolver writes every 16-byte output record.
     * Only the 32-byte AVFL header must be inherited from the flat source.
     * Do not copy another 31.6 MiB before immediately overwriting it. */
    memcpy(f->geometry.data,f->flats.data,AVP_VK_FLAT_HEADER_BYTES);
    f->geometry.bytes=f->flats.bytes;
    f->geometry.pixels=f->flats.pixels;
    for(uint32_t x=0u;x<f->layers.width;x++)
        for(uint32_t i=f->layers.column_start[x];
            i<f->layers.column_start[x+1u];i++)
            used[f->layers.spans[i].source_slot]=1u;
    /* Flat slots were collected by the projection workers; no tape rescan. */
    avp_packed_art_age_r776(cache,used);
    for(uint32_t slot=0u;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        const AvpGpuRgbImage *image;
        size_t n;
        if(!used[slot])continue;
        image=avp_world_scene_source(state,slot);
        if(!image||!image->rgb||image->width<=0||image->height<=0||
           image->width>8192||image->height>8192||
           scene->image[slot].width!=(uint32_t)image->width||
           scene->image[slot].height!=(uint32_t)image->height||
           scene->image[slot].encoding!=(image->cry16 ?
              AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8))goto done;
        n=(size_t)image->width*(size_t)image->height*4u;
        if(n>64u*1024u*1024u||total+n>512ull*1024u*1024u||
           !avp_layer_pack_art(f,&staging,cache,slot,image,n,used,AVP_PACKED_ART_CAP))goto done;
        total+=n;
        f->images[slot]=image;
    }
    f->cry_lut=avp_world_gpu_shared_cry_lut_r776();
    if(!f->cry_lut){
        f->owned_cry_lut=malloc(65536u*sizeof(uint32_t));
        if(!f->owned_cry_lut||!avp_world_gpu_build_cry_lut(f->owned_cry_lut,65536u))goto done;
        f->cry_lut=f->owned_cry_lut;
    }
    if(!avp_layer_resolve_all(f,visible,&active))goto done;
    for(uint32_t slot=0u;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++){
        if(!visible[slot])continue;
        const AvpVkWallPixelSource *src=&f->pixels[slot];
        f->slots.order[unique++]=slot;
        f->slots.slots[slot]=(AvpVkWallSlot){1u,1u,src->width,src->height,
                                             src->encoding};
        f->upload_images[slot]=*f->images[slot];
        /* Coverage is already RESOLVED in the per-pixel AVFL tape. GPU
         * samplers must not discard masked texels that are never referenced.
         * Only this separate upload view clears the alpha pointer. Original
         * scene source and independent oracle retain their exact alpha. */
        f->upload_images[slot].alpha=NULL;
    }
    f->slots.used_count=unique;
    f->slots.active_columns=unique;
    f->geometry.source_pixels=active;
    f->geometry.source_slots=unique;
    put32(f->geometry.data+24u,active);
    if(!avp_vk_layered_builder_metadata_valid(f,visible,active,unique))goto done;
    /* Explicit developer audit: preserve the old exhaustive independently
     * replayed builder check for A/B testing without charging it to every
     * normal Hybrid gameplay frame. This only ADDS validation. */
    {const char *audit=getenv("AVP_HYBRID_FULL_VALIDATE");
     if(audit&&strcmp(audit,"1")==0 &&
        !avp_vk_layered_frame_validate(f))goto done;}
    f->validated_build=1u; /* no writes to packet after this point */
    *out=*f;memset(f,0,sizeof(*f));ok=1;
done:
    avp_world_gpu_staging_dispose(&staging);
    avp_vk_layered_frame_dispose(f);free(f);
    return ok;
}
/* The independent layer/alpha replay happened during frame construction,
 * and the packet remains immutable until it is disposed. Do not run that
 * expensive replay again inside the Vulkan submitter. Standalone diagnostics
 * without the builder certificate still use the original full validator. */
int avp_vk_layered_frame_ready_for_present(const AvpVkLayeredFrame *f)
{
    if(!f)return 0;
    if(!f->validated_build)return avp_vk_layered_frame_validate(f);
    return f->geometry.data&&f->flats.data&&f->layers.column_start&&
        f->cry_lut&&f->slots.used_count&&
        f->geometry.bytes==f->flats.bytes&&
        f->geometry.bytes==AVP_VK_FLAT_HEADER_BYTES+
            (size_t)f->layers.width*f->layers.height*16u&&
        f->geometry.bytes<=AVP_VK_FLAT_MAX_BYTES&&
        get32(f->geometry.data)==AVP_VK_FLAT_MAGIC&&
        get32(f->geometry.data+4u)==AVP_VK_FLAT_VERSION&&
        get32(f->geometry.data+8u)==f->layers.width&&
        get32(f->geometry.data+12u)==f->layers.height&&
        get32(f->geometry.data+16u)==16u&&
        get32(f->geometry.data+20u)==32u&&
        get32(f->geometry.data+28u)==0u;
}

/* Run this only on a freshly builder-validated packet; it uses the validated
 * original-source reference rather than replaying all occluded wall spans a
 * third time. The separate oracle_make/oracle_matches_world remain independent
 * and the GPU's first complete frame still undergoes exact readback parity. */
/* Integer source->destination bounding: floor(destination*source/region)
 * must stay inside the native interval [x0,x1). Its inverse pixel range is
 * [ceil(x0*region/source),ceil(x1*region/source)). This remains conservative
 * for odd display resolutions, letterboxing, and downsampling. */
int avp_vk_layered_frame_slot_scissor(const AvpVkLayeredFrame *f,
    uint32_t slot,uint32_t region_x,uint32_t region_y,
    uint32_t region_width,uint32_t region_height,
    uint32_t *x,uint32_t *y,uint32_t *width,uint32_t *height)
{
    AvpVkSourceBounds b;
    uint64_t sx0,sy0,sx1,sy1;
    uint32_t sw,sh;
    if(!f||!x||!y||!width||!height||
       slot>=AVP_WORLD_SCENE_IMAGE_SLOTS||!region_width||!region_height||
       region_width>UINT32_MAX-region_x||region_height>UINT32_MAX-region_y)
        return 0;
    if(!f->validated_build&&!f->filtered_records){
        *x=region_x;*y=region_y;
        *width=region_width;*height=region_height;
        return 1;
    }
    sw=f->layers.width;sh=f->layers.height;
    b=f->visible_bounds[slot];
    if(!sw||!sh||b.x0>=b.x1||b.y0>=b.y1||
       b.x1>sw||b.y1>sh)return 0;
    sx0=((uint64_t)b.x0*region_width+sw-1u)/sw;
    sx1=((uint64_t)b.x1*region_width+sw-1u)/sw;
    sy0=((uint64_t)b.y0*region_height+sh-1u)/sh;
    sy1=((uint64_t)b.y1*region_height+sh-1u)/sh;
    if(sx0>=sx1||sy0>=sy1||sx1>region_width||sy1>region_height){
        /* Slot is invisible at this downsampled output scale. */
        *x=region_x;*y=region_y;*width=0u;*height=0u;
        return 1;
    }
    *x=region_x+(uint32_t)sx0;*y=region_y+(uint32_t)sy0;
    *width=(uint32_t)(sx1-sx0);*height=(uint32_t)(sy1-sy0);
    return 1;
}

/* R379: Independent exact-color comparison against the original Software
 * raster remains mandatory. At 1080p it used to replay ~2 million CRY/RGB
 * samples on the main thread AFTER the four-worker geometry build. Split
 * only this immutable scan into disjoint row bands; no pixel is skipped,
 * and all bands are joined before the final mismatch count is returned. */
typedef struct AvpLayerWorldCompareBand {
    const AvpVkLayeredFrame *frame;
    const uint32_t *world;
    uint32_t pitch,width,y0,y1;
    uint32_t mismatches;
    int ok;
} AvpLayerWorldCompareBand;
static void avp_layer_world_compare_band(AvpLayerWorldCompareBand *job)
{
    const AvpVkLayeredFrame *f=job->frame;
    uint32_t errors=0u;
    job->ok=0;
    /* Sample at most 64 pairs across this band. The heuristic only selects
     * a loop; each loop still checks every pixel and rejects invalid refs. */
    unsigned samples=0u,repeats=0u;
    if(job->width>=2u){
        const uint32_t pairs=job->width/2u;
        const uint64_t total=(uint64_t)pairs*(job->y1-job->y0);
        samples=total<64u?(unsigned)total:64u;
        for(unsigned i=0;i<samples;i++){
            const uint64_t pair=(uint64_t)i*total/samples;
            const uint8_t *p=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES+
                ((size_t)(job->y0+pair/pairs)*job->width+(size_t)(pair%pairs)*2u)*16u;
            repeats+=get32(p)!=AVP_VK_FLAT_NO_IMAGE&&memcmp(p,p+16u,16u)==0;
        }
    }
    const int paired=samples>=16u&&repeats*2u>=samples;
    if(!paired){
        for(uint32_t y=job->y0;y<job->y1;y++){
            const uint32_t *row=job->world+(size_t)y*job->pitch;
            const uint8_t *p=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES+
                (size_t)y*job->width*16u;
            for(uint32_t x=0u;x<job->width;x++,p+=16u){
                uint32_t rgb=0u;uint8_t alpha=0u;
                if(!read_ref(f,p,&rgb,&alpha)||
                   (get32(p)!=AVP_VK_FLAT_NO_IMAGE&&alpha!=255u))return;
                if((row[x]&0xffffffu)!=rgb)errors++;
            }
        }
    }else
    for(uint32_t y=job->y0;y<job->y1;y++){
        const uint32_t *row=job->world+(size_t)y*job->pitch;
        const uint8_t *p=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES+
            (size_t)y*job->width*16u;
        /* R727: identical adjacent references share their validated sample.
         * Every destination pixel is still independently compared. */
        uint32_t x=0u;
        for(;x+1u<job->width;x+=2u,p+=32u){
            uint32_t rgb=0u;uint8_t alpha=0u;
            if(!read_ref(f,p,&rgb,&alpha)||
               (get32(p)!=AVP_VK_FLAT_NO_IMAGE&&alpha!=255u))return;
            errors+=(row[x]&0xffffffu)!=rgb;
            if(memcmp(p,p+16u,16u)!=0){
                if(!read_ref(f,p+16u,&rgb,&alpha)||
                   (get32(p+16u)!=AVP_VK_FLAT_NO_IMAGE&&alpha!=255u))return;
            }
            errors+=(row[x+1u]&0xffffffu)!=rgb;
        }
        if(x<job->width){
            uint32_t rgb=0u;uint8_t alpha=0u;
            if(!read_ref(f,p,&rgb,&alpha)||
               (get32(p)!=AVP_VK_FLAT_NO_IMAGE&&alpha!=255u))return;
            errors+=(row[x]&0xffffffu)!=rgb;
        }
    }
    job->mismatches=errors;
    job->ok=1;
}
/* R790: same immutable row-band dispatch for nearest and filtered tapes.
 * Worker failure or malformed records fail closed. No GL calls on workers. */
static void avp_gl_filtered_compare_band_r790(AvpLayerWorldCompareBand *job);
static void avp_layer_compare_dispatch_r790(AvpLayerWorldCompareBand *job)
{
    if(job->frame->filtered_records)avp_gl_filtered_compare_band_r790(job);
    else avp_layer_world_compare_band(job);
}
#if !defined(_WIN32)
static void *avp_layer_compare_worker_r790(void *opaque)
{
    avp_layer_compare_dispatch_r790((AvpLayerWorldCompareBand*)opaque);
    return NULL;
}
#endif
static int avp_layer_compare_rows_r790(const AvpVkLayeredFrame *f,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *mismatches)
{
    AvpLayerWorldCompareBand jobs[4]={{0}};
    uint32_t errors=0u;
    unsigned n=1u;
#if !defined(_WIN32)
    pthread_t threads[4];
    int started[4]={0};
    if((uint64_t)width*height>=262144u)n=4u;
    {const char *override=getenv("AVP_HYBRID_SOURCE_THREADS");
     if(override&&strcmp(override,"1")==0)n=1u;
     else if(override&&strcmp(override,"4")==0&&height>=4u)n=4u;}
    if(height<n)n=1u;
#endif
    for(unsigned i=0u;i<n;i++){
        jobs[i].frame=f;
        jobs[i].world=world;
        jobs[i].pitch=pitch;
        jobs[i].width=width;
        jobs[i].y0=(uint32_t)((uint64_t)i*height/n);
        jobs[i].y1=(uint32_t)((uint64_t)(i+1u)*height/n);
    }
#if !defined(_WIN32)
    for(unsigned i=1u;i<n;i++){
        if(pthread_create(&threads[i],NULL,avp_layer_compare_worker_r790,
                          &jobs[i])==0)started[i]=1;
        else avp_layer_compare_dispatch_r790(&jobs[i]);
    }
#endif
    avp_layer_compare_dispatch_r790(&jobs[0]);
#if !defined(_WIN32)
    for(unsigned i=1u;i<n;i++)if(started[i])
        (void)pthread_join(threads[i],NULL);
#endif
    for(unsigned i=0u;i<n;i++){
        if(!jobs[i].ok)return 0; /* fail-closed; never trust partial parity */
        errors+=jobs[i].mismatches;
    }
    if(mismatches)*mismatches=errors;
    return errors==0u;
}
int avp_vk_layered_frame_validated_tape_matches_world(const AvpVkLayeredFrame *f,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *mismatches)
{
    if(mismatches)*mismatches=UINT32_MAX;
    if(!f||!f->validated_build||!mismatches||!world||
       f->filtered_records||!f->geometry.data||!f->cry_lut||!width||!height||
       width!=f->layers.width||height!=f->layers.height||pitch<width||
       width>AVP_VK_WALL_PIXEL_MAX_FRAME_BYTES/4u||
       height>AVP_VK_WALL_PIXEL_MAX_FRAME_BYTES/4u/width||
       (size_t)pitch>SIZE_MAX/sizeof(uint32_t)/height||
       (uint64_t)width*height*16u+AVP_VK_FLAT_HEADER_BYTES>f->geometry.bytes||
       (uint64_t)width*height*16u+AVP_VK_FLAT_HEADER_BYTES>AVP_VK_FLAT_MAX_BYTES)return 0;
    return avp_layer_compare_rows_r790(f,world,pitch,width,height,mismatches);
}
/* R733: raw byte equality with a previously independently certified world
 * is stronger than RGB equality. On any difference use the full comparison. */
static int layered_cached_world_matches_r788(AvpVkLayeredFrame *f,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *mismatches,int *reused)
{
    if(reused)*reused=0;
    if(mismatches)*mismatches=UINT32_MAX;
    if(!f||!mismatches||!reused||!world||!width||!height||pitch<width||
       width!=f->layers.width||height!=f->layers.height||
       (uint64_t)width*height>AVP_VK_WALL_PIXEL_MAX_FRAME_BYTES/4u||
       (size_t)pitch>SIZE_MAX/sizeof(uint32_t)/height||
       !(f->filtered_records?avp_gl_filtered_frame_ready_r787(f):
         (f->validated_build&&avp_vk_layered_frame_ready_for_present(f))))return 0;
    const size_t row_bytes=(size_t)width*sizeof(uint32_t);
    const size_t bytes=row_bytes*height;
    if(f->verified_world&&f->verified_world_bytes==bytes){
        int equal=1;
        if(pitch==width)equal=!memcmp(f->verified_world,world,bytes);
        else for(uint32_t y=0;y<height;y++){
            if(memcmp(f->verified_world+(size_t)y*width,world+(size_t)y*pitch,row_bytes)){
                equal=0;break;
            }
        }
        if(equal){*mismatches=0;*reused=1;return 1;}
    }
    const int matches=f->filtered_records?avp_gl_filtered_frame_matches_world_r787(f,world,pitch,width,height,mismatches):
        avp_vk_layered_frame_validated_tape_matches_world(f,world,pitch,width,height,mismatches);
    if(!matches){
        free(f->verified_world);f->verified_world=NULL;f->verified_world_bytes=0;return 0;
    }
    if(f->verified_world_bytes!=bytes){
        free(f->verified_world);f->verified_world=malloc(bytes);
        f->verified_world_bytes=f->verified_world?bytes:0;
    }
    /* Allocation failure is harmless: full validation already succeeded. */
    if(f->verified_world){
        if(pitch==width)memcpy(f->verified_world,world,bytes);
        else for(uint32_t y=0;y<height;y++)
            memcpy(f->verified_world+(size_t)y*width,world+(size_t)y*pitch,row_bytes);
    }
    return 1;
}
int avp_vk_layered_frame_cached_world_matches(AvpVkLayeredFrame *f,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,uint32_t *errors,int *reused){
    if(f&&f->filtered_records){if(errors)*errors=UINT32_MAX;if(reused)*reused=0;return 0;}
    return layered_cached_world_matches_r788(f,world,pitch,width,height,errors,reused);
}
int avp_gl_filtered_frame_cached_matches_r788(AvpVkLayeredFrame *f,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,uint32_t *errors,int *reused){
    if(!avp_gl_filtered_frame_ready_r787(f)){if(errors)*errors=UINT32_MAX;if(reused)*reused=0;return 0;}
    return layered_cached_world_matches_r788(f,world,pitch,width,height,errors,reused);
}
int avp_vk_layered_frame_oracle_make(const AvpVkLayeredFrame *f,
    uint32_t format,uint8_t *dst,size_t bytes)
{
    uint8_t *temp=NULL;
    if(!f||!dst||!f->flats.data||!f->layers.column_start||
       (format!=AVP_VK_WALL_PIXEL_RGBA8&&format!=AVP_VK_WALL_PIXEL_BGRA8)||
       (uint64_t)f->layers.width*f->layers.height*4u!=bytes||
       bytes>AVP_VK_WALL_PIXEL_MAX_FRAME_BYTES)return 0;
    temp=(uint8_t*)malloc(bytes);
    if(!temp)return 0;
    for(uint32_t y=0u;y<f->layers.height;y++){
        for(uint32_t x=0u;x<f->layers.width;x++){
            AvpVkFlatTexel ref;
            uint32_t rgb=0u;uint8_t alpha=0u;
            size_t at=((size_t)y*f->layers.width+x)*4u;
            /* Derive from original independently captured source layers,
             * NEVER from the GPU stream and never from Software RGB pixels. */
            if(!replay_pixel(f,x,y,&ref,NULL,NULL))goto fail;
            if(ref.slot!=AVP_VK_FLAT_NO_IMAGE &&
               (!source_ref(f,ref.slot,ref.source_x,ref.source_y,
                            ref.cry_shade,&rgb,&alpha)||alpha!=255u))goto fail;
            temp[at]=(uint8_t)(format==AVP_VK_WALL_PIXEL_BGRA8 ? rgb : rgb>>16u);
            temp[at+1u]=(uint8_t)(rgb>>8u);
            temp[at+2u]=(uint8_t)(format==AVP_VK_WALL_PIXEL_BGRA8 ? rgb>>16u : rgb);
            temp[at+3u]=255u;
        }
    }
    memcpy(dst,temp,bytes);free(temp);return 1;
fail:
    free(temp);return 0;
}
int avp_vk_layered_frame_oracle_matches_world(const AvpVkLayeredFrame *f,
    const uint32_t *software_world,uint32_t pitch,uint32_t width,uint32_t height,
    uint32_t *mismatches)
{
    uint32_t errors=0u;
    if(mismatches)*mismatches=UINT32_MAX;
    if(!f||!mismatches||!software_world||!f->flats.data||
       !f->layers.column_start||!f->cry_lut||!width||!height||
       width!=f->layers.width||height!=f->layers.height||pitch<width||
       width>AVP_VK_WALL_PIXEL_MAX_FRAME_BYTES/4u||
       height>AVP_VK_WALL_PIXEL_MAX_FRAME_BYTES/4u/width||
       (size_t)pitch>SIZE_MAX/sizeof(uint32_t)/height)return 0;
    for(uint32_t y=0u;y<height;y++){
        const uint32_t *row=software_world+(size_t)y*pitch;
        for(uint32_t x=0u;x<width;x++){
            AvpVkFlatTexel ref;
            uint32_t rgb=0u;
            uint8_t alpha=0u;
            /* Preserve original independent wall/portal alpha and depth
             * replay. Do not use the already-resolved GPU geometry. */
            if(!replay_pixel(f,x,y,&ref,NULL,NULL))return 0;
            if(ref.slot!=AVP_VK_FLAT_NO_IMAGE &&
               (!source_ref(f,ref.slot,ref.source_x,ref.source_y,
                            ref.cry_shade,&rgb,&alpha)||alpha!=255u))return 0;
            if((row[x]&0x00ffffffu)!=rgb)errors++;
        }
    }
    *mismatches=errors;
    return errors==0u;
}
int avp_vk_layered_frame_compare(const AvpVkLayeredFrame *f,uint32_t format,
    const uint8_t *gpu,size_t bytes,uint32_t *mismatches)
{
    uint8_t *oracle=NULL;uint32_t errors=0u;
    if(mismatches)*mismatches=UINT32_MAX;
    if(!mismatches||!gpu||!f||!f->layers.width||
       (uint64_t)f->layers.width*f->layers.height*4u!=bytes)return 0;
    oracle=(uint8_t*)malloc(bytes);
    if(!oracle)return 0;
    if(!avp_vk_layered_frame_oracle_make(f,format,oracle,bytes)){
        free(oracle);return 0;
    }
    for(size_t i=0;i<bytes;i+=4u)
        if(memcmp(gpu+i,oracle+i,4u)!=0)errors++;
    free(oracle);
    *mismatches=errors;
    return errors==0u;
}

int avp_gl_world_bilinear_build_r786(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpGLFlatBilinearR785 *out){
    AvpGLFlatBilinearR785 temp={0};
    const AvpGpuRgbImage *sources[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    if(!scene||!state||!out||out->records||out->count||out->source_pixels||out->source_slots||
       !avp_gl_flat_bilinear_build_r785(scene,&temp))return 0;
    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){
        const AvpWorldImageMeta *m=&scene->image[k];
        const AvpGpuRgbImage *im=avp_world_scene_source(state,k);
        if(im&&im->rgb&&im->width>0&&im->height>0&&m->width==(unsigned)im->width&&m->height==(unsigned)im->height&&
           m->encoding==(im->cry16?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8))sources[k]=im;
    }
    for(size_t i=0;i<temp.count;i++){
        AvpGLBilinearR785 *r=&temp.records[i];
        if(r->material==AVP_GL_BILINEAR_VOID_R785)continue;
        unsigned k=r->material>>9u;
        if(k>=AVP_WORLD_SCENE_IMAGE_SLOTS||!sources[k])goto fail;
        temp.sampled[k]=1u;
        int a=bilinear_coverage_r786(sources[k],r);
        if(a<0)goto fail;
        if(!a)*r=(AvpGLBilinearR785){0,0,0,AVP_GL_BILINEAR_VOID_R785};
    }
    if(!avp_gl_wall_bilinear_overlay_r786(scene,sources,&temp))goto fail;
    uint8_t seen[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};temp.source_pixels=temp.source_slots=0;
    for(size_t i=0;i<temp.count;i++)if(temp.records[i].material!=AVP_GL_BILINEAR_VOID_R785){
        unsigned k=temp.records[i].material>>9u;temp.source_pixels++;
        if(!seen[k]){seen[k]=1;temp.source_slots++;}
    }
    *out=temp;return 1;
fail:
    avp_gl_flat_bilinear_dispose_r785(&temp);return 0;
}

/* R787: production GL bilinear tape, with the existing packed source-art
 * ownership. Only visible materials need upload. A distinct record pointer
 * prevents accidental admission to the nearest/Vulkan AVFL validator. */
int avp_gl_filtered_frame_build_r787(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpVkLayeredFrame *out,AvpVkPackedArtCache *cache)
{
    AvpGLFlatBilinearR785 filtered={0};
    AvpWorldGpuStaging staging={0};
    AvpVkLayeredFrame *f=NULL;
    uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    size_t total=0;
    int ok=0;
    if(!scene||!state||!out||out->filtered_records||out->filtered_compact||out->geometry.data||out->flats.data||
       out->layers.column_start||out->slots.used_count||out->cry_lut)return 0;
    if(!avp_gl_world_bilinear_build_r786(scene,state,&filtered))return 0;
    if(!filtered.source_slots)goto done;
    f=calloc(1,sizeof(*f));if(!f)goto done;
    f->layers.width=scene->width;f->layers.height=scene->height;
    f->geometry.pixels=(uint32_t)filtered.count;
    f->geometry.source_pixels=filtered.source_pixels;
    f->geometry.source_slots=filtered.source_slots;
    /* Pack in the existing bounds walk, not in the GL submission loop.
     * Allocation/representation failure leaves the original tape usable. */
    const char *compact=getenv("AVP_OPENGL_COMPACT_BILINEAR");
    if(!compact||strcmp(compact,"0"))f->filtered_compact=malloc(filtered.count*sizeof(*f->filtered_compact));
    for(unsigned y=0;y<scene->height;y++)for(unsigned x=0;x<scene->width;x++){
        const size_t idx=(size_t)y*scene->width+x;
        const AvpGLBilinearR785 *r=&filtered.records[idx];
        const unsigned k=r->material>>9u;
        if(r->material!=AVP_GL_BILINEAR_VOID_R785&&k>=AVP_WORLD_SCENE_IMAGE_SLOTS)goto done;
        if(f->filtered_compact){
            const AvpWorldImageMeta *m=k<AVP_WORLD_SCENE_IMAGE_SLOTS?&scene->image[k]:NULL;
            if(!avp_gl_bilinear_compact_r791(r,m?m->width:0u,m?m->height:0u,&f->filtered_compact[idx])){
                free(f->filtered_compact);f->filtered_compact=NULL;
            }
        }
        if(r->material==AVP_GL_BILINEAR_VOID_R785)continue;
        AvpVkSourceBounds *b=&f->visible_bounds[k];
        if(!used[k]){*b=(AvpVkSourceBounds){x,y,x+1u,y+1u};used[k]=1;}
        else{if(x<b->x0)b->x0=x;if(y<b->y0)b->y0=y;if(x>=b->x1)b->x1=x+1u;if(y>=b->y1)b->y1=y+1u;}
    }
    /* Retain all sampled source art, even when a wall hides it or alpha
     * rejects it. Otherwise an alpha edit could make an exact reuse stale. */
    avp_packed_art_age_r776(cache,filtered.sampled);
    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(filtered.sampled[k]){
        const AvpGpuRgbImage *im=avp_world_scene_source(state,k);
        if(!im||!im->rgb||im->width<=0||im->height<=0||im->width>8192||im->height>8192||
           scene->image[k].width!=(unsigned)im->width||scene->image[k].height!=(unsigned)im->height||
           scene->image[k].encoding!=(im->cry16?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8))goto done;
        size_t n=(size_t)im->width*im->height*4u;
        if(n>64u*1024u*1024u||n>128u*1024u*1024u-total||!avp_layer_pack_art(f,&staging,cache,k,im,n,filtered.sampled,AVP_PACKED_ART_CAP))goto done;
        total+=n;f->images[k]=im;
        if(!used[k])continue;
        const AvpVkWallPixelSource *src=&f->pixels[k];
        f->slots.order[f->slots.used_count++]=k;
        f->slots.slots[k]=(AvpVkWallSlot){1u,1u,src->width,src->height,src->encoding};
    }
    f->slots.active_columns=f->slots.used_count;
    f->cry_lut=avp_world_gpu_shared_cry_lut_r776();
    if(!f->cry_lut){
        f->owned_cry_lut=malloc(65536u*sizeof(uint32_t));
        if(!f->owned_cry_lut||!avp_world_gpu_build_cry_lut(f->owned_cry_lut,65536u))goto done;
        f->cry_lut=f->owned_cry_lut;
    }
    f->filtered_records=filtered.records;filtered.records=NULL;
    if(!avp_gl_filtered_frame_ready_r787(f))goto done;
    *out=*f;memset(f,0,sizeof(*f));ok=1;
done:
    avp_gl_flat_bilinear_dispose_r785(&filtered);
    avp_world_gpu_staging_dispose(&staging);
    avp_vk_layered_frame_dispose(f);free(f);return ok;
}
int avp_gl_filtered_frame_ready_r787(const AvpVkLayeredFrame *f){
    return f&&f->filtered_records&&!f->validated_build&&!f->geometry.data&&!f->flats.data&&
        f->layers.width&&f->layers.height&&f->layers.width<=8192u&&f->layers.height<=8192u&&
        f->geometry.pixels==(size_t)f->layers.width*f->layers.height&&
        f->geometry.pixels<=AVP_VK_FLAT_MAX_BYTES/16u&&f->geometry.source_pixels<=f->geometry.pixels&&
        f->geometry.source_pixels&&f->slots.used_count&&f->slots.used_count<=AVP_WORLD_SCENE_IMAGE_SLOTS&&
        f->slots.used_count==f->geometry.source_slots&&f->cry_lut;
}
/* Independent packed-art color oracle, including void black. This is a
 * conservative development gate: the full Software world still exists. */
static void avp_gl_filtered_compare_band_r790(AvpLayerWorldCompareBand *job)
{
    const AvpVkLayeredFrame *f=job->frame;
    const uint32_t *world=job->world;
    const uint32_t pitch=job->pitch,width=job->width;
    job->ok=0;
    uint32_t mismatches=0;
    /* R789: local to a single immutable frame comparison. Reuse decoded
     * neighbors, not a previous frame or an interpolated pixel. All weights
     * and every destination color remain independently checked. */
    uint32_t px=0,py=0,material=AVP_GL_BILINEAR_VOID_R785,colors[4];
    uint32_t last_weights=UINT32_MAX,last_rgb=0;
    for(unsigned y=job->y0;y<job->y1;y++)for(unsigned x=0;x<width;x++){
        const AvpGLBilinearR785 *r=&f->filtered_records[(size_t)y*width+x];
        uint32_t rgb=0;
        if(r->material!=AVP_GL_BILINEAR_VOID_R785){
            const unsigned wx=r->weights&2047u,wy=r->weights>>11u;
            if(wx>1024u||wy>1024u)return;
            if(r->material!=material||r->x!=px||r->y!=py){
                unsigned k=r->material>>9u;if(k>=AVP_WORLD_SCENE_IMAGE_SLOTS)return;
                const AvpVkWallPixelSource *a=&f->pixels[k];
                if(!avp_world_gpu_bilinear_footprint_r789(a->words,a->width,a->height,a->encoding,f->cry_lut,
                   r->x&65535u,r->x>>16u,r->y&65535u,r->y>>16u,(int)(r->material&511u)-255,colors))return;
                px=r->x;py=r->y;material=r->material;last_weights=UINT32_MAX;
            }
            if(last_weights!=r->weights){last_rgb=avp_world_gpu_bilinear_mix_r789(colors,wx,wy);last_weights=r->weights;}
            rgb=last_rgb;
        }
        mismatches+=(rgb!=(world[(size_t)y*pitch+x]&0xffffffu));
    }
    job->mismatches=mismatches;job->ok=1;
}
int avp_gl_filtered_frame_matches_world_r787(const AvpVkLayeredFrame *f,
    const uint32_t *world,uint32_t pitch,uint32_t width,uint32_t height,uint32_t *errors){
    if(errors)*errors=UINT32_MAX;
    if(!avp_gl_filtered_frame_ready_r787(f)||!world||pitch<width||
       width!=f->layers.width||height!=f->layers.height||
       (size_t)pitch>SIZE_MAX/sizeof(uint32_t)/height)return 0;
    return avp_layer_compare_rows_r790(f,world,pitch,width,height,errors);
}

/* Direct GL source-art acquisition, using the same exact cache. No pixel tape. */
int avp_gl_direct_art_r792(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,const uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS],
    AvpVkLayeredFrame *out,AvpVkPackedArtCache *cache){
    if(!scene||!state||!used||!out||out->cry_lut||out->filtered_records||out->geometry.data||out->layers.spans)return 0;
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(out->shared_art[i]||out->owned_words[i])return 0;
    AvpVkLayeredFrame f={0};AvpWorldGpuStaging staging={0};size_t total=0;int ok=0;
    avp_packed_art_age_r776(cache,used);
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(used[i]){
        const AvpGpuRgbImage *im=avp_world_scene_source(state,i);
        if(!im||!im->rgb||im->width<=0||im->height<=0||im->width>8192||im->height>8192||
           scene->image[i].width!=(unsigned)im->width||scene->image[i].height!=(unsigned)im->height||
           scene->image[i].encoding!=(im->cry16?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8))goto done;
        size_t n=(size_t)im->width*im->height*4u;
        if(n>64u*1024u*1024u||n>128u*1024u*1024u-total||!avp_layer_pack_art(&f,&staging,cache,i,im,n,used,AVP_DIRECT_PACKED_ART_CAP_R820))goto done;
        total+=n;f.images[i]=im;
    }
    f.cry_lut=avp_world_gpu_shared_cry_lut_r776();
    if(!f.cry_lut){f.owned_cry_lut=malloc(65536u*4);if(!f.owned_cry_lut||!avp_world_gpu_build_cry_lut(f.owned_cry_lut,65536u))goto done;f.cry_lut=f.owned_cry_lut;}
    *out=f;memset(&f,0,sizeof(f));ok=1;
done:avp_world_gpu_staging_dispose(&staging);avp_vk_layered_frame_dispose(&f);return ok;
}
