#include "../fp_row_cache_r531.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static uint32_t rng=0x894123ab;static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static AvpR531Cache cache;
int main(void){uint8_t data[320*240],pal[208][3];unsigned long long pixels=0;unsigned hits=0,misses=0;
for(unsigned h=1080;h<=1440;h+=360){unsigned w=h*16/9;size_t n=(size_t)w*h;uint32_t *a=malloc((n+16)*4),*b=malloc((n+16)*4);assert(a&&b);
for(int k=0;k<24;k++){int sw=1+rnd()%320,sh=1+rnd()%240;for(int i=0;i<sw*sh;i++)data[i]=(k%3==0&&i%2)?0:(k%3==1?1+rnd()%207:(i%sw<sw/2?0:1+rnd()%207));for(unsigned i=0;i<208;i++)for(int j=0;j<3;j++)pal[i][j]=rnd();int x=(int)(rnd()%500)-160,y=(int)(rnd()%400)-170;
for(int j=0;j<6;j++){if(j==3)data[rnd()%(sw*sh)]^=1;if(j==5)pal[1][1]^=1;int xx=x+j*(k%2?1:2),yy=y+j*5;unsigned ww=w-j*2;size_t nn=(size_t)ww*h;for(size_t i=0;i<nn+16;i++)a[i]=b[i]=rnd();avp_gpu_fp_wide_blit(a+8,ww,h,data,sizeof data,sw,sh,pal,208,xx,yy,0);int hit=avp_r531_cached_draw(&cache,b+8,ww,h,data,sizeof data,sw,sh,pal,208,xx,yy);if(!hit){misses++;avp_micro_fp_wide_blit_r529(b+8,ww,h,data,sizeof data,sw,sh,pal,208,xx,yy,0);}else hits++;assert(!memcmp(a,b,(nn+16)*4));pixels+=nn;}}
/* Directed tests: stable dual phases, rejected fragmented/dense art,
 * and one phase surviving the other phase's failed allocation. */
for(int pattern=0;pattern<4;pattern++){
 int sw=320,sh=240;for(int i=0;i<sw*sh;i++)data[i]=pattern==0?(i%sw<40?1:0):pattern==1?(i%2?0:1):pattern==2?1:(i%sw<160?1:0);
 for(int j=0;j<7;j++){
  int x=-8+(j&1),y=-6;for(size_t i=0;i<n+16;i++)a[i]=b[i]=rnd();
  avp_gpu_fp_wide_blit(a+8,w,h,data,sizeof data,sw,sh,pal,208,x,y,0);
  int hit=avp_r531_cached_draw(&cache,b+8,w,h,data,sizeof data,sw,sh,pal,208,x,y);
  if(!hit){misses++;avp_micro_fp_wide_blit_r529(b+8,w,h,data,sizeof data,sw,sh,pal,208,x,y,0);}else hits++;
  assert(!memcmp(a,b,(n+16)*4));pixels+=n;
  if(pattern==0&&j>=2)assert(hit);
  if((pattern==1||pattern==2)&&j>=2)assert(!hit);
  if(h==1080&&pattern==3&&j>=2)assert(hit==(j&1));
 }
}
free(a);free(b);}assert(hits&&misses);printf("PASS %llu pixels with guards, %u cached draws, %u fallback draws; cache %zu bytes\n",pixels,hits,misses,sizeof cache);}
