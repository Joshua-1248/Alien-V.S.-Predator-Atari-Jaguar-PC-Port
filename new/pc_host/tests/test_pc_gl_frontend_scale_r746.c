#define _POSIX_C_SOURCE 200809L
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../src/pc_gl_frontend_scale_r746.h"
static uint32_t rngstate=0x579b33ab;
static uint32_t rng(void){rngstate^=rngstate<<13;rngstate^=rngstate>>17;rngstate^=rngstate<<5;return rngstate;}
static void fit(unsigned dw,unsigned dh,unsigned *x,unsigned *y,unsigned *w,unsigned *h){
    *h=dh;*w=(unsigned)(((unsigned long long)dh*320u+120u)/240u);
    if(*w>dw){*w=dw;*h=(unsigned)(((unsigned long long)dw*240u+160u)/320u);}
    *x=(dw-*w)/2u;*y=(dh-*h)/2u;
}
__attribute__((noinline)) static void old(const uint32_t *src,unsigned sw,uint32_t *dst,unsigned dw,unsigned dh){
    unsigned x0,y0,w,h;fit(dw,dh,&x0,&y0,&w,&h);
    memset(dst,0,(size_t)dw*dh*sizeof(*dst));
    for(unsigned y=0;y<h;y++){
        unsigned sy=14u+(unsigned)(((unsigned long long)y*240u)/h);
        const uint32_t *in=src+(size_t)sy*sw;
        uint32_t *out=dst+(size_t)(y0+y)*dw+x0;
        for(unsigned x=0;x<w;x++)out[x]=in[((unsigned long long)x*320u)/w];
    }
}
__attribute__((noinline)) static int newer(const uint32_t *src,unsigned sw,unsigned sh,uint32_t *dst,unsigned dw,unsigned dh){
    unsigned x,y,w,h;fit(dw,dh,&x,&y,&w,&h);return avp_gl_frontend_scale_r746(src,sw,sh,dst,dw,dh,x,y,w,h);
}
static uint64_t words;
static void check(unsigned sw,unsigned sh,unsigned dw,unsigned dh){
    size_t n=(size_t)dw*dh,ns=(size_t)sw*sh;uint32_t *src=malloc((ns+1)*4),*a=malloc((n+2)*4),*b=malloc((n+2)*4);assert(src&&a&&b);
    for(size_t k=0;k<ns;k++)src[k+1]=rng();
    a[0]=b[0]=0x11223344;a[n+1]=b[n+1]=0xaabbccdd;
    memset(a+1,0x77,n*4);memset(b+1,0x99,n*4);
    old(src+1,sw,a+1,dw,dh);assert(newer(src+1,sw,sh,b+1,dw,dh));
    assert(!memcmp(a,b,(n+2)*4));assert(b[0]==0x11223344&&b[n+1]==0xaabbccdd);words+=n+2;free(src);free(a);free(b);
}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(int argc,char **argv){(void)argv;
    if(argc>1){const unsigned sizes[][2]={{608,456},{960,720},{1920,1080},{2560,1440},{3840,2160},{1080,1920}};uint32_t *src=malloc(336u*254u*4);assert(src);for(size_t i=0;i<336u*254u;i++)src[i]=rng();
        for(unsigned k=0;k<sizeof(sizes)/sizeof(*sizes);k++){unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h;uint32_t *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);old(src,336,a,w,h);assert(newer(src,336,254,b,w,h)&&!memcmp(a,b,n*4));double v[2][5];
            for(unsigned r=0;r<5;r++)for(unsigned j=0;j<2;j++){unsigned which=(j+r)%2;double t=now();for(unsigned i=0;i<20;i++){if(which)assert(newer(src,336,254,b,w,h));else old(src,336,a,w,h);}v[which][r]=(now()-t)*1000/20;}
            for(unsigned j=0;j<2;j++)for(unsigned r=0;r<5;r++)for(unsigned s=r+1;s<5;s++)if(v[j][s]<v[j][r]){double t=v[j][s];v[j][s]=v[j][r];v[j][r]=t;}
            printf("%ux%u old %.4f ms new %.4f ms\n",w,h,v[0][2],v[1][2]);free(a);free(b);}
        free(src);return 0;}
    unsigned cases=0;
    for(unsigned w=1;w<=32;w++)for(unsigned h=1;h<=32;h++){unsigned sw=320+rng()%17,sh=254+rng()%5;check(sw,sh,w,h);cases++;}
    for(unsigned i=0;i<1200;i++){unsigned sw=320+rng()%49,sh=254+rng()%17,dw=1+rng()%511,dh=1+rng()%333;check(sw,sh,dw,dh);cases++;}
    const unsigned big[][2]={{320,240},{608,456},{1920,1080},{2560,1440},{3840,2160},{1080,1920},{4096,3072},{4097,1},{1,4097},{500,1999},{1921,1081}};
    for(unsigned i=0;i<sizeof(big)/sizeof(*big);i++){check(352,260,big[i][0],big[i][1]);cases++;}
    uint32_t one=0x12345678;assert(!avp_gl_frontend_scale_r746(&one,319,254,&one,1,1,0,0,1,1));assert(!avp_gl_frontend_scale_r746(&one,320,253,&one,1,1,0,0,1,1));assert(!avp_gl_frontend_scale_r746(NULL,320,254,&one,1,1,0,0,1,1));assert(!avp_gl_frontend_scale_r746(&one,320,254,&one,4097,1,0,0,4097,1));assert(!avp_gl_frontend_scale_r746(&one,320,254,&one,1,1,1,0,1,1));assert(one==0x12345678);
    printf("PASS %u exact frontend cases, %llu compared words, 5 rejection cases\n",cases,(unsigned long long)words);return 0;
}
