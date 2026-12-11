#ifndef AVP_WALL_RGB_AF_R634_H
#define AVP_WALL_RGB_AF_R634_H
#include "wall_rgb_r630.h"
#include "floor_rgb_af_r632.h"
#include <math.h>
/* Opaque RGB base-level clamped wall columns. Each AF tap retains its
 * original double offsets, 10-bit weights and per-tap rounding. */
typedef struct AvpR634RgbAfWall {
 const uint8_t *rgb; unsigned w,h,taps; uint8_t lut[256];
 unsigned x0[16],x1[16],ax[16]; double dv[16];
} AvpR634RgbAfWall;
static inline unsigned avp_r634_clamp(int x,unsigned n){return x<0?0u:(unsigned)x>=n?n-1u:(unsigned)x;}
static inline int avp_r634_rgb_wall_prepare(AvpR634RgbAfWall *c,const AvpGpuRgbImage *t,double u,AvpFilterPlan p,int shade){
 if(!t||!t->rgb||t->cry16||t->alpha||p.level||!p.bilinear||p.taps<2u||p.taps>16u||t->width<1||t->height<1||t->width>4096||t->height>4096||!isfinite(u)||u<0.0||u>1.0||!isfinite(p.du)||!isfinite(p.dv)||fabs(p.du)>1.0||fabs(p.dv)>1.0)return 0;
 AvpRgbFloorBlockR632 block;if(!avp_filter_rgb_floor_prepare_r632(&block,t,NULL,p))return 0;
 c->rgb=t->rgb;c->w=(unsigned)t->width;c->h=(unsigned)t->height;c->taps=p.taps;
 avp_r629_rgb_shade(c->lut,shade);
 for(unsigned i=0;i<p.taps;i++){
  
  const double fx=(u+block.u_offset[i])*(double)c->w-0.5;
  int x=(int)fx;x-=fx<(double)x;
  const unsigned ax=(unsigned)((fx-(double)x)*1024.0+0.5);
  c->ax[i]=ax>1024u?1024u:ax;c->x0[i]=avp_r634_clamp(x,c->w);c->x1[i]=avp_r634_clamp(x+1,c->w);c->dv[i]=block.v_offset[i];
 }
 return 1;
}
static inline uint32_t avp_r634_rgb_wall_sample(const AvpR634RgbAfWall *c,double v){
 unsigned r=0,g=0,b=0;
 for(unsigned i=0;i<c->taps;i++){
  const double fy=(v+c->dv[i])*(double)c->h-0.5;
  int y=(int)fy;y-=fy<(double)y;
  unsigned ay=(unsigned)((fy-(double)y)*1024.0+0.5);if(ay>1024u)ay=1024u;
  const unsigned by=1024u-ay,ax=c->ax[i],bx=1024u-ax;
  const size_t row0=(size_t)avp_r634_clamp(y,c->h)*c->w,row1=(size_t)avp_r634_clamp(y+1,c->h)*c->w;
  const uint8_t *a=c->rgb+3u*(row0+c->x0[i]),*d=c->rgb+3u*(row1+c->x1[i]);
  const uint8_t *e=c->rgb+3u*(row0+c->x1[i]),*f=c->rgb+3u*(row1+c->x0[i]);
  const unsigned w00=bx*by,w10=ax*by,w01=bx*ay,w11=ax*ay;
  uint64_t rb=(UINT64_C(524288)<<32u)|UINT64_C(524288);unsigned gg=524288u;
#define AVP_R634_ADD(p,w) do {rb+=(((uint64_t)c->lut[(p)[0]]<<32u)|c->lut[(p)[2]])*(w);gg+=(unsigned)c->lut[(p)[1]]*(w);}while(0)
  AVP_R634_ADD(a,w00);AVP_R634_ADD(e,w10);AVP_R634_ADD(f,w01);AVP_R634_ADD(d,w11);
#undef AVP_R634_ADD
  r+=(unsigned)(rb>>52u);g+=gg>>20u;b+=(unsigned)((rb>>20u)&255u);
 }
 const unsigned n=c->taps;return (((r+n/2u)/n)<<16u)|(((g+n/2u)/n)<<8u)|((b+n/2u)/n);
}
#endif
