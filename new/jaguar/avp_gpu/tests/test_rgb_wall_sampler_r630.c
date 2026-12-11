#include "../wall_rgb_r630.h"
#include "jaguar/avp_gpu/texture_filter.h"
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
static uint32_t rng=630u;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
 static uint32_t cry[65536];uint8_t lut[256];
 const int dims[][2]={{128,128},{239,321},{512,512},{1254,1254},{4096,2048},{128,4096}};
 const int shades[]={-300,-255,-197,-80,-1,0,1,255};
 unsigned long long checks=0;
 for(unsigned t=0;t<sizeof(dims)/sizeof(dims[0]);t++){
  size_t n=(size_t)dims[t][0]*dims[t][1]*3u;
  uint8_t *rgb=malloc(n);assert(rgb);for(size_t i=0;i<n;i++)rgb[i]=(uint8_t)(rnd()>>24);
  AvpGpuRgbImage im={dims[t][0],dims[t][1],rgb,NULL,NULL};
  AvpFilterPlan p={0u,1u,1u,0.,0.};
  for(unsigned s=0;s<sizeof(shades)/sizeof(shades[0]);s++){
   avp_filter_make_shade_lut(lut,shades[s]);
   for(unsigned x=0;x<257;x++){
    const double u=x==0?0.:x==256?1.:(double)(rnd()>>8)/16777215.;
    AvpR630RgbWall c;avp_r630_rgb_wall_prepare(&c,&im,u,shades[s]);
    for(unsigned y=0;y<513;y++){
     double v=y==0?0.:y==512?1.:(y&1)?(double)y/512.:(double)(rnd()>>8)/16777215.;
     unsigned a=0;uint32_t expected=avp_filter_sample_prepared_shaded(&im,NULL,u,v,p,0,shades[s],cry,&a,lut);
     uint32_t got=avp_r630_rgb_wall_sample(&c,v);
     if(got!=expected||a!=255u){fprintf(stderr,"Mismatch %u %u %u %u %08x %08x\n",t,s,x,y,got,expected);abort();}checks++;
    }
   }
  }
  free(rgb);
 }
 printf("PASS %llu exact RGB samples including edge and out-of-order row cache access\n",checks);
 return 0;
}
