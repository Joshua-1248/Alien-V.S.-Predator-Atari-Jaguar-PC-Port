#include "../vision_init_r620.h"
#include "../vision_coverage_parallel_r618.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static unsigned rnd(unsigned x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
static volatile uint64_t sink;
static void consume(uint32_t *s,uint32_t *h,size_t n){uint64_t sum=0;for(size_t i=0;i<n;i+=16)sum+=(uint64_t)s[i]+h[i];sink=sum;}
static void run(uint32_t *s,uint32_t *h,unsigned w,unsigned height,int new_path){
    if(new_path){AvpVisionInitR620 p={s,h,w};avp_vision_init_dispatch_r620(&p,height);}
    else{memset(h,0,(size_t)w*height*4);AvpCoveragePassR618 p={s,NULL,NULL,w,AVP_COV_TAG_R618};avp_coverage_dispatch_r618(&p,height,1);}
}
int main(int argc,char **argv){(void)argv;
    const unsigned dims[][2]={{17,29},{320,228},{1920,1080},{2559,1440},{2560,1440},{2561,1441},{3440,1440},{3840,2160}};
    unsigned long long checks=0;
    for(unsigned d=0;d<sizeof dims/sizeof *dims;d++){
        unsigned w=dims[d][0],height=dims[d][1];size_t n=(size_t)w*height,bytes=(n+2)*4;
        int large=w>=2560&&height>=1440;
        if(argc>1&&!large)continue;
        uint32_t *a=malloc(bytes),*b=malloc(bytes),*ha=malloc(bytes),*hb=malloc(bytes);assert(a&&b&&ha&&hb);
        assert(avp_vision_init_eligible_r620(w,height,1,0,a,ha)==large);
        assert(!avp_vision_init_eligible_r620(w,height,0,0,a,ha));assert(!avp_vision_init_eligible_r620(w,height,1,1,a,ha));
        assert(!avp_vision_init_eligible_r620(w,height,1,0,NULL,ha));assert(!avp_vision_init_eligible_r620(w,height,1,0,a,NULL));
        assert(!avp_vision_init_eligible_r620(UINT_MAX,UINT_MAX,1,0,a,ha));
        for(unsigned pattern=0;pattern<5;pattern++){
            if(argc==1){
                for(size_t i=0;i<n+2;i++){a[i]=b[i]=pattern==0?0:pattern==1?UINT32_MAX:pattern==2?rnd(i+1):pattern==3?rnd(i+1)&0xffffff:rnd(i+1)|0xff000000;ha[i]=hb[i]=rnd(i+423);}
                run(a+1,ha+1,w,height,0);run(b+1,hb+1,w,height,1);
                assert(!memcmp(a,b,bytes)&&!memcmp(ha,hb,bytes));checks+=2*(n+2);
            }else for(unsigned read=0;read<2;read++){
                double best[2]={1e9,1e9};
                for(unsigned k=0;k<9;k++)for(unsigned t=0;t<2;t++){
                    unsigned m=(k+t)&1;memset(a,pattern*51,bytes);memset(ha,0x53,bytes);
                    double start=now();run(a+1,ha+1,w,height,m);if(read)consume(a+1,ha+1,n);double ms=(now()-start)*1000;
                    if(k>=2&&ms<best[m])best[m]=ms;
                }
                printf("%ux%u pattern=%u read=%u R619 %.3f R620 %.3f speedup %.3fx\n",w,height,pattern,read,best[0],best[1],best[0]/best[1]);fflush(stdout);
            }
        }
        free(a);free(b);free(ha);free(hb);
    }
    printf("PASS %llu scene/heat words including guards\n",checks);return 0;
}
