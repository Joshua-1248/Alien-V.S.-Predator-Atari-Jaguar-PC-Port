#ifndef AVP_WALL_CRY_HORIZONTAL_R634_H
#define AVP_WALL_CRY_HORIZONTAL_R634_H
#include "texture_filter.h"
#include <math.h>
/* All prepared V offsets must be zero, so exact vertical
 * coordinates and weights are shared by every anisotropic tap. */
static inline uint32_t avp_r634_cry_horizontal(const AvpFilterCryWallColumn *c,double v){
 const unsigned h=c->height,w=c->width,n=c->taps;
 const double fy=v*(double)h-0.5;
 int y=(int)fy;y-=fy<(double)y;
 unsigned ay=(unsigned)((fy-(double)y)*1024.0+0.5);if(ay>1024u)ay=1024u;
 const unsigned by=1024u-ay;
 const size_t row0=(size_t)(y<0?0u:(unsigned)y>=h?h-1u:(unsigned)y)*w,row1=(size_t)(y+1<0?0u:(unsigned)(y+1)>=h?h-1u:(unsigned)(y+1))*w;
 unsigned rr=0,gg=0,bb=0;
 for(unsigned i=0;i<n;i++){
  const unsigned x0=c->x0[i],x1=c->x1[i],ax=c->ax[i],bx=1024u-ax;
  const uint16_t a=c->cry[row0+x0],b=c->cry[row0+x1],e=c->cry[row1+x0],f=c->cry[row1+x1];
  const uint32_t ca=c->cry_rgb[(a&0xff00u)|c->shade_lut[a&255u]],cb=c->cry_rgb[(b&0xff00u)|c->shade_lut[b&255u]],ce=c->cry_rgb[(e&0xff00u)|c->shade_lut[e&255u]],cf=c->cry_rgb[(f&0xff00u)|c->shade_lut[f&255u]];
  const unsigned w00=bx*by,w10=ax*by,w01=bx*ay,w11=ax*ay;
  rr+=((ca>>16u)*w00+(cb>>16u)*w10+(ce>>16u)*w01+(cf>>16u)*w11+524288u)>>20u;
  gg+=(((ca>>8u)&255u)*w00+((cb>>8u)&255u)*w10+((ce>>8u)&255u)*w01+((cf>>8u)&255u)*w11+524288u)>>20u;
  bb+=((ca&255u)*w00+(cb&255u)*w10+(ce&255u)*w01+(cf&255u)*w11+524288u)>>20u;
 }
 return (((rr+n/2u)/n)<<16u)|(((gg+n/2u)/n)<<8u)|((bb+n/2u)/n);
}
#endif
