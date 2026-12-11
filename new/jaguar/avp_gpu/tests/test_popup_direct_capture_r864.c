/* R864: real shared HUD capture. Popup messages must use the ordered GPU
 * post-HUD packet, never force the complete world back to CPU rendering.
 * No retail ROM needed: synthetic glyphs/art exercise the exact capture. */
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>

s16 player_type=PT_HUMAN,show_mt=0,num_weps=0;
s16 nrg_x=0,nrg_y=0,nrg_barwidth=0,nrg_height=0;
u8 map_on=0;
AvpMapInfo map_info;
AvpAmmoInfo ammo_info[6];
static u32 msg_control=0xffffffu;
u32 avp_hudmsg_rgb24(void){return msg_control;}
/* The test owns a complete, blank source scene. */
int avp_world_scene_complete(const AvpWorldScenePacket *p){
    if(!p||!p->maze||!p->columns||!p->hits||!p->map_width||!p->map_height)return 0;
    for(unsigned x=0;x<p->width;x++)if(!p->columns[x].ready)return 0;
    return 1;
}
/* The unused original-system branches are linked but not executed in this
 * ROM-free fixture. Their signatures match the real shared interfaces. */
AvpAmp level1amps[AVP_NUM_AMPS];
AvpCocoonState cocoon_data[AVP_MAX_COCOONS];
s32 sin_ang,cos_ang;
u32 x_pos,y_pos;
s8 hud_bright;
s16 inwep_no,outwep_no,inwep_bright,outwep_bright,invis_bright,medpak_bright;
s16 nrg_width,nrg_nframes,fade_level;
u8 cur_weps,invis_stat,show_coords;
u16 pred_vision_vmode;
s32 score;
u8 acs_level;
s16 player_energy;
u32 avp_amp_slot_generation(unsigned slot){(void)slot;return 0;}
s32 sin_d0(u16 angle){(void)angle;return 0;}
s32 cos_d0(u16 angle){(void)angle;return 0;}
unsigned avp_hud_tracker_frame(void){return 0;}
unsigned avp_hud_energy_frame(void){return 0;}
unsigned avp_hud_energy_pixels(void){return 0;}
int avp_gpu_tracker_ring_bit(const u8 *brush,size_t sz,unsigned f,unsigned x,unsigned y){(void)brush;(void)sz;(void)f;(void)x;(void)y;return 0;}
unsigned avp_gpu_tracker_blip_index(s16 x,s16 z){(void)x;(void)z;return 0;}
s32 avp_presentation_interpolate_fixed(s32 p,s32 c,double a,s32 m){(void)p;(void)a;(void)m;return c;}
void avp_gpu_automap_hatch_completion(const AvpAvpGpuState *s,const u8 *maze,u16 mw,u16 mh,u8 done[4096]){
    (void)s;(void)maze;(void)mw;(void)mh;memset(done,0,4096);
}
void avp_gpu_automap_sample(u32 x,u32 y,s32 si,s32 co,unsigned w,unsigned h,int px,int py,int *sx,int *sy){
    (void)x;(void)y;(void)si;(void)co;(void)w;(void)h;*sx=px;*sy=py;
}
int main(void){
    enum {W=1920u,H=1080u};
    static u8 qconv[131072],font[64u*19u],art_rgb[427u*200u*3u],art_a[427u*200u];
    static u32 art_rgba[427u*200u];
    static AvpWorldRayColumn columns[W];
    static AvpWorldRayHit hit;
    static u8 maze[8];
    AvpWorldScenePacket scene={0};
    scene.width=W;scene.height=H;scene.columns=columns;scene.hits=&hit;
    scene.hit_capacity_per_column=1;scene.map_width=scene.map_height=1;scene.maze=maze;
    for(unsigned x=0;x<W;x++)columns[x].ready=1;
    for(unsigned i=0;i<sizeof(font);i++)font[i]=0xffu;
    memset(art_a,255,sizeof art_a);
    AvpGpuRgbImage art={0};art.width=427u;art.height=200u;art.rgb=art_rgb;art.alpha=art_a;
    AvpGpuExternalSprites *ext=calloc(1,sizeof(*ext));assert(ext);
    for(unsigned sp=0;sp<3;sp++){ext->wide_hud[sp]=&art;ext->wide_hud_rgba[sp]=art_rgba;}
    AvpAvpGpuState *s=calloc(1,sizeof(*s));assert(s);
    s->qconv=qconv;s->qconv_size=sizeof qconv;
    s->host_external_sprites=ext;s->host_widescreen_hud=1;s->host_widescreen_fov=1;
    s->hmsg_font=font;s->hmsg_font_size=sizeof font;
    for(unsigned sp=0;sp<3;sp++)s->hud_pal_cry[sp][17]=0xf37fu;
    for(unsigned i=0;i<3;i++){strcpy(s->hud_msg[i],"WARNING");s->hud_msg_x[i]=30u;}
    u32 *base=calloc(320u*228u*4u,sizeof(*base));assert(base);
    AvpTrackerTapeR824 packet={0};unsigned left,cw;
    unsigned cases=0;
    for(unsigned sp=0;sp<3;sp++)for(unsigned hires=0;hires<2;hires++)
      for(unsigned filtered=0;filtered<2;filtered++)for(unsigned fixed=0;fixed<2;fixed++){
        player_type=(s16)(sp*4u);
        s->host_hud_full_resolution=(unsigned char)hires;
        s->host_filter_mode=filtered?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;
        s->host_filter_mask=1u<<AVP_FILTER_HUD;
        s->hud_fixed_hue=(unsigned char)fixed;s->hud_msg_valid=7u;
        /* The ordinary no-popup path still works; popups select the existing
         * post-map packet, including when enhanced automap is disabled. */
        int ok=avp_gpu_capture_automap_r826(s,&scene,0,base,AVP_DIRECT_HUD_WORDS_R794,
                                            &left,&cw,&packet);
        if(!ok){fprintf(stderr,"R864 capture failure sp=%u full=%u filter=%u fixed=%u\n",
                       sp,hires,filtered,fixed);return 1;}
        assert(left==0u&&cw==W&&packet.map_words_r834>=9232u);
        assert(packet.words[8]==0x846u&&packet.words[15]>=9232u);
        const size_t glyph=(size_t)64u*320u+(sp?70u:64u)+30u;
        const u32 ink=packet.words[packet.words[15]+glyph];
        if(fixed)assert((ink&0x80000000u)!=0u);
        else assert(ink!=0u&&(ink&0x80000000u)==0u);
        assert(base[glyph*4u]==0u); /* message is NOT drawn in base ink */
        cases++;
      }
    /* The same packet carries AWA *before* popup text. A zero waveform
     * remains legal; its resource trailer must not overwrite the text. */
    player_type=PT_PREDATOR;s->host_hud_full_resolution=1;
    s->predator_scope_valid=1;s->host_hires_predator_awa=1;
    s->hud_fixed_hue=0;
    assert(avp_gpu_capture_automap_r826(s,&scene,0,base,AVP_DIRECT_HUD_WORDS_R794,
                                        &left,&cw,&packet));
    const size_t end=packet.map_words_r834;
    assert(end>=5u&&packet.words[end-5u]==0x8580aafau);
    assert(packet.words[15]>=9232u&&packet.words[15]<end-5u);
    assert(packet.words[packet.words[15]+64u*320u+100u]);
    cases++;
    /* R865: the Software/compatibility renderer must use the exact same
     * 4:3 popup plane as the shared GPU message tail. This is the real
     * widescreen compositor, not an isolated coordinate oracle. */
    {
        enum { SW=640u, SH=360u };
        static const char *const messages[3]={"COMBI STICK","DOOR JAMMED","ATTAINED"};
        static const unsigned positions[3]={64u,87u,110u};
        AvpJaguarFramebuffer output={0};output.width=SW;output.height=SH;
        output.pixels=malloc((size_t)SW*SH*sizeof(*output.pixels));assert(output.pixels);
        for(size_t i=0;i<(size_t)SW*SH;i++)output.pixels[i]=0x304050u;
        player_type=PT_PREDATOR;s->predator_scope_valid=0u;
        s->hud_fixed_hue=1u;s->hud_msg_valid=7u;
        for(unsigned line=0;line<3;line++){
            const unsigned count=(unsigned)strlen(messages[line]);
            strcpy(s->hud_msg[line],messages[line]);
            s->hud_msg_x[line]=(192u-count*13u)/2u;
        }
        assert(avp_gpu_overlay_wide_hud_r850(s,&output,maze,1u,1u,0,0,1,0,0,1,0u,NULL,SW));
        const unsigned left=(SW-((SH*4u+1u)/3u))/2u,center=(SH*4u+1u)/3u;
        for(unsigned line=0;line<3u;line++){
            const unsigned x0=70u+s->hud_msg_x[line],count=(unsigned)strlen(messages[line]);
            const unsigned py=(positions[line]+9u)*SH/228u;
            for(unsigned chr=0;chr<count;chr++){
                if(messages[line][chr]==' ')continue; /* retail 1bpp font skips spaces */
                const unsigned source_x=x0+chr*13u+5u;
                const unsigned px=left+(source_x*center+center/2u)/320u;
                const u32 got=output.pixels[(size_t)py*SW+px];
                if(got!=0xffff00u)fprintf(stderr,
                    "R865 software popup broken line=%u char=%u x=%u got=%06x\n",
                    line,chr,px,got);
                assert(got==0xffff00u);
            }
        }
        free(output.pixels);free(s->hud_native_tiles);s->hud_native_tiles=NULL;
        puts("R865 Software/compat Widescreen popup: COMBI STICK, DOOR JAMMED, ATTAINED are centered and continuous");
    }
    free(packet.words);free(base);free(s);free(ext);
    printf("PASS: %u wide HUD popup capture cases; ordered GPU text layer, all species, full-res on/off, filtering, fixed hue, Predator AWA\n",cases);
    return 0;
}
