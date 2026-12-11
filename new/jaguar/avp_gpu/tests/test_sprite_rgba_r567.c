#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/sprite_rgba_r567.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static uint32_t rng=0x567;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static uint32_t lut[65536];
static double sec(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
 const unsigned dims[][2]={{1,1},{1,127},{127,1},{64,96},{256,384},{503,317},{1254,1254}};
 const AvpFilterPlan p={0,1,1,0,0};uint64_t checks=0;volatile uint64_t sink=0;
 for(unsigned k=0;k<sizeof(dims)/sizeof(dims[0]);k++){
  unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h;
  AvpGpuRgbImage im={(int)w,(int)h,malloc(n*3),NULL,malloc(n)};assert(im.rgb&&im.alpha);
  for(size_t i=0;i<n;i++){for(unsigned c=0;c<3;c++)im.rgb[3*i+c]=(uint8_t)(rnd()>>24);im.alpha[i]=i%5==0?0:i%5==1?255:(uint8_t)(rnd()>>24);}
  assert(avp_sprite_rgba_eligible_r567(&im,p));
  for(unsigned j=0;j<500000;j++){
   double u=((int)(rnd()%131072u)-32768)/65536.0,v=((int)(rnd()%131072u)-32768)/65536.0;
   if(j%7==0){u=((double)(rnd()%w)+0.5)/w;v=((double)(rnd()%h)+0.5)/h;}
   unsigned a,b;uint32_t old=avp_filter_sample_prepared(&im,NULL,u,v,p,0,0,lut,&a);
   uint32_t now=avp_sprite_rgba_sample_r567(&im,avp_sprite_axis_r567(u,w),avp_sprite_axis_r567(v,h),&b);
   assert(old==now&&a==b);checks++;
  }
  if(k>=4&&!getenv("NO_BENCH")){
   enum{ W=768,H=768 }; AvpSpriteAxisR567 rows[H],cols[W];double vs[H],us[W];
   for(unsigned i=0;i<W;i++){us[i]=((double)i+0.5)/W;cols[i]=avp_sprite_axis_r567(us[i],w);}
   for(unsigned i=0;i<H;i++){vs[i]=((double)i+0.5)/H;rows[i]=avp_sprite_axis_r567(vs[i],h);}
   for(int round=0;round<3;round++){
    double t=sec();for(int r=0;r<4;r++)for(unsigned x=0;x<W;x++)for(unsigned y=0;y<H;y++){unsigned a;uint32_t c=avp_filter_sample_prepared(&im,NULL,us[x],vs[y],p,0,0,lut,&a);sink+=c+a;}double old=sec()-t;
    t=sec();for(int r=0;r<4;r++)for(unsigned x=0;x<W;x++)for(unsigned y=0;y<H;y++){unsigned a;uint32_t c=avp_sprite_rgba_sample_r567(&im,cols[x],rows[y],&a);sink+=c+a;}double now=sec()-t;
    printf("%ux%u -> %dx%d: %.3f ms -> %.3f ms (%.3fx)\n",w,h,W,H,old*250,now*250,old/now);
   }
  }
  free(im.rgb);free(im.alpha);
 }
 printf("PASS %llu exact RGB/alpha comparisons, sink=%llu\n",(unsigned long long)checks,(unsigned long long)sink);return 0;
}
