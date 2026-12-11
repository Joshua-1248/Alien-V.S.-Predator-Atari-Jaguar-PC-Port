/* Actual retail glyph coverage and replacement HUD ownership. The scene
 * beneath text is synthetic, including colors equal to the text itself. */
#include "../software_renderer.c"
#include <stdio.h>
s16 player_type=PT_HUMAN,show_mt=0,num_weps=0;
s16 nrg_x=0,nrg_y=0,nrg_barwidth=0,nrg_height=0;
u8 map_on=0;
AvpMapInfo map_info;
AvpAmmoInfo ammo_info[6];
static u32 msg_step=1;
u32 avp_hudmsg_rgb24(void){return msg_step;}
#define CHECK(c) do{if(!(c)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#c);return 1;}}while(0)
static u32 be32(const u8 *p){return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|p[3];}
static u32 blend_expected(const u8 *glyphs,unsigned w,unsigned h,unsigned x,unsigned y,u32 bg,int linear){
    const u32 ink=0x00ff00u;
    if(!linear)return glyphs[(size_t)((uint64_t)y*228/h)*320+((uint64_t)x*320/w)]?ink:bg;
    double tx=((double)x+.5)*320/w-.5,ty=((double)y+.5)*228/h-.5;
    int nx=(int)floor(tx),ny=(int)floor(ty);double fx=tx-nx,fy=ty-ny;
    double r=0,g=0,b=0;
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
        int xx=nx+i,yy=ny+j;double weight=(i?fx:1-fx)*(j?fy:1-fy);
        u32 c=(xx>=0&&xx<320&&yy>=0&&yy<228&&glyphs[yy*320+xx])?ink:bg;
        r+=weight*((c>>16)&255);g+=weight*((c>>8)&255);b+=weight*(c&255);
    }
    return ((u32)(r+.5)<<16)|((u32)(g+.5)<<8)|(u32)(b+.5);
}
int main(int argc,char **argv){
    CHECK(argc==2); FILE *f=fopen(argv[1],"rb");CHECK(f);u8 *rom=malloc(4194304);CHECK(rom&&fread(rom,1,4194304,f)==4194304);fclose(f);
    u32 hp=be32(rom+0x15c34)-0x800000u,np=be32(rom+0x15c38)-0x800000u;
    CHECK(hp<np&&np<=4194304&&np-hp>=64*19);
    static AvpAvpGpuState s; s.hmsg_font=rom+hp;s.hmsg_font_size=np-hp;
    static u32 before[320*228],after[320*228];static u8 glyphs[320*228];
    /* Retail $D7B8..$D806 toggles each message line independently.
       Use the actual ROM font and all eight control combinations. */
    static u32 line_pixels[320*228];
    AvpJaguarFramebuffer line_fb={320,228,line_pixels};
    unsigned long long line_checks=0;
    s.hud_msg_valid=7;
    for(unsigned l=0;l<3;l++){strcpy(s.hud_msg[l],"A");s.hud_msg_x[l]=89;}
    for(unsigned combo=0;combo<8;combo++){
        msg_step=0;
        for(unsigned l=0;l<3;l++)if(combo&(1u<<l))msg_step|=(0x31u+l)<<(16u-8u*l);
        for(size_t j=0;j<320u*228u;j++)line_pixels[j]=0x314159u;
        draw_hud_messages_native(&s,&line_fb);
        for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){
            u32 expected=0x314159u;
            for(unsigned l=0;l<3;l++)if((combo&(1u<<l))&&y>=64+23*l&&y<83+23*l&&x>=153&&x<165){
                unsigned gx=x-153,gy=y-64-23*l;
                if(rom[hp+gy*64+gx/8]&(0x80u>>(gx%8)))expected=0x00ff00u;
            }
            CHECK(line_pixels[y*320+x]==expected);line_checks++;
        }
    }
    printf("PASS %llu retail glyph pixel checks for eight independent line masks\n",line_checks);
    msg_step=1;
    s.hud_msg_valid=4;strcpy(s.hud_msg[2],"WARNING");s.hud_msg_x[2]=0;
    unsigned glyph_count=0,tracker_overlap=0;
    const char *word="WARNING";
    for(unsigned k=0;word[k];k++)for(unsigned y=0;y<19;y++)for(unsigned x=0;x<12;x++){
        unsigned sx=(unsigned)(word[k]-'A')*13+x;
        if(rom[hp+y*64+sx/8]&(0x80u>>(sx%8))){unsigned dx=64+13*k+x,dy=110+y;glyphs[dy*320+dx]=1;glyph_count++;if(dx<112&&dy>=125)tracker_overlap++;}
    }
    CHECK(glyph_count>0&&tracker_overlap>0);
    /* Every cell must be protected, including when no cocoon is active. */
    unsigned protected=0;
    for(int y=14;y<214;y++)for(int x=0;x<320;x++){
        int cell=x>=44&&x<76&&((y>=90&&y<122)||(y>=130&&y<162)||(y>=170&&y<202));
        if(cell){CHECK(hud_dynamic_pixel(1,x,y));protected++;}
    }
    CHECK(protected==3072);CHECK(!hud_dynamic_pixel(1,43,90));CHECK(!hud_dynamic_pixel(1,76,90));
