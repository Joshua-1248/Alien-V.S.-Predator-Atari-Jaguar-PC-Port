/* Exercise actual production native CLUT dispatch with serial and pool modes. */
#define _DEFAULT_SOURCE 1
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>
#include <time.h>
s16 player_type=PT_HUMAN,player_energy=100,player_dead=0,destruct_flag=0,cur_level=1,fade_level=0;
u16 fade_c=0,xtra_c=0;
static AvpAvpGpuState state;
static u8 q[131072];
static u32 rng=413;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    ensure_cry_rgb_table();for(size_t i=0;i<sizeof q;i++)q[i]=(u8)(rnd()>>24);
    state.qconv=q;state.qconv_size=sizeof q;
    const unsigned dims[][2]={{31,17},{320,228},{853,607},{1920,1080},{2560,1440}};
    const u16 inks[]={0,1,0x7121,0x8030,0xffff};
    unsigned long long checks=0;
    for(unsigned d=0;d<5;d++){
        unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h,nb=(n+7)/8;
        u32 *a=malloc(n*4),*b=malloc(n*4),*src=malloc(n*4);
        u16 *wa=malloc(n*2),*wb=malloc(n*2),*ws=malloc(n*2);
        u8 *valid=malloc(nb),*vc=malloc(nb);assert(a&&b&&src&&wa&&wb&&ws&&valid&&vc);
        AvpJaguarFramebuffer fb={w,h,b};AvpNativeCrySurface sa={a,wa,valid,n},sb={b,wb,valid,n};
        for(size_t i=0;i<n;i++){src[i]=rnd()&0xffffffu;ws[i]=(u16)(rnd()>>8);}
        for(unsigned pat=0;pat<5;pat++){
            for(size_t i=0;i<nb;i++)valid[i]=pat==0?255:pat==1?0:pat==2?(u8)i:pat==3?(u8)(rnd()>>24):(i/128)%2?255:0;
            memcpy(vc,valid,nb);
            for(unsigned k=0;k<sizeof inks/sizeof inks[0];k++){
                fade_c=inks[k];
                memcpy(a,src,n*4);memcpy(wa,ws,n*2);
                avp_r577_native_clut(&sa,avp_jaguar_game_clut(fade_c,xtra_c,fade_level),q,k_cry_rgb);
                for(unsigned serial=0;serial<2;serial++){
                    memcpy(b,src,n*4);memcpy(wb,ws,n*2);
                    if(serial)setenv("AVP_NATIVE_CRY_SERIAL","1",1);else unsetenv("AVP_NATIVE_CRY_SERIAL");
                    state.host_game_micro_optimization=1;r557_surface=&sb;
                    apply_game_clut(&state,&fb,0);assert(r557_surface==&sb);r557_surface=NULL;
                    assert(!memcmp(a,b,n*4));assert(!memcmp(wa,wb,n*2));assert(!memcmp(valid,vc,nb));checks+=n;
                }
            }
            if(d==4&&!getenv("NO_BENCH")){
                double best[2]={1e9,1e9};fade_c=0x7121;
                for(unsigned serial=0;serial<2;serial++){
                    if(serial)setenv("AVP_NATIVE_CRY_SERIAL","1",1);else unsetenv("AVP_NATIVE_CRY_SERIAL");
                    for(unsigned j=0;j<7;j++){
                        memcpy(b,src,n*4);memcpy(wb,ws,n*2);r557_surface=&sb;
                        double t=now();apply_game_clut(&state,&fb,0);double ms=(now()-t)*1000;
                        r557_surface=NULL;if(j&&ms<best[serial])best[serial]=ms;
                    }
                }
                printf("pattern=%u serial=%.3f ms pool=%.3f ms speedup=%.3fx\n",pat,best[1],best[0],best[1]/best[0]);
            }
        }
        free(a);free(b);free(src);free(wa);free(wb);free(ws);free(valid);free(vc);
    }
    unsetenv("AVP_NATIVE_CRY_SERIAL");
    AvpRasterPool *pool=pthread_getspecific(avp_raster_pool_key);
    assert(pool&&pool->worker_count);printf("pool workers=%u plus caller\n",pool->worker_count);
    pthread_setspecific(avp_raster_pool_key,NULL);avp_raster_pool_destroy(pool);
    printf("PASS %llu production native RGB/word comparisons, validity unchanged\n",checks);
}
