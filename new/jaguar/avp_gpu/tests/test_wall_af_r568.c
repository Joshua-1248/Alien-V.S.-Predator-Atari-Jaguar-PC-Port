#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/texture_filter.h"
#include "jaguar/cry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
u16 avp_jaguar_rgb_to_cry_qconv(u8 r,u8 g,u8 b,const u8 *q,size_t n)
{(void)q;(void)n;return (u16)(((unsigned)r<<8u)|((unsigned)g ^ b));}
static uint32_t seed=0xf1a2b3c4u;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static double frac(void){return (double)(rnd()&0xffffffu)/16777215.;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile uint32_t sink;
static AvpFilterWallAfCacheR568 empty(void){AvpFilterWallAfCacheR568 c={0};c.slot[0].row=c.slot[1].row=~0u;return c;}
static uint32_t map[65536];
int main(void){
 unsigned long long checks=0;
 for(unsigned i=0;i<65536;i++)map[i]=rnd()&0xffffffu;
 const unsigned sizes[][2]={{1,1},{128,128},{512,512},{127,239},{1254,1254}};
 for(unsigned k=0;k<sizeof sizes/sizeof sizes[0];k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;
  uint16_t *cry=malloc(n*2); uint8_t *rgb=calloc(n,3);assert(cry&&rgb);
  for(size_t i=0;i<n;i++)cry[i]=(uint16_t)rnd();
  AvpGpuRgbImage s={0};s.width=(int)w;s.height=(int)h;s.rgb=rgb;s.cry16=cry;
  for(unsigned level=0;level<3;level++){
   AvpFilterImage mip={0};mip.levels=level+1;
   mip.mip[level].width=(w>>level)?w>>level:1;mip.mip[level].height=(h>>level)?h>>level:1;mip.mip[level].cry=cry;
   for(int shade=-260;shade<=260;shade+=65){uint8_t lut[256];avp_filter_make_shade_lut(lut,shade);
    for(unsigned c=0;c<30;c++){
     AvpFilterPlan p={level,2+c%15,1,frac()*0.7,0};AvpFilterCryWallColumn col;
     assert(avp_filter_cry_wall_column_prepare(&col,&s,level?&mip:NULL,frac()*2-.5,p,0,map,lut));
     AvpFilterWallAfCacheR568 cache=empty();
     for(unsigned j=0;j<1024;j++){
      double v=j<512?(double)j/425.-.1:frac()*2-.5;
      if(j%17==0)v=0;
      if(j%31==0)v=1;
      uint32_t a=avp_filter_cry_wall_column_sample(&col,v),b=avp_filter_cry_wall_horizontal_af_r568(&col,&cache,v);
      if(a!=b){fprintf(stderr,"mismatch %u %u %d %u %.17g %x %x\n",w,h,shade,level,v,a,b);return 1;}checks++;
     }
    }
   }
  }
  if(k==2 && !getenv("NO_BENCH")){uint8_t lut[256];avp_filter_make_shade_lut(lut,-27);AvpFilterPlan p={0,8,1,12.0/w,0};
   for(unsigned factor=1;factor<=4;factor*=2){unsigned rows=h*factor;double times[2]={0,0};
    for(unsigned rep=0;rep<4;rep++)for(unsigned test=0;test<2;test++){
     unsigned mode=(test+rep)%2; double start=now();uint32_t acc=0;
     for(unsigned c=0;c<96;c++){AvpFilterCryWallColumn col;AvpFilterWallAfCacheR568 cache=empty();
      assert(avp_filter_cry_wall_column_prepare(&col,&s,NULL,(c+.23)/96,p,0,map,lut));
      for(unsigned j=0;j<rows;j++){double v=(j+.5)/rows;acc+=mode?avp_filter_cry_wall_horizontal_af_r568(&col,&cache,v):avp_filter_cry_wall_column_sample(&col,v);}
     }sink=acc;times[mode]+=now()-start;
    }
    printf("%ux%u %ux magnification baseline %.3f ms cached %.3f ms speedup %.3fx\n",w,h,factor,times[0]*1000/4,times[1]*1000/4,times[0]/times[1]);
   }
  }free(cry);free(rgb);
 }
 printf("PASS %llu exact samples\n",checks);return 0;
}
