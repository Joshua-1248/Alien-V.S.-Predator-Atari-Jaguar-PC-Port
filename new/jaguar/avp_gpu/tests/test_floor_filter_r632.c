#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/floor_filter_r629.h"
#include "jaguar/avp_gpu/floor_filter_r632.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static uint32_t state=629;static uint32_t rnd(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static double unit(void){return rnd()/4294967295.0;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint32_t rgb[65536];static uint8_t lut[256];static volatile uint32_t sink;
static void offsets(AvpFilterCryFloorBlock *b,unsigned taps,double du,double dv){b->taps=taps;for(unsigned i=0;i<taps;i++){double f=((double)i+.5)/taps-.5;b->u_offset[i]=f*du;b->v_offset[i]=f*dv;}}
int main(int argc,char **argv){(void)argv;unsigned long long checks=0;const unsigned dims[][2]={{128,128},{512,512},{1254,1254},{63,127},{1,1},{256,64}};const unsigned ts[]={1,2,3,4,8,16};
 for(unsigned i=0;i<65536;i++)rgb[i]=rnd()&0xffffffu;
 for(unsigned d=0;d<6;d++){AvpFilterCryFloorBlock b={0};b.width=dims[d][0];b.height=dims[d][1];b.power_of_two=!(b.width&(b.width-1))&&!(b.height&(b.height-1));b.cry_rgb=rgb;b.shade_lut=lut;size_t n=(size_t)b.width*b.height;uint16_t *cry=malloc(n*2);assert(cry);b.cry=cry;for(size_t i=0;i<n;i++)cry[i]=(uint16_t)rnd();
 for(unsigned k=0;k<6;k++)for(unsigned s=0;s<5;s++){avp_filter_make_shade_lut(lut,(int)s*128-256);offsets(&b,ts[k],(s-2.0)*.17,(2.0-s)*.11);for(unsigned i=0;i<120000;i++){double u=unit(),v=unit();if(i%7==0)u=(double)(i%(b.width+1))/b.width;if(i%11==0)v=(double)(i%(b.height+1))/b.height;if(i%13==0)u=unit()*8-4;if(i%17==0)v=unit()*8-4;uint32_t a=avp_filter_cry_floor_block_sample(&b,u,v),c=avp_r632_floor_filter(&b,u,v);if(a!=c){fprintf(stderr,"mismatch %u %u %.17g %.17g %x %x\n",d,k,u,v,a,c);return 1;}checks++;}}
 if(argc>1 && d<3){avp_filter_make_shade_lut(lut,-32);const size_t count=2560*128;double *uv=malloc(count*2*sizeof(double));assert(uv);for(size_t i=0;i<count;i++){double u=(i%2560)*.00073+(i/2560)*.031,v=(i%2560)*.00043+(i/2560)*.019;uv[i*2]=u-floor(u);uv[i*2+1]=v-floor(v);}for(unsigned k=0;k<6;k++){offsets(&b,ts[k],.055,.021);double best[2]={1e9,1e9};uint32_t sums[2]={0};for(unsigned r=0;r<6;r++)for(unsigned j=0;j<2;j++){unsigned m=(r+j)&1;uint32_t sum=0;double t=now();if(m){for(size_t i=0;i<count;i++)sum+=avp_r632_floor_filter(&b,uv[2*i],uv[2*i+1]);}else{for(size_t i=0;i<count;i++)sum+=avp_filter_cry_floor_block_sample(&b,uv[2*i],uv[2*i+1]);}double e=now()-t;if(e<best[m])best[m]=e;sink=sum;sums[m]=sum;}assert(sums[0]==sums[1]);printf("%ux%u taps=%u base %.3f new %.3f speedup %.3fx\n",b.width,b.height,b.taps,best[0]*1000,best[1]*1000,best[0]/best[1]);fflush(stdout);}free(uv);}free(cry);}
 printf("PASS %llu exact samples\n",checks);return 0;}
