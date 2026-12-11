#ifndef AVP_FLOOR_BILINEAR_R625_H
#define AVP_FLOOR_BILINEAR_R625_H
#include "texture_filter.h"
/* Only for opaque 128x128, single-tap wrapping, validated cell UV [0,1].
 * No change to binary64 coordinates or the 1024-step filter weights.
 * R and B occupy separate 32-bit lanes of a 64-bit integer. Each sum is
 * <=255*1048576 + 524288 < 2^32, so there can be no cross-lane carry. */
static inline uint32_t avp_r625_flat_rgb_pair(uint32_t c, unsigned w, uint64_t *rb)
{
    *rb+=(((uint64_t)(c>>16u)<<32u)|(c&255u))*w;
    return ((c>>8u)&255u)*w;
}
static inline uint32_t avp_r625_floor_bilinear_128(const AvpFilterCryFloorBlock *b,double u,double v)
{
    const double fx=u*128.0-0.5,fy=v*128.0-0.5;
    /* Negative range is [-0.5,0), so floor is -1 there. */
    const int x=fx<0.0?-1:(int)fx,y=fy<0.0?-1:(int)fy;
    const unsigned ax=(unsigned)((fx-(double)x)*1024.0+0.5);
    const unsigned ay=(unsigned)((fy-(double)y)*1024.0+0.5);
    const unsigned x0=(unsigned)x&127u,x1=(unsigned)(x+1)&127u;
    const unsigned y0=((unsigned)y&127u)*128u,y1=((unsigned)(y+1)&127u)*128u;
    const uint16_t t00=b->cry[y0+x0],t10=b->cry[y0+x1],t01=b->cry[y1+x0],t11=b->cry[y1+x1];
    const uint32_t c00=b->cry_rgb[(t00&0xff00u)|b->shade_lut[t00&255u]];
    const uint32_t c10=b->cry_rgb[(t10&0xff00u)|b->shade_lut[t10&255u]];
    const uint32_t c01=b->cry_rgb[(t01&0xff00u)|b->shade_lut[t01&255u]];
    const uint32_t c11=b->cry_rgb[(t11&0xff00u)|b->shade_lut[t11&255u]];
    const unsigned w00=(1024u-ax)*(1024u-ay),w10=ax*(1024u-ay),w01=(1024u-ax)*ay,w11=ax*ay;
    uint64_t rb=(UINT64_C(524288)<<32u)|UINT64_C(524288);
    unsigned g=524288u;
    g+=avp_r625_flat_rgb_pair(c00,w00,&rb);g+=avp_r625_flat_rgb_pair(c10,w10,&rb);
    g+=avp_r625_flat_rgb_pair(c01,w01,&rb);g+=avp_r625_flat_rgb_pair(c11,w11,&rb);
    return (uint32_t)((rb>>36u)&0xff0000u)|((g>>20u)<<8u)|(uint32_t)((rb>>20u)&255u);
}
#endif
