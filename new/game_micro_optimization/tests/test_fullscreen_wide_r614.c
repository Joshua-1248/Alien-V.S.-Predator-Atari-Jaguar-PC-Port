#define _POSIX_C_SOURCE 200809L
#include "../fullscreen_scale_r613.h"
#include "../../pc_host/include/platform_pc_scale.h"
#include "../../jaguar/avp_gpu/host_widescreen.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
 const unsigned dims[][2]={{1920,1080},{2560,1440},{2561,1441},{3440,1440},{3840,2160},{4096,1080}};
 uint64_t checks=0;
 for(unsigned i=0;i<sizeof dims/sizeof *dims;i++){
  unsigned w=dims[i][0],h=dims[i][1],sw=avp_host_wide_native_width(w,h);size_t n=(size_t)w*h;
  uint32_t *src=malloc((size_t)sw*228*4),*a=malloc((n+2)*4),*b=malloc((n+2)*4);assert(src&&a&&b);
  for(unsigned j=0;j<sw*228;j++)src[j]=j*0x9e3779b9u+1234;
  a[0]=b[0]=a[n+1]=b[n+1]=0x123abcde;
  avp_pc_scale_nearest32(src,sw,228,a+1,w,h);
  assert(avp_fullscreen_scale_parallel_r613(src,sw,228,sw,b+1,w,h,0,0,w,h));assert(!memcmp(a,b,(n+2)*4));checks+=n;
  if(!getenv("NO_BENCH")){
   double best[2]={1e9,1e9};for(unsigned rep=0;rep<8;rep++)for(unsigned t=0;t<2;t++){
    unsigned opt=(rep+t)%2;double st=now();for(unsigned j=0;j<10;j++)if(opt)assert(avp_fullscreen_scale_parallel_r613(src,sw,228,sw,b+1,w,h,0,0,w,h));else avp_pc_scale_nearest32(src,sw,228,a+1,w,h);
    double ms=(now()-st)*100;if(rep>=2&&ms<best[opt])best[opt]=ms;
   }assert(!memcmp(a,b,(n+2)*4));printf("%ux%u source=%ux228 serial=%.3f parallel=%.3f speedup=%.3fx\n",w,h,sw,best[0],best[1],best[0]/best[1]);
  }free(src);free(a);free(b);
 }
 printf("PASS %llu exact wide-scale pixels plus guards\n",(unsigned long long)checks);return 0;
}
