#define _POSIX_C_SOURCE 200809L
#include "../wall_rgb_af_r634.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static uint32_t seed=634;static uint32_t rnd(void){seed=seed*1664525u+1013904223u;return seed;}
static double frac(void){return (double)(rnd()>>8)/16777215.;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile uint32_t sink;
static uint32_t cry[65536];
int main(void){
 const int dims[][2]={{1,1},{128,128},{239,321},{512,512},{1254,1254}};unsigned long long checks=0;
 for(unsigned k=0;k<5;k++){
  unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h*3;uint8_t *rgb=malloc(n);assert(rgb);for(size_t i=0;i<n;i++)rgb[i]=rnd()>>24;
  AvpGpuRgbImage im={(int)w,(int)h,rgb,NULL,NULL};
  for(unsigned taps=2;taps<=16;taps++)for(int shade=-300;shade<=300;shade+=75){uint8_t lut[256];avp_filter_make_shade_lut(lut,shade);
   for(unsigned col=0;col<10;col++){
    double u=col==0?0.:col==1?1.:frac();AvpFilterPlan p={0,taps,1,col%3==0?0.:frac()*2.-1.,col%3==1?0.:frac()*2.-1.};AvpR634RgbAfWall c;assert(avp_r634_rgb_wall_prepare(&c,&im,u,p,shade));
    for(unsigned j=0;j<257;j++){double v=j==0?0.:j==256?1.:j&1?frac():j/256.;unsigned a=0;uint32_t ref=avp_filter_sample_prepared_shaded(&im,NULL,u,v,p,0,shade,cry,&a,lut),got=avp_r634_rgb_wall_sample(&c,v);if(a!=255||ref!=got){fprintf(stderr,"mismatch %u %u %d %u %u %08x %08x\n",w,h,shade,taps,j,ref,got);return 1;}checks++;}
   }
  }
  if(k>=2&&!getenv("NO_BENCH"))for(unsigned taps=2;taps<=16;taps*=2)for(unsigned axis=0;axis<2;axis++){
   AvpFilterPlan p={0,taps,1,axis?0.:16./w,axis?16./h:0.};uint8_t lut[256];avp_filter_make_shade_lut(lut,-73);double best[2]={1e9,1e9};unsigned rows=512;
   for(unsigned rep=0;rep<3;rep++)for(unsigned t=0;t<2;t++){unsigned m=(rep+t)&1;uint32_t acc=0;double start=now();for(unsigned x=0;x<32;x++){double u=(x+.5)/32.;AvpR634RgbAfWall c;if(m)assert(avp_r634_rgb_wall_prepare(&c,&im,u,p,-73));for(unsigned j=0;j<rows;j++){double v=(j+.5)/rows;unsigned a;acc+=m?avp_r634_rgb_wall_sample(&c,v):avp_filter_sample_prepared_shaded(&im,NULL,u,v,p,0,-73,cry,&a,lut);}}sink=acc;double dt=now()-start;if(dt<best[m])best[m]=dt;}
   printf("%ux%u taps=%u axis=%u %.3f %.3f %.3fx\n",w,h,taps,axis,best[0]*1000,best[1]*1000,best[0]/best[1]);fflush(stdout);
  }
  free(rgb);
 }
 printf("PASS %llu exact color/alpha comparisons\n",checks);return 0;
}
