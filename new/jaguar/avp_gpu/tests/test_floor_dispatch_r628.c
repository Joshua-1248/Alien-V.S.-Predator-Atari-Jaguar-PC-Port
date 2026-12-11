/* Compare actual production scanline dispatch with archived R627. */
#include "../floor_bilinear_r627.h"
#include "../floor_bilinear_r628.h"
static unsigned long long cache_calls,cache_resets;
#if defined(__linux__) && defined(__GNUC__) && !defined(__clang__) && UINTPTR_MAX > UINT32_MAX
static inline uint32_t counted_r628(const AvpFilterCryFloorBlock *b,AvpFloorBilinearR628 *q,double u,double v){
    cache_calls++;if(!q->valid)cache_resets++;
    return avp_r628_floor_bilinear_128(b,q,u,v);
}
#define avp_r628_floor_bilinear_128 counted_r628
#else
static inline uint32_t counted_r627(const AvpFilterCryFloorBlock *b,AvpFloorBilinearR627 *q,double u,double v){
    cache_calls++;if(!q->valid)cache_resets++;
    return avp_r627_floor_bilinear_128(b,q,u,v);
}
#define avp_r627_floor_bilinear_128 counted_r627
#endif
#include "../software_renderer.c"
#undef avp_r628_floor_bilinear_128
#undef avp_r627_floor_bilinear_128
#include <assert.h>
/* Reference wrapper is compiled from archived R627 production source. */
void avp_r628_reference_floor(void *,unsigned,unsigned);
void avp_r628_reference_init(void);
static uint32_t rng=0x566;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
 ensure_cry_rgb_table();r557_surface=NULL;avp_r628_reference_init();
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);
 s->host_filter_mask=1u<<AVP_FILTER_GEOMETRY;
 u8 maze[8*16*16]={0};
 for(unsigned i=0;i<256;i++)maze[i*8+4]=maze[i*8+5]=(u8)((i/16+i%16)&1u);
 const unsigned sizes[][2]={{320,228},{1280,720},{1920,1080},{2560,1440}};
 const unsigned texsize[][2]={{128,128},{512,512}};
 unsigned long long checks=0;
 for(unsigned k=0;k<4;k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;
  u32 *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
  AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};
  for(unsigned t=0;t<2;t++){
   unsigned tw=texsize[t][0],th=texsize[t][1];size_t tn=(size_t)tw*th;
   u16 *cry2=malloc(tn*2);u16 *cry=malloc(tn*2);u8 *rgbp=malloc(tn*3),*alpha=malloc(tn);assert(cry2&&cry&&rgbp&&alpha);
   for(size_t i=0;i<tn;i++){cry2[i]=(u16)(rnd()>>16);cry[i]=(u16)(rnd()>>16);uint32_t c=k_cry_rgb[cry[i]];rgbp[3*i]=(u8)(c>>16);rgbp[3*i+1]=(u8)(c>>8);rgbp[3*i+2]=(u8)c;alpha[i]=(u8)(rnd()>>24);}
   for(unsigned phase=0;phase<6;phase++){
    AvpGpuRgbImage tex={(int)tw,(int)th,rgbp,phase==5?NULL:cry,phase==2?alpha:NULL};
    AvpGpuRgbImage tex2=tex; if(tex.cry16)tex2.cry16=cry2;
    s->host_filter_mode=phase==4?AVP_TEXFILTER_NEAREST:AVP_TEXFILTER_BILINEAR;s->host_aniso=phase==3?4u:1u;
    AvpFloorPass p={0};p.state=s;p.maze=maze;p.mw=p.mh=16;p.px=8.0;p.py=8.0;
    p.focal=phase==1?w*.5:phase==0?w*2.0:w*32.0;p.fx=phase&1?.6:1.;p.fy=phase&1?.8:0.;p.rx=-p.fy;p.ry=p.fx;p.flat_tex[0]=&tex;p.flat_tex[1]=&tex2;
    
    for(unsigned rot=0;rot<4;rot++){
     p.flat_rotation[0]=rot;p.flat_rotation[1]=(rot+1u)&3u;
     for(size_t i=0;i<n;i++)a[i]=b[i]=rnd()&0xffffffu;
     for(unsigned band=0;band<4;band++){
      unsigned first=band*h/4,last=first+16;if(last>h)last=h;
      s->host_game_micro_optimization=1;p.quad_cache_enabled=0;p.fb=&fa;
      avp_r628_reference_floor(&p,first,last);
      p.fb=&fb;avp_floor_rows(&p,first,last);
     }
     assert(!memcmp(a,b,n*4));checks+=n;
    }

   }
   free(cry2);free(cry);free(rgbp);free(alpha);
  }
  free(a);free(b);printf("PASS %ux%u\n",w,h);
 }
 free(s);assert(cache_calls>0 && cache_resets>0);printf("PASS %llu framebuffer comparisons; %llu cache calls, %llu invalid entries\n",checks,cache_calls,cache_resets);return 0;
}
