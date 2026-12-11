#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/floor_bilinear_r627.h"
#include "jaguar/avp_gpu/floor_bilinear_r628.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <math.h>
static uint32_t rng=627; static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint32_t rgb[65536];static uint16_t cry[16384];static uint8_t lut[256];static volatile uint32_t sink;
static double frac(double x){return x-floor(x);}
int main(int argc,char **argv){(void)argv;unsigned long long checks=0;AvpFilterCryFloorBlock b={0};b.cry=cry;b.cry_rgb=rgb;b.shade_lut=lut;b.width=b.height=128;b.power_of_two=b.taps=1;
 for(unsigned i=0;i<65536;i++)rgb[i]=rnd()&0xffffff;for(unsigned i=0;i<16384;i++)cry[i]=(uint16_t)rnd();
 for(int shade=-256;shade<=256;shade+=32){avp_filter_make_shade_lut(lut,shade); AvpFloorBilinearR628 q={0};AvpFloorBilinearR627 ref={0};
 for(unsigned i=0;i<1500000;i++){double u=(double)rnd()/4294967295.0,v=(double)rnd()/4294967295.0;
 if(i%11==0)u=(double)(i%129)/128.;if(i%13==0)v=(double)(i%129)/128.;if(i%17==0)u=((double)(i%127)+0.5+((double)(i%1024)+0.5)/1024.)/128.;
 uint32_t a=avp_r627_floor_bilinear_128(&b,&ref,u,v),c=avp_r628_floor_bilinear_128(&b,&q,u,v);if(a!=c){fprintf(stderr,"mismatch %g %g %x %x\n",u,v,a,c);return 1;}checks++;}}
 /* Check all 1025x1025 weights at the wrapping seam, including exact
  * half-way rounding and all-zero/all-255 channels. */
 avp_filter_make_shade_lut(lut,0);
 for(unsigned k=0;k<4;k++){
  for(unsigned j=0;j<65536;j++)rgb[j]=k==0?0u:k==1?0xffffffu:k==2?((j&1)?0xff00ffu:0x00ff00u):rnd()&0xffffffu;
  AvpFloorBilinearR628 q={0};AvpFloorBilinearR627 ref={0};
  for(unsigned a=0;a<=1024;a++)for(unsigned d=0;d<=1024;d++){
   double u=(0.5+(double)a/1024.)/128.,v=(0.5+(double)d/1024.)/128.;
   assert(avp_r627_floor_bilinear_128(&b,&ref,u,v)==avp_r628_floor_bilinear_128(&b,&q,u,v));checks++;
   u=(double)a/2048./128.;v=(double)d/2048./128.;
   assert(avp_r627_floor_bilinear_128(&b,&ref,u,v)==avp_r628_floor_bilinear_128(&b,&q,u,v));checks++;
  }
 }
 printf("PASS %llu exact samples\n",checks);if(argc<2)return 0;
 avp_filter_make_shade_lut(lut,-26);const unsigned width=2560,rows=512;double *uv=malloc((size_t)width*rows*2*sizeof(double));assert(uv);
 for(unsigned k=0;k<6;k++){for(unsigned y=0;y<rows;y++){double u=(y+.5)/rows,v=1-u;double du=(k==0?0.0001:k==1?.001:k==2?.003:k==3?.01:k==4?.03:.1),dv=du*.71;for(unsigned x=0;x<width;x++){size_t i=((size_t)y*width+x)*2;uv[i]=frac(u);uv[i+1]=frac(v);u+=du;v+=dv;}}
 double best[2]={1e9,1e9};uint32_t sums[2]={0};for(unsigned r=0;r<8;r++)for(unsigned j=0;j<2;j++){unsigned m=(r+j)&1;uint32_t sum=0;double st=now();if(m){AvpFloorBilinearR628 q={0};AvpFloorBilinearR627 ref={0};for(size_t i=0;i<(size_t)width*rows*2;i+=2)sum+=avp_r628_floor_bilinear_128(&b,&q,uv[i],uv[i+1]);}else{AvpFloorBilinearR627 ref={0};for(size_t i=0;i<(size_t)width*rows*2;i+=2)sum+=avp_r627_floor_bilinear_128(&b,&ref,uv[i],uv[i+1]);}double elapsed=now()-st;if(elapsed<best[m])best[m]=elapsed;sink=sum;sums[m]=sum;}assert(sums[0]==sums[1]);printf("pattern %u base %.3f new %.3f speedup %.3fx\n",k,best[0]*1000,best[1]*1000,best[0]/best[1]);}
 free(uv);return 0;}
