#ifndef AVP_SPRITE_RGBA_R567_H
#define AVP_SPRITE_RGBA_R567_H
#include "jaguar/avp_gpu/texture_filter.h"
#include <math.h>
/* Exact level-zero, clamped, alpha-aware bilinear sampling. Keep the original
 * double operation order, including weight*alpha*channel and final division.
 * Only use for straight RGB PNGs; CRY-backed images and other plans fall back. */
#define AVP_SPRITE_RGBA_ROWS_R567 2048
 typedef struct AvpSpriteAxisR567 { unsigned lo,hi; double frac; } AvpSpriteAxisR567;
static inline AvpSpriteAxisR567 avp_sprite_axis_r567(double uv,unsigned extent)
{
    const double f=uv*(double)extent-0.5;
    const int i=(int)floor(f);
    const int j=i+1;
    const unsigned lo=(unsigned)(i<0?0:i>=(int)extent?(int)extent-1:i);
    const unsigned hi=(unsigned)(j<0?0:j>=(int)extent?(int)extent-1:j);
    return (AvpSpriteAxisR567){lo,hi,f-(double)i};
}
static inline int avp_sprite_rgba_eligible_r567(const AvpGpuRgbImage *s,AvpFilterPlan p)
{
    return s&&s->rgb&&s->alpha&&!s->cry16&&s->width>0&&s->height>0&&
        p.level==0u&&p.taps<=1u&&p.bilinear;
}
static inline uint32_t avp_sprite_rgba_sample_r567(const AvpGpuRgbImage *s,
    AvpSpriteAxisR567 x,AvpSpriteAxisR567 y,unsigned *alpha)
{
    const size_t row0=(size_t)y.lo*(unsigned)s->width,row1=(size_t)y.hi*(unsigned)s->width;
    const size_t at[4]={row0+x.lo,row0+x.hi,row1+x.lo,row1+x.hi};
    const double wt[4]={(1.0-x.frac)*(1.0-y.frac),x.frac*(1.0-y.frac),
                        (1.0-x.frac)*y.frac,x.frac*y.frac};
    double aa=0,rr=0,gg=0,bb=0;
    for(unsigned k=0;k<4;k++){
        const uint8_t *p=s->rgb+at[k]*3u;
        const double wa=wt[k]*s->alpha[at[k]];
        aa+=wa;rr+=wa*p[0];gg+=wa*p[1];bb+=wa*p[2];
    }
    *alpha=(unsigned)(aa+0.5);
    if(aa<0.0001)return 0u;
    return ((unsigned)(rr/aa+0.5)<<16u)|((unsigned)(gg/aa+0.5)<<8u)|(unsigned)(bb/aa+0.5);
}
#endif
