#include "../native_cry_clut_r577.h"
#include "../native_cry_live_r557.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static u32 rng=8371;
static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static u8 q[131072];static u32 table[65536];
static void reference(AvpNativeCrySurface *s,u16 ink){
    for(size_t i=0;i<s->count;i++){
        if(avp_native_cry_valid(s,i))avp_r557_blend(s,i,ink,table);
        else if(ink)s->rgb[i]=avp_micro_cry_rmw(s->rgb[i],ink,q,sizeof q,table);
    }
}
static double now(void){return (double)clock()/CLOCKS_PER_SEC;}
int main(void){
    for(size_t i=0;i<sizeof q;i++)q[i]=(u8)(rnd()>>24);
    for(unsigned i=0;i<65536u;i++)table[i]=avp_native_cry_rgb((u16)i);
    unsigned long long maps=0,pixels=0;
    /* Every modifier, independently exhaust both component dimensions. */
    for(unsigned ink=0;ink<65536u;ink++){
        AvpR577Clut m;avp_r577_clut_init(&m,(u16)ink);
        for(unsigned j=0;j<256u;j++){
            const u16 a=(u16)((j<<8)|((ink+j)&255u)),b=(u16)(((ink+j)&255u)<<8|j);
            assert(avp_r577_clut_word(&m,a)==avp_jaguar_rmw_blend_cry(a,(u16)ink));
            assert(avp_r577_clut_word(&m,b)==avp_jaguar_rmw_blend_cry(b,(u16)ink));maps+=2;
        }
    }
    const size_t sizes[]={1,7,8,9,4097,320u*228u,853u*607u,2560u*1440u};
    const u16 inks[]={0,1,0x0080,0x8000,0x7f7f,0xffff,0x7121,0x5035};
    for(unsigned k=0;k<sizeof sizes/sizeof sizes[0];k++){
        size_t n=sizes[k],nb=avp_native_cry_valid_bytes(n);
        u32 *a=malloc(n*4),*b=malloc(n*4),*src=malloc(n*4);
        u16 *wa=malloc(n*2),*wb=malloc(n*2),*ws=malloc(n*2);
        u8 *valid=malloc(nb),*vc=malloc(nb);assert(a&&b&&src&&wa&&wb&&ws&&valid&&vc);
        for(size_t i=0;i<n;i++){src[i]=rnd();ws[i]=(u16)(rnd()>>8);}
        AvpNativeCrySurface sa={a,wa,valid,n},sb={b,wb,valid,n};
        for(unsigned pat=0;pat<5;pat++){
            for(size_t i=0;i<nb;i++)valid[i]=pat==0?255:pat==1?0:pat==2?(u8)i:pat==3?(u8)(rnd()>>24):(i/128)%2?255:0;
            memcpy(vc,valid,nb);
            for(unsigned m=0;m<sizeof inks/sizeof inks[0];m++){
                memcpy(a,src,n*4);memcpy(b,src,n*4);memcpy(wa,ws,n*2);memcpy(wb,ws,n*2);
                reference(&sa,inks[m]);avp_r577_native_clut(&sb,inks[m],q,table);
                assert(!memcmp(a,b,n*4));assert(!memcmp(wa,wb,n*2));assert(!memcmp(valid,vc,nb));pixels+=n;
            }
            if(k==7&&!getenv("NO_BENCH")){
                double best[2]={1e9,1e9};
                for(unsigned opt=0;opt<2;opt++)for(unsigned j=0;j<5;j++){
                    memcpy(a,src,n*4);memcpy(wa,ws,n*2);double t=now();
                    if(opt)avp_r577_native_clut(&sa,0x7121,q,table);else reference(&sa,0x7121);
                    double ms=(now()-t)*1000;if(ms<best[opt])best[opt]=ms;
                }
                printf("pattern=%u baseline=%.3f ms optimized=%.3f ms speedup=%.3fx\n",pat,best[0],best[1],best[0]/best[1]);
            }
        }
        free(a);free(b);free(src);free(wa);free(wb);free(ws);free(valid);free(vc);
    }
    printf("PASS %llu split-map comparisons; %llu RGB/native word comparisons; validity unchanged\n",maps,pixels);
}
