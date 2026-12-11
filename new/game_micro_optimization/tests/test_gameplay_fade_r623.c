/* Differential test of frozen-frame fade, including high bytes and guards. */
#include "../gameplay_fade_r623.h"
#include "jaguar/cry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
static uint32_t rng=0x7289faba;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static void reference(const uint32_t *src,uint32_t *dst,size_t n,uint16_t mod,const uint8_t *q,size_t qn,int black){
    memcpy(dst,src,n*sizeof(*dst));
    if(black)memset(dst,0,n*sizeof(*dst));
    else if(mod && q && qn>=131072u)for(size_t i=0;i<n;i++)dst[i]=avp_jaguar_rmw_xrgb8888(src[i],mod,q,qn);
}
static void check(int ok){if(!ok){fprintf(stderr,"mismatch\n");exit(1);}}
int main(int argc,char **argv){
    static uint8_t q[131072];for(size_t i=0;i<sizeof q;i++)q[i]=(uint8_t)next();
    const unsigned dims[][2]={{320,228},{1920,1080},{2560,1440},{2561,1441},{3840,2160}};
    const uint16_t mods[]={0,1,0x80,0x00f0,0x8881,0x7f02,0xffff,0x1234};
    unsigned long long compared=0;
    for(unsigned d=0;d<sizeof dims/sizeof*dims;d++){
        unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h;
        uint32_t *s=malloc((n+2)*4),*a=malloc((n+2)*4),*b=malloc((n+2)*4),*saved=malloc((n+2)*4);check(s&&a&&b&&saved);
        for(size_t i=0;i<n+2;i++)s[i]=i%13?next():0;
        memcpy(saved,s,(n+2)*4);
        for(unsigned k=0;k<12;k++){
            uint16_t m=mods[k%8];const uint8_t *table=k==9?NULL:q;size_t qn=k==10?131071u:sizeof q;int black=k==8||k==11;
            a[0]=b[0]=0x12345678;a[n+1]=b[n+1]=0xabcdef12;
            reference(s+1,a+1,n,m,table,qn,black);
            avp_gameplay_fade_parallel_r623(s+1,b+1,w,h,m,table,qn,black);
            check(memcmp(a,b,(n+2)*4)==0);check(memcmp(s,saved,(n+2)*4)==0);compared+=n+2;
        }
        if(argc>1 && d>=1 && d!=3){
            for(unsigned k=0;k<3;k++){
                uint16_t m=k==0?0x00f0:0;int black=k==2;double best[2]={1e9,1e9};
                for(unsigned r=0;r<7;r++)for(unsigned j=0;j<2;j++){
                    unsigned variant=(j+r)&1;double t=ms();
                    if(variant)avp_gameplay_fade_parallel_r623(s+1,b+1,w,h,m,q,sizeof q,black);
                    else reference(s+1,a+1,n,m,q,sizeof q,black);
                    t=ms()-t;if(t<best[variant])best[variant]=t;
                }
                check(memcmp(a+1,b+1,n*4)==0);
                printf("%ux%u %s %.4f %.4f %.3fx\n",w,h,k==0?"modifier":k==1?"copy":"black",best[0],best[1],best[0]/best[1]);
            }
        }
        free(s);free(a);free(b);free(saved);
    }
    printf("PASS %llu exact output/guard words; source snapshots immutable\n",compared);return 0;
}
