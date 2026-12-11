#ifndef AVP_FLOOR_RGB_R629_H
#define AVP_FLOOR_RGB_R629_H
#include "floor_bilinear_r625.h"
/* Opaque, base-level RGB floor textures with validated [0,1] UVs.
 * Fog is applied to each texel before interpolation, exactly as before. */
static inline void avp_r629_rgb_shade(uint8_t lut[256],int shade)
{
    const unsigned k=shade<0?(unsigned)(shade< -255?0:255+shade):255u;
    for(unsigned i=0;i<256;i++)lut[i]=(uint8_t)(i*k/255u);
}
static inline uint32_t avp_r629_rgb_texel(const uint8_t *p,const uint8_t lut[256])
{
    return ((uint32_t)lut[p[0]]<<16u)|((uint32_t)lut[p[1]]<<8u)|lut[p[2]];
}
static inline uint32_t avp_r629_rgb_floor(const AvpGpuRgbImage *t,const uint8_t lut[256],double u,double v)
{
    const unsigned w=(unsigned)t->width,h=(unsigned)t->height;
    const double fx=u*(double)w-0.5,fy=v*(double)h-0.5;
    const int x=fx<0.0?-1:(int)fx,y=fy<0.0?-1:(int)fy;
    unsigned ax=(unsigned)((fx-(double)x)*1024.0+0.5),ay=(unsigned)((fy-(double)y)*1024.0+0.5);
    if(ax>1024u)ax=1024u;
    if(ay>1024u)ay=1024u;
    const unsigned x0=x<0?w-1u:(unsigned)x,y0=y<0?h-1u:(unsigned)y;
    const unsigned x1=x0+1u==w?0u:x0+1u,y1=y0+1u==h?0u:y0+1u;
    const size_t row0=(size_t)y0*w,row1=(size_t)y1*w;
    const uint32_t c00=avp_r629_rgb_texel(t->rgb+3u*(row0+x0),lut),c10=avp_r629_rgb_texel(t->rgb+3u*(row0+x1),lut),c01=avp_r629_rgb_texel(t->rgb+3u*(row1+x0),lut),c11=avp_r629_rgb_texel(t->rgb+3u*(row1+x1),lut);
    const unsigned w00=(1024u-ax)*(1024u-ay),w10=ax*(1024u-ay),w01=(1024u-ax)*ay,w11=ax*ay;
    uint64_t rb=(UINT64_C(524288)<<32u)|UINT64_C(524288);
    unsigned g=524288u;
    g+=avp_r625_flat_rgb_pair(c00,w00,&rb);g+=avp_r625_flat_rgb_pair(c10,w10,&rb);
    g+=avp_r625_flat_rgb_pair(c01,w01,&rb);g+=avp_r625_flat_rgb_pair(c11,w11,&rb);
    return (uint32_t)((rb>>36u)&0xff0000u)|((g>>20u)<<8u)|(uint32_t)((rb>>20u)&255u);
}
#endif
