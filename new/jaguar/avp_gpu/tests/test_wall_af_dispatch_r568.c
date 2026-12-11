/* Production draw_wall_seg_shift parity, including opaque replacements and
 * excluded alpha, minified, point and anisotropic paths. */
#include "../texture_filter.h"
static unsigned long long af_calls;
static uint32_t counted_af(const AvpFilterCryWallColumn *c,AvpFilterWallAfCacheR568 *cache,double v)
{af_calls++;return avp_filter_cry_wall_horizontal_af_r568(c,cache,v);}
#define avp_filter_cry_wall_horizontal_af_r568 counted_af
#include "../software_renderer.c"
#undef avp_filter_cry_wall_horizontal_af_r568
#include <assert.h>
static uint32_t rng=0x565;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
 ensure_cry_rgb_table();r557_surface=NULL;
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);
 s->host_filter_mask=1u<<AVP_FILTER_GEOMETRY;
 const unsigned sizes[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
 const unsigned texsize[][2]={{128,128},{512,512},{1254,1254},{239,321}};
 unsigned long long checks=0,eligible=0;
 for(unsigned k=0;k<4;k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;
  u32 *a=malloc(n*4),*b=malloc(n*4);float *da=malloc(n*4),*db=malloc(n*4);assert(a&&b&&da&&db);
  AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};AvpMaze2Occlusion oa={0},ob={0};oa.width=ob.width=w;oa.height=ob.height=h;oa.depth=da;ob.depth=db;
  for(unsigned t=0;t<4;t++){
   unsigned tw=texsize[t][0],th=texsize[t][1];size_t tn=(size_t)tw*th;
   u16 *cry=malloc(tn*2);u8 *rgbp=malloc(tn*3),*alpha=malloc(tn);assert(cry&&rgbp&&alpha);
   for(size_t i=0;i<tn;i++){cry[i]=(u16)(rnd()>>16);uint32_t c=k_cry_rgb[cry[i]];rgbp[3*i]=(u8)(c>>16);rgbp[3*i+1]=(u8)(c>>8);rgbp[3*i+2]=(u8)c;alpha[i]=(u8)(rnd()>>24);}
   for(unsigned phase=0;phase<6;phase++){
    AvpGpuRgbImage tex={(int)tw,(int)th,rgbp,cry,phase==2?alpha:NULL};
    s->host_filter_mode=phase==4?AVP_TEXFILTER_NEAREST:AVP_TEXFILTER_BILINEAR;s->host_aniso=(phase==3||phase==5)?16u:1u;
    for(size_t i=0;i<n;i++){a[i]=b[i]=rnd()&0xffffffu;da[i]=db[i]=(float)(rnd()%9);}
    for(unsigned x=0;x<w;x+=getenv("SHORT_TEST")?31u:1u){
     int wh=phase==1?(int)(th/2u):(int)(th+(rnd()%(th*2u+1u)));
     if(phase==3)wh=(int)(th*3u);
     if(wh<1)wh=1;
     int base=(int)(rnd()%h)-(int)h/2,shift=(int)(rnd()%129)-64,shade=(int)(rnd()%511)-255,tx=(int)(rnd()%128);
     PcRayHit hit={0};hit.clip_lo=(int)(rnd()%h)/4;hit.clip_hi=(int)h-(int)(rnd()%h)/4;hit.d=0.25+(rnd()%1000)/200.0;if(phase==3)hit.d=16.0;hit.tc=(double)(rnd()&65535u)/65536.0;hit.wall=(u8)rnd();
     float z=1.f+(float)(rnd()%7);
     s->host_game_micro_optimization=0;draw_wall_seg_shift(s,&fa,&hit,x,base-20,base+wh+20,base,wh,&tex,tx,shift,shade,&oa,z);
     s->host_game_micro_optimization=1;draw_wall_seg_shift(s,&fb,&hit,x,base-20,base+wh+20,base,wh,&tex,tx,shift,shade,&ob,z);
     if(phase==0&&t>0){int lo=base-20,hi=base+wh+20;if(lo<hit.clip_lo)lo=hit.clip_lo;if(hi>hit.clip_hi)hi=hit.clip_hi;if(lo<hi)eligible+=(unsigned)(hi-lo);}
    }
    assert(!memcmp(a,b,n*4));assert(!memcmp(da,db,n*4));checks+=n;
   }
   free(cry);free(rgbp);free(alpha);
  }
  free(a);free(b);free(da);free(db);printf("PASS %ux%u\n",w,h);
 }
 const char *opt=getenv("AVP_WALL_AF_R568");assert((af_calls>0)==(opt&&opt[0]=='1'&&!opt[1]));printf("PASS %llu cached AF calls\n",af_calls);free(s);printf("PASS %llu framebuffer color/depth entries, %llu eligible column rows before depth rejection\n",checks,eligible);return 0;
}
