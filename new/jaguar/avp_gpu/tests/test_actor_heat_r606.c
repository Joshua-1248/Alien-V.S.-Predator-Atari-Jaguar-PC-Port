#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/actor_heat_r606.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static u32 rng=606u;
static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static unsigned old(const AvpAmp *a,double d,unsigned st,u32 c){return st==1||st==3?avp_thermal_heat_intensity(a,d,c):avp_thermal_intensity(a,d,c);}
static double sec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile unsigned sink;
int main(void){
    const unsigned species[]={AC_HUMAN,AC_PREDATOR,AC_AQUEEN,AC_ALIEN,AC_ACRAWL,AC_FACEHUG,AC_EGG,AC_COCOON,AC_SPARK1};
    const double ds[]={-1,0,1,3.49999999,3.5,3.50000001,4,10,32,128,1000,INFINITY,-INFINITY,NAN};
    unsigned long long count=0;
    for(unsigned j=0;j<sizeof species/sizeof *species;j++)for(unsigned st=0;st<4;st++)for(unsigned d=0;d<sizeof ds/sizeof *ds;d++)for(unsigned mode=0;mode<3;mode++){
        AvpAmp a={0};a.creature=species[j];a.animseq=mode==1?AS_HIDDEN:AS_STAND;a.flags=mode==2?(1u<<AMP_DEAD):0;
        AvpActorHeatR606 p=avp_actor_heat_prepare_r606(&a,ds[d],st);
        for(unsigned i=0;i<4096;i++){u32 c=rnd();assert(old(&a,ds[d],st,c)==avp_actor_heat_sample_r606(p,c));count++;}
    }
    AvpAmp a={0};a.creature=AC_ALIEN;a.animseq=AS_STAND;
    for(unsigned st=1;st<=2;st++){
        AvpActorHeatR606 p=avp_actor_heat_prepare_r606(&a,7.3,st);
        for(u32 c=0;c<0x1000000u;c++){assert(old(&a,7.3,st,c)==avp_actor_heat_sample_r606(p,c));count++;}
        if(!getenv("NO_BENCH")){
            double best[2]={1e9,1e9};
            for(unsigned t=0;t<6;t++){unsigned fast=t%2,acc=0;double start=sec();
                for(unsigned i=0;i<1048576;i++){u32 c=(i*2654435761u)&0xffffffu;acc+=fast?avp_actor_heat_sample_r606(p,c):old(&a,7.3,st,c);}
                sink=acc;double ms=(sec()-start)*1000.;if(ms<best[fast])best[fast]=ms;
            }
            printf("style %u old %.3f ms new %.3f ms speedup %.3fx\n",st,best[0],best[1],best[0]/best[1]);
        }
    }
    printf("PASS %llu exact intensity comparisons\n",count);
}
