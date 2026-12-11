/* Production AAF row-span cache regression. Compile without NDEBUG. */
#define _GNU_SOURCE
#ifndef R572_RENDERER
#define R572_RENDERER "../software_renderer.c"
#endif
#include R572_RENDERER
#include <assert.h>
#include <time.h>
s16 sprite_rescale=128;
static void be16(u8 *p,unsigned x){p[0]=(u8)(x>>8);p[1]=(u8)x;}
static size_t make_sprite(u8 *d,unsigned v){
    unsigned nc=v%4==0?1:v%4==1?3:v%4==2?64:96;
    unsigned used=10+nc*2;
    memset(d,0,65536);d[1]=1;d[7]=8;d[8]=(u8)(int8_t)(-(int)nc/2);d[9]=(u8)(int8_t)(-(int)nc/2+(int)nc);
    for(unsigned x=0;x<nc;x++){
        if((x+v)%13==0)continue;
        int top=v%7==0?-128:-80+(int)((x*3+v)%53),bottom=v%7==0?127:30+(int)((x+v)%43);
        if((x+v)%17==0)bottom=top;
        be16(d+10+x*2,used-8);d[used]=(u8)(int8_t)top;d[used+1]=(u8)(int8_t)bottom;used+=2;
        for(int y=top;y<bottom;y++){
            unsigned p=(unsigned)(x*5113u+(unsigned)(y+128)*1793u+v*113u)&65535u;
            if((x+(unsigned)(y+128)+v)%7==0)p=0;
            else if((x+(unsigned)(y+128)+v)%23==0)p=1;
            be16(d+used,p);used+=2;
        }
    }assert(used<65536);return used;
}
static double now(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    ensure_cry_rgb_table();AvpAvpGpuState *s=calloc(1,sizeof *s);u8 *aaf=malloc(65536);assert(s&&aaf);
    const unsigned dims[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
    const double range[]={0.055,0.21,0.9,2.2,7.5,14.0};
    uint64_t checks=0,heatchecks=0,nativechecks=0,writes=0;
    for(unsigned k=0;k<4;k++){
        unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h,nb=(n+7)/8;
        u32 *a=malloc(n*4),*b=malloc(n*4),*ha=malloc(n*4),*hb=malloc(n*4);u16 *ca=malloc(n*2),*cb=malloc(n*2);u8 *va=malloc(nb),*vb=malloc(nb);float *depth=malloc(n*4);double *z=malloc(w*sizeof *z);assert(a&&b&&ha&&hb&&ca&&cb&&va&&vb&&depth&&z);
        AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b};AvpNativeCrySurface na={a,ca,va,n},ns={b,cb,vb,n};AvpMaze2Occlusion oc={w,h,depth};
        for(unsigned v=0;v<60;v++){
            AvpAmp actor={0};actor.creature=v%2?AC_ALIEN:AC_HUMAN;actor.animseq=AS_RUN;
            actor.xpos=(s32)(range[v%6]*65536);actor.ypos=(s32)((double)actor.xpos*((int)(v%7)-3)*0.19);actor.yoffset=(s16)((int)(v%9)-4)*20;actor.angle=(u16)(v*7717u);sprite_rescale=(s16)(48+(v%4)*112);
            PcSpriteChoice ch=sprite_choice(&actor,0,0);assert(ch.aaf>=0&&ch.aaf<63);s->aaf[ch.aaf]=aaf;s->aaf_size[ch.aaf]=make_sprite(aaf,v);
            const int nat=v%3==0,heat=v%3!=1;
            for(size_t i=0;i<n;i++){ca[i]=cb[i]=(u16)(i*53u+v);a[i]=b[i]=k_cry_rgb[ca[i]];ha[i]=hb[i]=0x81506070u;depth[i]=(v%4&&i%11<3)?0.05f:FLT_MAX;}
            memset(va,0x55,nb);memset(vb,0x55,nb);for(unsigned x=0;x<w;x++)z[x]=v%4&&x%13<4?0.05:50.0;
            s->host_game_micro_optimization=0;r557_surface=nat?&na:NULL;draw_amp_sprite(s,&fa,&actor,0,0,1,0,0,1,w*.5,v%4?z:NULL,v%4?&oc:NULL,heat?ha:NULL,AVP_VISION_ENHANCED_THERMAL);
            s->host_game_micro_optimization=1;r557_surface=nat?&ns:NULL;draw_amp_sprite(s,&fb,&actor,0,0,1,0,0,1,w*.5,v%4?z:NULL,v%4?&oc:NULL,heat?hb:NULL,AVP_VISION_ENHANCED_THERMAL);r557_surface=NULL;
            assert(!memcmp(a,b,n*4));assert(!memcmp(ha,hb,n*4));assert(!memcmp(ca,cb,n*2));assert(!memcmp(va,vb,nb));checks+=n;if(heat)heatchecks+=n;if(nat)nativechecks+=n;
            for(size_t i=0;i<n;i++)writes+=b[i]!=k_cry_rgb[(u16)(i*53u+v)];
        }
        if(!getenv("NO_BENCH")&&k<=2){
            AvpAmp actor={0};actor.creature=AC_ALIEN;actor.animseq=AS_RUN;actor.xpos=65536;PcSpriteChoice ch=sprite_choice(&actor,0,0);s->aaf[ch.aaf]=aaf;s->aaf_size[ch.aaf]=make_sprite(aaf,3);sprite_rescale=128;s->host_game_micro_optimization=1;
            for(unsigned j=0;j<3;j++){actor.xpos=(s32)((j+1)*2*65536);double best=1e9;for(unsigned rep=0;rep<3;rep++){double t=now();for(unsigned it=0;it<300;it++)draw_amp_sprite(s,&fa,&actor,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0);double dt=(now()-t)*1e6/300;if(dt<best)best=dt;}printf("%ux%u range=%g optimized us %.3f\n",w,h,actor.xpos/65536.,best);}
        }
        free(a);free(b);free(ha);free(hb);free(ca);free(cb);free(va);free(vb);free(depth);free(z);
    }
    printf("PASS %llu color pixels, %llu active heat pixels, %llu native words/validity pixels, %llu changed RGB pixels\n",(unsigned long long)checks,(unsigned long long)heatchecks,(unsigned long long)nativechecks,(unsigned long long)writes);assert(writes);free(s);free(aaf);return 0;
}
