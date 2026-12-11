#define _GNU_SOURCE
#include "../software_renderer.c"
#include <assert.h>
#include <time.h>
s16 sprite_rescale=128;
static uint32_t rng=0x567u;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static int draw_test(AvpAvpGpuState *s,AvpJaguarFramebuffer *fb,const AvpAmp *a,PcSpriteChoice ch,const AvpGpuRgbImage *im,double px,double py,double fx,double fy,double rx,double ry,double focal,const double *z,const AvpMaze2Occlusion *occ,u32 *heat,unsigned style,unsigned target){
#ifdef TEST_FILTERED_AAF
 (void)im;(void)target;return draw_amp_sprite_filtered(s,fb,a,ch,px,py,fx,fy,rx,ry,focal,z,occ,heat,style);
#else
 return draw_amp_sprite_replacement(s,fb,a,ch,im,px,py,fx,fy,rx,ry,focal,z,occ,heat,style,target);
#endif
}
static double sec(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
 ensure_cry_rgb_table();
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);
 /* 32 columns, 48 rows; all column offsets may share valid data. */
 u8 aaf[172]={0,1,0,0,0,0,0,8,240,16};
 for(unsigned i=76;i<sizeof aaf;i+=2){aaf[i]=0x72;aaf[i+1]=(u8)(i*13u);}
 for(unsigned x=0;x<32;x++){aaf[10+x*2]=0;aaf[11+x*2]=66;}
 aaf[74]=232;aaf[75]=24;
 s->aaf[0]=aaf;s->aaf_size[0]=sizeof aaf;s->host_filter_mask=255u;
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
  for(unsigned variant=0;variant<18;variant++){
   AvpAmp actor={0};PcSpriteChoice ch={.aaf=0,.mirror=(int)(variant&1u)};
   actor.xpos=(s32)(variant%3==0?65536:variant%3==1?16384:6554);actor.ypos=(s32)((int)(variant%4)-1)*actor.xpos/4;actor.yoffset=(s16)((int)(variant%3)-1)*12;
   actor.creature=variant%2?AC_ALIEN:AC_SPARK1;actor.animseq=AS_STAND;
   s->host_filter_mode=variant%6==4?AVP_TEXFILTER_NEAREST:variant%6==5?AVP_TEXFILTER_NEAREST_MIP:AVP_TEXFILTER_BILINEAR;
   for(size_t i=0;i<n;i++){initial[i]=a[i]=b[i]=(rnd()&0xffffffu)|0xff000000u;ha[i]=hb[i]=0x81506070u;depth[i]=(i%7==0)?0.05f:3.f;}
   for(unsigned i=0;i<w;i++)z[i]=i%13==0?0.05:3.0;
   const int heat=variant%3!=0; const unsigned style=1u+(variant/3)%3u;const double focal=w*.5;
   s->host_game_micro_optimization=0;assert(draw_test(s,&fa,&actor,ch,&im,0,0,1,0,0,1,focal,z,&occ,heat?ha:NULL,style,AVP_FILTER_PROPS));
   s->host_game_micro_optimization=1;assert(draw_test(s,&fb,&actor,ch,&im,0,0,1,0,0,1,focal,z,&occ,heat?hb:NULL,style,AVP_FILTER_PROPS));
   assert(!memcmp(a,b,n*4));assert(!memcmp(ha,hb,n*4));
   for(size_t i=0;i<n;i++)writes+=a[i]!=initial[i];checks+=n;
  }
  if(k<4&&!getenv("NO_BENCH")){
   AvpAmp actor={0};PcSpriteChoice ch={.aaf=0};actor.creature=AC_SPARK1;
   s->host_filter_mode=AVP_TEXFILTER_BILINEAR;
   for(unsigned d=0;d<3;d++){
    actor.xpos=d==0?2*65536:d==1?32768:8192;
    for(unsigned micro=0;micro<2;micro++){
     s->host_game_micro_optimization=micro;double t=sec();unsigned reps=d==2?3u:10u;
     for(unsigned i=0;i<reps;i++)assert(draw_test(s,&fa,&actor,ch,&im,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0,AVP_FILTER_PROPS));
     printf("%ux%u distance %g micro %u %.4f ms\n",w,h,actor.xpos/65536.,micro,(sec()-t)*1000/reps);
    }
   }
  }
  free(a);free(b);free(ha);free(hb);free(initial);free(depth);free(z);
 }
 avp_gpu_sprite_scratch_destroy(&s->host_aaf_sprite_scratch);free(s);free(im.rgb);free(im.alpha);assert(writes>0);
 printf("PASS %llu framebuffer color/thermal pairs, %llu covered writes\n",(unsigned long long)checks,(unsigned long long)writes);return 0;
}
