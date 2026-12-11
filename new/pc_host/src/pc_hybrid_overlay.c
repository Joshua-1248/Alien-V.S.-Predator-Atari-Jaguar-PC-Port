#include "pc/pc_hybrid_overlay.h"
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <pthread.h>
#endif
#if defined(__SSE2__) && (defined(__x86_64__) || defined(__i386__)) && !defined(AVP_OVERLAY_SCALAR)
#include <emmintrin.h>
#define AVP_OVERLAY_SSE2 1
#endif

int avp_hybrid_overlay_ensure(AvpHybridOverlay *f,uint32_t w,uint32_t h)
{
    size_t n;
    uint32_t *world,*foreground;
    if(!f)return 0;
    f->valid=0;
    if(!w||!h||w>AVP_HYBRID_OVERLAY_MAX_PIXELS/h)return 0;
    if(f->world && f->foreground && f->width==w && f->height==h)return 1;
    n=(size_t)w*h;
    world=(uint32_t*)malloc(n*sizeof(uint32_t));
    foreground=(uint32_t*)malloc(n*sizeof(uint32_t));
    if(!world||!foreground){free(world);free(foreground);return 0;}
    free(f->world);free(f->foreground);
    f->world=world;f->foreground=foreground;
    f->width=w;f->height=h;
    f->changed=f->transparent=0u;
    f->min_x=f->max_x=f->min_y=f->max_y=0u;
    return 1;
}
void avp_hybrid_overlay_invalidate(AvpHybridOverlay *f)
{
    if(f)f->valid=0;
}
void avp_hybrid_overlay_destroy(AvpHybridOverlay *f)
{
    if(!f)return;
    free(f->world);free(f->foreground);
    memset(f,0,sizeof(*f));
}
/* R729: extraction is independent for each destination row. A worker
 * writes only its own band and publishes private counts and bounds. */
typedef struct {
    AvpHybridOverlay *frame;
    const uint32_t *final;
    uint32_t stride,y0,y1,changed,minx,miny,maxx,maxy;
} AvpOverlayBand;
static void avp_overlay_band(AvpOverlayBand *band)
{
    AvpHybridOverlay *f=band->frame;
    const uint32_t *final=band->final;
    uint32_t stride=band->stride;
    uint32_t changed=0u,minx=0u,miny=0u,maxx=0u,maxy=0u;
    for(uint32_t y=band->y0;y<band->y1;y++){
        const uint32_t *row=final+(size_t)y*stride;
        const uint32_t *world=f->world+(size_t)y*f->width;
        uint32_t *fg=f->foreground+(size_t)y*f->width;
        uint32_t x=0u, row_changed=0u, row_min=f->width, row_max=0u;
#ifdef AVP_OVERLAY_SSE2
        /* Compare RGB only; high bytes never affect foreground eligibility.
         * Four unaligned pixels at a time, with exact scalar bounds/tail. */
        const __m128i rgb_mask=_mm_set1_epi32(0x00ffffff);
        const __m128i alpha=_mm_set1_epi32((int)0xff000000u);
        static const unsigned char count[16]={0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4};
        static const unsigned char first[16]={0,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0};
        static const unsigned char last[16]={0,1,2,2,3,3,3,3,4,4,4,4,4,4,4,4};
#if defined(__GNUC__) || defined(__clang__)
        /* R739: aggregate four vector masks before updating bounds/counts.
         * Exact per-vector stores preserve the original read/write order,
         * even when the caller uses overlapping buffers on the serial path. */
        for(;x+16u<=f->width;x+=16u){
            unsigned bits=0;
            for(unsigned k=0;k<16u;k+=4u){
                __m128i c=_mm_and_si128(_mm_loadu_si128((const __m128i*)(row+x+k)),rgb_mask);
                __m128i w=_mm_and_si128(_mm_loadu_si128((const __m128i*)(world+x+k)),rgb_mask);
                __m128i equal=_mm_cmpeq_epi32(c,w);
                bits|=((unsigned)_mm_movemask_ps(_mm_castsi128_ps(equal))^15u)<<k;
                _mm_storeu_si128((__m128i*)(fg+x+k),_mm_andnot_si128(equal,_mm_or_si128(c,alpha)));
            }
            if(bits){
                if(!row_changed)row_min=x+(unsigned)__builtin_ctz(bits);
                row_max=x+32u-(unsigned)__builtin_clz(bits);
                unsigned n=bits-((bits>>1u)&0x5555u);
                n=(n&0x3333u)+((n>>2u)&0x3333u);
                n=(n+(n>>4u))&0x0f0fu;
                row_changed+=(n+(n>>8u))&31u;
            }
        }
#endif
        for(;x+4u<=f->width;x+=4u){
            __m128i c=_mm_and_si128(_mm_loadu_si128((const __m128i*)(row+x)),rgb_mask);
            __m128i w=_mm_and_si128(_mm_loadu_si128((const __m128i*)(world+x)),rgb_mask);
            __m128i equal=_mm_cmpeq_epi32(c,w);
            unsigned bits=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(equal))^15u;
            _mm_storeu_si128((__m128i*)(fg+x),_mm_andnot_si128(equal,_mm_or_si128(c,alpha)));
            if(bits){
                if(!row_changed)row_min=x+first[bits];
                row_max=x+last[bits];row_changed+=count[bits];
            }
        }
#endif
        for(;x<f->width;x++){
            uint32_t color=row[x]&0xffffffu;
            if((world[x]&0xffffffu)==color)fg[x]=0u;
            else{
                fg[x]=0xff000000u|color;
                if(!row_changed)row_min=x;
                row_max=x+1u;row_changed++;
            }
        }
        if(row_changed){
            if(!changed){minx=row_min;maxx=row_max;miny=y;}
            else{if(row_min<minx)minx=row_min;if(row_max>maxx)maxx=row_max;}
            maxy=y+1u;changed+=row_changed;
        }
    }
    band->changed=changed;band->minx=minx;band->miny=miny;
    band->maxx=maxx;band->maxy=maxy;
}
#if !defined(_WIN32)
static void *avp_overlay_worker(void *arg)
{
    avp_overlay_band((AvpOverlayBand *)arg);return NULL;
}
/* Preserve serial behavior if a caller aliases its input with the output.
 * The normal game path uses separate allocations. Subtraction avoids
 * overflow from forming pointer-range end addresses. */