#ifdef AVP_HUD_SPARSE_GCC
    s.host_hud_replay_storage=avp_hud_replay_allocate(320*228);
    AvpHudRmwOps *ops=avp_hud_replay_begin(s.host_hud_replay_storage,320*228,1);
#else
    AvpHudRmwOps *ops=calloc(320*228,sizeof(*ops));s.host_hud_replay_storage=ops;
#endif
    CHECK(ops);unsigned long long comparisons=0;
    const unsigned sizes[][2]={{640,456},{1440,1080},{1920,1440},{1365,768}};
    for(unsigned z=0;z<4;z++){
        unsigned w=sizes[z][0],h=sizes[z][1],stride=w+7;size_t n=(size_t)w*h;
        u32 *pix=malloc(n*4),*mask=malloc((size_t)stride*h*4);CHECK(pix&&mask);AvpJaguarFramebuffer fb={w,h,pix};
        for(int linear=0;linear<2;linear++)for(int blink=0;blink<2;blink++)for(int micro=0;micro<2;micro++){
            s.host_filter_mode=linear?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;s.host_filter_mask=1u<<AVP_FILTER_HUD;s.host_game_micro_optimization=micro;msg_step=!blink;
            for(size_t i=0;i<n;i++)pix[i]=i%7?0x725042u:0x00ff00u;
            for(size_t i=0;i<(size_t)stride*h;i++)mask[i]=i%stride>=w?0x12345678u:0;
            overlay_hud_messages_last(&s,&fb,before,after,ops,mask,stride);
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                size_t i=(size_t)y*w+x;u32 bg=i%7?0x725042u:0x00ff00u;
                u32 expected=blink?bg:blend_expected(glyphs,w,h,x,y,bg,linear);
                CHECK(pix[i]==expected);if(!blink&&!linear&&glyphs[(size_t)((uint64_t)y*228/h)*320+((uint64_t)x*320/w)])CHECK(mask[(size_t)y*stride+x]==1);
                if(blink)CHECK(!mask[(size_t)y*stride+x]);comparisons++;
            }
            for(unsigned y=0;y<h;y++)for(unsigned x=w;x<stride;x++)CHECK(mask[(size_t)y*stride+x]==0x12345678u);
        }
        free(pix);free(mask);
    }
    static AvpGpuExternalSprites ext;
    static u8 rgb_bytes[640*400*3],alpha_bytes[640*400];
    memset(rgb_bytes,0x99,sizeof rgb_bytes);memset(alpha_bytes,255,sizeof alpha_bytes);
    AvpGpuRgbImage png={640,400,rgb_bytes,NULL,alpha_bytes};
    int enabled=1;ext.hud[1]=&png;s.host_external_sprites=&ext;s.host_world_tex_enabled=&enabled;
    player_type=PT_ALIEN;
    unsigned long long png_checks=0;
    for(unsigned z=0;z<4;z++){
        unsigned w=sizes[z][0],h=sizes[z][1];size_t n=(size_t)w*h;
        u32 *pix=malloc(n*4),*mask=calloc(n,4);CHECK(pix&&mask);AvpJaguarFramebuffer fb={w,h,pix};
        for(int linear=0;linear<2;linear++){
            memset(mask,0,n*4);for(size_t i=0;i<n;i++)pix[i]=0x314159u;
            s.host_filter_mode=linear?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;
            CHECK(draw_hud_static_png(&s,&fb,mask,w));unsigned painted=0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                unsigned nx=linear?(unsigned)(((double)x+.5)*320/w):(unsigned)((uint64_t)x*320/w);
                unsigned ny=linear?(unsigned)(((double)y+.5)*228/h):(unsigned)((uint64_t)y*228/h);
                size_t at=(size_t)y*w+x;
                if(nx>=44&&nx<76&&((ny>=90&&ny<122)||(ny>=130&&ny<162)||(ny>=170&&ny<202))){CHECK(pix[at]==0x314159u&&!mask[at]);png_checks++;}
                if(mask[at])painted++;
            }
            CHECK(painted>0);
        }
        free(pix);free(mask);
    }
    printf("PASS %llu replacement PNG cocoon-cell protection checks\n",png_checks);
    printf("PASS %u cocoon cells, %u retail glyph pixels (%u in tracker region), %llu output comparisons\n",protected,glyph_count,tracker_overlap,comparisons);
    free(s.host_hud_replay_storage);free(rom);return 0;
}
