/* Production integration regression. Retail overlays extracted by the R529 helper. */
#define main previous_weapon_test
#include "test_fp_coverage_r535.c"
#undef main
s16 sprite_rescale=128;
u8 invis_stat=2;
u16 pred_vision_vmode;
static unsigned long long total, writes, actorwrites, hudchecks, modechecks;
static void palette(const char *dir,int file,int pf,unsigned colors){
    u8 raw[417];load(dir,file,pf,colors);assert(readfile(dir,pf,"NONE",raw,sizeof raw)==colors*2);
    for(unsigned i=0;i<colors;i++)state.fp_pal_cry[file-133][i]=(u16)((raw[i*2]<<8)|raw[i*2+1]);
}
static void check(unsigned w,unsigned h,int wide){
    const size_t n=(size_t)w*h;u32 *rgbbuf=malloc(n*4),*ref=malloc(n*4);u16 *words=malloc(n*2);u8 *valid=malloc((n+7)/8);assert(rgbbuf&&ref&&words&&valid);
    AvpNativeCrySurface s={rgbbuf,words,valid,n};AvpJaguarFramebuffer fb={w,h,rgbbuf},old={w,h,ref};
    const unsigned cw=wide?avp_host_wide_center_width(h):w;
    for(int id=0;id<30;id++){
        int file,sw,sh,ox,oy,four=id>=25;unsigned colors=four?16:208;
        if(four){AvpFpUseOverlayDesc d;assert(avp_gpu_fp_use_overlay_desc(id-25,&d));file=d.file;sw=d.width;sh=d.height;ox=d.x_offset;oy=d.y_offset;}else{AvpFpOverlayDesc d;assert(avp_gpu_fp_overlay_desc(id,&d));file=d.file;sw=d.width;sh=d.height;ox=d.x_offset;oy=d.y_offset;}
        pose=(AvpFirstPersonOverlayState){0};pose.swing_enabled=1;pose.swing_x=id%7-3;pose.swing_y=id%5-2;
        if(four){pose.use1_visible=1;pose.use1_id=id-25;}else{pose.overlay_visible=1;pose.overlay_id=id;}
        int x0=160+ox+pose.swing_x,y0=114+oy+pose.swing_y;
        r557_surface=NULL;for(size_t i=0;i<n;i++)ref[i]=k_cry_rgb[0x9a55];
        if(wide)overlay_first_person_wide(&state,&old,0,0);else overlay_first_person_scaled(&state,&old,0,0);
        r557_surface=&s;memset(valid,255,(n+7)/8);for(size_t i=0;i<n;i++){words[i]=0x9a55;rgbbuf[i]=k_cry_rgb[0x9a55];}
        avp_vision_coverage_begin(rgbbuf,n);if(wide)overlay_first_person_wide(&state,&fb,0,0);else overlay_first_person_scaled(&state,&fb,0,0);
        avp_r557_resolve_rgb_writes(&s);
        int left=(int)(w-cw)/2;int k=file-133;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            const int64_t rel=(int64_t)x-left;
            int sx=(int)(rel>=0?rel*320/cw:-((-rel*320+cw-1)/cw))-x0,sy=(int)((uint64_t)y*228/h)-y0;
            unsigned pi=0;if(sx>=0&&sx<sw&&sy>=0&&sy<sh)pi=four?((art[k][sy*((sw+1)/2)+sx/2]>>((sx&1)?0:4))&15):art[k][sy*sw+sx];
            u16 expected=(pi&&pi<colors)?state.fp_pal_cry[k][pi]:0x9a55;size_t i=(size_t)y*w+x;
            assert(avp_native_cry_valid(&s,i));assert(words[i]==expected);assert(rgbbuf[i]==k_cry_rgb[expected]);assert(rgbbuf[i]==ref[i]);writes+=(pi&&pi<colors);total++;
        }
    }
    /* Actual AAF raster path, original zero transparency, compare to prior RGB output. */
    u8 aaf[]={0,1,0,0,0,0,0,8,0,1,0,4,255,2,0x9a,0x55,0,0,0x82,0x77};
    state.aaf[0]=aaf;state.aaf_size[0]=sizeof aaf;AvpAmp a={0};a.creature=AC_ABLOOD;a.animseq=AS_STAND;a.xpos=32768;
    for(size_t i=0;i<n;i++){rgbbuf[i]=ref[i]=k_cry_rgb[0x9a55];words[i]=0x9a55;}memset(valid,255,(n+7)/8);
    r557_surface=NULL;draw_amp_sprite(&state,&old,&a,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0);
    r557_surface=&s;avp_vision_coverage_begin(rgbbuf,n);draw_amp_sprite(&state,&fb,&a,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0);
    for(size_t i=0;i<n;i++)actorwrites+=(rgbbuf[i]>>24)==254u;
    avp_r557_resolve_rgb_writes(&s);for(size_t i=0;i<n;i++){assert(avp_native_cry_valid(&s,i));assert(rgbbuf[i]==ref[i]);assert(rgbbuf[i]==k_cry_rgb[words[i]]);}
    /* Mapped production HUD ink operates on distinct underlying native words. */
    AvpJaguarFramebuffer scratch={320,228,native};R558HudMap m={0};m.scratch=&scratch;m.surface=&s;m.stride=w;
    for(unsigned x=0;x<=320;x++)m.xe[x]=(w-cw)/2+(unsigned)(((uint64_t)x*cw+319)/320);for(unsigned y=0;y<=228;y++)m.ye[y]=(unsigned)(((uint64_t)y*h+227)/228);
    for(size_t i=0;i<n;i++){words[i]=(u16)i;rgbbuf[i]=k_cry_rgb[words[i]];}memset(valid,255,(n+7)/8);memset(native,0,sizeof native);
    r558_hud_map=&m;hud_rmw_apply_native(&state,&scratch,50*320+70,0x927f);hud_rmw_apply_native(&state,&scratch,50*320+70,0x31d1);r558_hud_map=NULL;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){size_t i=(size_t)y*w+x;u16 expected=(u16)i;if(y>=m.ye[50]&&y<m.ye[51]&&x>=m.xe[70]&&x<m.xe[71])expected=avp_jaguar_rmw_blend_cry(avp_jaguar_rmw_blend_cry(expected,0x927f),0x31d1);assert(words[i]==expected);assert(rgbbuf[i]==k_cry_rgb[expected]);hudchecks++;}
    /* Final actual TOM mode conversion, compared with staged oracle. */
    static u8 q[131072];state.qconv=q;state.qconv_size=sizeof q;player_type=PT_PREDATOR;state.host_hud_full_resolution=w>320;
    for(unsigned mode=0;mode<2;mode++){
        pred_vision_vmode=mode?0x0ec3:0x06c7;for(size_t i=0;i<n;i++){words[i]=(u16)(i*171u);rgbbuf[i]=k_cry_rgb[words[i]];}
        assert(avp_native_vmode_present(&s,w,h,pred_vision_vmode,w>320,q,sizeof q,ref,n));present_predator_vmode(&state,&fb);assert(!memcmp(rgbbuf,ref,n*4));modechecks+=n;
    }
    state.host_hud_full_resolution=0;player_type=PT_HUMAN;r557_surface=NULL;free(rgbbuf);free(ref);free(words);free(valid);
}
int main(int argc,char **argv){assert(argc==2);ensure_cry_rgb_table();for(int id=0;id<25;id++){AvpFpOverlayDesc d;assert(avp_gpu_fp_overlay_desc(id,&d));palette(argv[1],d.file,d.palette_file,208);}for(int id=0;id<5;id++){AvpFpUseOverlayDesc d;assert(avp_gpu_fp_use_overlay_desc(id,&d));palette(argv[1],d.file,d.palette_file,16);}check(320,228,0);check(853,607,0);check(1920,1080,1);check(2560,1440,1);assert(actorwrites&&writes);free(state.hud_native_tiles);printf("PASS: retail overlay pixels=%llu writes=%llu AAF native writes=%llu HUD pixels=%llu VMODE pixels=%llu\n",total,writes,actorwrites,hudchecks,modechecks);return 0;}
