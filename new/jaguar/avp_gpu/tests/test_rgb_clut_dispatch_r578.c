/* Exercise actual apply_game_clut dispatch, both micro settings, with synthetic
 * game state. Link only the referenced renderer functions. */
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>
s16 player_type=PT_HUMAN,player_energy=100,player_dead=0,destruct_flag=0,cur_level=1,fade_level=0;
u16 fade_c=0,xtra_c=0;
static AvpAvpGpuState state;
static u8 q[131072];
static u32 rng=413;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
    ensure_cry_rgb_table();for(size_t i=0;i<sizeof q;i++)q[i]=(u8)(rnd()>>24);
    state.qconv=q;state.qconv_size=sizeof q;state.have_prev_sim=1;
    const unsigned dims[][2]={{31,17},{320,228},{853,607},{1920,1080},{2560,1440}};
    unsigned long long checks=0;
    for(unsigned d=0;d<5;d++){
        unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h;
        u32 *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
        AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};
        for(unsigned mode=0;mode<6;mode++){
            fade_c=mode==0?0:mode==2?0:0x7121;xtra_c=mode==5?0x0012:0;
            fade_level=mode==4?8:0;
            state.prev_damage=avp_damage_sample(mode==3?0:0x8030,xtra_c,player_type,cur_level,1);
            state.render_alpha=mode==2?0.5:mode==3?0.00390625:0.75;
            for(size_t i=0;i<n;i++)a[i]=b[i]=rnd()&0xffffffu;
            state.host_game_micro_optimization=0;apply_game_clut(&state,&fa,mode!=0);
            state.host_game_micro_optimization=1;apply_game_clut(&state,&fb,mode!=0);
            assert(!memcmp(a,b,n*4));checks+=n;
        }
        free(a);free(b);
    }
    printf("PASS %llu production dispatch pixel comparisons (micro OFF vs ON)\n",checks);
}
