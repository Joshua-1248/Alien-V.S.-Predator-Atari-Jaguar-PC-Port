#include "../fp_row_cache_r530.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static uint32_t rng=0x894123ab;static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static AvpR530Cache cache;
int main(void){uint8_t data[320*240],pal[208][3];unsigned long long pixels=0;unsigned hits=0,misses=0;
for(unsigned h=1080;h<=1440;h+=360){unsigned w=h*16/9;size_t n=(size_t)w*h;uint32_t *a=malloc((n+16)*4),*b=malloc((n+16)*4);assert(a&&b);
for(int k=0;k<24;k++){int sw=1+rnd()%320,sh=1+rnd()%240;for(int i=0;i<sw*sh;i++)data[i]=(k%3==0&&i%2)?0:rnd()%256;for(unsigned i=0;i<208;i++)for(int j=0;j<3;j++)pal[i][j]=rnd();int x=(int)(rnd()%500)-160,y=(int)(rnd()%400)-170;
for(int j=0;j<6;j++){if(j==3)data[rnd()%(sw*sh)]^=1;if(j==5)pal[1][1]^=1;int xx=x+j*(k%2?1:2),yy=y+j*5;unsigned ww=w-j*2;size_t nn=(size_t)ww*h;for(size_t i=0;i<nn+16;i++)a[i]=b[i]=rnd();avp_gpu_fp_wide_blit(a+8,ww,h,data,sizeof data,sw,sh,pal,208,xx,yy,0);int hit=avp_r530_cached_draw(&cache,b+8,ww,h,data,sizeof data,sw,sh,pal,208,xx,yy);if(!hit){misses++;avp_micro_fp_wide_blit_r529(b+8,ww,h,data,sizeof data,sw,sh,pal,208,xx,yy,0);}else hits++;assert(!memcmp(a,b,(nn+16)*4));pixels+=nn;}}
free(a);free(b);}assert(hits&&misses);printf("PASS %llu pixels with guards, %u cached draws, %u fallback draws; cache %zu bytes\n",pixels,hits,misses,sizeof cache);}
