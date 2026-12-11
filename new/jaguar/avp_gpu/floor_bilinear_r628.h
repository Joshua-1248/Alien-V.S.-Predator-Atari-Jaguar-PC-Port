#ifndef AVP_FLOOR_BILINEAR_R628_H
#define AVP_FLOOR_BILINEAR_R628_H
#include "floor_bilinear_r625.h"
/* Scanline-local color reuse. Invalidate on bound texture or shade change. */
typedef struct AvpFloorBilinearR628 { unsigned key,valid; uint64_t rb[4]; unsigned g[4]; } AvpFloorBilinearR628;
static inline uint32_t avp_r628_floor_bilinear_128(const AvpFilterCryFloorBlock *b,AvpFloorBilinearR628 *q,double u,double v)
{
    const double fx=u*128.0-0.5,fy=v*128.0-0.5;
    /* Negative range is [-0.5,0), so floor is -1 there. */
    const int x=fx<0.0?-1:(int)fx,y=fy<0.0?-1:(int)fy;
    const unsigned ax=(unsigned)((fx-(double)x)*1024.0+0.5);
    const unsigned ay=(unsigned)((fy-(double)y)*1024.0+0.5);
    const unsigned x0=(unsigned)x&127u,y0=((unsigned)y&127u)*128u;
    const unsigned key=y0+x0;
    if(!q->valid || q->key!=key){
        const unsigned x1=(unsigned)(x+1)&127u,y1=((unsigned)(y+1)&127u)*128u;
        const unsigned idx[4]={y0+x0,y0+x1,y1+x0,y1+x1};
        for(unsigned i=0;i<4;i++){
            const uint16_t t=b->cry[idx[i]];
            const uint32_t c=b->cry_rgb[(t&0xff00u)|b->shade_lut[t&255u]];
            q->rb[i]=((uint64_t)(c>>16u)<<32u)|(c&255u);
            q->g[i]=(c>>8u)&255u;
        }
        /* Exact polynomial coefficients in unsigned modular arithmetic. */
        q->rb[3]=q->rb[3]-q->rb[2]-q->rb[1]+q->rb[0];
        q->rb[1]-=q->rb[0];q->rb[2]-=q->rb[0];
        q->g[3]=q->g[3]-q->g[2]-q->g[1]+q->g[0];
        q->g[1]-=q->g[0];q->g[2]-=q->g[0];
        q->rb[0]=(q->rb[0]<<20u)+((UINT64_C(524288)<<32u)|UINT64_C(524288));
        q->rb[1]<<=10u;q->rb[2]<<=10u;
        q->g[0]=(q->g[0]<<20u)+524288u;
        q->g[1]<<=10u;q->g[2]<<=10u;
        q->key=key;q->valid=1u;
    }
    const unsigned xy=ax*ay;
    const uint64_t rb=q->rb[0]+q->rb[1]*ax+q->rb[2]*ay+q->rb[3]*xy;
    const unsigned g=q->g[0]+q->g[1]*ax+q->g[2]*ay+q->g[3]*xy;
    return (uint32_t)((rb>>36u)&0xff0000u)|((g>>20u)<<8u)|(uint32_t)((rb>>20u)&255u);
}
#endif
