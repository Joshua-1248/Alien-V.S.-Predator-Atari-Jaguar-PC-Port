/* Exercise actual production scanline dispatch, with optimization off/on. */
#include "../software_renderer.c"
#include <assert.h>
/* GNU/ELF link wrapper counts real production dispatch, not predicted eligibility. */
static unsigned long long cached_calls;
uint32_t __real_avp_filter_floor_quad_r566(const AvpFilterCryFloorBlock *,AvpFilterFloorQuadR566 *,double,double);
uint32_t __wrap_avp_filter_floor_quad_r566(const AvpFilterCryFloorBlock *b,AvpFilterFloorQuadR566 *q,double u,double v){
 cached_calls++;return __real_avp_filter_floor_quad_r566(b,q,u,v);
}
static uint32_t rng=0x566;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
 ensure_cry_rgb_table();r557_surface=NULL;
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);
 s->host_filter_mask=1u<<AVP_FILTER_GEOMETRY;
 u8 maze[8*16*16]={0};
 const unsigned sizes[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
 const unsigned texsize[][2]={{128,128},{512,512},{1254,1254},{239,321}};
 unsigned long long checks=0;
 for(unsigned k=0;k<4;k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;
  u32 *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
  AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};
  for(unsigned t=0;t<4;t++){
   unsigned tw=texsize[t][0],th=texsize[t][1];size_t tn=(size_t)tw*th;
   u16 *cry=malloc(tn*2);u8 *rgbp=malloc(tn*3),*alpha=malloc(tn);assert(cry&&rgbp&&alpha);
   for(size_t i=0;i<tn;i++){cry[i]=(u16)(rnd()>>16);uint32_t c=k_cry_rgb[cry[i]];rgbp[3*i]=(u8)(c>>16);rgbp[3*i+1]=(u8)(c>>8);rgbp[3*i+2]=(u8)c;alpha[i]=(u8)(rnd()>>24);}
   for(unsigned phase=0;phase<6;phase++){
    AvpGpuRgbImage tex={(int)tw,(int)th,rgbp,phase==5?NULL:cry,phase==2?alpha:NULL};
    s->host_filter_mode=phase==4?AVP_TEXFILTER_NEAREST:AVP_TEXFILTER_BILINEAR;s->host_aniso=phase==3?4u:1u;
    AvpFloorPass p={0};p.state=s;p.maze=maze;p.mw=p.mh=16;p.px=8.49;p.py=8.51;
    p.focal=phase==1?w*.5:w*32.0;p.fx=phase&1?.6:1.;p.fy=phase&1?.8:0.;p.rx=-p.fy;p.ry=p.fx;p.flat_tex[0]=&tex;
    unsigned long long prior=cached_calls;
    for(unsigned rot=0;rot<4;rot++){
     p.flat_rotation[0]=rot;
     for(size_t i=0;i<n;i++)a[i]=b[i]=rnd()&0xffffffu;
     for(unsigned band=0;band<4;band++){
      unsigned first=band*h/4,last=first+16;if(last>h)last=h;
      s->host_game_micro_optimization=1;p.quad_cache_enabled=0;p.fb=&fa;
      const unsigned long long before=cached_calls;
      avp_floor_rows(&p,first,last);assert(cached_calls==before);
      p.quad_cache_enabled=1;p.fb=&fb;avp_floor_rows(&p,first,last);
     }
     assert(!memcmp(a,b,n*4));checks+=n;
    }
    if(t==0||phase>=2)assert(cached_calls==prior);
    if(t>0&&phase==0)assert(cached_calls>prior);
   }
   free(cry);free(rgbp);free(alpha);
  }
  free(a);free(b);printf("PASS %ux%u\n",w,h);
 }
 free(s);printf("PASS %llu framebuffer comparisons; %llu actual cached sampler calls\n",checks,cached_calls);return 0;
}
