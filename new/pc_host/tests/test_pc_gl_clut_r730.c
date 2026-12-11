/* R730: independently authored CLUT differential and timing fixture. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include "../src/pc_gl_world_r704.h"
static uint32_t rng=730u;
static uint32_t next(void){return rng=rng*1664525u+1013904223u;}
static uint8_t q[131072];
static uint32_t lut[65536];
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void scalar(uint32_t *p,size_t n,AvpDamagePresentationBlend b,const uint8_t *table,size_t bytes){
    if(avp_gl_world_clut_active(b)&&table&&bytes>=131072u)
        for(size_t i=0;i<n;i++)p[i]=avp_damage_blend_pixel(p[i],b,table,bytes);
}
static const AvpDamagePresentationBlend effects[]={{0,0x7121,256},{0x7121,0x5035,127},{0x7121,0,127},{0,0x7121,127},{0,0,256},{0,0x7121,0},{0x7121,0,0},{0x7121,0,256},{0x7121,0x7121,0}};
int main(int argc,char **argv){
    const size_t cap=2560u*1440u+3u;
    uint32_t *input=malloc(cap*4),*a=malloc((cap+2)*4),*b=malloc((cap+2)*4);assert(input&&a&&b);
    for(unsigned i=0;i<65536;i++){uint8_t r,g,bl;avp_jaguar_cry16_to_rgb((uint16_t)i,&r,&g,&bl);lut[i]=((uint32_t)r<<16)|((uint32_t)g<<8)|bl;}
    for(unsigned i=0;i<sizeof q;i++)q[i]=(uint8_t)(next()>>24);
    for(size_t i=0;i<cap;i++)input[i]=next();
    if(argc>1&&!strcmp(argv[1],"bench")){
        const size_t ns[]={1920u*1080u,2560u*1440u};
        for(unsigned res=0;res<2;res++)for(unsigned k=0;k<4;k++){
            const size_t n=ns[res];double elapsed[2]={0};
            for(unsigned rep=0;rep<12;rep++){
                for(unsigned turn=0;turn<2;turn++){
                    unsigned mode=(turn+rep)%2u;uint32_t *dst=mode?b:a;
                    memcpy(dst,input,n*4);setenv("AVP_HYBRID_SOURCE_THREADS",mode?"4":"1",1);
                    double t=now();avp_gl_world_clut_reference(dst,n,effects[k],q,sizeof q,lut);elapsed[mode]+=now()-t;
                }
                assert(!memcmp(a,b,n*4));
            }
            printf("%zu pixels effect %u: one %.3f ms four %.3f ms (12 calls each, exact)\n",n,k,elapsed[0]*1000/12,elapsed[1]*1000/12);
        }
    }else{
        const size_t ns[]={0,1,4095,4096,4097,8193,65537,1048575,1048576,1048579,1920u*1080u,2560u*1440u+3u};
        size_t pixels=0,cases=0;
        for(unsigned k=0;k<sizeof effects/sizeof effects[0];k++)for(unsigned j=0;j<sizeof ns/sizeof ns[0];j++){
            size_t n=ns[j];q[next()%sizeof q]^=0xa5;
            memcpy(a+1,input,n*4);scalar(a+1,n,effects[k],q,sizeof q);
            for(unsigned mode=0;mode<3;mode++){
                if(mode==2)unsetenv("AVP_HYBRID_SOURCE_THREADS");else setenv("AVP_HYBRID_SOURCE_THREADS",mode?"4":"1",1);
                b[0]=b[n+1]=0xdeadbeefu;memcpy(b+1,input,n*4);
                avp_gl_world_clut_reference(b+1,n,effects[k],q,sizeof q,lut);
                assert(b[0]==0xdeadbeefu&&b[n+1]==0xdeadbeefu&&!memcmp(a+1,b+1,n*4));pixels+=n;cases++;
            }
        }
        setenv("AVP_HYBRID_SOURCE_THREADS","4",1);
        for(unsigned j=0;j<3;j++){
            size_t n=65537;const uint8_t *table=j==0?NULL:q;size_t bytes=j==1?sizeof q-1:sizeof q;
            memcpy(a,input,n*4);memcpy(b,input,n*4);scalar(a,n,effects[1],table,bytes);
            avp_gl_world_clut_reference(b,n,effects[1],table,bytes,j==2?NULL:lut);assert(!memcmp(a,b,n*4));pixels+=n;cases++;
        }
        /* A writable aliased QCONV table must use the existing serial behavior. */
        const size_t n=65537;memcpy(a,input,n*4);memcpy(b,input,n*4);
        setenv("AVP_HYBRID_SOURCE_THREADS","1",1);avp_gl_world_clut_reference(a,n,effects[1],(uint8_t*)a,131072,lut);
        setenv("AVP_HYBRID_SOURCE_THREADS","4",1);avp_gl_world_clut_reference(b,n,effects[1],(uint8_t*)b,131072,lut);
        assert(!memcmp(a,b,n*4));pixels+=n;cases++;
        printf("PASS %zu cases, %zu exact compared pixels; forced/auto, odd sizes, all endpoints, mutation, invalid tables, scalar fallback, alias\n",cases,pixels);
    }
    free(input);free(a);free(b);return 0;
}
