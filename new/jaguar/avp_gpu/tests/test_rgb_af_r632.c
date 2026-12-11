#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/floor_rgb_af_r632.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static uint32_t rng=632;static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double unit(void){return rnd()/4294967295.0;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint32_t cry[65536];static volatile uint32_t sink;
int main(int argc,char **argv){(void)argv;unsigned long long checks=0;const unsigned dims[][2]={{1,1},{63,127},{128,128},{512,512},{1254,1254},{4096,2048}};const unsigned ts[]={1,2,3,4,8,16};const int shades[]={-300,-170,-32,0,128};
for(unsigned d=0;d<6;d++){unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h;uint8_t *rgb=malloc(n*3),*rgba=malloc(n*4);assert(rgb&&rgba);for(size_t i=0;i<n*3;i++)rgb[i]=(uint8_t)rnd();for(size_t i=0;i<n*4;i++)rgba[i]=(uint8_t)rnd();AvpGpuRgbImage t={(int)w,(int)h,rgb,NULL,NULL};AvpFilterImage m={0};m.levels=2;m.mip[1]=(AvpFilterMip){w,h,rgba,NULL};uint8_t lut[256],clut[256];
for(unsigned level=0;level<2;level++)for(unsigned k=0;k<6;k++)for(unsigned s=0;s<5;s++){AvpFilterPlan p={level,ts[k],1,(s-2.0)*.17,(2.0-s)*.11};AvpRgbFloorBlockR632 b;assert(avp_filter_rgb_floor_prepare_r632(&b,&t,&m,p));avp_r629_rgb_shade(lut,shades[s]);avp_filter_make_shade_lut(clut,shades[s]);for(unsigned i=0;i<30000;i++){double u=unit(),v=unit();if(i%7==0)u=(double)(i%(w+1))/w;if(i%11==0)v=(double)(i%(h+1))/h;if(i%13==0)u=unit()*8-4;if(i%17==0)v=unit()*8-4;unsigned a;uint32_t old=avp_filter_sample_prepared_shaded(&t,&m,u,v,p,1,shades[s],cry,&a,clut),c=avp_r632_rgb_floor(&b,lut,u,v);assert(a==255&&old==c);checks++;}}
if(argc>1&&d>=2&&d<=4){size_t count=2560*64;double *uv=malloc(count*2*sizeof(double));assert(uv);for(size_t i=0;i<count;i++){double u=(i%2560)*.00073+(i/2560)*.031,v=(i%2560)*.00043+(i/2560)*.019;uv[2*i]=u-floor(u);uv[2*i+1]=v-floor(v);}for(unsigned level=0;level<2;level++)for(unsigned k=0;k<6;k++){AvpFilterPlan p={level,ts[k],1,.055,.021};AvpRgbFloorBlockR632 b;assert(avp_filter_rgb_floor_prepare_r632(&b,&t,&m,p));avp_r629_rgb_shade(lut,-32);avp_filter_make_shade_lut(clut,-32);double best[2]={1e9,1e9};uint32_t sums[2]={0};for(unsigned r=0;r<4;r++)for(unsigned j=0;j<2;j++){unsigned q=(r+j)&1;uint32_t sum=0;double start=now();if(q){for(size_t i=0;i<count;i++)sum+=avp_r632_rgb_floor(&b,lut,uv[2*i],uv[2*i+1]);}else{for(size_t i=0;i<count;i++){unsigned a;sum+=avp_filter_sample_prepared_shaded(&t,&m,uv[2*i],uv[2*i+1],p,1,-32,cry,&a,clut);}}double el=now()-start;if(el<best[q])best[q]=el;sink=sum;sums[q]=sum;}assert(sums[0]==sums[1]);printf("%ux%u level=%u taps=%u base %.3f new %.3f %.3fx\n",w,h,level,ts[k],best[0]*1000,best[1]*1000,best[0]/best[1]);fflush(stdout);}free(uv);}
free(rgb);free(rgba);}
printf("PASS %llu exact RGB and alpha samples\n",checks);return 0;}