static int avp_overlay_disjoint(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x<=y ? y-x>=an : x-y>=bn;
}
#endif
int avp_hybrid_overlay_finish(AvpHybridOverlay *f,
    const uint32_t *final,uint32_t stride,uint32_t cap_percent)
{
    uint64_t n;
    uint32_t changed=0u,minx=0u,miny=0u,maxx=0u,maxy=0u;
    if(!f)return 0;
    f->valid=0;
    f->changed=f->transparent=0u;
    if(!final||!f->world||!f->foreground||!f->width||!f->height||
       f->height>AVP_HYBRID_OVERLAY_MAX_PIXELS/f->width||
       stride<f->width||cap_percent>100u)return 0;
    n=(uint64_t)f->width*f->height;
    /* Reject an unbounded source array address calculation. */
    if((size_t)stride>SIZE_MAX/sizeof(uint32_t)/f->height)return 0;
    unsigned workers=1u;
#if !defined(_WIN32)
    pthread_t threads[4];int started[4]={0};
    if(n>=1048576u&&f->height>=4u)workers=4u;
    const char *override=getenv("AVP_HYBRID_SOURCE_THREADS");
    if(override&&strcmp(override,"1")==0)workers=1u;
    else if(override&&strcmp(override,"4")==0&&f->height>=4u)workers=4u;
    if(workers>1u&&(!avp_overlay_disjoint(final,(size_t)stride*f->height*4u,
           f->foreground,(size_t)n*4u)||!avp_overlay_disjoint(f->world,(size_t)n*4u,
           f->foreground,(size_t)n*4u)))workers=1u;
#endif
    AvpOverlayBand bands[4]={{0}};
    for(unsigned k=0;k<workers;k++){
        AvpOverlayBand *band=&bands[k];
        band->frame=f;band->final=final;band->stride=stride;
        band->y0=(uint32_t)((uint64_t)k*f->height/workers);
        band->y1=(uint32_t)((uint64_t)(k+1u)*f->height/workers);
    }
#if !defined(_WIN32)
    for(unsigned k=1;k<workers;k++){
        if(pthread_create(&threads[k],NULL,avp_overlay_worker,&bands[k])==0)started[k]=1;
        else avp_overlay_band(&bands[k]);
    }
#endif
    avp_overlay_band(&bands[0]);
#if !defined(_WIN32)
    for(unsigned k=1;k<workers;k++)if(started[k])(void)pthread_join(threads[k],NULL);
#endif
    for(unsigned k=0;k<workers;k++){
        const AvpOverlayBand *band=&bands[k];
        if(!band->changed)continue;
        if(!changed){minx=band->minx;maxx=band->maxx;miny=band->miny;}
        else{if(band->minx<minx)minx=band->minx;if(band->maxx>maxx)maxx=band->maxx;}
        maxy=band->maxy;changed+=band->changed;
    }
    f->changed=changed;
    f->transparent=(uint32_t)(n-changed);
    f->min_x=minx;f->max_x=maxx;f->min_y=miny;f->max_y=maxy;
    /* Compare integers in uint64_t: no rounding or overflow at huge sizes.
     * Global CLUT/thermal fades often touch everything: fall back cleanly. */
    if((uint64_t)changed*100u>n*cap_percent)return 0;
    f->valid=1;
    return 1;
}
int avp_hybrid_overlay_reconstruct(const AvpHybridOverlay *f,
    uint32_t *dst,size_t dst_pixels)
{
    size_t n;
    if(!f||!f->valid||!f->world||!f->foreground||!dst||
       !f->width||!f->height||
       f->height>AVP_HYBRID_OVERLAY_MAX_PIXELS/f->width)return 0;
    n=(size_t)f->width*f->height;
    if(dst_pixels<n)return 0;
    for(size_t i=0u;i<n;i++){
        const uint32_t fg=f->foreground[i];
        if(fg>>24u==255u)dst[i]=fg&0x00ffffffu;
        else if(fg>>24u==0u)dst[i]=f->world[i]&0x00ffffffu;
        else return 0; /* partial alpha is intentionally never emitted */
    }
    return 1;
}
