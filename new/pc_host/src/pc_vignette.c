#include "pc/pc_vignette.h"
#include <stdlib.h>
#include <string.h>
#include "../../game_micro_optimization/vignette_fast.h"

/* Radial falloff in the final viewport's normalized coordinates (not the
 * Jaguar projection).  x^2+y^2 = 0 at center, nearly 2 at corners.
 * The smoothstep eliminates a harsh visible inner ring. All per-frame work
 * uses the precomputed 8-bit weights; no per-frame sqrt/pow/floats. */
int avp_pc_vignette_prepare(AvpPcVignetteMask *cache,unsigned width,unsigned height)
{
    uint8_t *weights;
    size_t n;
    if(!cache||!width||!height||width>SIZE_MAX/height)return 0;
    if(cache->weights&&cache->width==width&&cache->height==height)return 1;
    n=(size_t)width*height;
    weights=(uint8_t *)malloc(n);
    if(!weights)return 0;
    /* R745: normalized pixel-center distances are exactly symmetric.
     * Compute one quadrant with the original integer formula, mirror each
     * row and copy its opposite row. Odd dimensions include the center once. */
    const unsigned half_w=width/2u+width%2u, half_h=height/2u+height%2u;
    /* R748: horizontal distance is invariant across rows. Bound the local
     * table to ordinary PC resolutions (including 8K); wider masks keep
     * the original calculation. The smoothstep has only 256 inputs. */
    uint32_t dx2[4096];
    uint8_t curve[256];
    const int mapped=half_w<=sizeof(dx2)/sizeof(dx2[0]);
    if(mapped)for(unsigned x=0;x<half_w;x++){
        const uint32_t dx=(uint32_t)(((uint64_t)width-(2u*(uint64_t)x+1u))*1024u/width);
        dx2[x]=dx*dx;
    }
    for(unsigned t=0;t<256u;t++)curve[t]=(uint8_t)((t*t*(765u-2u*t)+32512u)/65025u);
    for(unsigned y=0;y<half_h;y++){
        const uint32_t dy=(uint32_t)(((uint64_t)height-(2u*(uint64_t)y+1u))*1024u/height);
        const uint32_t dy2=dy*dy;
        uint8_t *row=weights+(size_t)y*width;
        for(unsigned x=0;x<half_w;x++){
            uint32_t r2;
            if(mapped)r2=dx2[x]+dy2;
            else{
                const uint32_t dx=(uint32_t)(((uint64_t)width-(2u*(uint64_t)x+1u))*1024u/width);
                r2=dx*dx+dy2;
            }
            unsigned t=0u;
            if(r2>=2100000u)t=255u;
            else if(r2>400000u)t=(unsigned)(((uint64_t)(r2-400000u)*255u)/1700000u);
            const uint8_t weight=curve[t];
            row[x]=row[width-1u-x]=weight;
        }
        if(y!=height-1u-y)memcpy(weights+(size_t)(height-1u-y)*width,row,width);
    }
    /* The full mask remains the single source of truth. Edge spans are
     * optional: on allocation failure the old full-row loop still works. */
    unsigned *left_count=(unsigned*)malloc((size_t)height*sizeof(unsigned));
    unsigned *right_count=(unsigned*)malloc((size_t)height*sizeof(unsigned));
    if(!left_count||!right_count){
        free(left_count);free(right_count);
        left_count=right_count=NULL;
    }
    free(cache->weights);
    free(cache->left_count);
    free(cache->right_count);
    cache->left_count=left_count;
    cache->right_count=right_count;
    cache->span_valid=0u;
    cache->weights=weights;
    cache->width=width;
    cache->height=height;
    return 1;
}

void avp_pc_vignette_destroy(AvpPcVignetteMask *cache)
{
    if(!cache)return;
    free(cache->weights);
    free(cache->left_count);
    free(cache->right_count);
    cache->left_count=cache->right_count=NULL;
    cache->span_valid=0u;
    cache->weights=NULL;
    cache->width=cache->height=0u;
}

typedef struct AvpVignettePassR615 {
    const AvpPcVignetteMask *cache;
    uint32_t *pixels;
    unsigned pitch,x,y,width,strength;
    int micro;
} AvpVignettePassR615;

