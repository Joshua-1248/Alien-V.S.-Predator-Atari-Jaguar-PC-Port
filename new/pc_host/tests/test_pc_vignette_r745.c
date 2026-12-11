#define _POSIX_C_SOURCE 200809L
#include "pc/pc_vignette.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t seed=0x745dba1u;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static uint8_t weight(unsigned x,unsigned y,unsigned w,unsigned h){
 uint64_t ax=2ull*x+1,ay=2ull*y+1;
 uint32_t dx=(uint32_t)((ax>w?ax-w:w-ax)*1024/w),dy=(uint32_t)((ay>h?ay-h:h-ay)*1024/h);
 unsigned r=dx*dx+dy*dy,t=r>=2100000u?255u:r>400000u?(unsigned)((uint64_t)(r-400000u)*255u/1700000u):0u;
 return (uint8_t)((t*t*(765u-2u*t)+32512u)/65025u);
}
static uint32_t pixel(uint32_t p,unsigned m,unsigned s){unsigned a=(m*s+50)/100,b=256-a;if(!a)return p;return (((p>>16&255)*b>>8)<<16)|(((p>>8&255)*b>>8)<<8)|((p&255)*b>>8);}
static unsigned cases;static uint64_t words;
static void shape(AvpPcVignetteMask *m,unsigned w,unsigned h,unsigned count){
 assert(avp_pc_vignette_prepare(m,w,h));
 for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)assert(m->weights[(size_t)y*w+x]==weight(x,y,w,h));
 unsigned pitch=w+9,fh=h+4;size_t n=(size_t)pitch*fh;uint32_t *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
 for(unsigned k=0;k<count;k++){
  unsigned s=count==100?k+1:1+rnd()%100;
  for(size_t i=0;i<n;i++)a[i]=b[i]=rnd();
  for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){size_t at=(size_t)(y+2)*pitch+x+3;a[at]=pixel(a[at],m->weights[(size_t)y*w+x],s);}
  avp_pc_vignette_apply_micro(m,b,pitch,pitch,fh,3,2,w,h,s,k&1);
  assert(!memcmp(a,b,n*4));assert(m->span_valid&&m->span_strength==s);
  for(unsigned y=0;y<h;y++){unsigned l=0,r=0;const uint8_t *row=m->weights+(size_t)y*w;while(l<w&&(row[l]*s+50)/100)l++;while(r<w-l&&(row[w-1-r]*s+50)/100)r++;assert(m->left_count[y]==l&&m->right_count[y]==r);}
  cases++;words+=n;
 }
 free(a);free(b);
}
#ifdef R745_BENCH
int old_prepare(AvpPcVignetteMask*,unsigned,unsigned);
void old_destroy(AvpPcVignetteMask*);
void old_apply_micro(AvpPcVignetteMask*,uint32_t*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,int);
static double now(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec*1000.0+ts.tv_nsec/1e6;}
static double med(double *a){for(unsigned i=0;i<5;i++)for(unsigned j=i+1;j<5;j++)if(a[j]<a[i]){double t=a[i];a[i]=a[j];a[j]=t;}return a[2];}
static void bench(unsigned w,unsigned h){
 size_t n=(size_t)w*h;uint32_t *p=malloc(n*4);assert(p);for(size_t i=0;i<n;i++)p[i]=rnd();
 double prep[2][5],strength[2][5],frame[2][5];
 for(unsigned i=0;i<5;i++)for(unsigned j=0;j<2;j++){
  unsigned v=(i+j)%2;AvpPcVignetteMask m={0};int(*prepare)(AvpPcVignetteMask*,unsigned,unsigned)=v?avp_pc_vignette_prepare:old_prepare;void(*destroy)(AvpPcVignetteMask*)=v?avp_pc_vignette_destroy:old_destroy;
  void(*apply)(AvpPcVignetteMask*,uint32_t*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,int)=v?avp_pc_vignette_apply_micro:old_apply_micro;
  double t=now();for(unsigned k=0;k<8;k++){assert(prepare(&m,w,h));destroy(&m);}prep[v][i]=(now()-t)/8;
  assert(prepare(&m,w,h));t=now();for(unsigned k=0;k<40;k++)apply(&m,p,w,w,h,0,0,w,h,50+k%2,1);strength[v][i]=(now()-t)/40;
  apply(&m,p,w,w,h,0,0,w,h,55,v);t=now();for(unsigned k=0;k<60;k++)apply(&m,p,w,w,h,0,0,w,h,55,v);frame[v][i]=(now()-t)/60;destroy(&m);
 }
 printf("%ux%u mask %.4f %.4f strength+SIMD %.4f %.4f frame scalar->SIMD %.4f %.4f ms\n",w,h,med(prep[0]),med(prep[1]),med(strength[0]),med(strength[1]),med(frame[0]),med(frame[1]));free(p);
}
#endif
int main(int argc,char **argv){
#ifdef R745_BENCH
 if(argc>1){bench(608,456);bench(1920,1080);bench(2560,1440);return 0;}
#endif
 (void)argc;(void)argv;AvpPcVignetteMask m={0};
 for(unsigned w=1;w<=24;w++)for(unsigned h=1;h<=23;h++)shape(&m,w,h,100);
 for(unsigned k=0;k<300;k++){unsigned w=1+rnd()%257,h=1+rnd()%199;shape(&m,w,h,3);}
 shape(&m,640,361,10);shape(&m,1921,1081,5);shape(&m,2560,1440,3);shape(&m,3840,2160,2);
 avp_pc_vignette_destroy(&m);printf("PASS %u cases, %llu full-buffer word comparisons\n",cases,(unsigned long long)words);return 0;
}
