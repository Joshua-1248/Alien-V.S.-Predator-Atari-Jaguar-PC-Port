#ifndef AVP_NATIVE_CRY_WALL_FAST_R563_H
#define AVP_NATIVE_CRY_WALL_FAST_R563_H
#include "native_cry_compositor.h"
#include "wall_raster_dda.h"
/* Opaque 128x128 native texture. Caller clips and owns the validity bytes.
 * Fresh is only valid for an exclusively owned, cleared terminal column.
 * All other spans retain the exact original <= depth test. */
static inline void avp_native_wall128_r563(AvpNativeCrySurface *s,float *owners,
    unsigned stride,unsigned x,int y0,int y1,int base,int height,
    const u16 *tex,unsigned tx,int shift,int shade,const u32 *lut,float z,int fresh)
{
    AvpWallRowDda rows=avp_wall_row_dda_begin(y0-base,height);
    size_t at=(size_t)y0*stride+x;
    int previous=-1;u16 word=0;u32 color=0;
    const u8 bit=(u8)(1u<<(x&7u));
    /* Width is byte-aligned at this dispatch boundary. */
    size_t vi=at>>3;const unsigned vs=stride>>3;
    for(int y=y0;y<y1;++y,at+=stride,vi+=vs,avp_wall_row_dda_advance(&rows)){
        if(!fresh && owners[at]<=z)continue;
        owners[at]=z;
        int ty=avp_wall_row_dda_value(&rows)+shift;
        if(ty<0)ty=0;
        if(ty>127)ty=127;
        if(ty!=previous){
            const u16 c=tex[(unsigned)ty*128u+tx];
            int intensity=(int)(c&255u)+shade;
            if(intensity<0)intensity=0;
            if(intensity>255)intensity=255;
            word=(u16)((c&0xff00u)|(unsigned)intensity);
            color=lut[word];previous=ty;
        }
        s->rgb[at]=color;s->words[at]=word;
        s->valid[vi]|=bit;
    }
}
#endif
