/* R570: exercise the actual original filtered AAF renderer, not a copy. */
#define _GNU_SOURCE
#include "../software_renderer.c"
#include "jaguar/avp_resources.h"
#include <assert.h>
#include <time.h>
s16 sprite_rescale=128;
static uint64_t checks,covered,hits,frames;
static double sec(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static AvpAvpGpuState *base,*opt;
static u32 a[320*228],b[320*228],ha[320*228],hb[320*228];
static float depth[320*228];static double z[320];
static void compare(const AvpAmp *actor,PcSpriteChoice ch,int mode,int micro,int occ){
    AvpJaguarFramebuffer fa={320,228,a},fb={320,228,b};AvpMaze2Occlusion oc={320,228,depth};
    for(unsigned i=0;i<320*228;i++){a[i]=b[i]=0xff000000u|((i*7919u)&0xffffffu);ha[i]=hb[i]=0x81506070u;depth[i]=i%13u==0?0.01f:100.f;}
    for(unsigned i=0;i<320;i++)z[i]=i%19u==0?0.01:100.;
    base->host_filter_mode=opt->host_filter_mode=(unsigned)mode;
    opt->host_game_micro_optimization=micro;
    int ar=draw_amp_sprite_filtered(base,&fa,actor,ch,0,0,1,0,0,1,160.,occ?z:NULL,occ?&oc:NULL,ha,AVP_VISION_ENHANCED_THERMAL);
    int br=draw_amp_sprite_filtered(opt,&fb,actor,ch,0,0,1,0,0,1,160.,occ?z:NULL,occ?&oc:NULL,hb,AVP_VISION_ENHANCED_THERMAL);
    assert(ar==br);assert(!memcmp(a,b,sizeof a));assert(!memcmp(ha,hb,sizeof ha));
    for(unsigned i=0;i<320*228;i++)covered+=(a[i]>>24)!=255u;
    checks+=320u*228u;
    assert(!opt->host_aaf_sprite_scratch.mip_chain.source);
}
static void set_aaf(unsigned id,u8 *d,size_t n){base->aaf[id]=opt->aaf[id]=d;base->aaf_size[id]=opt->aaf_size[id]=n;}
static void put16(u8 *p,unsigned x){p[0]=(u8)(x>>8);p[1]=(u8)x;}
static void synthetic(void){
    /* 64x64 sprite with shared columns, odd transparent runs and valid data. */
    u8 d[268]={0,1,0,0,0,0,0,8,224,32};
    for(unsigned x=0;x<64;x++)put16(d+10+x*2,130);
    d[138]=224;d[139]=32;
    for(unsigned i=0;i<64;i++)put16(d+140+2*i,i%7?0xa000u+i*257u:0u);
    set_aaf(0,d,sizeof d);AvpAmp actor={0};actor.xpos=2*65536;actor.creature=AC_ALIEN;
    PcSpriteChoice ch={.aaf=0};
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);
    AvpGpuSpriteScratch *s=&opt->host_aaf_sprite_scratch;
    assert(!s->cached_aaf_size);
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);
    assert(s->cached_aaf_size==260u);
    assert(avp_gpu_sprite_cache_hit(s,d+8,260,sizeof d,0,opt->qconv,opt->qconv_size));hits++;
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,1);
    d[141]^=0x77;assert(!avp_gpu_sprite_cache_hit(s,d+8,260,sizeof d,0,opt->qconv,opt->qconv_size));
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);
    opt->qconv[0]^=1;assert(!avp_gpu_sprite_cache_hit(s,d+8,260,sizeof d,0,opt->qconv,opt->qconv_size));
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);opt->qconv[0]^=1;
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);
    ch.mirror=1;compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);assert(!s->cached_aaf_size);
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);assert(s->cached_mirror==1);
    compare(&actor,ch,AVP_TEXFILTER_BILINEAR,1,0);assert(!s->cached_aaf_size);
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);assert(!s->cached_aaf_size);
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);assert(s->cached_aaf_size);
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,0,0);assert(!s->cached_aaf_size);
    /* Different backing allocation with exact same bytes is safe, mutation is not. */
    u8 copy[sizeof d];memcpy(copy,d,sizeof d);set_aaf(0,copy,sizeof copy);
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);assert(!s->cached_aaf_size);
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);assert(s->cached_aaf_size);
    set_aaf(0,d,sizeof d);assert(avp_gpu_sprite_cache_hit(s,d+8,260,sizeof d,1,opt->qconv,opt->qconv_size));
    compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);
    /* A detached viewport must not borrow any cache allocations. */
    AvpGpuSpriteScratch clone=*s;avp_gpu_sprite_scratch_detach(&clone);assert(!clone.cached_input);avp_gpu_sprite_scratch_destroy(&clone);
    if(!getenv("NO_BENCH")){
        AvpJaguarFramebuffer fb={320,228,b};opt->host_filter_mode=AVP_TEXFILTER_NEAREST_MIP;
        for(int churn=0;churn<2;churn++)for(int micro=0;micro<2;micro++){
            opt->host_game_micro_optimization=micro;double best=1e9;
            for(int run=0;run<3;run++){double t=sec();for(unsigned i=0;i<3000;i++){
                ch.mirror=churn?(int)(i&1u):0;assert(draw_amp_sprite_filtered(opt,&fb,&actor,ch,0,0,1,0,0,1,160.,NULL,NULL,NULL,0));
            }double elapsed=(sec()-t)*1e6/3000.;if(elapsed<best)best=elapsed;}
            printf("synthetic %s micro=%d %.3f us/draw\n",churn?"alternating":"repeat",micro,best);
        }
    }
}
int main(int argc,char **argv){
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);AvpRomImage rom={0};rom.size=4194304;rom.data=malloc(rom.size);assert(rom.data&&fread(rom.data,1,rom.size,f)==rom.size&&fgetc(f)==EOF);fclose(f);
    base=calloc(1,sizeof(*base));opt=calloc(1,sizeof(*opt));assert(base&&opt);char tag[5];u8 *q=NULL;size_t qn=0;
    assert(avp_resources_decode_file(&rom,239,tag,&q,&qn)&&qn>=131072);base->qconv=opt->qconv=q;base->qconv_size=opt->qconv_size=qn;ensure_cry_rgb_table();
    synthetic();
    unsigned eligible=0;
    for(unsigned sheet=0;sheet<63;sheet++){
        u8 *d=NULL;size_t n=0;assert(avp_resources_decode_aaf(&rom,sheet,&d,&n));set_aaf(sheet,d,n);
        for(unsigned fi=0;fi<pc_be16(d);fi++){
            AvpAmp actor={0};actor.xpos=2*65536;actor.animframe=(u8)fi;actor.creature=AC_ALIEN;
            PcSpriteChoice ch={.aaf=(int)sheet,.mirror=(int)(fi&1u)};
            compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,0);
            actor.xpos=3*65536;actor.ypos=32768;
            compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,1);
            const size_t cache_n=opt->host_aaf_sprite_scratch.cached_aaf_size;
            if(cache_n)eligible++;
            actor.xpos=4*65536;actor.ypos=-32768;
            compare(&actor,ch,AVP_TEXFILTER_NEAREST_MIP,1,1);
            frames++;
        }free(d);
    }
    assert(frames==210&&eligible&&covered);printf("PASS retail frames=%llu eligible=%u pixels=%llu covered=%llu synthetic hit checks=%llu\n",(unsigned long long)frames,eligible,(unsigned long long)checks,(unsigned long long)covered,(unsigned long long)hits);
    avp_gpu_sprite_scratch_destroy(&base->host_aaf_sprite_scratch);avp_gpu_sprite_scratch_destroy(&opt->host_aaf_sprite_scratch);free(base);free(opt);free(q);free(rom.data);return 0;
}
