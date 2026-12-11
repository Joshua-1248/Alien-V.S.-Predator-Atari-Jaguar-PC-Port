#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "amp.h"
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} }while(0)
static AvpAmp banks[2][AVP_NUM_AMPS], initial[2][AVP_NUM_AMPS], expected[2][AVP_NUM_AMPS];
AvpAmp *amp_data;
static unsigned host_amp_capacity,host_enemies_frozen,entime,actions;
static u16 cur_amp_no;
static uint64_t hash;
static uint32_t rng=0x31415926;
static uint32_t random32(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static int hostile_amp_type(const AvpAmp*a){return a->creature<6;}
/* Retail actor group: amp_dispatch_r520.inc takes its non-April path. */
int avp_prototype_actor_group_r884(void){return 0;}
static void noop(AvpAmp*a){hash+=cur_amp_no+(u16)a->oldenergy;}
static void mutate(AvpAmp*a){
    const unsigned slot=cur_amp_no-1u;
    hash=hash*UINT64_C(1099511628211)+slot+(u16)a->oldenergy;
    a->energy=(s16)(a->energy+1);
    if(!actions)return;
    if(slot+1<AVP_NUM_AMPS){AvpAmp*b=amp_data+slot+1;
       switch((unsigned)a->timer%4){case 0:b->mode=mutate;b->host_static=0;break;case 1:b->mode=NULL;break;case 2:b->host_static=1;break;default:b->mode=noop;b->host_static=0;break;}}
    if(a->timer==17 && slot>0)amp_data[slot-1].mode=mutate;
    if(a->timer==18)host_amp_capacity=slot+1;
    if(a->timer==19)host_amp_capacity=AVP_NUM_AMPS;
    if(a->timer==20)amp_data=banks[1];
    if(a->timer==21)cur_amp_no=31;
    if(a->timer==22)host_enemies_frozen^=1;
    if(a->timer==23)entime^=1;
}
static __attribute__((noinline)) void original(void){
    for(unsigned i=0;i<host_amp_capacity;i++){
        AvpAmp *a=&amp_data[i];cur_amp_no=(u16)(i+1u);
        if(a->host_static || !a->mode)continue;
        if(host_enemies_frozen && hostile_amp_type(a))continue;
        if(entime!=0)a->oldenergy=a->energy;
        AvpAmpModeFn fn=a->mode;fn(a);
    }
}
static __attribute__((noinline)) void candidate(void){
#include "../amp_dispatch_r520.inc"
}
static void reset(unsigned cap,unsigned frozen,unsigned phase){
    memcpy(banks,initial,sizeof banks);amp_data=banks[0];host_amp_capacity=cap;host_enemies_frozen=frozen;entime=phase;cur_amp_no=42;hash=1;
}
static uint64_t now(void){struct timespec t;CHECK(clock_gettime(CLOCK_MONOTONIC,&t)==0);return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;}
int main(int argc,char**argv){
    (void)argv;
    unsigned tests=0;actions=1;
    for(unsigned trial=0;trial<16000;trial++){
        memset(initial,0,sizeof initial);
        unsigned cap=trial%4==0?0:trial%4==1?300:trial%4==2?AVP_NUM_AMPS:random32()%(AVP_NUM_AMPS+1);
        unsigned density=trial%101,frozen=trial%2,phase=trial%8;
        for(unsigned b=0;b<2;b++)for(unsigned i=0;i<AVP_NUM_AMPS;i++){
            AvpAmp*a=&initial[b][i];a->mode=random32()%100<density?mutate:NULL;a->host_static=(u8)(random32()%7==0);a->creature=(u16)(random32()%40);a->energy=(s16)(random32()%1000);a->timer=(s32)(random32()%31);
        }
        reset(cap,frozen,phase);original();memcpy(expected,banks,sizeof banks);unsigned expected_cap=host_amp_capacity,expected_bank=amp_data==banks[1],expected_frozen=host_enemies_frozen,expected_phase=entime;u16 expected_cur=cur_amp_no;uint64_t expected_hash=hash;
        reset(cap,frozen,phase);candidate();CHECK(memcmp(expected,banks,sizeof banks)==0);CHECK(expected_cap==host_amp_capacity&&expected_bank==(unsigned)(amp_data==banks[1])&&expected_cur==cur_amp_no&&expected_frozen==host_enemies_frozen&&expected_phase==entime&&expected_hash==hash);tests++;
    }
    printf("PASS %u dynamic dispatch fixtures (entire actor arrays, order hash, capacity, rebind, freeze, phase, final slot)\n",tests);
    if(argc<2)return 0;
    actions=0;
    for(unsigned cap=300;cap<=AVP_NUM_AMPS;cap=cap==300?AVP_NUM_AMPS:AVP_NUM_AMPS+1){
      for(unsigned density=0;density<=100;density+=20){
        memset(initial,0,sizeof initial);
        for(unsigned i=0;i<cap;i++) {initial[0][i].mode=random32()%100<density?noop:NULL;initial[0][i].host_static=(u8)(random32()%8==0);initial[0][i].energy=(s16)i;}
        for(unsigned r=0;r<5;r++){
            double elapsed[2];uint64_t sums[2];
            for(unsigned j=0;j<2;j++){unsigned k=(j+r)%2;reset(cap,0,1);uint64_t t=now();for(unsigned i=0;i<40000;i++){if(k)candidate();else original();}elapsed[k]=(double)(now()-t)/40000;sums[k]=hash;}
            CHECK(sums[0]==sums[1]);printf("BENCH cap=%u density=%u round=%u original_ns=%.2f candidate_ns=%.2f checksum=%llu\n",cap,density,r,elapsed[0],elapsed[1],(unsigned long long)sums[0]);
        }
      }
    }
}
