#include "../rgb_clut_r578.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
static u8 q[131072];static u32 rgb[65536];
static u32 rng=34221;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static void reference(u32 *px,size_t n,AvpDamagePresentationBlend b){
    for(size_t i=0;i<n;i++)px[i]=avp_micro_damage_blend(px[i],b,q,sizeof q,rgb);
}
static double now(void){return (double)clock()/CLOCKS_PER_SEC;}
int main(void){
    const size_t n=2560u*1440u;
    u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4);assert(src&&a&&b);
    for(unsigned i=0;i<65536u;i++)rgb[i]=avp_native_cry_rgb((u16)i);
    unsigned long long checks=0;
    const AvpDamagePresentationBlend blends[]={ {0,0,256},{0,0x7121,256},{0x7121,0,0},{0x7121,0x7121,0},{0x7121,0x7121,128},{0,0x7121,1},{0,0x7121,255},{0x7121,0,128},{0x7121,0x8030,128},{0x0080,0xffff,127},{0x0001,0x8000,255}};
    for(unsigned table=0;table<2;table++){
        for(size_t i=0;i<sizeof q;i++)q[i]=(u8)(rnd()>>24);
        for(size_t i=0;i<n;i++)src[i]=rnd();
        for(unsigned k=0;k<sizeof blends/sizeof blends[0];k++){
            AvpR578Clut p;avp_r578_init(&p,blends[k]);
            memcpy(a,src,n*4);memcpy(b,src,n*4);reference(a,n,blends[k]);
            /* Arbitrary disjoint worker spans, including empty spans. */
            avp_r578_rgb_span(b,0,&p,q,rgb);
            for(size_t i=0;i<n;){size_t z=1u+(rnd()%8192u);if(z>n-i)z=n-i;avp_r578_rgb_span(b+i,z,&p,q,rgb);i+=z;}
            assert(!memcmp(a,b,n*4));checks+=n;
        }
        /* Exhaust all 24-bit RGB inputs, including ties and black. */
        AvpDamagePresentationBlend bb={0x1234,0x8f80,193};AvpR578Clut p;avp_r578_init(&p,bb);
        for(unsigned base=0;base<(1u<<24);){size_t z=(1u<<24)-base;if(z>n)z=n;
            for(size_t i=0;i<z;i++)a[i]=b[i]=(u32)(base+i)|0xa5000000u;
            reference(a,z,bb);avp_r578_rgb_span(b,z,&p,q,rgb);assert(!memcmp(a,b,z*4));checks+=z;base+=(unsigned)z;
        }
    }
    if(!getenv("NO_BENCH"))for(unsigned pattern=0;pattern<2;pattern++){
        for(size_t i=0;i<n;i++)src[i]=pattern?0x805040u:rnd();
        for(unsigned k=0;k<3;k++){
            AvpDamagePresentationBlend bb=k==0?(AvpDamagePresentationBlend){0,0x7121,256}:k==1?(AvpDamagePresentationBlend){0,0x7121,128}:(AvpDamagePresentationBlend){0x1234,0x8f80,193};
            double best[2]={1e9,1e9};
            for(unsigned opt=0;opt<2;opt++)for(unsigned j=0;j<5;j++){
                memcpy(a,src,n*4);double t=now();
                if(opt){AvpR578Clut p;avp_r578_init(&p,bb);avp_r578_rgb_span(a,n,&p,q,rgb);}else reference(a,n,bb);
                double ms=(now()-t)*1000;if(ms<best[opt])best[opt]=ms;
            }
            printf("pattern=%u mode=%u baseline=%.3f ms optimized=%.3f ms speedup=%.3fx\n",pattern,k,best[0],best[1],best[0]/best[1]);
        }
    }
    printf("PASS %llu RGB comparisons\n",checks);free(src);free(a);free(b);
}