static void vignette_rows_r615(void *context,unsigned first,unsigned last)
{
    const AvpVignettePassR615 *pass=context;
    const AvpPcVignetteMask *cache=pass->cache;
    uint32_t *pixels=pass->pixels;
    const unsigned pitch=pass->pitch,x=pass->x,y=pass->y,width=pass->width,strength=pass->strength;
#if defined(__linux__) && defined(__SSE2__) && defined(__x86_64__)
    const int micro=pass->micro;
#endif
    for(unsigned row=first;row<last;row++){
        uint32_t *out=pixels+(size_t)(y+row)*pitch+x;
        const uint8_t *mask=cache->weights+(size_t)row*width;
        const unsigned left=cache->span_valid?cache->left_count[row]:width;
        const unsigned right=cache->span_valid?cache->right_count[row]:0u;
        /* Original integer rounding and channel packing are unchanged. */
        for(unsigned span=0;span<2u;span++){
            const unsigned begin=span?width-right:0u;
            const unsigned end=span?width:left;
            unsigned col=begin;
#if defined(__linux__) && defined(__SSE2__) && defined(__x86_64__)
            if(micro && cache->span_valid && width>=640u)
                col=avp_micro_vignette_span(out,mask,begin,end,strength);
#endif
            for(;col<end;col++){
                const unsigned opacity=(mask[col]*strength+50u)/100u;
                if(opacity){
                    const uint32_t color=out[col];
                    const unsigned brightness=256u-opacity;
                    out[col]=((color&0x00ff00ffu)*brightness>>8&0x00ff00ffu)|
                             ((color&0x0000ff00u)*brightness>>8&0x0000ff00u);
                }
            }
        }
    }
}

static void vignette_apply_impl(AvpPcVignetteMask *cache,
    uint32_t *pixels,unsigned pitch,unsigned frame_width,unsigned frame_height,
    unsigned x,unsigned y,unsigned width,unsigned height,unsigned strength,int micro,AvpVignetteDispatchFn dispatch)
{
    if(!cache||!pixels||!strength||!width||!height||strength>100u||
       frame_width>pitch||x>frame_width||y>frame_height||
       width>frame_width-x||height>frame_height-y)return;
    if(!avp_pc_vignette_prepare(cache,width,height))return;
    /* R390: the vignette has a contiguous zero-opacity middle interval on
     * each row. Calculate its exact bounds only when dimensions or intensity
     * change. At constant intensity, never read/touch pixels in that region. */
    if(cache->left_count && cache->right_count &&
       (!cache->span_valid||cache->span_strength!=strength)){
        /* On the generated radial mask, opacity decreases monotonically
         * towards the middle and is symmetric in both axes. Find the first
         * zero via binary search; preserve the old all-nonzero convention. */
        const unsigned half_h=height/2u+height%2u;
        const unsigned half_w=width/2u+width%2u;
        for(unsigned row=0;row<half_h;row++){
            const uint8_t *mask=cache->weights+(size_t)row*width;
            unsigned lo=0u,hi=half_w;
            while(lo<hi){
                unsigned mid=lo+(hi-lo)/2u;
                if((mask[mid]*strength+50u)/100u)lo=mid+1u;
                else hi=mid;
            }
            const unsigned left=lo==half_w?width:lo;
            const unsigned right=lo==half_w?0u:lo;
            cache->left_count[row]=cache->left_count[height-1u-row]=left;
            cache->right_count[row]=cache->right_count[height-1u-row]=right;
        }
        cache->span_strength=strength;
        cache->span_valid=1u;
    }
    AvpVignettePassR615 pass={cache,pixels,pitch,x,y,width,strength,micro};
    /* Prepare mask/spans on the caller; workers only read them and own
     * disjoint rows. The dispatcher must complete before the cache is reused. */
    if(dispatch && micro && cache->span_valid && width>=1920u && height>=1080u &&
       (uint64_t)width*height<=UINT32_MAX)
        dispatch(vignette_rows_r615,&pass,height,(unsigned)((uint64_t)width*height));
    else vignette_rows_r615(&pass,0u,height);
}

void avp_pc_vignette_apply(AvpPcVignetteMask *cache,
    uint32_t *pixels,unsigned pitch,unsigned frame_width,unsigned frame_height,
    unsigned x,unsigned y,unsigned width,unsigned height,unsigned strength)
{
    vignette_apply_impl(cache,pixels,pitch,frame_width,frame_height,x,y,width,height,strength,0,NULL);
}

void avp_pc_vignette_apply_micro(AvpPcVignetteMask *cache,
    uint32_t *pixels,unsigned pitch,unsigned frame_width,unsigned frame_height,
    unsigned x,unsigned y,unsigned width,unsigned height,unsigned strength,int enabled)
{
    vignette_apply_impl(cache,pixels,pitch,frame_width,frame_height,x,y,width,height,strength,enabled,NULL);
}

void avp_pc_vignette_apply_dispatch_r615(AvpPcVignetteMask *cache,
    uint32_t *pixels,unsigned pitch,unsigned frame_width,unsigned frame_height,
    unsigned x,unsigned y,unsigned width,unsigned height,unsigned strength,
    AvpVignetteDispatchFn dispatch)
{
    vignette_apply_impl(cache,pixels,pitch,frame_width,frame_height,x,y,width,height,strength,1,dispatch);
}
