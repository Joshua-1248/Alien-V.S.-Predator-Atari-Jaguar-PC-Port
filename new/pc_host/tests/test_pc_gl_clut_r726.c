/* R726: independently authored differential test of the live GL CLUT helper.
 * Reference is the original scalar Jaguar-derived color conversion. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include "../src/pc_gl_world_r704.h"
static uint32_t rng=726u;
static uint32_t next(void){return rng=rng*1664525u+1013904223u;}
static uint8_t q[131072];
static uint32_t lut[65536];
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void baseline(uint32_t *p,size_t n,AvpDamagePresentationBlend b,const uint8_t *qconv,size_t bytes){
    if(avp_gl_world_clut_active(b)&&qconv&&bytes>=131072u)
        for(size_t i=0;i<n;i++)p[i]=avp_damage_blend_pixel(p[i],b,qconv,bytes);
}
int main(void){
    const size_t n=1920u*1080u;
    uint32_t *input=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4);assert(input&&a&&b);
    for(unsigned i=0;i<65536;i++){uint8_t r,g,bl;avp_jaguar_cry16_to_rgb((uint16_t)i,&r,&g,&bl);lut[i]=((uint32_t)r<<16)|((uint32_t)g<<8)|bl;}
    for(unsigned i=0;i<sizeof q;i++)q[i]=(uint8_t)(next()>>24);
    size_t checked=0;
    for(unsigned round=0;round<4096;round++){
        const size_t count=1u+(next()%8192u);
        AvpDamagePresentationBlend effect={(uint16_t)(next()>>16),(uint16_t)(next()>>16),next()%257u};
        if(round%7==0)effect.previous=0;
        if(round%11==0)effect.current=0;
        if(round%13==0)effect.previous=effect.current;
        if(round%17==0)effect.weight=0;
        if(round%19==0)effect.weight=256;
        if(round%23==0)q[next()%sizeof q]^=0xa5;
        for(size_t i=0;i<count;i++)a[i]=b[i]=next();
        const uint8_t *table=round%29==0?NULL:q;
        size_t bytes=round%31==0?sizeof q-1:sizeof q;
        baseline(a,count,effect,table,bytes);
        avp_gl_world_clut_reference(b,count,effect,table,bytes,round%37==0?NULL:lut);
        assert(!memcmp(a,b,count*4));checked+=count;
    }
    const AvpDamagePresentationBlend effects[]={{0,0x7121,256},{0x7121,0x5035,127},{0x7121,0,127},{0,0,256}};
    for(unsigned k=0;k<sizeof effects/sizeof effects[0];k++){
        for(unsigned i=0;i<65536;i++)a[i]=b[i]=lut[i]|0xa5000000u;
        baseline(a,65536,effects[k],q,sizeof q);avp_gl_world_clut_reference(b,65536,effects[k],q,sizeof q,lut);
        assert(!memcmp(a,b,65536*4));checked+=65536;
    }
    printf("PASS %zu exact differential pixels (random RGB, all CRY colors, QCONV mutation, scalar fallback, invalid table)\n",checked);
    for(size_t i=0;i<n;i++)input[i]=lut[next()>>16];
    for(unsigned k=0;k<3;k++){
        double old=0,fast=0;
        for(unsigned rep=0;rep<8;rep++){
            memcpy(a,input,n*4);memcpy(b,input,n*4);
            double t=now();baseline(a,n,effects[k],q,sizeof q);old+=now()-t;
            t=now();avp_gl_world_clut_reference(b,n,effects[k],q,sizeof q,lut);fast+=now()-t;
            assert(!memcmp(a,b,n*4));
        }
        printf("1080p CLUT case %u: old %.3f ms, new %.3f ms (8 calls, exact)\n",k,old*125,fast*125);
    }
    free(input);free(a);free(b);return 0;
}
