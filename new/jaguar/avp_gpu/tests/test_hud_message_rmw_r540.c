/* R540: retail glyphs and palette inks; actual PC native and scaled message paths. */
#include "../software_renderer.c"
#include <zlib.h>
#include <assert.h>
s16 player_type=PT_HUMAN;
static u32 msg_step;
u32 avp_hudmsg_rgb24(void){return msg_step;}
static unsigned be32r(const u8 *p){return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|p[3];}
static u32 backdrop(size_t i){return (u32)((i*0x329d2b1u+0x725042u)&0xffffffu);}
static u32 apply_ref(u32 bg,u16 ink,const u8 *q){
    u16 a=avp_jaguar_rgb_to_cry_qconv((u8)(bg>>16),(u8)(bg>>8),(u8)bg,q,131072);
    int y=(a&255)+(int)(int8_t)ink;
    int c=(a>>12)+(int)(int8_t)(ink>>8&240)/16;
    int r=((a>>8)&15)+(int)(int8_t)((ink>>4)&240)/16;
    if(y<0)y=0;if(y>255)y=255;if(c<0)c=0;if(c>15)c=15;if(r<0)r=0;if(r>15)r=15;
    u8 rr,gg,bb;avp_jaguar_cry16_to_rgb((u16)((c<<12)|(r<<8)|y),&rr,&gg,&bb);
    return ((u32)rr<<16)|((u32)gg<<8)|bb;
}
static u8 glyphs[320*228];
static void mark(const u8 *font,int species,unsigned combo){
    memset(glyphs,0,sizeof glyphs);
    for(unsigned l=0;l<3;l++)if(combo&(1u<<l))for(unsigned y=0;y<19;y++)for(unsigned x=0;x<12;x++)
        if(font[y*64+x/8]&(128u>>(x%8)))glyphs[(64+23*l+y)*320+(species?70:64)+89+x]=1;
}
static u32 expected(const u8 *q,u16 ink,int linear,unsigned w,unsigned h,unsigned x,unsigned y,u32 bg){
    if(!linear)return glyphs[(size_t)((uint64_t)y*228/h)*320+((uint64_t)x*320/w)]?apply_ref(bg,ink,q):bg;
    double tx=((double)x+.5)*320/w-.5,ty=((double)y+.5)*228/h-.5;
    int nx=(int)floor(tx),ny=(int)floor(ty);double fx=tx-nx,fy=ty-ny;
    double r=0,g=0,b=0;u32 blended=apply_ref(bg,ink,q);int touched=0;
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
        int xx=nx+i,yy=ny+j;double weight=(i?fx:1-fx)*(j?fy:1-fy);
        int cov=xx>=0&&xx<320&&yy>=0&&yy<228&&glyphs[yy*320+xx];
        u32 c=cov?blended:bg;touched|=cov;
        r+=weight*((c>>16)&255);g+=weight*((c>>8)&255);b+=weight*(c&255);
    }
    return touched?((u32)(r+.5)<<16)|((u32)(g+.5)<<8)|(u32)(b+.5):bg;
}
int main(int argc,char **argv){
    assert(argc==2); FILE *f=fopen(argv[1],"rb");assert(f);u8 *rom=malloc(4194304),*q=malloc(131072);assert(rom&&q&&fread(rom,1,4194304,f)==4194304);fclose(f);
    assert(!memcmp(rom+0x3fa650,"GZIP",4));z_stream z={0};z.next_in=rom+0x3fa658;z.avail_in=be32r(rom+0x3fa654);z.next_out=q;z.avail_out=131072;assert(inflateInit2(&z,31)==Z_OK);assert(inflate(&z,Z_FINISH)==Z_STREAM_END&&z.total_out==131072);inflateEnd(&z);
    static AvpAvpGpuState s; s.qconv=q;s.qconv_size=131072;s.hmsg_font=rom+be32r(rom+0x15c34)-0x800000;s.hmsg_font_size=be32r(rom+0x15c38)-be32r(rom+0x15c34);s.hud_msg_valid=7;
    static u32 before[320*228],after[320*228];
    for(unsigned l=0;l<3;l++){strcpy(s.hud_msg[l],"A");s.hud_msg_x[l]=89;}
    ensure_cry_rgb_table();
#ifdef AVP_HUD_SPARSE_GCC
    s.host_hud_replay_storage=avp_hud_replay_allocate(320*228);
    AvpHudRmwOps *ops=avp_hud_replay_begin(s.host_hud_replay_storage,320*228,0);
#else
    AvpHudRmwOps *ops=calloc(320*228,sizeof(*ops));s.host_hud_replay_storage=ops;
#endif
    assert(ops);unsigned long long native_checks=0,scaled_checks=0,mask_checks=0;
    static const unsigned sizes[][2]={{640,456},{1365,768},{1920,1080},{2560,1440}};
    static const u16 inks[]={0xf37f,0xff7f,0x327f};
    for(unsigned sp=0;sp<3;sp++){
        unsigned off=0x387800+sp*72;assert(!memcmp(rom+off,"NONE",4)&&be32r(rom+off+4)==64);
        for(unsigned k=0;k<32;k++)s.hud_pal_cry[sp][k]=(u16)((rom[off+8+2*k]<<8)|rom[off+9+2*k]);
        avp_jaguar_build_hud_rmw_palette(s.hud_pal_cry[sp],64,s.hud_active_pal[sp]);
        assert(s.hud_active_pal[sp][17]==inks[sp]);player_type=(s16)(4*sp);
        printf("species %u retail palette %04x adjusted ink %04x\n",sp,s.hud_pal_cry[sp][17],inks[sp]);
        for(unsigned combo=0;combo<8;combo++){
            msg_step=0;for(unsigned l=0;l<3;l++)if(combo&(1u<<l))msg_step|=255u<<(16-8*l);mark(s.hmsg_font,sp,combo);
            for(unsigned micro=0;micro<2;micro++)for(unsigned fixed=0;fixed<2;fixed++){
                s.host_game_micro_optimization=micro;s.hud_fixed_hue=fixed;
                AvpJaguarFramebuffer fb={320,228,after};for(size_t i=0;i<320u*228u;i++)after[i]=backdrop(i);
                draw_hud_messages_native(&s,&fb);
                for(size_t i=0;i<320u*228u;i++){
                    u32 want=glyphs[i]?(fixed?avp_pc_popup_ink_for_species(player_type):apply_ref(backdrop(i),inks[sp],q)):backdrop(i);
                    if(after[i]!=want){fprintf(stderr,"native mismatch sp=%u combo=%u micro=%u fixed=%u offset=%zu got=%06x want=%06x\n",sp,combo,micro,fixed,i,after[i],want);return 1;}native_checks++;
                }
            }
        }
        s.hud_fixed_hue=0;msg_step=0xff00ff;mark(s.hmsg_font,sp,5);
        for(unsigned t=0;t<4;t++){
            unsigned w=sizes[t][0],h=sizes[t][1];size_t n=(size_t)w*h;u32 *pixels=malloc(n*4),*mask=malloc(n*4);assert(pixels&&mask);AvpJaguarFramebuffer fb={w,h,pixels};
            for(unsigned linear=0;linear<2;linear++)for(unsigned micro=0;micro<2;micro++){
                s.host_game_micro_optimization=micro;s.host_filter_mode=linear?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;s.host_filter_mask=1u<<AVP_FILTER_HUD;
                for(size_t i=0;i<n;i++)pixels[i]=backdrop(i);memset(mask,0,n*4);
                overlay_hud_messages_last(&s,&fb,before,after,ops,mask,w);
                for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                    size_t i=(size_t)y*w+x;u32 want=expected(q,inks[sp],linear,w,h,x,y,backdrop(i));
                    if(pixels[i]!=want){fprintf(stderr,"scaled mismatch sp=%u %ux%u linear=%u micro=%u x=%u y=%u got=%06x want=%06x\n",sp,w,h,linear,micro,x,y,pixels[i],want);return 1;}scaled_checks++;
                    if(!linear){unsigned cov=glyphs[(size_t)((uint64_t)y*228/h)*320+((uint64_t)x*320/w)];assert(mask[i]==cov);mask_checks++;}
                }
            }
            free(pixels);free(mask);
        }
    }
    printf("PASS %llu native, %llu scaled and %llu explicit coverage comparisons\n",native_checks,scaled_checks,mask_checks);
    free(s.host_hud_replay_storage);free(rom);free(q);return 0;
}
