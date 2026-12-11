#ifndef AVP_NATIVE_CRY_WALL_COLUMN_H
#define AVP_NATIVE_CRY_WALL_COLUMN_H
#include "native_cry_compositor.h"
#include "jaguar/avp_gpu/wall_raster_dda.h"
#include "jaguar/avp_gpu/hires_alpha_blend.h"
#include <limits.h>
/* Staged host-projection writer. 128x128, opaque, point-sampled only.
 * words must come from verified native decode/composition, not inverse RGB.
 * Caller supplies pre-clipped geometry (including portal/door apertures),
 * resolved/reflected source column and optional matching depth surface.
 * Fresh mode requires a known-cleared, exclusively owned opaque span.
 * Validity bytes must be exclusively owned or serialized across workers;
 * a parallel column dispatch with unaligned boundaries is NOT safe.
 * Geometry, filtered sampling and original Jaguar depth parity are separate.
 */
static inline int avp_native_cry_wall128(AvpNativeCrySurface *s,float *owners,
    unsigned stride,unsigned x,int y0,int y1,int base_y0,int wall_h,
    const u16 *texture,unsigned tx,int shift,int shade,float depth,int fresh)
{
    if(!s||!texture||!stride||x>=stride||tx>=128u||wall_h<=0||y0<0||y1<y0||
       (size_t)y1>s->count/stride||shade < -32768||shade > 32767||
       (int64_t)y0-base_y0< -1000000||(int64_t)y1-base_y0>1000000) return 0;
    int previous=-1;u16 color=0;
    AvpWallRowDda rows=avp_wall_row_dda_begin(y0-base_y0,wall_h);
    for(int y=y0;y<y1;y++){
        size_t at=(size_t)y*stride+x;
        if(!owners||fresh||!(owners[at]<=depth)){
            /* DDA is valid only when its step is <= denominator. For
             * minification use the exact signed midpoint division. */
            int64_t row=wall_h>=128?avp_wall_row_dda_value(&rows):
                (((int64_t)y-base_y0)*2+1)*128/((int64_t)wall_h*2);
            row+=shift;
            int ty=row<0?0:row>127?127:(int)row;
            if(ty!=previous){
                u16 c=texture[(unsigned)ty*128u+tx];
                int v=(int)(c&255u)+shade;
                color=(u16)((c&0xff00u)|(v<0?0:v>255?255:v));
                previous=ty;
            }
            if(owners)owners[at]=depth;
            avp_native_cry_store(s,at,color);
        }
        if(wall_h>=128)avp_wall_row_dda_advance(&rows);
    }
    return 1;
}
/* An RGB-only replacement or filtered result has no authoritative CRY word.
 * Preserve both planes on rejected/transparent pixels. Blend against the
 * current CRY value, NOT a stale RGB plane. Even identical-color opaque
 * writes invalidate native provenance. */
static inline int avp_native_cry_wall_rgb(AvpNativeCrySurface *s,float *owners,
    size_t at,float depth,u32 color,unsigned alpha)
{
    if(!s||at>=s->count||!alpha||(owners&&owners[at]<=depth))return 0;
    if(owners)owners[at]=depth;
    avp_native_cry_store_rgb(s,at,avp_gpu_hires_alpha_blend(avp_native_cry_get_rgb(s,at),color,alpha));
    return 1;
}
#endif
