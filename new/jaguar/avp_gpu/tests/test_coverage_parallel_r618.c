#include "../vision_coverage_parallel_r618.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static unsigned rng(unsigned x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
static void init(uint32_t **a,size_t n,unsigned pattern){
 for(size_t i=0;i<n;i++){
  unsigned r=rng((unsigned)i+12345u), hit=pattern==0?0:pattern==1?1:pattern==2?(r%128u==0):pattern==3?(r%3u==0):((i/128)%2==0);
  a[0][i]=(r&0xffffffu)|(hit?(r&0xfe000000u):0xff000000u);
  a[1][i]=r%9u;
  a[2][i]=hit?(r|0x01000000u):0u;
  if(hit&&(i%3u==0))a[2][i]=1u;
 }
}
static void run(uint32_t **a,unsigned w,unsigned h,unsigned op,unsigned mask,int parallel){
 AvpCoveragePassR618 p={a[0]+1,mask&1?a[1]+1:NULL,mask&2?a[2]+1:NULL,w,(AvpCoverageOpR618)op};
 if(parallel){avp_coverage_dispatch_r618(&p,h,1);return;}
 size_t n=(size_t)w*h;
 switch(op){
 case AVP_COV_TAG_R618: avp_vision_coverage_begin(p.scene,n);break;
 case AVP_COV_RETAG_R618: avp_vision_actor_finish_retag_r594(p.scene,p.background,n);break;
 case AVP_COV_FINISH_R618: avp_vision_coverage_finish_r593(p.scene,p.background,p.heat,n,1);break;
 case AVP_COV_HEAT_R618: avp_vision_heat_refresh_r592(p.heat,p.scene,n);break;
 case AVP_COV_HUD_R618: avp_hud_coverage_resolve_r591(p.heat,p.background,n);break;
 }
}
int main(int argc,char **argv){(void)argv;
 const unsigned dims[][2]={{17,29},{1280,720},{1920,1080},{2560,1440},{2561,1441},{3840,2160}};
 uint64_t checks=0;
 for(unsigned d=0;d<sizeof dims/sizeof *dims;d++){
  unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h+2,bytes=n*4;
  if(argc>1 && (w!=2560 && w!=3840))continue;
  uint32_t *src[3],*a[3],*b[3];for(unsigned k=0;k<3;k++){src[k]=malloc(bytes);a[k]=malloc(bytes);b[k]=malloc(bytes);assert(src[k]&&a[k]&&b[k]);}
  for(unsigned op=0;op<5;op++)for(unsigned mask=1;mask<4;mask++){
   if((op==0&&mask!=1)||(op==1&&mask!=1)||((op==3||op==4)&&!(mask&2))||(op==3&&mask!=2))continue;
   if(argc>1&&mask!=(op<=1?1:op==3?2:3))continue;
   for(unsigned pattern=0;pattern<5;pattern++){
    init(src,n,pattern);
    if(argc==1){
     for(unsigned k=0;k<3;k++){memcpy(a[k],src[k],bytes);memcpy(b[k],src[k],bytes);}
     run(a,w,h,op,mask,0);run(b,w,h,op,mask,1);
     for(unsigned k=0;k<3;k++){assert(!memcmp(a[k],b[k],bytes));checks+=n;}
    }else{
     double best[2]={1e9,1e9};
     for(unsigned k=0;k<8;k++)for(unsigned t=0;t<2;t++){
      unsigned m=(k+t)&1;for(unsigned z=0;z<3;z++)memcpy(a[z],src[z],bytes);
      double start=now();run(a,w,h,op,mask,m);double ms=(now()-start)*1000;
      if(k>=2&&ms<best[m])best[m]=ms;
     }
     printf("%ux%u op=%u mask=%u pattern=%u serial %.3f parallel %.3f speedup %.3fx\n",w,h,op,mask,pattern,best[0],best[1],best[0]/best[1]);fflush(stdout);
    }
   }
  }
  for(unsigned k=0;k<3;k++){free(src[k]);free(a[k]);free(b[k]);}
 }
 printf("PASS %llu word comparisons including guards\n",(unsigned long long)checks);
 return 0;
}
