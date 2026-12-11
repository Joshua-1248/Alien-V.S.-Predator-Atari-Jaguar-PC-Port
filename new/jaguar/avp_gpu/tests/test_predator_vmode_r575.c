/* Exhaustive RGB-domain comparison through production VMODE rows, plus
 * normal parallel dispatch and native-word fallback regression. */
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>
#include <time.h>
s16 player_type=PT_PREDATOR;
u8 invis_stat=2;
u16 pred_vision_vmode;
static u32 rng=12345;
static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){return (double)clock()/CLOCKS_PER_SEC;}
int main(void){
    static u8 q[131072];
    const size_t n=4096u*4096u;
    u32 *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
    AvpJaguarFramebuffer fa={0},fb={0};fa.width=fb.width=4096;fa.height=fb.height=4096;fa.pixels=a;fb.pixels=b;
    AvpAvpGpuState state={0};state.qconv=q;state.qconv_size=sizeof q;state.host_hud_full_resolution=1;
    uint64_t checks=0;
    for(unsigned table=0;table<2;table++){
        for(size_t i=0;i<sizeof q;i++)q[i]=table?(u8)(rnd()>>24):(u8)(i^(i>>8));
        for(unsigned m=2;m<=6;m+=4){
            pred_vision_vmode=(u16)m;
            for(size_t i=0;i<n;i++)a[i]=b[i]=(u32)i|((u32)(i&255u)<<24);
            state.host_game_micro_optimization=0;present_predator_vmode(&state,&fa);
            state.host_game_micro_optimization=1;present_predator_vmode(&state,&fb);
            assert(!memcmp(a,b,n*4));checks+=n;
        }
    }
    /* Original-width/disabled full resolution, odd widths, native-valid
     * and RGB-only pixels, preserving the native dispatch path. */
    const unsigned sizes[][2]={{160,114},{320,228},{853,607},{1920,1080},{2560,1440}};
    for(unsigned s=0;s<sizeof sizes/sizeof sizes[0];s++){
        unsigned w=sizes[s][0],h=sizes[s][1];size_t count=(size_t)w*h;
        fa.width=fb.width=w;fa.height=fb.height=h;
        u16 *words=malloc(count*2);u8 *valid=malloc((count+7)/8);assert(words&&valid);
        for(size_t i=0;i<count;i++)words[i]=(u16)rnd();
        for(size_t i=0;i<(count+7)/8;i++)valid[i]=(u8)(rnd()>>24);
        AvpNativeCrySurface sa={0},sb={0};sa.rgb=a;sb.rgb=b;sa.words=sb.words=words;sa.valid=sb.valid=valid;sa.count=sb.count=count;
        for(unsigned native=0;native<2;native++)for(unsigned full=0;full<2;full++)for(unsigned m=2;m<=6;m+=4){
            state.host_hud_full_resolution=full;pred_vision_vmode=(u16)m;
            for(size_t i=0;i<count;i++)a[i]=b[i]=rnd();
            state.host_game_micro_optimization=0;r557_surface=native?&sa:NULL;present_predator_vmode(&state,&fa);
            state.host_game_micro_optimization=1;r557_surface=native?&sb:NULL;present_predator_vmode(&state,&fb);
            r557_surface=NULL;assert(!memcmp(a,b,count*4));checks+=count;
        }
        free(words);free(valid);
    }
    printf("PASS %llu output pixel comparisons\n",(unsigned long long)checks);
    if(!getenv("NO_BENCH")){
        fa.width=2560;fa.height=1440;size_t count=(size_t)fa.width*fa.height;
        u32 *src=malloc(count*4);assert(src);
        AvpVmodePass p={0};p.fb=&fa;p.q=q;p.n=sizeof q;p.full_resolution=1;
        for(unsigned pattern=0;pattern<2;pattern++){
            for(size_t i=0;i<count;i++)src[i]=pattern?((u32)((i/32u)&255u)*0x010101u):rnd();
            for(unsigned m=2;m<=6;m+=4){p.mode=m;double best[2]={1e9,1e9};
                for(unsigned micro=0;micro<2;micro++){p.micro=micro;
                    for(unsigned j=0;j<5;j++){memcpy(a,src,count*4);double start=now();avp_vmode_rows(&p,0,fa.height);double ms=(now()-start)*1000;if(ms<best[micro])best[micro]=ms;}
                }
                printf("pattern=%s mode=%u baseline=%.3f ms optimized=%.3f ms speedup=%.3fx\n",pattern?"runs":"random",m,best[0],best[1],best[0]/best[1]);
            }
        }free(src);
    }
    free(a);free(b);return 0;
}
