#define main r557_test_main
#include "test_native_live_r557.c"
#undef main
#include <time.h>
static unsigned rng=0x563;
static unsigned rnd(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
 r557_test_main();
 r563_wall_enabled=1;
 for(unsigned i=0;i<128u*128u;i++)texture[i]=(u16)(rnd()>>16);
 AvpGpuRgbImage tex={128,128,texrgb,texture,NULL};
 const unsigned sizes[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
 for(unsigned k=0;k<4;k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h,nb=(n+7)/8;
  u32 *r1=malloc(n*4),*r2=malloc(n*4);u16 *w1=malloc(n*2),*w2=malloc(n*2);u8 *v1=malloc(nb),*v2=malloc(nb);float *d1=malloc(n*4),*d2=malloc(n*4);
  assert(r1&&r2&&w1&&w2&&v1&&v2&&d1&&d2);
  AvpNativeCrySurface a={r1,w1,v1,n},b={r2,w2,v2,n};AvpJaguarFramebuffer f1={w,h,r1},f2={w,h,r2};AvpMaze2Occlusion o1={0},o2={0};o1.width=o2.width=w;o1.height=o2.height=h;o1.depth=d1;o2.depth=d2;
  for(unsigned phase=0;phase<4;phase++){
   for(size_t i=0;i<n;i++){r1[i]=r2[i]=rnd()&0xffffff;w1[i]=w2[i]=(u16)rnd();d1[i]=d2[i]=phase==0?FLT_MAX:(float)(rnd()%8);}
   for(size_t i=0;i<nb;i++)v1[i]=v2[i]=(u8)rnd();
   for(unsigned x=0;x<w;x++){
    int wh=64+(int)(rnd()%(4*h+128)),base=(int)(rnd()%h)-(int)h/2;
    int lo=base-(int)(rnd()%20),hi=base+wh+(int)(rnd()%20);
    int shift=(int)(rnd()%129)-64,shade=(int)(rnd()%511)-255,tx=(int)(rnd()%128);
    PcRayHit hit={0};hit.clip_lo=(int)(rnd()%h)/4;hit.clip_hi=(int)h-(int)(rnd()%h)/4;
#if defined(__clang__) && !defined(_WIN32)
    hit.fresh_depth=phase==0;
#endif
    float z=1.f+(float)(rnd()%7);
    state.host_game_micro_optimization=0;r557_surface=&a;draw_wall_seg_shift(&state,&f1,&hit,x,lo,hi,base,wh,&tex,tx,shift,shade,&o1,z);
    state.host_game_micro_optimization=1;r557_surface=&b;draw_wall_seg_shift(&state,&f2,&hit,x,lo,hi,base,wh,&tex,tx,shift,shade,&o2,z);
   }
   assert(!memcmp(r1,r2,n*4));assert(!memcmp(w1,w2,n*2));assert(!memcmp(v1,v2,nb));assert(!memcmp(d1,d2,n*4));
  }
  if(w==2560){
   for(unsigned fresh=0;fresh<2;fresh++){
    double t[2]={0};
    for(unsigned trial=0;trial<2;trial++)for(unsigned pass=0;pass<2;pass++){
     unsigned opt=(trial+pass)&1u;state.host_game_micro_optimization=opt;r557_surface=&a;
     for(size_t i=0;i<n;i++)d1[i]=FLT_MAX;
     clock_t start=clock();
     for(unsigned rep=0;rep<4;rep++)for(unsigned x=0;x<w;x++){
      PcRayHit hit={0};hit.clip_hi=(int)h;
#if defined(__clang__) && !defined(_WIN32)
      hit.fresh_depth=fresh;
#endif
      draw_wall_seg_shift(&state,&f1,&hit,x,0,(int)h,-100,(int)h+200,&tex,x%128,0,-35,&o1,(float)(20-rep));
     }
     t[opt]+=(double)(clock()-start)/CLOCKS_PER_SEC;
    }
    printf("wall %s 1440p CPU seconds baseline %.6f candidate %.6f speedup %.3fx\n",fresh?"fresh":"depth-tested",t[0],t[1],t[0]/t[1]);
   }
  }
  printf("PASS production micro-off vs micro-on %ux%u: %zu RGB/CRY/validity/depth comparisons\n",w,h,4*n);
  r557_surface=NULL;free(r1);free(r2);free(w1);free(w2);free(v1);free(v2);free(d1);free(d2);
 }
 return 0;
}
