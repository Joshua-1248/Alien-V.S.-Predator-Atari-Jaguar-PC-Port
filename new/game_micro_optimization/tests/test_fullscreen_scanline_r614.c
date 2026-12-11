#define _POSIX_C_SOURCE 200809L
#include "../scanline_fast.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint32_t rng=0x12345678u;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(void){
 const unsigned dims[][2]={{17,29},{1919,1080},{1920,1080},{2560,1440},{2561,1441},{3840,2160}};
 uint64_t checks=0;
 for(unsigned d=0;d<sizeof dims/sizeof *dims;d++){
  unsigned w=dims[d][0],h=dims[d][1],p=w+3;size_t n=(size_t)p*h+8;
  uint32_t *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4);assert(src&&a&&b);
  for(size_t i=0;i<n;i++)src[i]=rnd();
  for(unsigned style=0;style<AVP_SCAN_STYLE_COUNT;style++)for(unsigned pattern=0;pattern<4;pattern++){
   AvpPcScanlines s={1,style,pattern==0?1:pattern==1?2:pattern==2?8:16,pattern==0?15:pattern==1?3:pattern==2?4:16,pattern==3?100:65,(style*7+d+pattern)%32};
   memcpy(a,src,n*4);memcpy(b,src,n*4);avp_scanline_apply(&s,a+1,p,w,h);
   avp_micro_scanline_parallel_r614(&s,b+1,p,w,h);assert(!memcmp(a,b,n*4));checks+=(uint64_t)w*h;
   memcpy(b,src,n*4);for(unsigned j=7;j>0;j--)avp_micro_scanline_apply_cycle_rows_r614(&s,b+1,p,w,h,1,(uint64_t)h*(j-1)/7,(uint64_t)h*j/7);
   assert(!memcmp(a,b,n*4));checks+=(uint64_t)w*h;
   if(!getenv("NO_BENCH")&&(d==3||d==5)){
    double best[2]={1e9,1e9};for(unsigned rep=0;rep<6;rep++)for(unsigned t=0;t<2;t++){
     unsigned opt=(rep+t)%2;memcpy(b,src,n*4);double st=now();
     if(opt)avp_micro_scanline_parallel_r614(&s,b+1,p,w,h);else avp_micro_scanline_apply(&s,b+1,p,w,h);
     double ms=(now()-st)*1000;if(rep>=2&&ms<best[opt])best[opt]=ms;assert(!memcmp(a,b,n*4));
    }printf("%ux%u style=%u pattern=%u serial=%.3f parallel=%.3f speedup=%.3fx\n",w,h,style,pattern,best[0],best[1],best[0]/best[1]);
   }
  }
  AvpPcScanlines off=avp_scanline_defaults();memcpy(b,src,n*4);avp_micro_scanline_parallel_r614(&off,b+1,p,w,h);assert(!memcmp(b,src,n*4));
  free(src);free(a);free(b);
 }
 printf("PASS %llu exact pixel comparisons plus padding and guards\n",(unsigned long long)checks);return 0;
}
