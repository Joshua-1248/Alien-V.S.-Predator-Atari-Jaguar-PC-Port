#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/floor_rgb_r629.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <time.h>
static uint32_t state=6292;static uint32_t rnd(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint32_t rgb[65536];static volatile uint32_t sink;
int main(int argc,char **argv){(void)argv;unsigned long long checks=0;const unsigned dims[][2]={{1,1},{63,127},{128,128},{512,512},{1254,1254},{4096,2048}};const int shades[]={-300,-255,-170,-32,-1,0,128};const AvpFilterPlan plan={0,1,1,0,0};
 for(unsigned d=0;d<6;d++){unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h;uint8_t *p=malloc(n*3);assert(p);for(size_t i=0;i<n*3;i++)p[i]=(uint8_t)rnd();AvpGpuRgbImage t={(int)w,(int)h,p,NULL,NULL};uint8_t lut[256],cry_lut[256];
 for(unsigned s=0;s<7;s++){avp_r629_rgb_shade(lut,shades[s]);avp_filter_make_shade_lut(cry_lut,shades[s]);for(unsigned i=0;i<200000;i++){double u=rnd()/4294967295.,v=rnd()/4294967295.;if(i%5==0)u=(double)(i%(w+1))/w;if(i%7==0)v=(double)(i%(h+1))/h;unsigned a=0;uint32_t old=avp_filter_sample_prepared_shaded(&t,NULL,u,v,plan,1,shades[s],rgb,&a,cry_lut),newc=avp_r629_rgb_floor(&t,lut,u,v);if(old!=newc||a!=255){fprintf(stderr,"mismatch %u %d %.17g %.17g %x %x alpha %u\n",d,shades[s],u,v,old,newc,a);return 1;}checks++;}}
 if(argc>1 && d>=2){size_t count=2560*256;double *uv=malloc(count*2*sizeof(double));assert(uv);for(unsigned pattern=0;pattern<2;pattern++){for(size_t i=0;i<count;i++){double u=(i%2560)*(pattern?.0031:.00013)+(i/2560)*.031,v=(i%2560)*(pattern?.0013:.000071)+(i/2560)*.019;uv[i*2]=u-floor(u);uv[i*2+1]=v-floor(v);}for(unsigned s=3;s<=5;s+=2){avp_r629_rgb_shade(lut,shades[s]);avp_filter_make_shade_lut(cry_lut,shades[s]);double best[2]={1e9,1e9};uint32_t sums[2]={0};for(unsigned r=0;r<6;r++)for(unsigned j=0;j<2;j++){unsigned m=(r+j)&1;uint32_t sum=0;double tm=now();if(m){for(size_t i=0;i<count;i++)sum+=avp_r629_rgb_floor(&t,lut,uv[2*i],uv[2*i+1]);}else{for(size_t i=0;i<count;i++){unsigned a;sum+=avp_filter_sample_prepared_shaded(&t,NULL,uv[2*i],uv[2*i+1],plan,1,shades[s],rgb,&a,cry_lut);}}double e=now()-tm;if(e<best[m])best[m]=e;sink=sum;sums[m]=sum;}assert(sums[0]==sums[1]);printf("%ux%u pattern=%u shade=%d base %.3f new %.3f speedup %.3fx\n",w,h,pattern,shades[s],best[0]*1000,best[1]*1000,best[0]/best[1]);fflush(stdout);}}free(uv);}free(p);}
 printf("PASS %llu exact samples\n",checks);return 0;}
