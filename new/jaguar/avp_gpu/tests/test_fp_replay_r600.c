#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/fp_replay_r600.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t rng=0x600fa77u;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
#if defined(__GNUC__) || defined(__clang__)
#define NOINLINE __attribute__((noinline))
#else
#define NOINLINE
#endif
static NOINLINE void old(uint32_t *dst,const uint32_t *src,size_t w){
    for(size_t x=0;x<w;x++){const uint32_t p=src[x];const unsigned a=p>>24;
        if(a)dst[x]=a==255u?(p&0xffffffu):avp_gpu_hires_alpha_blend(dst[x],p&0xffffffu,a);}
}
static NOINLINE void fast(uint32_t *dst,const uint32_t *src,size_t w){avp_r600_fp_replay(dst,src,w);}
static double sec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    uint64_t count=0;
    for(unsigned n=0;n<=65152;n++)assert(n/255==((n+1+(n>>8))>>8));
    /* Every foreground/background byte pair at each alpha, different channel values. */
    for(unsigned alpha=0;alpha<256;alpha++)for(unsigned f=0;f<256;f++){
        uint32_t a[256],b[256],src[256];
        for(unsigned g=0;g<256;g++){
            a[g]=b[g]=(rnd()&0xff000000u)|(g<<16)|((255-g)<<8)|((g+123)&255);
            src[g]=(alpha<<24)|(f<<16)|((255-f)<<8)|((f+111)&255);}
        old(a,src,256);fast(b,src,256);assert(!memcmp(a,b,sizeof a));count+=256;
    }
    for(unsigned pattern=0;pattern<256;pattern++)for(unsigned w=0;w<=37;w++)for(unsigned off=0;off<4;off++){
        uint32_t a[48],b[48],src[48],orig[48];
        for(unsigned i=0;i<48;i++){unsigned k=(pattern>>(2*(i%4)))&3u;
            unsigned alpha=k==0?0:k==1?255:k==2?1+rnd()%254:rnd()%256;
            src[i]=(rnd()&0xffffffu)|(alpha<<24);a[i]=b[i]=rnd();}
        memcpy(orig,src,sizeof orig);old(a+off,src+(3-off),w);fast(b+off,src+(3-off),w);
        assert(!memcmp(a,b,sizeof a)&&!memcmp(src,orig,sizeof src));count+=w;
    }
    printf("exact pixel comparisons=%llu\n",(unsigned long long)count);
    if(getenv("NO_BENCH"))return 0;
    const size_t w=1024,h=720,n=w*h;
    uint32_t *a=malloc(n*4),*b=malloc(n*4),*src=malloc(n*4);assert(a&&b&&src);
    const char *names[]={"transparent","opaque","partial","random","clustered","sparse","sprite-like"};
    for(unsigned k=0;k<7;k++){
        for(size_t i=0;i<n;i++){
            unsigned r=rnd(),x=i%w,y=i/w,alpha;
            switch(k){case 0:alpha=0;break;case 1:alpha=255;break;case 2:alpha=1+r%254;break;
            case 3:alpha=r%3==0?0:r%3==1?255:1+r%254;break;
            case 4:alpha=(i/64)%3==0?0:(i/64)%3==1?255:1+r%254;break;
            case 5:alpha=r%53==0?1+r%254:0;break;
            default:alpha=x<160||x>900||y<100?0:x<170||x>890||y<110?1+r%254:255;break;}
            src[i]=(rnd()&0xffffffu)|(alpha<<24);a[i]=b[i]=rnd();
        }
        double best[2]={1e9,1e9};
        for(unsigned rep=0;rep<5;rep++)for(unsigned t=0;t<2;t++){
            unsigned j=(t+rep)%2;double start=sec();
            for(unsigned frame=0;frame<30;frame++)for(size_t y=0;y<h;y++)(j?fast:old)((j?b:a)+y*w,src+y*w,w);
            double ms=(sec()-start)*1000/30;if(ms<best[j])best[j]=ms;
        }
        assert(!memcmp(a,b,n*4));printf("%s old %.3f ms new %.3f ms speedup %.2fx\n",names[k],best[0],best[1],best[0]/best[1]);
    }
    free(a);free(b);free(src);return 0;
}
