#ifndef AVP_WALL_RGB_R630_H
#define AVP_WALL_RGB_R630_H
#include "floor_rgb_r629.h"
/* Base-level opaque RGB, clamped U/V. Cache exact unrounded horizontal sums. */
typedef struct AvpR630RgbRow { unsigned y,r,g,b; } AvpR630RgbRow;
typedef struct AvpR630RgbWall {
 const uint8_t *rgb; unsigned w,h,x0,x1,ax; uint8_t lut[256]; AvpR630RgbRow row[2];
} AvpR630RgbWall;
static inline void avp_r630_rgb_wall_prepare(AvpR630RgbWall *c,const AvpGpuRgbImage *t,double u,int shade){
 c->rgb=t->rgb;c->w=(unsigned)t->width;c->h=(unsigned)t->height;
 const double fx=u*(double)c->w-0.5;const int x=fx<0.0?-1:(int)fx;
 unsigned ax=(unsigned)((fx-(double)x)*1024.0+0.5);c->ax=ax>1024u?1024u:ax;
 c->x0=x<0?0u:(unsigned)x;c->x1=(unsigned)(x+1)>=c->w?c->w-1u:(unsigned)(x+1);
 avp_r629_rgb_shade(c->lut,shade);c->row[0].y=c->row[1].y=~0u;
}
static inline AvpR630RgbRow avp_r630_rgb_wall_row(AvpR630RgbWall *c,unsigned y){
 AvpR630RgbRow *r=&c->row[y&1u];if(r->y!=y){
  const size_t off=(size_t)y*c->w;const uint8_t *a=c->rgb+3u*(off+c->x0),*b=c->rgb+3u*(off+c->x1);
  const unsigned ax=c->ax,bx=1024u-ax;
  r->r=c->lut[a[0]]*bx+c->lut[b[0]]*ax;r->g=c->lut[a[1]]*bx+c->lut[b[1]]*ax;r->b=c->lut[a[2]]*bx+c->lut[b[2]]*ax;r->y=y;
 }return *r;
}
static inline uint32_t avp_r630_rgb_wall_sample(AvpR630RgbWall *c,double v){
 const double fy=v*(double)c->h-0.5;const int y=fy<0.0?-1:(int)fy;
 unsigned ay=(unsigned)((fy-(double)y)*1024.0+0.5);if(ay>1024u)ay=1024u;
 const unsigned y0=y<0?0u:(unsigned)y,y1=(unsigned)(y+1)>=c->h?c->h-1u:(unsigned)(y+1);
 const AvpR630RgbRow a=avp_r630_rgb_wall_row(c,y0),b=avp_r630_rgb_wall_row(c,y1);const unsigned by=1024u-ay;
 return (((a.r*by+b.r*ay+524288u)>>20u)<<16u)|(((a.g*by+b.g*ay+524288u)>>20u)<<8u)|((a.b*by+b.b*ay+524288u)>>20u);
}
#endif
