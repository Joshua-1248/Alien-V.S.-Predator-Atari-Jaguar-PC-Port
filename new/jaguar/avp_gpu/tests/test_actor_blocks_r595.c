#define _POSIX_C_SOURCE 200809L
#include "../thermal_vision.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=595;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(u32 *r,u32 *src,size_t n,unsigned p){
    for(size_t k=0;k<n;k++){
        src[k]=rnd();u32 v=rnd();
        if(p==0)r[k]=0;
        else if(p==1)r[k]=v|1u;
        else if(p==2)r[k]=(rnd()>>31)?v:0;
        else if(p==3)r[k]=((k/128u)&1u)?v:0;
        else if(p==4)r[k]=(rnd()>>24)<3u?v:0;
        else r[k]=(k%1024u==0)?(u32)((k/1024u)%256u)<<24|1u:0;
    }
}
int main(void){
    const size_t n=2560u*1440u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*r=malloc(n*4);assert(src&&a&&b&&r);
    unsigned long long checks=0;
    const size_t sizes[]={0,1,255,4095,4096,4097,320u*228u,853u*607u,1920u*1080u,n};
    for(unsigned style=1;style<=3;style++){
        for(size_t k=0;k<65536u;k++){r[k]=(u32)(k%256u)<<24|(u32)(k/256u);src[k]=rnd();}
        memcpy(a,src,65536u*4);memcpy(b,src,65536u*4);
        avp_thermal_composite_full(r,a,65536u,style);avp_thermal_composite_blocks_r595(r,b,65536u,style);
        assert(!memcmp(a,b,65536u*4));checks+=65536u;
        for(unsigned d=0;d<sizeof sizes/sizeof sizes[0];d++)for(unsigned p=0;p<6;p++){
            size_t z=sizes[d];fill(r,src,z,p);memcpy(a,src,z*4);memcpy(b,src,z*4);
            avp_thermal_composite_full(r,a,z,style);avp_thermal_composite_blocks_r595(r,b,z,style);
            assert(!memcmp(a,b,z*4));for(size_t k=0;k<z;k++)if(!r[k])assert(b[k]==src[k]);checks+=z;
        }
    }
    /* Exercise the actual block path at unaligned starts, every eight-lane
     * presence mask, all high-byte values, and a partial final block. */
    for(unsigned style=1;style<=3;style++)for(unsigned pat=0;pat<256;pat++){
        const size_t off=pat%4u,len=4096u+pat%4u,total=off+len+4u;
        memset(r,0,total*4);for(size_t k=0;k<total;k++)src[k]=rnd();
        for(unsigned j=0;j<8u;j++)if(pat&(1u<<j)){
            r[off+8u+j]=((u32)(pat+j)%256u<<24)|1u;
            r[off+len-8u+j]=((u32)(255u-pat+j)%256u<<24)|3u;
        }
        memcpy(a,src,total*4);memcpy(b,src,total*4);
        avp_thermal_composite_lut_r585(r+off,a+off,len,style);
        avp_thermal_composite_blocks_r595(r+off,b+off,len,style);
        assert(!memcmp(a,b,total*4));checks+=len;
    }
    u32 pixel=0xa5123456u,record=0xff012345u;
    avp_thermal_composite_blocks_r595(&record,&pixel,1,0);assert(pixel==0xa5123456u);
    avp_thermal_composite_blocks_r595(&record,&pixel,1,4);assert(pixel==0xa5123456u);
    avp_thermal_composite_blocks_r595(NULL,&pixel,1,1);assert(pixel==0xa5123456u);
    avp_thermal_composite_blocks_r595(&record,NULL,1,1);
    printf("PASS %llu exact pixel comparisons\n",checks);
    if(!getenv("NO_BENCH"))for(unsigned style=1;style<=3;style++)for(unsigned p=0;p<6;p++){
        fill(r,src,n,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<8;j++)for(unsigned k=0;k<2;k++){
            unsigned opt=(j+k)&1u;
            memcpy(a,src,n*4);double t=now();
            if(opt)avp_thermal_composite_blocks_r595(r,a,n,style);
            else avp_thermal_composite_lut_r585(r,a,n,style);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("style=%u pattern=%u R594=%.3f ms R595=%.3f ms speedup=%.3fx\n",style,p,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(r);return 0;
}
