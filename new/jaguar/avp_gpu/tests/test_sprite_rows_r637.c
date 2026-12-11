#define _GNU_SOURCE
#include "../software_renderer.c"
#include "sprite_reference_r636.inc"
#include <assert.h>
#include <time.h>
s16 sprite_rescale=128;
static uint32_t rng=0x567u;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static int draw_test(int ref,int kind,AvpAvpGpuState *s,AvpJaguarFramebuffer *fb,const AvpAmp *a,PcSpriteChoice ch,const AvpGpuRgbImage *im,double focal,const double *z,const AvpMaze2Occlusion *occ,u32 *heat,unsigned style){
 if(kind==0)return ref?draw_amp_sprite_replacement_reference_r636(s,fb,a,ch,im,0,0,1,0,0,1,focal,z,occ,heat,style,AVP_FILTER_PROPS):draw_amp_sprite_replacement(s,fb,a,ch,im,0,0,1,0,0,1,focal,z,occ,heat,style,AVP_FILTER_PROPS);
 return ref?draw_amp_sprite_filtered_reference_r636(s,fb,a,ch,0,0,1,0,0,1,focal,z,occ,heat,style):draw_amp_sprite_filtered(s,fb,a,ch,0,0,1,0,0,1,focal,z,occ,heat,style);
}
static void set_aaf_pattern(u8 *aaf,unsigned pattern){
 for(unsigned col=0;col<32;col++)for(unsigned row=0;row<48;row++){
  unsigned i=76+98*col+2*row;
  int covered=pattern==0||(pattern==1?(row>=8+col%8&&row<40-col%8):(row+col*3)%5==0);
  aaf[i]=covered?(u8)(1+(col*17+row*13)%255):0;
  aaf[i+1]=covered?(u8)(i*13u+row*7u):0;
 }
}
static double sec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
 ensure_cry_rgb_table();
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);
 /* 32 independent 48-row column payloads; diverse CRY colors. */
 u8 aaf[74+32*98]={0,1,0,0,0,0,0,8,240,16};
 for(unsigned x=0;x<32;x++){unsigned off=66+98*x;aaf[10+x*2]=(u8)(off>>8);aaf[11+x*2]=(u8)off;aaf[74+x*98]=232;aaf[75+x*98]=24;}
 set_aaf_pattern(aaf,0);
 for(unsigned i=0;i<63;i++){s->aaf[i]=aaf;s->aaf_size[i]=sizeof aaf;}s->host_filter_mask=255u;
 AvpGpuRgbImage im={128,192,NULL,NULL,NULL};size_t tn=(size_t)im.width*im.height;
 im.rgb=malloc(tn*3);im.alpha=malloc(tn);assert(im.rgb&&im.alpha);
 for(size_t i=0;i<tn;i++){for(unsigned c=0;c<3;c++)im.rgb[i*3+c]=(u8)(rnd()>>24);im.alpha[i]=(i%128<32||i%128>=96||i/128<24||i/128>=168)?0:i%5==1?255:(u8)(rnd()>>24);}
 assert(avp_sprite_rgba_sparse_r605(&im,256,256));
 const unsigned dims[][2]={{320,228},{853,607},{1920,1080},{2560,1440},{240,2300}};
 uint64_t checks=0,writes=0;
 for(unsigned k=0;k<5;k++){
  unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h;
  u32 *a=malloc(n*4),*b=malloc(n*4),*ha=malloc(n*4),*hb=malloc(n*4),*initial=malloc(n*4);float *depth=malloc(n*4);double *z=malloc(w*sizeof(double));assert(a&&b&&ha&&hb&&initial&&depth&&z);
  AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};AvpMaze2Occlusion occ={w,h,depth};
  for(unsigned kind=0;kind<2;kind++)for(unsigned variant=0;variant<36;variant++){
   for(size_t i=0;i<tn;i++)im.alpha[i]=variant%4==0?255:variant%4==1?(i%128<32||i%128>=96||i/128<24||i/128>=168?0:255):variant%4==2?(u8)(rnd()>>24):(i%5?0:(u8)(rnd()>>24));
   set_aaf_pattern(aaf,variant%3);
   AvpAmp actor={0};PcSpriteChoice ch={.aaf=0,.mirror=(int)(variant&1u)};
   actor.xpos=(s32)(variant>=30?262144:variant>=24?131072:variant%4==0?65536:variant%4==1?32768:variant%4==2?24576:8192);actor.ypos=(s32)((int)(variant%4)-1)*actor.xpos/4;actor.yoffset=(s16)((int)(variant%3)-1)*12;
   actor.creature=variant%2?AC_ALIEN:AC_SPARK1;actor.animseq=AS_STAND;
   s->host_filter_mode=variant%6==4?AVP_TEXFILTER_NEAREST:variant%6==5?AVP_TEXFILTER_NEAREST_MIP:AVP_TEXFILTER_BILINEAR;
   for(size_t i=0;i<n;i++){initial[i]=a[i]=b[i]=(rnd()&0xffffffu)|0xff000000u;ha[i]=hb[i]=0x81506070u;depth[i]=i%11==0?FLT_MAX:i%11==1?NAN:i%11==2?-INFINITY:i%11==3?INFINITY:i%7==0?0.05f:3.f;}
   for(unsigned i=0;i<w;i++)z[i]=i%13==0?0.05:3.0;
   const int heat=variant%3!=0; const unsigned style=1u+(variant/3)%3u;const double focal=w*.5;
   s->host_game_micro_optimization=variant%11!=0;
   const AvpMaze2Occlusion *o=variant%5?&occ:NULL;
   assert(draw_test(1,kind,s,&fa,&actor,ch,&im,focal,z,o,heat?ha:NULL,style));
   assert(draw_test(0,kind,s,&fb,&actor,ch,&im,focal,z,o,heat?hb:NULL,style));
   assert(!memcmp(a,b,n*4));assert(!memcmp(ha,hb,n*4));
   for(size_t i=0;i<n;i++)writes+=a[i]!=initial[i];checks+=n;
  }
  if(k==3&&getenv("BENCH")){
   AvpAmp actor={0};PcSpriteChoice ch={.aaf=0};actor.creature=AC_ALIEN;actor.animseq=AS_STAND;
   for(unsigned pattern=0;pattern<3;pattern++)for(int kind=0;kind<2;kind++)for(unsigned d=0;d<6;d++)for(unsigned mask=0;mask<3;mask++){
    for(size_t i=0;i<tn;i++)im.alpha[i]=pattern==0?255:pattern==1?(i%128<32||i%128>=96||i/128<24||i/128>=168?0:255):(i%5?0:(u8)(rnd()>>24));
    set_aaf_pattern(aaf,pattern);s->host_game_micro_optimization=1;
    actor.xpos=d==0?65536:d==1?32768:d==2?24576:d==3?8192:d==4?131072:262144;
    s->host_filter_mode=AVP_TEXFILTER_BILINEAR;
    for(size_t i=0;i<n;i++)depth[i]=mask==0?FLT_MAX:mask==1?(i%7==0?0.05f:FLT_MAX):0.05f;
    double best[2]={1e9,1e9};unsigned reps=2;
    for(unsigned sample=0;sample<4;sample++){
     int ref=sample%2;const double t=sec();
     for(unsigned j=0;j<reps;j++)assert(draw_test(ref,kind,s,&fa,&actor,ch,&im,w*.5,NULL,&occ,NULL,1));
     double ms=(sec()-t)*1000/reps;if(sample>=2&&ms<best[ref])best[ref]=ms;
    }
    printf("pattern=%u kind=%d distance=%g mask=%u R636=%.4f R637=%.4f speedup=%.3f\n",pattern,kind,actor.xpos/65536.,mask,best[1],best[0],best[1]/best[0]);fflush(stdout);
   }
  }
  free(a);free(b);free(ha);free(hb);free(initial);free(depth);free(z);
 }
 avp_gpu_sprite_scratch_destroy(&s->host_aaf_sprite_scratch);free(s);free(im.rgb);free(im.alpha);assert(writes>0);
 printf("PASS %llu framebuffer color/thermal pairs, %llu covered writes\n",(unsigned long long)checks,(unsigned long long)writes);return 0;
}
