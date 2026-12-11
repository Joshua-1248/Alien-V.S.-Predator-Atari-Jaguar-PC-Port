#define _POSIX_C_SOURCE 200809L
#include "../fullscreen_scale_r613.h"
#include "../../pc_host/include/platform_pc_scale.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static uint64_t now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
static void reference(const uint32_t *s,unsigned stride,uint32_t *d,unsigned dw,unsigned dh,
    unsigned x,unsigned y,unsigned w,unsigned h,int front){
    if(!front){avp_pc_scale_nearest32(s,320,228,d,dw,dh);return;}
    memset(d,0,(size_t)dw*dh*4u);
    for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++)
        d[(size_t)(y+j)*dw+x+i]=s[(size_t)((uint64_t)j*240u/h)*stride+(uint64_t)i*320u/w];
}
static uint64_t checked;
int main(void){
    const unsigned dims[][2]={{1,1},{319,227},{640,480},{1440,1080},{1920,1080},{1920,1440},{2560,1440},{2561,1441},{3440,1440},{3840,2160},{4096,2160},{4096,1}};
    uint32_t *source=malloc(337u*254u*4u);assert(source);
    for(unsigned i=0;i<337u*254u;i++)source[i]=i*0x9e3779b9u+0xa18d27u;
    assert(!avp_fullscreen_scale_parallel_r613(source,320,228,320,source,0,0,0,0,0,0));
    for(unsigned f=0;f<2;f++)for(unsigned k=0;k<sizeof(dims)/sizeof(*dims);k++){
        const unsigned dw=dims[k][0],dh=dims[k][1],stride=f?337:320,sh=f?240:228;
        unsigned w=dw,h=dh;
        if(f){w=(unsigned)(((uint64_t)h*320u+120u)/240u);if(w>dw){w=dw;h=(unsigned)(((uint64_t)w*240u+160u)/320u);}}
        const unsigned x=(dw-w)/2u,y=(dh-h)/2u;const size_t n=(size_t)dw*dh;
        const uint32_t *s=source+(f?14u*stride:0u);
        uint32_t *a=malloc((n+2u)*4u),*b=malloc((n+2u)*4u);assert(a&&b);
        for(size_t i=0;i<n+2;i++)a[i]=b[i]=0xaabbccddu;
        reference(s,stride,a+1,dw,dh,x,y,w,h,f);
        assert(avp_fullscreen_scale_parallel_r613(s,320,sh,stride,b+1,dw,dh,x,y,w,h));
        assert(!memcmp(a,b,(n+2u)*4u));checked+=n;
        AvpFullscreenScaleR613 pass;assert(avp_fullscreen_scale_init_r613(&pass,s,320,sh,stride,b+1,dw,dh,x,y,w,h));
        memset(b+1,0x56,n*4u);
        for(unsigned j=11;j>0;j--)avp_fullscreen_scale_rows_r613(&pass,(unsigned)((uint64_t)dh*(j-1)/11),(unsigned)((uint64_t)dh*j/11));
        assert(!memcmp(a,b,(n+2u)*4u));checked+=n;
        if(n>=1440u*1080u && !getenv("NO_BENCH")){
            uint64_t best[2]={UINT64_MAX,UINT64_MAX};
            for(unsigned rep=0;rep<10;rep++)for(unsigned t=0;t<2;t++){
                unsigned opt=(t+rep)%2;uint64_t start=now();
                for(unsigned i=0;i<10;i++)if(opt)assert(avp_fullscreen_scale_parallel_r613(s,320,sh,stride,b+1,dw,dh,x,y,w,h));else reference(s,stride,a+1,dw,dh,x,y,w,h,f);
                uint64_t elapsed=now()-start;if(rep>=2&&elapsed<best[opt])best[opt]=elapsed;
            }
            assert(!memcmp(a,b,(n+2u)*4u));
            printf("%s %ux%u R612 %.3f ms R613 %.3f ms ratio %.3fx\n",f?"frontend":"native",dw,dh,best[0]/1e7,best[1]/1e7,(double)best[0]/best[1]);
        }
        free(a);free(b);
    }
    free(source);printf("PASS %llu exact pixels plus guards\n",(unsigned long long)checked);return 0;
}
