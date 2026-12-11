#define _POSIX_C_SOURCE 200809L
#include "amp_range_r521.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>
#include <string.h>
static uint32_t rng=0x72143197u;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint32_t ref(int32_t a,int32_t b){int64_t d=(int64_t)a-b;return (uint32_t)(d<0?-d:d);}
static uint64_t tested;
static void check(int32_t a,int32_t b,uint32_t lim){uint32_t v=ref(a,b);if(avp_amp_distance_r521(a,b)!=v||avp_amp_axis_range_r521(a,b,lim)!=(v<=lim)){fprintf(stderr,"FAIL %d %d %u\n",a,b,lim);exit(1);}tested++;}
typedef struct {int32_t ax,ay,bx,by;uint32_t lim;} Input;
static Input q[65536];
static uint64_t now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
__attribute__((noinline)) static uint64_t oldloop(void){uint64_t n=0;for(unsigned j=0;j<256;j++)for(unsigned i=0;i<65536;i++){Input a=q[i];n+=ref(a.ax,a.bx)<=a.lim&&ref(a.ay,a.by)<=a.lim;}return n;}
__attribute__((noinline)) static uint64_t newloop(void){uint64_t n=0;for(unsigned j=0;j<256;j++)for(unsigned i=0;i<65536;i++){Input a=q[i];n+=avp_amp_axis_range_r521(a.ax,a.bx,a.lim)&&avp_amp_axis_range_r521(a.ay,a.by,a.lim);}return n;}
int main(int argc,char **argv){
    static const int32_t edge[]={INT32_MIN,INT32_MIN+1,-4194304,-65536,-1,0,1,65535,65536,4194303,4194304,INT32_MAX-1,INT32_MAX};
    static const uint16_t pixels[]={0,1,20,30,57,60,65,70,77,80,90,96,128,512,576,640,1152,2304,3456,4608,65535};
    for(unsigned i=0;i<sizeof edge/sizeof*edge;i++)for(unsigned j=0;j<sizeof edge/sizeof*edge;j++)for(unsigned k=0;k<sizeof pixels/sizeof*pixels;k++){check(edge[i],edge[j],(uint32_t)pixels[k]<<9);uint32_t d=ref(edge[i],edge[j]);check(edge[i],edge[j],d);if(d)check(edge[i],edge[j],d-1);if(d<UINT32_MAX)check(edge[i],edge[j],d+1);}
    for(unsigned i=0;i<2000000;i++){int32_t a=(int32_t)next(),b=(int32_t)next();check(a,b,next());check(a,b,(next()&65535u)<<9);uint32_t d=ref(a,b);check(a,b,d);if(d)check(a,b,d-1);}
    for(unsigned i=0;i<1000000;i++){int32_t a=next()&0x3fffff,b=next()&0x3fffff;check(a,b,(next()&0xfffu)<<9);check(a,b,ref(a,b));}
    printf("PASS %llu exact signed-coordinate distance/range comparisons\n",(unsigned long long)tested);
    if(argc>1&&!strcmp(argv[1],"--bench"))for(unsigned workload=0;workload<3;workload++){
        for(unsigned i=0;i<65536;i++){Input *p=q+i;p->ax=next()&0x3fffff;p->ay=next()&0x3fffff;p->bx=next()&0x3fffff;p->by=next()&0x3fffff;p->lim=(uint32_t)pixels[workload==0?16:workload==1?4:next()%21]<<9;if(workload==1){p->bx=p->ax+(int32_t)(next()&0x1ffff)-65536;p->by=p->ay+(int32_t)(next()&0x1ffff)-65536;}}
        for(unsigned r=0;r<7;r++){uint64_t t=now(),s1,s2,t1,t2;if(r&1){s2=newloop();t2=now()-t;t=now();s1=oldloop();t1=now()-t;}else{s1=oldloop();t1=now()-t;t=now();s2=newloop();t2=now()-t;}if(s1!=s2)return 1;printf("workload=%u round=%u old_ns=%llu new_ns=%llu sum=%llu\n",workload,r,(unsigned long long)t1,(unsigned long long)t2,(unsigned long long)s1);}}
    return 0;
}
