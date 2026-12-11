#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/sprite_rgba_r605.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
static uint32_t rng=605u;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double sec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
enum{W=512,H=512,OW=768,OH=768};
static uint8_t rgb[W*H*3],alpha[W*H];
static uint32_t out[OW*OH],ref[OW*OH];
static AvpSpriteAxisR567 xs[OW],ys[OH];
static AvpGpuRgbImage im={W,H,rgb,NULL,alpha};
#define RUN(NAME,FN) __attribute__((noinline)) static void NAME(uint32_t *dst){for(unsigned x=0;x<OW;x++)for(unsigned y=0;y<OH;y++){unsigned a;uint32_t c=FN(&im,xs[x],ys[y],&a);dst[x*OH+y]=c|(a<<24);}}
RUN(old,avp_sprite_rgba_sample_r567)
RUN(fast,avp_sprite_rgba_sample_r605)
static void selected(uint32_t *dst){if(avp_sprite_rgba_sparse_r605(&im,OW,OH))fast(dst);else old(dst);}
int main(void){
 uint64_t checks=0;
 for(unsigned mask=0;mask<16;mask++)for(unsigned i=0;i<65536;i++){
  uint8_t col[12],al[4];AvpGpuRgbImage small={2,2,col,NULL,al};
  for(unsigned k=0;k<4;k++){al[k]=(mask&(1u<<k))?(uint8_t)(1+rnd()%255):0;for(unsigned c=0;c<3;c++)col[k*3+c]=(uint8_t)rnd();}
  double u=(double)(rnd()%131072)/65536.-0.5,v=(double)(rnd()%131072)/65536.-0.5;
  AvpSpriteAxisR567 x=avp_sprite_axis_r567(u,2),y=avp_sprite_axis_r567(v,2);
  unsigned a,b;uint32_t c=avp_sprite_rgba_sample_r567(&small,x,y,&a),d=avp_sprite_rgba_sample_r605(&small,x,y,&b);
  assert(a==b&&c==d);checks++;
 }
 for(unsigned i=0;i<OW;i++)xs[i]=avp_sprite_axis_r567(((double)i+.5)/OW,W);
 for(unsigned i=0;i<OH;i++)ys[i]=avp_sprite_axis_r567(((double)i+.5)/OH,H);
 for(unsigned k=0;k<6;k++){
  for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
   unsigned i=y*W+x;for(unsigned c=0;c<3;c++)rgb[i*3+c]=(uint8_t)rnd();
   alpha[i]=k==0?0:k==1?255:k==2?(uint8_t)(1+rnd()%255):k==3?(rnd()%4==0?(uint8_t)(1+rnd()%255):0):k==4?(x>W/4&&x<W*3/4&&y>H/4&&y<H*3/4?255:0):(x>W/3&&x<W*2/3&&y>H/8&&y<H*7/8?(uint8_t)(1+rnd()%255):0);
  }
  old(ref);fast(out);for(unsigned i=0;i<OW*OH;i++)assert(ref[i]==out[i]);checks+=OW*OH;
  assert(!avp_sprite_rgba_sparse_r605(&im,31,31));
  const int sparse=avp_sprite_rgba_sparse_r605(&im,OW,OH);
  assert(sparse==(k!=1&&k!=2));
  selected(out);for(unsigned i=0;i<OW*OH;i++)assert(ref[i]==out[i]);checks+=OW*OH;
  if(!getenv("NO_BENCH")){
   double best[2]={100,100};for(int t=0;t<6;t++){int f=t&1;double start=sec();for(int r=0;r<8;r++)(f?selected:old)(out);double ms=(sec()-start)*125;if(ms<best[f])best[f]=ms;}
   printf("pattern %u old %.4f ms new %.4f ms %.3fx\n",k,best[0],best[1],best[0]/best[1]);
  }
 }
 printf("PASS %llu exact color/alpha comparisons\n",(unsigned long long)checks);
}
