/* R835: direct gameplay leaves the CPU scene stale. Replay the last
 * successful composition at modal entry, without display-space effects.
 * Keep an outgoing GPU snapshot for fade steps and a single CPU readback
 * for the original pause compositor or error recovery. */
#if defined(AVP_GL_GAMEPLAY_BUILD) && defined(__linux__)
#include "../jaguar/avp_gpu/world_texture_transfer.h"
static const u32 *avp_pc_gl_modal_lut_r835(void)
{
    static u32 lut[65536];static int ready;
    if(!ready)ready=avp_world_gpu_build_cry_lut(lut,65536u);
    return ready?lut:NULL;
}
static int avp_pc_gl_modal_allowed_r835(AvpPcVideo *v)
{
    if(!v||v->cfg.renderer_requested!=2||v->cfg.vr_sbs_preview||v->menu_open||
       !v->present_w||!v->present_h||v->present_w>v->win_w||v->present_h>v->win_h)return 0;
#ifdef AVP_LOCAL_MULTIPLAYER
    if(v->local_mp_walktest||v->local_mp_open||v->local_mp_paused||v->local_mp_terminal_visible)return 0;
#endif
    AvpGLPresent *g=&v->gl_present;
    if(!g->attempted&&!avp_gl_open_r702(g,v->dpy,v->win,v->screen))return 0;
    return g->ready&&(!v->cfg.video_vsync||g->has_swap)&&
        (!v->cfg.show_fps||avp_pc_host_fps_prepare(v,v->win_w));
}
static int avp_pc_gl_modal_finish_r835(AvpPcVideo *v,int drawn)
{
    AvpGLPresent *g=&v->gl_present;
    if(!drawn)return 0;
    const int ok=avp_gl_native_swap(g);avp_gl_native_unbind(g);
    if(!ok)return 0;
    g->active=1;g->frames++;
    v->gl_world_pending=v->gl_complete_pending=v->gl_world_active=0;
    avp_pc_hybrid_fps_show(v);XFlush(v->dpy);avp_fps_count_host_frame(v);
    return 1;
}
static int avp_pc_gl_modal_rgb_r835(AvpPcVideo *v,const u32 *pixels,unsigned w,unsigned h)
{
    if(!pixels||!avp_pc_gl_modal_allowed_r835(v))return 0;
    if(w==1u&&h==1u&&pixels[0]==0u){
        const uint64_t start=avp_pc_now_ns();
        if(avp_pc_gl_modal_finish_r835(v,avp_gl_black_draw_r841(&v->gl_present,v->win_w,v->win_h,v->cfg.video_vsync))){
            avp_diag_record_r840(&pc_diag_r840,DIAG_TIMING,avp_pc_now_ns(),"[OpenGL black timing] clear/swap %.3f ms; no world shader or texture upload.\n",(avp_pc_now_ns()-start)/1e6);
            return 1;
        }
        return 0;
    }
    AvpGLWorldEffects effects={0};effects.scan=v->cfg.scanlines;effects.cache_modal_rgb_r836=1;
    if(!v->gpu.computer_active)effects.vignette=v->cfg.vignette_enabled?v->cfg.vignette_strength:0u;
    return avp_pc_gl_modal_finish_r835(v,avp_gl_complete_draw_r783(&v->gl_present,&v->gl_world,
        pixels,w,h,v->present_w,v->present_h,v->win_w,v->win_h,
        (int)(v->win_w-v->present_w)/2,(int)(v->win_h-v->present_h)/2,v->cfg.video_vsync,&effects));
}
/* Preserve native 320x228 intermediate sampling, including odd output sizes. */
static int avp_pc_gl_terminal_r837(AvpPcVideo *v)
{
    if(v->fb.width!=320u||v->fb.height!=228u||!avp_pc_gl_modal_allowed_r835(v))return 0;
    if(!v->gl_terminal_packet_r837)v->gl_terminal_packet_r837=malloc(AVP_TERM_WORDS_R837*sizeof(uint32_t));
    if(!avp_gpu_computer_packet_r837(&v->gpu,v->gl_terminal_packet_r837,AVP_TERM_WORDS_R837))return 0;
    AvpGLWorldEffects e={0};e.scan=v->cfg.scanlines;e.cache_modal_rgb_r836=1;e.terminal_packet_r837=1;
    if(!avp_pc_gl_modal_finish_r835(v,avp_gl_complete_draw_r783(&v->gl_present,&v->gl_world,
       v->gl_terminal_packet_r837,AVP_TERM_W_R837,AVP_TERM_H_R837,v->present_w,v->present_h,v->win_w,v->win_h,
       (int)(v->win_w-v->present_w)/2,(int)(v->win_h-v->present_h)/2,v->cfg.video_vsync,&e)))return 0;
    if(!v->gl_modal_terminals_r835++)diag_video_printf_r840("[OpenGL terminal R837] native indexed artwork and text layers composed on GPU.\n");
    return 1;
}
static int avp_pc_gl_modal_capture_r835(AvpPcVideo *v,AvpJaguarFramebuffer *target,int keep_gpu)
{
    AvpGLPresent *g=&v->gl_present;AvpGLDirectCacheR792 *d=&v->gl_direct;AvpGLWorld *s=&v->gl_world;
    const unsigned w=target->width,h=target->height;
    const u32 *lut=avp_pc_gl_modal_lut_r835();
    if(!v->gl_last_modal_valid_r835||!target->pixels||!w||!h||!lut||
       w!=v->gl_last_modal_w_r835||h!=v->gl_last_modal_h_r835||w!=d->w||h!=d->h||
       !avp_pc_gl_modal_allowed_r835(v)||d->context!=g->ctx||!d->tex[2]||w>v->win_w||h>v->win_h)return 0;
    AvpGLWorldEffects effects=v->gl_last_modal_effects_r835;
    memset(&effects.scan,0,sizeof effects.scan);effects.vignette=0;effects.crosshair_unit=0;
    if(!avp_gl_gpu_frame_draw_r793(g,s,d->tex[2],w,h,lut,w,h,v->win_w,v->win_h,0,0,v->cfg.video_vsync,&effects))return 0;
    void (*readpx)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpx))g->getproc((const unsigned char*)"glReadPixels");
    void (*readbuffer)(unsigned)=(__typeof__(readbuffer))g->getproc((const unsigned char*)"glReadBuffer");
    void (*bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
    void (*copytex)(unsigned,int,int,int,int,int,int,int)=(__typeof__(copytex))g->getproc((const unsigned char*)"glCopyTexSubImage2D");
    if(!readpx||!readbuffer||!bindfb){avp_gl_native_unbind(g);return 0;}
    const int y=(int)(v->win_h-h);bindfb(0x8ca8,0);readbuffer(0x0405); /* GL_BACK, not compositor front buffer */
    if(keep_gpu&&copytex){
        if(!s->modal_tex_r835){g->gentex(1,&s->modal_tex_r835);g->bindtex(0x0de1,s->modal_tex_r835);
            g->param(0x0de1,0x2800,0x2600);g->param(0x0de1,0x2801,0x2600);}
        else g->bindtex(0x0de1,s->modal_tex_r835);
        if(s->modal_tex_r835){
            if(s->modal_w_r835!=w||s->modal_h_r835!=h){
                g->image(0x0de1,0,0x8058,w,h,0,0x1908,0x1401,NULL);
                if(!g->error()){s->modal_w_r835=w;s->modal_h_r835=h;}
                else s->modal_w_r835=s->modal_h_r835=0;
            }
            if(s->modal_w_r835==w&&s->modal_h_r835==h){copytex(0x0de1,0,0,0,0,y,w,h);s->modal_valid_r835=!g->error();}
        }
    }
    /* Once per modal entry, not every gameplay or fade frame. */
    g->pixelstore(0x0d05,4);g->pixelstore(0x0d02,0);g->pixelstore(0x0d03,0);g->pixelstore(0x0d04,0);
    readpx(0,y,w,h,0x80e1,0x8367,target->pixels);
    const int ok=!g->error();g->bindtex(0x0de1,g->tex);avp_gl_native_unbind(g);
    if(!ok){s->modal_valid_r835=0;return 0;}
    for(unsigned yy=0;yy<h/2u;yy++)for(unsigned x=0;x<w;x++){
        const size_t a=(size_t)yy*w+x,b=(size_t)(h-1u-yy)*w+x;
        u32 t=target->pixels[a];target->pixels[a]=target->pixels[b];target->pixels[b]=t;
    }
    for(size_t i=0;i<(size_t)w*h;i++)target->pixels[i]&=0x00ffffffu;
    if(!v->gl_modal_captures_r835++)diag_video_printf_r840("[OpenGL modal R835] captured completed GPU scene at modal entry (%ux%u).\n",w,h);
    return 1;
}
static void avp_pc_gl_modal_source_r835(AvpPcVideo *v,AvpJaguarFramebuffer *target,int keep_gpu)
{
    if(avp_pc_gl_modal_capture_r835(v,target,keep_gpu))return;
    /* Reconstruct frozen camera on capture failure, without simulation. */
    AvpNewPauseView *p=&v->pause_view;
    if(p->valid&&p->maze&&target->pixels){
        avp_gpu_render_maze(&v->gpu,target,p->maze,p->mw,p->mh,p->x,p->y,p->angle,
            p->rom_ok,p->level,p->vbl,p->smooth,p->debug);
        diag_video_printf_r840("[OpenGL modal R835] GPU capture unavailable; reconstructed frozen reference scene.\n");
    }
}
static int avp_pc_gl_modal_fade_r835(AvpPcVideo *v,u16 mod,int black)
{
    AvpGLWorld *s=&v->gl_world;
    if(!s->modal_valid_r835||!s->modal_tex_r835||
       s->modal_w_r835!=v->gameplay_fade_width||s->modal_h_r835!=v->gameplay_fade_height||
       !avp_pc_gl_modal_allowed_r835(v))return 0;
    /* The software reference clears the whole signal at the endpoint.
     * Avoid replaying the frozen scene and CRY shader for a black frame. */
    if(black){
        static const u32 zero=0;
        if(avp_pc_gl_modal_rgb_r835(v,&zero,1u,1u))return 1;
        return 0;
    }
    const u32 *lut=avp_pc_gl_modal_lut_r835();if(!lut)return 0;
    AvpGLWorldEffects effects={0};effects.scan=v->cfg.scanlines;
    effects.vignette=v->cfg.vignette_enabled?v->cfg.vignette_strength:0u;
    effects.clut=(AvpDamagePresentationBlend){mod,mod,256u};effects.qconv=v->gpu.qconv;effects.qconv_size=v->gpu.qconv_size;
    effects.life_fade=black?128u:0u;
    if(!avp_pc_gl_modal_finish_r835(v,avp_gl_gpu_frame_draw_r793(&v->gl_present,s,s->modal_tex_r835,
        s->modal_w_r835,s->modal_h_r835,lut,v->present_w,v->present_h,v->win_w,v->win_h,
        (int)(v->win_w-v->present_w)/2,(int)(v->win_h-v->present_h)/2,v->cfg.video_vsync,&effects))){s->modal_valid_r835=0;return 0;}
    if(!v->gl_modal_fades_r835++)diag_video_printf_r840("[OpenGL modal R835] frozen-scene CRY fade on GPU; no per-step framebuffer transfer.\n");
    return 1;
}
#endif
