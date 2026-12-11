/* Production AF wall draw differential, archived R633 reference with micro on. */
#include "../wall_rgb_af_r634.h"
static unsigned long long calls;
static inline uint32_t count_sample(const AvpR634RgbAfWall *c,double v){calls++;return avp_r634_rgb_wall_sample(c,v);}
#define avp_r634_rgb_wall_sample count_sample
#include "../wall_cry_horizontal_r634.h"
static unsigned long long cry_calls;
static inline uint32_t count_cry(const AvpFilterCryWallColumn *c,double v){cry_calls++;return avp_r634_cry_horizontal(c,v);}
#define avp_r634_cry_horizontal count_cry
#include "../software_renderer.c"
#include <assert.h>
#include <float.h>
extern void avp_r633_reference_wall(const AvpAvpGpuState *,AvpJaguarFramebuffer *,const void *,unsigned,int,int,int,int,const AvpGpuRgbImage *,int,int,int,AvpMaze2Occlusion *,float);
extern void avp_r633_reference_init(void);
static uint32_t rng=624;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile uint32_t sink;
static void init(u32 *a,float *d,size_t n,unsigned pattern){for(size_t i=0;i<n;i++){a[i]=(uint32_t)(i*2654435761u);d[i]=pattern==0?FLT_MAX:pattern==1?(i%11u<3u?1.f:FLT_MAX):pattern==2?(i%7u<5u?1.f:FLT_MAX):((i%13u)==0u?NAN:FLT_MAX);}}
static void columns(AvpAvpGpuState *s,AvpJaguarFramebuffer *fb,AvpMaze2Occlusion *o,const AvpGpuRgbImage *tex,unsigned pattern,unsigned wh,unsigned seed,int micro){
 s->host_game_micro_optimization=1;rng=seed;
 for(unsigned x=0;x<fb->width;x++){
  int h=(int)wh+(int)(rnd()%73u)-36,base=((int)fb->height-h)/2+(int)(rnd()%81u)-40;
  PcRayHit hit={0};hit.clip_lo=pattern?(int)(rnd()%61u):0;hit.clip_hi=(int)fb->height-(pattern?(int)(rnd()%61u):0);
  hit.d=.25+(rnd()%1000u)/200.;hit.tc=(rnd()&65535u)/65536.;hit.wall=(u8)rnd();
  int tx=(int)(rnd()%128u),shift=pattern?(int)(rnd()%257u)-128:0,shade=(int)(rnd()%511u)-255;
  if(micro)draw_wall_seg_shift(s,fb,&hit,x,base-9,base+h+9,base,h,tex,tx,shift,shade,o,2.f);
  else avp_r633_reference_wall(s,fb,&hit,x,base-9,base+h+9,base,h,tex,tx,shift,shade,o,2.f);
 }
}
int main(int argc,char **argv){
 (void)argv;ensure_cry_rgb_table();r557_surface=NULL;avp_r633_reference_init();
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);s->host_filter_mask=1u<<AVP_FILTER_GEOMETRY;s->host_aniso=8u;
 const unsigned sizes[][2]={{853,607},{1920,1080},{2560,1440}};
 const unsigned dims[][2]={{128,128},{512,512},{239,321},{1254,1254}};
 unsigned long long checks=0,cases=0;
 for(unsigned k=0;k<3;k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;if(argc>1 && k!=2)continue;
  u32 *a=malloc((n+2)*4),*b=malloc((n+2)*4);float *da=malloc((n+2)*4),*db=malloc((n+2)*4);assert(a&&b&&da&&db);
  AvpJaguarFramebuffer fa={w,h,a+1},fb={w,h,b+1};AvpMaze2Occlusion oa={0},ob={0};oa.width=ob.width=w;oa.height=ob.height=h;oa.depth=da+1;ob.depth=db+1;
  for(unsigned t=0;t<4;t++){
   unsigned tw=dims[t][0],th=dims[t][1];size_t tn=(size_t)tw*th;u16 *cry=malloc(tn*2);u8 *rgbp=malloc(tn*3),*alpha=malloc(tn);assert(cry&&rgbp&&alpha);
   for(size_t i=0;i<tn;i++){cry[i]=(u16)(rnd()>>16);uint32_t c=k_cry_rgb[cry[i]];rgbp[3*i]=(u8)(c>>16);rgbp[3*i+1]=(u8)(c>>8);rgbp[3*i+2]=(u8)c;alpha[i]=(u8)(rnd()>>24);}
   for(unsigned mode=0;mode<4;mode++){
    if(mode==2)continue;
    AvpGpuRgbImage tex={(int)tw,(int)th,rgbp,mode==1||mode==2?cry:NULL,mode==3?alpha:NULL};s->host_filter_mode=AVP_TEXFILTER_BILINEAR;
    const unsigned heights[]={96,192,384,476,1440,2800};
    for(unsigned j=0;j<6;j++){if(argc>1&&(j!=2&&j!=4))continue;
     for(unsigned pattern=0;pattern<4;pattern++){if(pattern>=2)continue; if(mode==3 && (t!=2||pattern!=0))continue; if(argc>1&&mode==3)continue;if(argc==1&&(j!=2&&j!=4))continue;
      init(a,da,n+2,pattern);memcpy(b,a,(n+2)*4);memcpy(db,da,(n+2)*4);
      columns(s,&fa,&oa,&tex,pattern,heights[j],624u+j,0);columns(s,&fb,&ob,&tex,pattern,heights[j],624u+j,1);
      if(memcmp(a,b,(n+2)*4)||memcmp(da,db,(n+2)*4)){fprintf(stderr,"mismatch %ux%u tex=%ux%u mode=%u wh=%u p=%u\n",w,h,tw,th,mode,heights[j],pattern);abort();}checks+=n+2;cases++;
      if(argc>1){double best[2]={1e9,1e9};for(unsigned r=0;r<2;r++)for(unsigned v=0;v<2;v++){unsigned m=(r+v)&1u;init(a,da,n+2,pattern);double start=now();columns(s,&fa,&oa,&tex,pattern,heights[j],624u+j,(int)m);double dt=now()-start;if(dt<best[m])best[m]=dt;sink^=a[n/2];}printf("%ux%u tex=%ux%u mode=%u wh=%u p=%u %.4f %.4f %.3fx\n",w,h,tw,th,mode,heights[j],pattern,best[0]*1e3,best[1]*1e3,best[0]/best[1]);fflush(stdout);}
     }
    }
   }
   free(cry);free(rgbp);free(alpha);
  }
  free(a);free(b);free(da);free(db);
 }
 printf("PASS %llu cases %llu color and depth words each incl guards, %llu new RGB sampler calls, %llu new CRY sampler calls\n",cases,checks,calls,cry_calls);assert(calls>0&&cry_calls>0);free(s);return 0;
}
