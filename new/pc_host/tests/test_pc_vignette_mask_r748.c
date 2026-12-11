#define _POSIX_C_SOURCE 200809L
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pc/pc_vignette.h"
int old_prepare(AvpPcVignetteMask*,unsigned,unsigned);
void old_destroy(AvpPcVignetteMask*);
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.+t.tv_nsec/1e6;}
static double med(double *a){for(int i=0;i<7;i++)for(int j=i+1;j<7;j++)if(a[j]<a[i]){double v=a[i];a[i]=a[j];a[j]=v;}return a[3];}
static unsigned seed=748;static unsigned rng(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static void verify(AvpPcVignetteMask*a,AvpPcVignetteMask*b,unsigned w,unsigned h){assert(old_prepare(a,w,h)&&avp_pc_vignette_prepare(b,w,h));assert(!memcmp(a->weights,b->weights,(size_t)w*h));}
int main(int argc,char**argv){(void)argv;AvpPcVignetteMask a={0},b={0};unsigned cases=0;unsigned long long bytes=0;
 if(argc>1){const unsigned sizes[][2]={{608,456},{960,720},{1920,1080},{2560,1440},{3840,2160},{7680,4320},{8193,111}};for(unsigned i=0;i<sizeof(sizes)/sizeof(*sizes);i++){unsigned w=sizes[i][0],h=sizes[i][1];verify(&a,&b,w,h);old_destroy(&a);avp_pc_vignette_destroy(&b);double ms[2][7];unsigned loops=w>=7680?4:16;for(int r=0;r<7;r++)for(int j=0;j<2;j++){int v=(r+j)&1;double t=now();for(unsigned k=0;k<loops;k++){if(v){assert(avp_pc_vignette_prepare(&b,w,h));avp_pc_vignette_destroy(&b);}else{assert(old_prepare(&a,w,h));old_destroy(&a);}}ms[v][r]=(now()-t)/loops;}printf("%ux%u old %.4f new %.4f ms\n",w,h,med(ms[0]),med(ms[1]));}return 0;}
 for(unsigned w=1;w<=64;w++)for(unsigned h=1;h<=64;h++){verify(&a,&b,w,h);cases++;bytes+=(size_t)w*h;}
 for(unsigned k=0;k<1200;k++){unsigned w=1+rng()%1200,h=1+rng()%800;verify(&a,&b,w,h);cases++;bytes+=(size_t)w*h;}
 const unsigned big[][2]={{608,456},{960,720},{1920,1080},{2560,1440},{3840,2160},{7680,4320},{8191,7},{8192,19},{8193,111},{16385,4},{1,16385},{8193,1},{8192,1},{8191,1},{1921,1081}};
 for(unsigned i=0;i<sizeof(big)/sizeof(*big);i++){unsigned w=big[i][0],h=big[i][1];verify(&a,&b,w,h);cases++;bytes+=(size_t)w*h;}
 assert(!avp_pc_vignette_prepare(NULL,1,1));assert(!avp_pc_vignette_prepare(&b,0,1));assert(!avp_pc_vignette_prepare(&b,1,0));assert(b.width==1921&&b.height==1081);old_destroy(&a);avp_pc_vignette_destroy(&b);printf("PASS %u mask comparisons, %llu bytes, 3 invalid inputs\n",cases,bytes);return 0;}
