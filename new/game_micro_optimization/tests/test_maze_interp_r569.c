#define _POSIX_C_SOURCE 200809L
#include "../maze_interp_fast.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#define N 32768u
static uint32_t rng=0x73481u;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint8_t a[N+16],b[N+16],d[N+16],ref[N+16];
static void reference(uint8_t *dst,const uint8_t *cur,const uint8_t *prev,size_t bytes,double alpha){
    memcpy(dst,cur,bytes);
    for(size_t o=0;o+8u<=bytes;o+=8u)for(unsigned k=6;k<8;k++){
        double q=(double)prev[o+k]+((double)cur[o+k]-(double)prev[o+k])*alpha;
        if(q<0)q=0;
        if(q>255)q=255;
        dst[o+k]=(uint8_t)(q+0.5);
    }
}
__attribute__((noinline)) static const uint8_t *old_view(uint8_t *dst,const uint8_t *cur,const uint8_t *prev,size_t bytes,double alpha){
#ifdef __clang__
    memcpy(dst,cur,bytes);
    for(size_t o=0;o+8u<=bytes;o+=8u){uint16_t x,y;memcpy(&x,cur+o+6,2);memcpy(&y,prev+o+6,2);if(x==y)continue;
        for(unsigned k=6;k<8;k++){double q=(double)prev[o+k]+((double)cur[o+k]-(double)prev[o+k])*alpha;if(q<0)q=0;
        if(q>255)q=255;
        dst[o+k]=(uint8_t)(q+0.5);}
    }
#else
    reference(dst,cur,prev,bytes,alpha);
#endif
    return dst;
}
__attribute__((noinline)) static const uint8_t *new_view(uint8_t *dst,const uint8_t *cur,const uint8_t *prev,size_t bytes,double alpha){return avp_micro_maze_view(dst,cur,prev,bytes,alpha);}
static void fixture(size_t n,unsigned mode){
    for(size_t i=0;i<n;i++)a[i]=(uint8_t)next();
    memcpy(b,a,n);
    if(mode==1 && n>=8)b[(next()%(n/8))*8+6]^=0xff;
    if(mode==2)for(size_t o=0;o+8<=n;o+=8)if((next()&127u)==0)b[o+7]^=0xff;
    if(mode==3)for(size_t o=0;o+8<=n;o+=8)b[o+6]^=0xff;
    if(mode==4)for(size_t o=0;o+8<=n;o+=8)b[o]^=0xff;
    if(mode==5)for(size_t i=0;i<n;i++)b[i]=(uint8_t)next();
}
static volatile uint64_t checksum;
static double sec(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
typedef const uint8_t *(*view_fn)(uint8_t*,const uint8_t*,const uint8_t*,size_t,double);
static double bench(view_fn f,unsigned rounds){double t=sec();for(unsigned i=0;i<rounds;i++){const uint8_t *p=f(d,a,b,N,(double)(i%1000)/1000.0);checksum+=p[(i*113u)%N];}return (sec()-t)*1e9/rounds;}
int main(int argc,char **argv){(void)argv;size_t total=0;unsigned direct=0;
    for(unsigned i=0;i<6000;i++){
        size_t n=i%13==0?N:next()%(N+1);unsigned mode=i%6;
        double alpha=(double)(next()%65537)/65536.0;
        if(i%11==0)alpha=0;
        if(i%17==0)alpha=1;
        if(i%23==0)alpha=-0.5;
        if(i%29==0)alpha=1.5;
        fixture(n,mode);memset(d,0xd3,sizeof d);reference(ref,a,b,n,alpha);
        const uint8_t *p=new_view(d,a,b,n,alpha);
        assert(!memcmp(p,ref,n));if(p==a){direct++;for(size_t j=0;j<sizeof d;j++)assert(d[j]==0xd3);}else {assert(p==d);for(size_t j=n;j<sizeof d;j++)assert(d[j]==0xd3);}
        assert(!memcmp(old_view(d,a,b,n,alpha),ref,n));total+=n;
    }
    printf("PASS %zu byte comparisons, %u direct views, 6000 fixtures\n",total,direct);
    if(argc>1)return 0;
    for(unsigned mode=0;mode<6;mode++){fixture(N,mode);double best_old=1e20,best_new=1e20;for(unsigned j=0;j<3;j++){double x=bench(old_view,15000),y=bench(new_view,15000);if(x<best_old)best_old=x;if(y<best_new)best_new=y;}printf("mode %u old %.1f ns new %.1f ns speedup %.3fx\n",mode,best_old,best_new,best_old/best_new);}
}
