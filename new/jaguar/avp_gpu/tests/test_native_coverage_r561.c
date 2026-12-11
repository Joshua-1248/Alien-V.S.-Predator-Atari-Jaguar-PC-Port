#define _POSIX_C_SOURCE 200809L
#include "../native_cry_live_r557.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static void reference(AvpNativeCrySurface *s){
    for(size_t i=0;i<s->count;i++){
        if((s->rgb[i]>>24)<254u)avp_native_cry_set_valid(s,i,0);
        s->rgb[i]&=0xffffffu;
    }
}
static unsigned rng=12345;
static unsigned next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    size_t checks=0;
    u32 a[1056],b[1056];u8 va[133],vb[133];
    for(unsigned k=0;k<20000u;k++){
        size_t n=k%1025u;unsigned offset=k%4u;
        for(size_t j=0;j<1056;j++){u32 r=next();unsigned marker=k%3u==0? (j%13u==0?0u:254u+(r&1u)):k%3u==1?(r>>24):255u;a[j]=b[j]=(r&0xffffffu)|(marker<<24);}
        for(size_t j=0;j<sizeof va;j++)va[j]=vb[j]=(u8)next();
        AvpNativeCrySurface x={a+offset,NULL,va+1,n},y={b+offset,NULL,vb+1,n};reference(&x);avp_r557_resolve_rgb_writes(&y);
        assert(!memcmp(a,b,sizeof a)&&!memcmp(va,vb,sizeof va));checks+=n;
    }
    printf("PASS %zu pixel comparisons, all markers, mixed initial validity, partial bytes and guards\n",checks);
    const size_t n=2560u*1440u, bytes=(n+7u)/8u;
    u32 *p=malloc(n*4u);u8 *v=malloc(bytes);assert(p&&v);AvpNativeCrySurface s={p,NULL,v,n};
    for(unsigned mode=0;mode<3;mode++){
        double sum[2]={0,0};unsigned long digest[2]={0,0};
        for(unsigned k=0;k<16;k++)for(unsigned j=0;j<2;j++){
            unsigned fast=(k+j)&1u;for(size_t i=0;i<n;i++){unsigned m=mode==0?255u:mode==1?(i%97u==0?0u:254u+(i&1u)):(i%3u==0?0u:255u);p[i]=(m<<24)|((unsigned)i&0xffffffu);}memset(v,255,bytes);
            double t=now();if(fast)avp_r557_resolve_rgb_writes(&s);else reference(&s);sum[fast]+=now()-t;
            for(size_t i=0;i<bytes;i++){digest[fast]+=v[i];}digest[fast]+=p[n-1u];
        }
        assert(digest[0]==digest[1]);printf("1440p mode=%u baseline %.3f ms candidate %.3f ms ratio %.3fx\n",mode,sum[0]*1000/16,sum[1]*1000/16,sum[0]/sum[1]);
    }
    free(p);free(v);return 0;
}
