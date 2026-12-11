/* Retail warning glyphs on deliberately identical-color backdrops. */
#define main r540_test_main
#include "test_hud_message_rmw_r540.c"
#undef main
static unsigned long long checks,collisions,cleared;
static unsigned covered(unsigned w,unsigned h,unsigned x,unsigned y,int linear){
    if(!linear)return glyphs[(size_t)((uint64_t)y*228/h)*320+((uint64_t)x*320/w)];
    double tx=((double)x+.5)*320/w-.5,ty=((double)y+.5)*228/h-.5;
    int nx=(int)floor(tx),ny=(int)floor(ty);double fx=tx-nx,fy=ty-ny;
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
        int xx=nx+i,yy=ny+j;double weight=(i?fx:1-fx)*(j?fy:1-fy);
        if(weight>0&&xx>=0&&xx<320&&yy>=0&&yy<228&&glyphs[yy*320+xx])return 1;
    }
    return 0;
}
static void run(AvpAvpGpuState *s,u16 ink,unsigned w,unsigned h,unsigned mode,int fixed,int both){
    const unsigned pad=mode==3?13u:0u,stride=w+pad*2u;
    const size_t n=(size_t)stride*h,count=320u*228u;
    u32 *scene=malloc(n*4),*heat=malloc(n*4),*bg=malloc(n*4),*before=malloc(count*4),*after=malloc(count*4);assert(scene&&heat&&bg&&before&&after);
    s->hud_fixed_hue=fixed;s->host_game_micro_optimization=mode==3;
    u32 c=avp_pc_popup_ink_for_species(player_type);
    if(!fixed){unsigned j;for(j=0;j<65536;j++){c=k_cry_rgb[j];if(hud_rmw_pixel(s,c,ink)==c)break;}assert(j<65536);}
    for(size_t i=0;i<n;i++){scene[i]=c;heat[i]=i%5?avp_thermal_record((unsigned)(i%255),c):0u;bg[i]=i%7==0;}
    if(mode==0){
        AvpJaguarFramebuffer f={w,h,scene};avp_vision_coverage_begin(scene,n);draw_hud_messages_native(s,&f);avp_hud_coverage_native_finish(scene,heat,stride);
        u32 old=avp_thermal_record(127,c);avp_thermal_remove_covered(&old,&c,1);assert(old!=0); /* previous implementation misses collision */
    }else{
        AvpJaguarFramebuffer native={320,228,after};
        for(size_t i=0;i<count;i++)before[i]=c;
        avp_vision_coverage_begin(before,count);memcpy(after,before,count*4);
#ifdef AVP_HUD_SPARSE_GCC
        AvpHudRmwOps *ops=avp_hud_replay_begin(s->host_hud_replay_storage,count,mode==3);s->host_hud_replay_active=s->host_hud_replay_storage;
#else
        AvpHudRmwOps *ops=s->host_hud_replay_storage;memset(ops,0,count*sizeof(*ops));s->host_hud_replay_active=ops;
#endif
        draw_hud_messages_native(s,&native);s->host_hud_replay_active=NULL;
        if(mode==1)avp_gpu_hud_replay_scaled_composite(scene,w,h,before,after,ops,hud_rmw_host_callback,s,heat,stride);
        if(mode==2)avp_filter_hud_replay(scene,w,h,before,after,ops,hud_rmw_host_callback,s,heat,stride);
        if(mode==3){AvpMicroHudReplay p={0};p.host=scene+pad;p.mask=heat+pad;p.before=before;p.after=after;p.rgb=k_cry_rgb;p.ops=ops;p.q=s->qconv;p.qsize=s->qconv_size;p.width=w;p.stride=stride;p.host_stride=stride;avp_micro_hud_replay_init(&p,h);avp_micro_hud_replay_rows(&p,0,228);}
        if(mode==4){avp_gpu_overlay_scaled_composite(scene,w,h,before,after);avp_predator_background_mark_scaled_overlay(heat,stride,w,h,before,after);}
    }
    /* R591: compare optimized resolver on the same retail-derived HUD writes. */
    u32 *opt_heat=malloc(n*4),*opt_bg=malloc(n*4);assert(opt_heat&&opt_bg);
    memcpy(opt_heat,heat,n*4);memcpy(opt_bg,bg,n*4);
    avp_hud_coverage_resolve_r591(opt_heat,both?opt_bg:NULL,n);
    avp_hud_coverage_resolve(heat,both?bg:NULL,n);
    assert(!memcmp(opt_heat,heat,n*4)&&!memcmp(opt_bg,bg,n*4));
    free(opt_heat);free(opt_bg);
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<stride;x++){
        size_t i=(size_t)y*stride+x;unsigned cov=x>=pad&&x<pad+w?covered(w,h,x-pad,y,mode==2):0;
        if(scene[i]!=c||heat[i]!=(cov||i%5==0?0u:avp_thermal_record((unsigned)(i%255),c))||bg[i]!=(unsigned)(i%7==0||(both&&cov))){fprintf(stderr,"mode=%u fixed=%d both=%d %ux%u x=%u y=%u cov=%u scene=%08x heat=%08x bg=%u\n",mode,fixed,both,w,h,x,y,cov,scene[i],heat[i],bg[i]);abort();}
        checks++;if(cov){collisions++;if(i%5)cleared++;}
    }
    free(scene);free(heat);free(bg);free(before);free(after);
}
int main(int argc,char **argv){
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);u8 *rom=malloc(4194304),*q=malloc(131072);assert(rom&&q&&fread(rom,1,4194304,f)==4194304);fclose(f);
    z_stream z={0};z.next_in=rom+0x3fa658;z.avail_in=be32r(rom+0x3fa654);z.next_out=q;z.avail_out=131072;assert(inflateInit2(&z,31)==Z_OK);assert(inflate(&z,Z_FINISH)==Z_STREAM_END&&z.total_out==131072);inflateEnd(&z);
    static AvpAvpGpuState s;s.qconv=q;s.qconv_size=131072;s.hmsg_font=rom+be32r(rom+0x15c34)-0x800000;s.hmsg_font_size=be32r(rom+0x15c38)-be32r(rom+0x15c34);s.hud_msg_valid=7;
    for(unsigned i=0;i<3;i++){strcpy(s.hud_msg[i],"A");s.hud_msg_x[i]=89;}
    ensure_cry_rgb_table();msg_step=0xff00ff;
