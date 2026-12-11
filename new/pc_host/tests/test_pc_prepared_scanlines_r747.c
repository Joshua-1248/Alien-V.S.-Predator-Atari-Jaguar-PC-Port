#define _POSIX_C_SOURCE 200809L
#include "../src/pc_prepared_scanlines_r747.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
static uint32_t seed=0x747abcd1u;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static unsigned long long checks;
static void verify(AvpPcScanlines s,unsigned w,unsigned h,unsigned pad,int all){
    unsigned pitch=w+pad;size_t n=(size_t)pitch*h+8;
    uint32_t *a=malloc(n*4),*b=malloc(n*4),*c=malloc(n*4);
    if(!a||!b||!c)abort();
    for(size_t i=0;i<n;i++)a[i]=rnd();
    memcpy(b,a,n*4);avp_scanline_apply(&s,b+1,pitch,w,h);
    for(int r=0;r<3;r++)for(int m=0;m<2;m++){
        if(!all&&(r!=2||m))continue;
        memcpy(c,a,n*4);avp_pc_prepared_scanlines_r747(&s,c+1,pitch,w,h,r,m);
        if(memcmp(b,c,n*4)){fprintf(stderr,"mismatch style=%u w=%u h=%u renderer=%d micro=%d\n",s.style,w,h,r,m);abort();}
        checks++;
    }
    free(a);free(b);free(c);
}
static void bench(void){
    unsigned w=1920,h=1080;size_t n=(size_t)w*h;uint32_t*a=malloc(n*4),*b=malloc(n*4);if(!a||!b)abort();
    for(size_t i=0;i<n;i++)a[i]=rnd();
    for(unsigned st=0;st<12;st++){
        AvpPcScanlines s={1,st,3,4,55,2};double t[2][5];
        for(unsigned r=0;r<5;r++)for(unsigned k=0;k<2;k++){
            unsigned opt=(r+k)%2;double elapsed=0;
            for(unsigned j=0;j<10;j++){
                memcpy(b,a,n*4);double z=now();
                if(opt)avp_pc_prepared_scanlines_r747(&s,b,w,w,h,2,0);else avp_scanline_apply(&s,b,w,w,h);
                elapsed+=now()-z;
            }
            t[opt][r]=elapsed*100;
        }
        for(unsigned k=0;k<2;k++)for(unsigned i=0;i<5;i++)for(unsigned j=i+1;j<5;j++)if(t[k][j]<t[k][i]){double z=t[k][i];t[k][i]=t[k][j];t[k][j]=z;}
        printf("style=%u baseline_ms=%.3f prepared_ms=%.3f\n",st,t[0][2],t[1][2]);
    }
    free(a);free(b);
}
int main(int argc,char **argv){
    (void)argv;if(argc>1){bench();return 0;}
    for(unsigned st=0;st<12;st++)for(unsigned t=1;t<=16;t++)for(unsigned sp=1;sp<=16;sp++){
        AvpPcScanlines s={1,st,t,sp,1+rnd()%100,rnd()%32};verify(s,65+rnd()%30,65+rnd()%15,rnd()%7,0);
    }
    for(unsigned i=0;i<1000;i++){
        AvpPcScanlines s={rnd()%3,rnd()%15,rnd()%18,rnd()%18,rnd()%103,rnd()%34};verify(s,1+rnd()%125,1+rnd()%100,rnd()%8,1);
    }
    for(unsigned st=0;st<12;st++){
        AvpPcScanlines s={1,st,3,4,55,2};verify(s,608,456,3,1);verify(s,1920,1080,3,1);verify(s,2560,1440,3,0);
    }
    printf("PASS %llu exact full-buffer policy comparisons\n",checks);return 0;
}
