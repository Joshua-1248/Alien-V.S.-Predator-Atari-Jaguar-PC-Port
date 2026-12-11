/* Actual R633 floor dispatcher versus the archived R632 implementation. */
#include "../texture_filter.h"
#include "../floor_rgb_af_r632.h"
static unsigned long long rgb_calls,rgb_multi_calls,rgb_mip_calls;
static uint32_t counted_rgb(const AvpRgbFloorBlockR632 *b,const uint8_t *lut,double u,double v){rgb_calls++;if(b->taps>1)rgb_multi_calls++;if(b->stride==4)rgb_mip_calls++;return avp_r632_rgb_floor(b,lut,u,v);}
#define avp_r632_rgb_floor counted_rgb
#include "../floor_rgb_af_r633.h"
static unsigned long long new_rgb_calls;
static uint32_t counted_new_rgb(const AvpRgbFloorBlockR632 *b,const uint8_t *lut,double u,double v){new_rgb_calls++;return avp_r633_rgb_floor(b,lut,u,v);}
#define avp_r633_rgb_floor counted_new_rgb
#if defined(__clang__) && defined(__x86_64__) && defined(__SSE2__)
#include "../floor_filter_r632.h"
static unsigned long long simd_calls;
static uint32_t counted_simd(const AvpFilterCryFloorBlock *b,double u,double v){simd_calls++;return avp_r632_floor_filter(b,u,v);}
#define avp_r632_floor_filter counted_simd
#endif
#include <assert.h>
#include <stdio.h>
#include <time.h>
static unsigned long long plan_calls,subtexel_calls,prepare_calls;
static AvpFilterPlan counted_plan(const AvpGpuRgbImage *s,const AvpFilterImage *m,AvpFilterDerivatives d,unsigned mode,unsigned aniso){
    plan_calls++;
    double ax=d.dudx*s->width,ay=d.dvdx*s->height,bx=d.dudy*s->width,by=d.dvdy*s->height;
    if(ax*ax+ay*ay<0.999999999 && bx*bx+by*by<0.999999999)subtexel_calls++;
    return avp_filter_plan_r631(s,m,d,mode,aniso);
}
static int counted_prepare(AvpFilterCryFloorBlock *b,const AvpGpuRgbImage *s,const AvpFilterImage *m,AvpFilterPlan p,int wrap,const uint32_t *cry,const uint8_t shade[256]){
    prepare_calls++;return avp_filter_cry_floor_block_prepare(b,s,m,p,wrap,cry,shade);
}
#define avp_filter_plan_r631 counted_plan
#define avp_filter_cry_floor_block_prepare counted_prepare
#include "../software_renderer.c"
#undef avp_filter_plan_r631
#undef avp_filter_cry_floor_block_prepare
void avp_r632_reference_floor(void *,unsigned,unsigned);
void avp_r632_reference_init(void);
static uint32_t rng=631u;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
 ensure_cry_rgb_table();r557_surface=NULL;avp_r632_reference_init();
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);s->host_filter_mask=1u<<AVP_FILTER_GEOMETRY;
 u8 maze[8*16*16]={0};for(unsigned i=0;i<256;i++)maze[i*8+4]=maze[i*8+5]=(u8)((i/16+i%16)&1u);
 unsigned char *qconv=malloc(131072);assert(qconv);for(size_t i=0;i<131072;i++)qconv[i]=(u8)(rnd()>>24);
 const unsigned sizes[][2]={{320,228},{1920,1080},{2560,1440}};
 const unsigned texsize[][2]={{128,128},{239,321},{512,512}};
 unsigned long long checks=0,cases=0;
 for(unsigned k=0;k<3;k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;
  u32 *a=malloc((n+16)*4),*b=malloc((n+16)*4);assert(a&&b);
  AvpJaguarFramebuffer fa={w,h,a+8},fb={w,h,b+8};
  for(unsigned t=0;t<3;t++){
   unsigned tw=texsize[t][0],th=texsize[t][1];size_t tn=(size_t)tw*th;
   u16 *cry=malloc(tn*2),*cry2=malloc(tn*2);u8 *rgb=malloc(tn*3),*alpha=malloc(tn);assert(cry&&cry2&&rgb&&alpha);
   for(size_t i=0;i<tn;i++){cry[i]=(u16)(rnd()>>16);cry2[i]=(u16)(rnd()>>16);uint32_t c=k_cry_rgb[cry[i]];rgb[3*i]=(u8)(c>>16);rgb[3*i+1]=(u8)(c>>8);rgb[3*i+2]=(u8)c;alpha[i]=(u8)(rnd()>>24);}
   for(unsigned phase=0;phase<8;phase++){
    AvpGpuRgbImage tex={(int)tw,(int)th,rgb,phase==4||phase>=6?NULL:cry,phase==5?alpha:NULL};
    AvpGpuRgbImage tex2=tex;if(tex.cry16)tex2.cry16=cry2;
    AvpFilterImage m={0},m2={0};assert(avp_filter_image_build(&m,&tex,phase>=6?NULL:qconv,phase>=6?0:131072));assert(avp_filter_image_build(&m2,&tex2,phase>=6?NULL:qconv,phase>=6?0:131072));
    s->host_filter_mode=phase==3?AVP_TEXFILTER_NEAREST_MIP:AVP_TEXFILTER_BILINEAR;s->host_aniso=phase==3?1u:phase==1?16u:8u;
    AvpFloorPass p={0};p.state=s;p.maze=maze;p.mw=p.mh=16;p.px=8.0;p.py=8.0;
    p.focal=phase==1||phase==7?w*.5:phase==2?w*2.0:w*32.0;p.fx=phase&1?.6:1.;p.fy=phase&1?.8:0.;p.rx=-p.fy;p.ry=p.fx;p.flat_tex[0]=&tex;p.flat_tex[1]=&tex2;p.flat_mip[0]=&m;p.flat_mip[1]=&m2;
    for(unsigned rot=0;rot<4;rot++){
     p.flat_rotation[0]=rot;p.flat_rotation[1]=(rot+1u)&3u;
     for(size_t i=0;i<n+16;i++)a[i]=b[i]=rnd()&0xffffffu;
     for(unsigned band=0;band<4;band++){
      unsigned first=band*h/4,last=first+16;if(last>h)last=h;
      s->host_game_micro_optimization=rot!=3;p.quad_cache_enabled=rot&1u;p.fb=&fa;
      avp_r632_reference_floor(&p,first,last);p.fb=&fb;avp_floor_rows(&p,first,last);
     }
     assert(!memcmp(a,b,(n+16)*4));checks+=n+16;cases++;
    }
    avp_filter_image_destroy(&m);avp_filter_image_destroy(&m2);
   }
   free(cry);free(cry2);free(rgb);free(alpha);
  }
  free(a);free(b);printf("PASS %ux%u\n",w,h);fflush(stdout);
 }
 free(qconv);free(s);assert(plan_calls>0 && subtexel_calls>0);
 #if defined(__clang__) && defined(__x86_64__) && defined(__SSE2__)
 assert(simd_calls>0);printf("R632 SIMD calls %llu\n",simd_calls);
#endif
 assert(rgb_calls>0 && rgb_multi_calls>0);
#if defined(__GNUC__) && !defined(__clang__)
 assert(new_rgb_calls>0);
#endif
 printf("R633 new RGB calls %llu\n",new_rgb_calls);printf("R632 RGB calls %llu, multitap %llu, RGB mip %llu\n",rgb_calls,rgb_multi_calls,rgb_mip_calls);
 printf("PASS %llu cases, %llu framebuffer/guard comparisons; %llu optimized plan calls, %llu subtexel, %llu total block preparations\n",cases,checks,plan_calls,subtexel_calls,prepare_calls);return 0;
}