#ifdef AVP_HUD_SPARSE_GCC
    s.host_hud_replay_storage=avp_hud_replay_allocate(320*228);
#else
    s.host_hud_replay_storage=calloc(320*228,sizeof(AvpHudRmwOps));
#endif
    assert(s.host_hud_replay_storage);
    for(unsigned sp=0;sp<3;sp++){
        unsigned off=0x387800+sp*72;for(unsigned k=0;k<32;k++)s.hud_pal_cry[sp][k]=(u16)((rom[off+8+2*k]<<8)|rom[off+9+2*k]);
        avp_jaguar_build_hud_rmw_palette(s.hud_pal_cry[sp],64,s.hud_active_pal[sp]);player_type=(s16)(sp*4);mark(s.hmsg_font,sp,5);
        for(int fixed=0;fixed<2;fixed++)for(int both=0;both<2;both++){
            run(&s,s.hud_active_pal[sp][17],320,228,0,fixed,both);run(&s,s.hud_active_pal[sp][17],640,456,1,fixed,both);
            run(&s,s.hud_active_pal[sp][17],960,684,2,fixed,both);run(&s,s.hud_active_pal[sp][17],1365,768,2,fixed,both);
            if(!fixed)run(&s,s.hud_active_pal[sp][17],1920,1080,3,fixed,both);run(&s,s.hud_active_pal[sp][17],853,607,4,fixed,both);
        }
    }
    printf("PASS %llu pixels, %llu identical-color coverage events, %llu live heat records cleared\n",checks,collisions,cleared);free(s.host_hud_replay_storage);free(rom);free(q);return 0;
}
