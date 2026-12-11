#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#define AVP_R526_TEST_CULL 1
#include "../../jaguar/avp_gpu/software_renderer.c"
#include <time.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
AvpAmp level1amps[AVP_NUM_AMPS];
s16 sprite_rescale=128;
u32 avp_amp_slot_generation(unsigned slot){return slot+1u;}
static void noop(AvpAmp *a){(void)a;}
static void put16(u8 *p,unsigned v){p[0]=(u8)(v>>8);p[1]=(u8)v;}
static void put32(u8 *p,unsigned v){p[0]=(u8)(v>>24);p[1]=(u8)(v>>16);p[2]=(u8)(v>>8);p[3]=(u8)v;}
/* One-frame, 8-column synthetic AAF image with selected empty columns. */
static size_t make_aaf(u8 *out,size_t capacity,unsigned variant)
{
    const unsigned cols=8u, frame=8u, head=2u+2u*cols;
    unsigned used=frame+head;
    assert(capacity>=frame+head+8u*2u*(60u+1u));
    memset(out,0,capacity);
    put16(out,1);put32(out+4,frame);
    out[frame]= (u8)(int8_t)-4;
    out[frame+1u]=4u;
    for(unsigned c=0;c<cols;c++){
        if(c==(variant%8u))continue;
        put16(out+frame+2u+2u*c,used-frame);
        out[used]=(u8)(int8_t)-30;
        out[used+1u]=30u;
        for(unsigned sy=0;sy<60u;sy++){
            unsigned v=(c*3277u+sy*719u+variant*131u)&0xffffu;
            if((c+sy+variant)%7u==0u)v=0;
            if((c+sy+variant)%29u==0u)v=1;
            put16(out+used+2u+2u*sy,v);
        }
        used+=122u;
    }
    return used;
}

