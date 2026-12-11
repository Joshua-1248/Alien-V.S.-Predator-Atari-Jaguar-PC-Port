#define _POSIX_C_SOURCE 200809L
#include "../texture_filter.h"
#include "game_micro_optimization/cry_rmw_fast.h"
void avp_r626_reference_hud(uint32_t*,unsigned,unsigned,const uint32_t*,const uint32_t*,const AvpHudRmwOps*,AvpHudRmwApply,void*,uint32_t*,unsigned,int,int);
static uint8_t qconv[131072];static uint32_t cryrgb[65536];
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t rng=624;static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint32_t ink(void *unused,uint32_t p,uint16_t a){(void)unused;return avp_micro_cry_rmw(p,a,qconv,sizeof qconv,cryrgb);}
static void fill(uint32_t *before,uint32_t *after,AvpHudRmwOps *ops,unsigned pat,unsigned zero){
 for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){
  size_t i=(size_t)y*320+x;before[i]=zero?0:rnd();after[i]=before[i];ops[i].count=0;
  int active=pat==0?y>164:pat==1?y<56:pat==2?((x<95||x>230)&&y>80&&y<220):pat==3?1:pat==4?((rnd()>>16)%6==0):pat==5?(y<30||y>194):pat==6?(x>140&&x<180&&y>110&&y<130):pat==7?(y==227||x==0||x==319):pat==8?((x/4+y/3)%3!=0):pat==9?(y>150):(pat==11?((x+y)&1):pat==12?((x/2+y/2)&1):1);
  if(!active)continue;
  if(pat==4||pat==6){ops[i].count=2;ops[i].ink[0]=0x2345;ops[i].ink[1]=(uint16_t)(rnd()|1u);after[i]=ink(NULL,ink(NULL,before[i],ops[i].ink[0]),ops[i].ink[1]);}
  else if(pat==7 && (x&1)){ops[i].count=AVP_HUD_REPLAY_MAX_INKS+1;after[i]=rnd();}
  else{ops[i].count=1;ops[i].ink[0]=pat>=8&&pat!=12?(uint16_t)(0x1234+(pat==10?rnd()%64:(x/4+y/3)%5)):0x1234;after[i]=ink(NULL,before[i],ops[i].ink[0]);}
 }
}
int main(int argc,char **argv){(void)argv;const unsigned dims[][2]={{853,607},{1920,1080},{2560,1440},{1921,1081},{3840,2160}};const size_t nn=320u*228u;uint32_t *before=malloc(nn*4),*after=malloc(nn*4);AvpHudRmwOps *ops=calloc(nn,sizeof(*ops));assert(before&&after&&ops);unsigned long long checks=0;for(unsigned i=0;i<sizeof qconv;i++)qconv[i]=(uint8_t)(rnd()>>16);for(unsigned i=0;i<65536;i++)cryrgb[i]=rnd()&0xffffffu;
 for(unsigned d=0;d<5;d++){if(argc>1&&d!=2)continue;unsigned w=dims[d][0],h=dims[d][1],stride=w+7;size_t n=(size_t)w*h+2,mn=(size_t)stride*h+2;uint32_t *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*mask=malloc(mn*4),*ma=malloc(mn*4),*mb=malloc(mn*4);assert(src&&a&&b&&mask&&ma&&mb);
 for(unsigned pat=0;pat<13;pat++)for(unsigned z=0;z<3;z++){
  fill(before,after,ops,pat,z);for(size_t i=0;i<n;i++)src[i]=z&&i%7?0:rnd();for(size_t i=0;i<mn;i++)mask[i]=rnd();
  double best[2]={1e9,1e9};unsigned repeat=argc>1?5:1;
  for(unsigned r=0;r<repeat;r++)for(unsigned k=0;k<2;k++){unsigned m=(r+k)&1;uint32_t *dst=m?b:a,*mk=m?mb:ma;memcpy(dst,src,n*4);memcpy(mk,mask,mn*4);double t=now();
   (m?avp_filter_hud_replay_r624:avp_r626_reference_hud)(dst+1,w,h,before,after,ops,ink,NULL,pat&1?mk+1:NULL,stride,z==1,1);
   double elapsed=now()-t;if(elapsed<best[m])best[m]=elapsed;
  }
  assert(!memcmp(a,b,n*4));assert(!memcmp(ma,mb,mn*4));checks+=n;
  if(argc>1)printf("%ux%u pattern=%u zero=%u old=%.3f new=%.3f %.3fx\n",w,h,pat,z,best[0]*1000,best[1]*1000,best[0]/best[1]);
 }
 free(src);free(a);free(b);free(mask);free(ma);free(mb);}
 free(before);free(after);free(ops);printf("PASS %llu exact RGB words and padded masks including guards\n",checks);return 0;}
