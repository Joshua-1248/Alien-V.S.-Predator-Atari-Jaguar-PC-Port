/* Compare the production filtered floor pass with micro-optimization off/on. */
#include "../software_renderer.c"
#include <assert.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
 ensure_cry_rgb_table();r557_surface=NULL;
 AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);s->host_filter_mask=1u<<AVP_FILTER_GEOMETRY;
 u8 maze[8*16*16]={0};for(unsigned i=0;i<256;i++){maze[8*i+4]=i%3;maze[8*i+5]=(i+1)%3;}
 u16 *cry=malloc(512u*512u*2);u8 *rgbp=malloc(512u*512u*3),*alpha=malloc(512u*512u);assert(cry&&rgbp&&alpha);
 for(unsigned i=0;i<512u*512u;i++){cry[i]=(u16)(i*1777u);uint32_t c=k_cry_rgb[cry[i]];rgbp[3*i]=(u8)(c>>16);rgbp[3*i+1]=(u8)(c>>8);rgbp[3*i+2]=(u8)c;alpha[i]=(u8)(i*31u);}
 AvpGpuRgbImage tex={512,512,rgbp,cry,NULL},rgba={512,512,rgbp,NULL,alpha};
 const unsigned sizes[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
 const double poses[][4]={{-20,8,-1,0},{40,8,1,0},{8,-20,0,-1},{8,40,0,1},{-2,8,1,0},{18,8,-1,0},{8,-2,0,1},{8,18,0,-1},{8,8,.6,.8},{.2,.2,-.6,-.8},{15.8,15.8,.6,.8},{-2,-2,.6,.8},{8,8,-.8,.6}};
 unsigned long long checks=0,changed=0;
 for(unsigned k=0;k<4;k++){
  unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;
  u32 *a=malloc(n*4),*b=malloc(n*4);float *da=malloc(n*4),*db=malloc(n*4);assert(a&&b&&da&&db);
  AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};AvpMaze2Occlusion oa={w,h,da},ob={w,h,db};
  AvpFloorPass p={0};p.state=s;p.maze=maze;p.mw=p.mh=16;p.focal=w*.5;p.flat_tex[0]=&tex;p.flat_tex[1]=&rgba;p.flat_rotation[0]=k%4;p.flat_rotation[1]=(k+1)%4;
  for(unsigned mode=0;mode<3;mode++){
   s->host_filter_mode=mode==0?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST_MIP;s->host_aniso=mode==2?4u:1u;
   for(unsigned j=0;j<sizeof poses/sizeof poses[0];j++){
    p.px=poses[j][0];p.py=poses[j][1];p.fx=poses[j][2];p.fy=poses[j][3];p.rx=-p.fy;p.ry=p.fx;
    for(size_t i=0;i<n;i++){a[i]=b[i]=0x00123456u;da[i]=db[i]=-1.f;}
    for(unsigned band=0;band<4;band++){
     unsigned first=band*(h-16)/3,last=first+16;
     s->host_game_micro_optimization=0;p.fb=&fa;p.clear_depth=&oa;avp_floor_rows(&p,first,last);
     s->host_game_micro_optimization=1;p.fb=&fb;p.clear_depth=&ob;avp_floor_rows(&p,first,last);
    }
    assert(!memcmp(a,b,n*4));assert(!memcmp(da,db,n*4));
    for(size_t i=0;i<n;i++)if(a[i]!=0x00123456u)changed++;
    checks+=n;
   }
  }
  printf("PASS %ux%u\n",w,h);fflush(stdout);
  if(k>=2 && !getenv("NO_BENCH")){
   s->host_filter_mode=AVP_TEXFILTER_BILINEAR;s->host_aniso=1;p.px=-20;p.py=8;p.fx=-1;p.fy=0;p.rx=0;p.ry=-1;p.fb=&fa;p.clear_depth=&oa;
   for(unsigned mode=0;mode<2;mode++){
    s->host_game_micro_optimization=mode;double best=1e9;
    for(unsigned rep=0;rep<3;rep++){
     double t=now();for(unsigned it=0;it<15;it++)avp_floor_rows(&p,0,h);double ms=(now()-t)*1000/15;if(ms<best)best=ms;
    }
    printf("void %ux%u micro=%u %.4f ms floor+depth\n",w,h,mode,best);
   }
  }
  free(a);free(b);free(da);free(db);
 }
 printf("PASS %llu color and %llu depth comparisons; %llu changed pixels\n",checks,checks,changed);
 free(cry);free(rgbp);free(alpha);free(s);return 0;
}
