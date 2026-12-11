/* Synthetic original-format artwork: verify the shared native weapon capture
 * and HUD ink intercept without a retail ROM or CPU backdrop in capture. */
#include "../software_renderer.c"
#include <assert.h>
s16 player_type=PT_HUMAN,cur_wepno=0;
static AvpFirstPersonOverlayState pose;
void avp_mazescrn_get_overlay_state(AvpFirstPersonOverlayState *out){*out=pose;}
static AvpAvpGpuState state;
static u8 art[52][320*240+1],qconv[131072];
static u32 ref[320*228],got[320*228],ops[AVP_DIRECT_HUD_WORDS_R794];
static unsigned calls;
static int emit(void *opaque,const u8 *pix,size_t n,int w,int h,const u8 pal[208][3],unsigned colors,int x,int y,int four){
    AvpJaguarFramebuffer *fb=opaque;calls++;
    if(four)draw_indexed4_native(fb,pix,n,w,h,pal,colors,x,y,NULL);
    else draw_indexed_native(fb,pix,n,w,h,pal,colors,x,y,NULL);
    return 1;
}
static int reject(void *o,const u8 *p,size_t n,int w,int h,const u8 pal[208][3],unsigned c,int x,int y,int f){(void)o;(void)p;(void)n;(void)w;(void)h;(void)pal;(void)c;(void)x;(void)y;(void)f;return 0;}
int main(void){
    AvpJaguarFramebuffer a={320,228,ref},b={320,228,got},v={320,228,NULL};
    size_t checks=0;
    for(unsigned i=0;i<52;i++){
        for(unsigned j=0;j<sizeof art[i];j++)art[i][j]=(u8)(j*31+i*13);
        state.fp_img[i]=art[i];state.fp_size[i]=sizeof art[i];
        for(unsigned j=0;j<208;j++){state.fp_pal[i][j][0]=j*31;state.fp_pal[i][j][1]=j*17;state.fp_pal[i][j][2]=j*43;}
    }
    for(int i=0;i<25;i++){AvpFpOverlayDesc d;assert(avp_gpu_fp_overlay_desc(i,&d));state.fp_pal_valid[d.file-133]=208;}
    for(int i=0;i<5;i++){AvpFpUseOverlayDesc d;assert(avp_gpu_fp_use_overlay_desc(i,&d));state.fp_pal_valid[d.file-133]=16;}
    for(unsigned i=0;i<50;i++){
        pose=(AvpFirstPersonOverlayState){0};pose.overlay_visible=1;pose.overlay_id=i%25;pose.use1_visible=pose.use2_visible=1;pose.use1_id=i%5;pose.use2_id=(i+1)%5;pose.swing_enabled=1;pose.swing_x=(int)i%17-8;pose.swing_y=(int)i%13-6;
        for(size_t j=0;j<320u*228u;j++)ref[j]=got[j]=(j*0x7b31u+i)&0xffffffu;
        overlay_first_person(&state,&a,i,0);
        unsigned old=calls;assert(avp_gpu_capture_fp_objects_r794(&state,i,0,emit,&b)&&calls==old+2);
        assert(!memcmp(ref,got,sizeof ref));checks+=320u*228u;
        assert(!avp_gpu_capture_fp_objects_r794(&state,i,0,reject,NULL)&&!direct_fp_r794);
    }
    state.host_filter_mode=AVP_TEXFILTER_BILINEAR;state.host_filter_mask=1u<<AVP_FILTER_WEAPONS;
    assert(!avp_gpu_capture_fp_objects_r794(&state,0,0,emit,&b));
    unsigned previous=calls;assert(avp_gpu_capture_fp_objects_r796(&state,0,0,1,emit,&b)&&calls==previous+2);
    assert(!avp_gpu_capture_fp_objects_r796(&state,0,0,1,reject,NULL)&&!direct_fp_r794);
    previous=calls;assert(avp_gpu_capture_fp_objects_r796(&state,0,0,2,emit,&b)&&calls==previous+2);
    assert(!avp_gpu_capture_fp_objects_r796(&state,0,0,2,reject,NULL)&&!direct_fp_r794);
    state.host_filter_mask=0;
    printf("PASS shared native weapon selection/capture: %zu pixels, %u objects; rejection recovery\n",checks,calls);
    state.qconv=qconv;state.qconv_size=sizeof qconv;
    for(unsigned i=0;i<sizeof qconv;i++)qconv[i]=(u8)(i*73u^(i>>8));
    for(unsigned fixed=0;fixed<2;fixed++){
        state.hud_fixed_hue=fixed;memset(ops,0,sizeof ops);
        AvpDirectHudCaptureR794 capture={&v,ops,0,0,0};direct_hud_r794=&capture;
        for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){
            size_t i=y*320u+x;ref[i]=got[i]=(i*0x314159u)&0xffffffu;
            if(i%7==0){put(&a,x,y,0x123456);put(&v,x,y,0x123456);}
            for(unsigned n=0;n<i%6;n++){u16 ink=(u16)(i*73u+n*171u);hud_rmw_apply_native(&state,&a,i,ink);hud_rmw_apply_native(&state,&v,i,ink);}
            if(i%19==0){state.hud_active_pal[0][0xec&31]=0x7192;hud_map_ink(&state,&a,x,y,0,0,320,228,NULL,0);hud_map_ink(&state,&v,x,y,0,0,320,228,NULL,0);}
        }
        direct_hud_r794=NULL;assert(!capture.failed);
        for(size_t i=0;i<320u*228u;i++){
            u32 *w=ops+i*4u;if(w[0]&0x80000000u)got[i]=w[0]&0xffffffu;
            for(unsigned n=0;n<((w[0]>>24)&7u);n++)got[i]=hud_rmw_pixel(&state,got[i],(u16)(w[1+n/2]>>((n&1u)*16u)));
        }
        assert(!memcmp(ref,got,sizeof ref));
        memset(ops,0,sizeof ops);direct_hud_r794=&capture;
        for(unsigned i=0;i<7;i++)hud_rmw_apply_native(&state,&v,0,0x7192);
        direct_hud_r794=NULL;assert(capture.failed);
        memset(ops,0,sizeof ops);capture.failed=0;capture.filtered=1;direct_hud_r794=&capture;
        put(&v,0,0,0x123456);hud_rmw_apply_native(&state,&v,0,0x7192);
        assert(!capture.failed);put(&v,0,0,0x123456);assert(capture.failed);direct_hud_r794=NULL;
    }
    puts("PASS native HUD ink/opaque/automap capture and overflow rejection: 145920 pixels");return 0;
}
