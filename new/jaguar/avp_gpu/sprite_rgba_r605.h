#ifndef AVP_SPRITE_RGBA_R605_H
#define AVP_SPRITE_RGBA_R605_H
#include "sprite_rgba_r567.h"
/* Cheap dispatch hint, not a correctness test. Sparse replacements benefit
 * from transparent sampling; densely covered and small projected sprites
 * retain the R567 sampler. No cached pointer, image metadata or allocation. */
static inline int avp_sprite_rgba_sparse_r605(const AvpGpuRgbImage *s,
    unsigned projected_width,unsigned projected_height)
{
    if(!s||!s->alpha||s->width<=0||s->height<=0||
       (uint64_t)projected_width*projected_height<4096u)return 0;
    unsigned zero=0;
    for(unsigned y=0;y<8;y++){
        const size_t row=(size_t)(((uint64_t)(2*y+1)*(unsigned)s->height)/16u)*(unsigned)s->width;
        for(unsigned x=0;x<8;x++){
            const size_t col=(size_t)(((uint64_t)(2*x+1)*(unsigned)s->width)/16u);
            zero+=s->alpha[row+col]==0u;
        }
    }
    return zero>=16u;
}
/* Exact level-zero interpolation: four transparent texels cannot contribute
 * color or opacity. Keep the old floating-point accumulation order. */
static inline uint32_t avp_sprite_rgba_sample_r605(const AvpGpuRgbImage *s,
    AvpSpriteAxisR567 x,AvpSpriteAxisR567 y,unsigned *alpha)
{
    const size_t row0=(size_t)y.lo*(unsigned)s->width,row1=(size_t)y.hi*(unsigned)s->width;
    const size_t i0=row0+x.lo,i1=row0+x.hi,i2=row1+x.lo,i3=row1+x.hi;
    const unsigned a0=s->alpha[i0],a1=s->alpha[i1],a2=s->alpha[i2],a3=s->alpha[i3];
    if(!(a0|a1|a2|a3)){*alpha=0;return 0;}
    const double wa0=((1.0-x.frac)*(1.0-y.frac))*a0,
                 wa1=(x.frac*(1.0-y.frac))*a1,
                 wa2=((1.0-x.frac)*y.frac)*a2,
                 wa3=(x.frac*y.frac)*a3;
    const double aa=((wa0+wa1)+wa2)+wa3;
    *alpha=(unsigned)(aa+0.5);
    if(aa<0.0001)return 0u;
    const uint8_t *p0=s->rgb+i0*3u,*p1=s->rgb+i1*3u,*p2=s->rgb+i2*3u,*p3=s->rgb+i3*3u;
    const double rr=((wa0*p0[0]+wa1*p1[0])+wa2*p2[0])+wa3*p3[0],
                 gg=((wa0*p0[1]+wa1*p1[1])+wa2*p2[1])+wa3*p3[1],
                 bb=((wa0*p0[2]+wa1*p1[2])+wa2*p2[2])+wa3*p3[2];
    return ((unsigned)(rr/aa+0.5)<<16u)|((unsigned)(gg/aa+0.5)<<8u)|(unsigned)(bb/aa+0.5);
}
#endif
