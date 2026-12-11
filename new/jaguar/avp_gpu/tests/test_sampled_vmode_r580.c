/* Actual production native-width VMODE dispatch, exact off/on comparison. */
#define _DEFAULT_SOURCE 1
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>
#include <time.h>
s16 player_type=PT_PREDATOR;
u8 invis_stat=2;
u16 pred_vision_vmode;
static AvpAvpGpuState state;
static u8 q[131072];
static u32 rng=580;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    state.qconv=q;state.qconv_size=sizeof q;
    for(size_t i=0;i<sizeof q;i++)q[i]=(u8)(rnd()>>24);
    const unsigned dims[][2]={{1,1},{7,9},{159,17},{160,114},{161,29},{319,23},{320,228},{321,17},{853,607},{1920,1080},{2560,1440}};
    unsigned long long checks=0;
    for(unsigned d=0;d<sizeof dims/sizeof dims[0];d++){
        unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h,nb=(n+7)/8;
        u32 *a=malloc(n*4),*b=malloc(n*4),*src=malloc(n*4);
        u16 *words=malloc(n*2),*wc=malloc(n*2);u8 *valid=malloc(nb),*vc=malloc(nb);
        assert(a&&b&&src&&words&&wc&&valid&&vc);
        AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};
        AvpNativeCrySurface sa={a,words,valid,n},sb={b,words,valid,n};
        for(size_t i=0;i<n;i++){src[i]=rnd();words[i]=(u16)(rnd()>>8);}memcpy(wc,words,n*2);
        for(unsigned pat=0;pat<5;pat++){
            for(size_t i=0;i<nb;i++)valid[i]=pat==1?255:pat==2?0:pat==3?(u8)i:(u8)(rnd()>>24);
            memcpy(vc,valid,nb);
            for(unsigned m=2;m<=6;m+=4){
                pred_vision_vmode=(u16)m;
                for(unsigned serial=0;serial<2;serial++){
                    if(serial)setenv("AVP_NATIVE_CRY_SERIAL","1",1);else unsetenv("AVP_NATIVE_CRY_SERIAL");
                    memcpy(a,src,n*4);memcpy(b,src,n*4);
                    state.host_game_micro_optimization=0;r557_surface=pat?&sa:NULL;present_predator_vmode(&state,&fa);
                    state.host_game_micro_optimization=1;r557_surface=pat?&sb:NULL;present_predator_vmode(&state,&fb);
                    r557_surface=NULL;
                    assert(!memcmp(a,b,n*4));assert(!memcmp(words,wc,n*2));assert(!memcmp(valid,vc,nb));checks+=n;
                }
                if(d==10&&!getenv("NO_BENCH")){
                    AvpVmodePass p={0};p.fb=&fa;p.q=q;p.n=sizeof q;p.mode=m;
                    avp_pred_vmode_span_bounds(p.bounds,w,m==6?320:160);avp_pred_vmode_sample_columns(p.sample_columns,w,m);
                    double best[2]={1e9,1e9};
                    for(unsigned opt=0;opt<2;opt++){p.micro=opt;for(unsigned j=0;j<8;j++){
                        memcpy(a,src,n*4);r557_surface=pat?&sa:NULL;
                        double t=now();avp_vmode_rows(&p,0,h);double ms=(now()-t)*1000;r557_surface=NULL;
                        if(j&&ms<best[opt])best[opt]=ms;
                    }}
                    printf("pattern=%u mode=%u baseline=%.3f ms optimized=%.3f ms speedup=%.3fx\n",pat,m,best[0],best[1],best[0]/best[1]);
                }
            }
        }
        free(a);free(b);free(src);free(words);free(wc);free(valid);free(vc);
    }
    AvpRasterPool *pool=pthread_getspecific(avp_raster_pool_key);assert(pool&&pool->worker_count);
    printf("pool workers=%u plus caller\n",pool->worker_count);pthread_setspecific(avp_raster_pool_key,NULL);avp_raster_pool_destroy(pool);
    printf("PASS %llu output pixel comparisons, native word and validity planes unchanged\n",checks);
}
