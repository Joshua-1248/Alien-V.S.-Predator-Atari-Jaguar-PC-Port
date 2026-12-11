#define _POSIX_C_SOURCE 200809L
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../include/platform_pc_scale.h"
#include "../../game_micro_optimization/fullscreen_scale_r613.h"
static uint32_t state=0x8a11495bu;
static uint32_t rnd(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static uint64_t words;
static void test(unsigned sw,unsigned sh,unsigned w,unsigned h,unsigned margin){
 unsigned dw=w+margin*2,dh=h+margin*2,stride=sw+3;size_t n=(size_t)dw*dh,ns=(size_t)stride*sh;
 uint32_t *s=malloc((ns+2)*4),*a=malloc((n+2)*4),*b=malloc((n+2)*4);assert(s&&a&&b);
 for(size_t i=0;i<ns+2;i++)s[i]=rnd();
 a[0]=b[0]=0x12345678;a[n+1]=b[n+1]=0x87654321;
 memset(a+1,0,n*4);memset(b+1,0x57,n*4);
 for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)a[1+(size_t)(y+margin)*dw+x+margin]=s[1+(size_t)((uint64_t)y*sh/h)*stride+(uint64_t)x*sw/w];
 AvpFullscreenScaleR613 p;assert(avp_fullscreen_scale_init_r613(&p,s+1,sw,sh,stride,b+1,dw,dh,margin,margin,w,h));
 unsigned cut=dh/3;avp_fullscreen_scale_rows_r613(&p,cut,dh);avp_fullscreen_scale_rows_r613(&p,0,cut);assert(!memcmp(a,b,(n+2)*4));words+=n+2;
 if(!margin){for(unsigned y=0;y<sh;y++)for(unsigned x=0;x<sw;x++)s[1+(size_t)y*sw+x]=s[1+(size_t)y*stride+x];memset(b+1,0x37,n*4);avp_pc_scale_nearest32(s+1,sw,sh,b+1,dw,dh);assert(!memcmp(a,b,(n+2)*4));words+=n+2;}
 free(s);free(a);free(b);
}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
__attribute__((noinline)) static void scale(const uint32_t *s,unsigned sw,unsigned sh,uint32_t *d,unsigned dw,unsigned dh){avp_pc_scale_nearest32(s,sw,sh,d,dw,dh);}
int main(int argc,char **argv){(void)argv;
 if(argc>1){const unsigned sizes[][4]={{320,228,640,456},{320,228,960,720},{320,228,1280,912},{320,228,1920,1080},{320,228,2560,1440},{320,228,1921,1081},{960,720,1920,1080},{1280,720,2560,1440},{1920,1080,3840,2160}};
 for(unsigned k=0;k<sizeof(sizes)/sizeof(*sizes);k++){unsigned sw=sizes[k][0],sh=sizes[k][1],dw=sizes[k][2],dh=sizes[k][3];size_t ns=(size_t)sw*sh,n=(size_t)dw*dh;uint32_t *s=malloc(ns*4),*d=malloc(n*4);assert(s&&d);for(size_t i=0;i<ns;i++)s[i]=rnd();scale(s,sw,sh,d,dw,dh);double v[7];for(unsigned r=0;r<7;r++){double t=now();for(unsigned i=0;i<50;i++)scale(s,sw,sh,d,dw,dh);v[r]=(now()-t)*20.;}for(unsigned r=0;r<7;r++)for(unsigned j=r+1;j<7;j++)if(v[j]<v[r]){double t=v[r];v[r]=v[j];v[j]=t;}printf("%ux%u -> %ux%u %.5f ms %08x\n",sw,sh,dw,dh,v[3],d[n/2]);free(s);free(d);}return 0;}
 unsigned cases=0;const unsigned factors[]={2,3,4,6,8};
 for(unsigned sw=1;sw<=65;sw++)for(unsigned i=0;i<5;i++)for(unsigned h=1;h<=9;h++){test(sw,1+rnd()%13,sw*factors[i],h,0);test(sw,1+rnd()%13,sw*factors[i],h,1+rnd()%5);cases+=2;}
 for(unsigned i=0;i<700;i++){test(1+rnd()%70,1+rnd()%35,1+rnd()%200,1+rnd()%90,i%3);cases++;}
 test(320,228,2560,1440,0);test(320,228,1920,1080,0);test(320,240,1920,1440,320);test(1023,9,4092,12,0);cases+=4;
 printf("PASS %u scale cases, %llu compared words\n",cases,(unsigned long long)words);return 0;}