static void draw_amp_layer_legacy(AvpAvpGpuState *state,AvpJaguarFramebuffer *fb,double px,double py,double fx,double fy,double rx,double ry,double focal,const double *zbuf,const AvpMaze2Occlusion *occlusion,int smooth_presentation,u32 *thermal_pixels,unsigned heat_style)
{
    unsigned i, count=0;
    double dist[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
    unsigned order[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
    for(i=0;i<AVP_NUM_AMPS;i++)if(level1amps[i].mode||level1amps[i].host_static){
        double dx=(double)level1amps[i].xpos/65536.0-px;
        double dy=(double)level1amps[i].ypos/65536.0-py;
        dist[count]=dx*dx+dy*dy;order[count++]=i;
    }
    /* Same distance sort as native AMP sprites: a nearby player must not
     * draw through a nearer enemy, or behind a farther enemy. */
    for(i=0;i<state->other_player_count&&i<AVP_GPU_OTHER_PLAYERS_MAX;i++){
        const AvpGpuOtherPlayer *a=&state->other_players[i];
        double dx=(double)a->x/65536.0-px,dy=(double)a->y/65536.0-py;
        dist[count]=dx*dx+dy*dy;order[count++]=AVP_NUM_AMPS+i;
    }
    if(state->host_game_micro_optimization && count>=128u){
        double tmp_dist[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
        unsigned tmp_order[AVP_NUM_AMPS+AVP_GPU_OTHER_PLAYERS_MAX];
        avp_sprite_order_hybrid(dist,order,tmp_dist,tmp_order,count);
    }else avp_sprite_order_insertion(dist,order,count);
    for(i=0;i<count;i++){
        unsigned oi=order[i];AvpAmp t;
        if(oi>=AVP_NUM_AMPS){
            const AvpGpuOtherPlayer *p=&state->other_players[oi-AVP_NUM_AMPS];
            memset(&t,0,sizeof(t));
            t.xpos=p->x;t.ypos=p->y;t.angle=p->angle;
            t.creature=p->creature;t.animseq=p->animation;t.animframe=p->frame;
            /* Host-only sprite proxy: this flag never makes a gameplay AMP
             * or mutates the shared collision/AI grid. */
            t.flags=(u16)(1u<<AMP_PLAYER);
            if(t.creature==AC_HUMAN && t.animseq==AS_WALK)
                t.animframe=0;
            if(t.creature==AC_PREDATOR && t.animseq==AS_STAND)
                t.animframe=0;
        }else{
            t=level1amps[oi];
            if(smooth_presentation&&state->have_prev_sim&&
               state->amp_prev_generation[oi]==avp_amp_slot_generation(oi)){
                double a=state->render_alpha;
                t.xpos=avp_presentation_interpolate_fixed(state->amp_prev_x[oi],t.xpos,a,2L<<16);
                t.ypos=avp_presentation_interpolate_fixed(state->amp_prev_y[oi],t.ypos,a,2L<<16);
                {u16 pa=state->amp_prev_angle[oi],ca=t.angle;
                 s16 da=(s16)(ca-pa);
                 if(da<=0x3000&&da>=-0x3000)t.angle=(u16)(pa+(s16)((double)da*a));}
            }
        }
        draw_amp_sprite(state,fb,&t,px,py,fx,fy,rx,ry,focal,zbuf,occlusion,thermal_pixels,heat_style);
    }
}

static double seconds(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (double)t.tv_sec+(double)t.tv_nsec*1e-9;}
static int benchmark(AvpAvpGpuState *s){
    const unsigned w=640,h=480;const size_t n=(size_t)w*h;
    AvpJaguarFramebuffer a={w,h,malloc(n*4)};
    assert(a.pixels);double zb[640];for(unsigned x=0;x<w;x++)zb[x]=64.0;
    const unsigned counts[]={147,414,768};
    for(unsigned k=0;k<3;k++)for(unsigned workload=0;workload<3;workload++)for(unsigned smooth=0;smooth<2;smooth++){
        memset(level1amps,0,sizeof(level1amps));s->have_prev_sim=(int)smooth;s->render_alpha=0.375;
        for(unsigned j=0;j<counts[k];j++){
            AvpAmp *p=&level1amps[j];p->mode=noop;p->creature=AC_ALIEN;p->animseq=AS_STAND;
            /* Workload 0: 5% in depth range; 1: 25%; 2: all. Mixed behind and beyond. */
            unsigned visible=workload==0?j%20==0:workload==1?j%4==0:1;
            p->xpos=(s32)((visible?5.0+(j%20)*.125:(j&1?-8.0-(j%12):9.0+(j%20)))*65536.0);
            p->ypos=(s32)(((int)(j%9)-4)*32768);
            s->amp_prev_generation[j]=j+1;s->amp_prev_x[j]=p->xpos-8192;s->amp_prev_y[j]=p->ypos+4096;
        }
        double old[5],now[5];unsigned iterations=workload==2?20:60;
        for(unsigned r=0;r<5;r++)for(unsigned pass=0;pass<2;pass++){
            unsigned opt=(r+pass)&1u;double t=seconds();
            for(unsigned i=0;i<iterations;i++){
                if(opt)draw_amp_layer(s,&a,0,0,1,0,0,1,120,zb,NULL,smooth,NULL,0,NULL);
                else draw_amp_layer_legacy(s,&a,0,0,1,0,0,1,120,zb,NULL,smooth,NULL,0);
            }
            (opt?now:old)[r]=(seconds()-t)*1e6/iterations;
        }
        for(unsigned i=1;i<5;i++)for(unsigned j=i;j>0;j--){if(old[j]<old[j-1]){double t=old[j];old[j]=old[j-1];old[j-1]=t;}if(now[j]<now[j-1]){double t=now[j];now[j]=now[j-1];now[j-1]=t;}}
        printf("actors=%u visible=%s smooth=%u old_us=%.3f new_us=%.3f ratio=%.3fx\n",counts[k],workload==0?"5%":workload==1?"25%":"100%",smooth,old[2],now[2],old[2]/now[2]);fflush(stdout);
    }
    free(a.pixels);return 0;
}
int main(int argc,char **argv){(void)argv;
    const unsigned sizes[][2]={{320,228},{1280,720},{2560,1440}};
    const unsigned counts[]={0,98,127,128,147,394,414,768};
    const unsigned creatures[]={AC_ALIEN,AC_PREDATOR,AC_EGG,AC_HUMAN,AC_FACEHUG,AC_DRUM};
    AvpAvpGpuState *s=calloc(1,sizeof(*s)); assert(s);
    u8 aaf[63][4096];
    for(unsigned i=0;i<63;i++){s->aaf[i]=aaf[i];s->aaf_size[i]=make_aaf(aaf[i],sizeof(aaf[i]),i);}
    s->host_game_micro_optimization=1;
    ensure_cry_rgb_table();
    if(argc>1){int ret=benchmark(s);free(s);return ret;}
    unsigned long long compared=0,heat_compared=0;unsigned cases=0, painted_cases=0;
    AvpGpuExternalSprites *pack=calloc(1,sizeof(*pack));assert(pack);
    /* Exact 8x60 AAF rectangle at 2x uniform scale; varied alpha. */
    u8 replacement_rgb[16*120*3],replacement_alpha[16*120];
    for(unsigned i=0;i<16*120;i++){
        replacement_rgb[3*i]=(u8)(i*7u);replacement_rgb[3*i+1]=(u8)(i*11u);
        replacement_rgb[3*i+2]=(u8)(i*17u);replacement_alpha[i]=(u8)(i*13u);
    }
    AvpGpuRgbImage replacement={0};replacement.width=16;replacement.height=120;
    replacement.rgb=replacement_rgb;replacement.alpha=replacement_alpha;
    for(unsigned i=0;i<63;i++){pack->props[i][0]=&replacement;pack->enemies[i][0]=&replacement;}
    int replacement_enabled=0;s->host_external_sprites=pack;s->host_world_tex_enabled=&replacement_enabled;
    for(unsigned z=0;z<3;z++){
        unsigned w=sizes[z][0],h=sizes[z][1];size_t n=(size_t)w*h;
        AvpJaguarFramebuffer a={w,h,malloc(n*4)},b={w,h,malloc(n*4)};
        AvpMaze2Occlusion oc={w,h,malloc(n*sizeof(float))};
        u32 *ta=malloc(n*4),*tb=malloc(n*4); double *zb=malloc(w*sizeof(double));
        assert(a.pixels&&b.pixels&&oc.depth&&ta&&tb&&zb);
        for(unsigned k=0;k<sizeof(counts)/sizeof(counts[0]);k++)for(unsigned v=0;v<16;v++){
            memset(level1amps,0,sizeof(level1amps));
            /* The original row-span path, filtering, and external alpha path. */
            replacement_enabled=(v==12||v==13);
            s->host_filter_mode=(v==14||v==15)?AVP_TEXFILTER_BILINEAR:0;
            s->host_filter_mask=(1u<<AVP_FILTER_ENEMIES)|(1u<<AVP_FILTER_PROPS);
            unsigned count=counts[k]; s->other_player_count=(v==3||v==7)?AVP_GPU_OTHER_PLAYERS_MAX:(v==2||v==6?3:0);
            s->have_prev_sim=(v&1u);s->render_alpha=0.375; s->host_extend_draw_distance=(v&6u)==6u?4:0;
            for(unsigned j=0;j<count;j++){
                unsigned i=(j*257u)%AVP_NUM_AMPS; AvpAmp *p=&level1amps[i];
                p->mode=j%3u?noop:NULL;p->host_static=(j%3u==0u);
                p->creature=creatures[(j+v)%6u]; p->animseq=AS_STAND;p->energy=100;
                p->xpos=(s32)((3u+(j*37u+v)%21u)*65536u);p->ypos=(s32)((int)((j*13u)%15u)-7)*32768;
                if(v==1&&j%7u==0){p->xpos=8*65536;p->ypos=0;}
                if(v>=4){
                    if(j%5u==0)p->xpos=-p->xpos;
                    if(j%7u==0)p->animseq=AS_HIDDEN;
                    if(j%11u==0)p->xpos=0;
                    if(j%13u==0)p->xpos=8*65536;
                }
                s->amp_prev_generation[i]=v>=4&&j%9u==0?0:i+1u;
                s->amp_prev_x[i]=p->xpos-(v>=4&&j%11u==0?-65536:8192);s->amp_prev_y[i]=p->ypos+4096;
            }
            for(unsigned j=0;j<s->other_player_count;j++){
                AvpGpuOtherPlayer *p=&s->other_players[j];p->x=(s32)((5u+j%12u)*65536u);p->y=(s32)((int)(j%5u)-2)*32768;p->creature=creatures[j%6];p->animation=AS_STAND; if(v>=4&&j%3u==0)p->x=-p->x;
            }
            for(size_t i=0;i<n;i++){a.pixels[i]=b.pixels[i]=0x00123456;ta[i]=tb[i]=0;oc.depth[i]=v==2&&i%37u<7u?1.5f:FLT_MAX;}
            for(unsigned i=0;i<w;i++)zb[i]=v==2&&i%13u==0?3.0:64.0;
            const double fx=v>=6?0.8:1.0,fy=v>=6?0.6:0.0;
            draw_amp_layer_legacy(s,&a,0,0,fx,fy,-fy,fx,w*0.5,zb,&oc,v&1u,v<8?ta:NULL,0);
            draw_amp_layer(s,&b,0,0,fx,fy,-fy,fx,w*0.5,zb,&oc,v&1u,v<8?tb:NULL,0,NULL);
            if(memcmp(a.pixels,b.pixels,n*4)||memcmp(ta,tb,n*4)){fprintf(stderr,"mismatch size=%u count=%u v=%u\n",z,count,v);return 1;}
            for(size_t i=0;i<n;i++)if(a.pixels[i]!=0x00123456){painted_cases++;break;}
            cases++; compared+=n;if(v<8)heat_compared+=n;
        }
        free(a.pixels);free(b.pixels);free(oc.depth);free(ta);free(tb);free(zb);
    }
    printf("PASS %u complete layer cases, %u painted, %llu color + %llu heat words\n",cases,painted_cases,compared,heat_compared);
    assert(painted_cases>0);avp_gpu_sprite_scratch_destroy(&s->host_aaf_sprite_scratch);free(pack);free(s);return 0;
}
