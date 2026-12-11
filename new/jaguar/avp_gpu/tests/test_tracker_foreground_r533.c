/* Exercise actual native and high-resolution tracker rendering. Input brushes
 * are decoded from the user's own retail cartridge by the companion script. */
#include "../software_renderer.c"
#include <stdio.h>
AvpAmp level1amps[AVP_NUM_AMPS];
s16 player_type=PT_HUMAN,show_mt=1;
static unsigned frame;
unsigned avp_hud_tracker_frame(void){return frame;}
#define CHECK(c) do{if(!(c)){fprintf(stderr,"FAIL line %d: %s (frame %u)\n",__LINE__,#c,frame);return 1;}}while(0)
static u8 *load(const char *dir,int file,size_t n){
    char path[4096];snprintf(path,sizeof path,"%s/file%d.bin",dir,file);
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    u8 *p=malloc(n);if(!p||fread(p,1,n,f)!=n||fgetc(f)!=EOF){free(p);p=NULL;}fclose(f);return p;
}
/* Independent expected brush lookup, deliberately not the renderer helper. */
static int foreground(const AvpAvpGpuState *s,unsigned x,unsigned y){
    if(x>=16&&x<112&&y>=175&&y<200)return s->tracker_base2[(y-175)*96+x-16];
    if(x>=112&&x<128&&y>=198&&y<200)return s->tracker_basex[(y-198)*16+x-112];
    if(x>=24&&x<104&&y>=165&&y<175){
        unsigned p=s->tracker_kill[(y-165)*80+x-24];return p?(int)p:-1;
    }
    return -1;
}
int main(int argc,char **argv){
    static AvpAvpGpuState s;
    static u8 q[131072];
    static u32 native[320*228];
    const u32 bg=0x304050u;
    unsigned long long checks=0,visible=0,hdchecks=0,hdvisible=0,upper_overwrites=0;
    CHECK(argc==2);
    s.tracker_base1=load(argv[1],192,s.tracker_base1_size=6144);
    s.tracker_base2=load(argv[1],193,s.tracker_base2_size=2400);
    s.tracker_ring=load(argv[1],191,s.tracker_ring_size=7680);
    s.tracker_blips=load(argv[1],195,s.tracker_blips_size=56);
    s.tracker_basex=load(argv[1],196,s.tracker_basex_size=32);
    s.tracker_kill=load(argv[1],194,s.tracker_kill_size=800);
    CHECK(s.tracker_kill&&s.tracker_base1&&s.tracker_base2&&s.tracker_ring&&s.tracker_blips&&s.tracker_basex);
    AvpTrackerCanvas canvas;
    memset(&canvas,0xEC,sizeof canvas);
    tracker_restore_upper(&s,&canvas);
    for(unsigned y=111;y<175;y++)for(unsigned x=16;x<112;x++)
        CHECK(canvas.pixel[(y-111)*112+x-16]==s.tracker_base1[(y-111)*96+x-16]);
    memset(&canvas,0xEC,sizeof canvas);
    tracker_restore_lower(&s,&canvas);
    unsigned selective=0,holes=0,lowerzero=0,extension=0;
    for(unsigned y=111;y<200;y++)for(unsigned x=16;x<128;x++){
        int p=foreground(&s,x,y);
        CHECK(canvas.pixel[(y-111)*112+x-16]==(p<0?0xEC:p));
        CHECK(tracker_foreground_blocks(&s,x,y)==(p>=0));
        if(x>=24&&x<104&&y>=165&&y<175){if(p>=0)selective++;else holes++;}
        if(x<112&&y>=175&&p==0)lowerzero++;
        if(x>=112&&y>=198&&p>=0)extension++;
    }
    CHECK(selective==398&&holes==402&&lowerzero==174&&extension==32);
    for(size_t i=0;i<sizeof q;i+=2){q[i]=0x88;q[i+1]=64;}
    s.qconv=q;s.qconv_size=sizeof q;
    for(unsigned i=1;i<32;i++)s.hud_active_pal[0][i]=(u16)(i*3u);
    /* Contacts at centre, in front of the meter, near the ring, and at the
     * far edge. Distances remain in the original tracker range. */
    s.map_teammate_count=3;
    s.map_teammates[0]=(AvpGpuMapTeammate){0,0};
    s.map_teammates[1]=(AvpGpuMapTeammate){(u32)(-3*65536),0};
    s.map_teammates[2]=(AvpGpuMapTeammate){(u32)(-4*65536),0};
    AvpJaguarFramebuffer fb={320,228,native};
    for(frame=0;frame<8;frame++)for(unsigned h=0;h<256;h++){
        double a=h*2.0*M_PI/256.0,fx=cos(a),fy=sin(a);
        for(unsigned i=0;i<320*228;i++)native[i]=bg;
        overlay_motion_tracker(&s,&fb,0,0,fx,fy,-fy,fx);
        for(unsigned y=111;y<200;y++)for(unsigned x=16;x<128;x++){
            int p=foreground(&s,x,y);u32 actual=native[(y+14)*320+x];
            if(p>=0){u32 want=p?hud_rmw_pixel(&s,bg,s.hud_active_pal[0][p&31]):bg;
                if(actual!=want){fprintf(stderr,"foreground mismatch h=%u x=%u y=%u index=%d got=%06x want=%06x\n",h,x,y,p,actual,want);return 1;}checks++;
            }else if(actual!=bg){visible++;
                if(x<112&&y<175){unsigned u=s.tracker_base1[(y-111)*96+x-16];
                    if(u&&actual!=hud_rmw_pixel(&s,bg,s.hud_active_pal[0][u&31]))upper_overwrites++;
                }
            }
        }
    }
    CHECK(visible>0&&upper_overwrites>0);
    printf("PASS: retail late blits: %u selective writes, %u transparent mask cells, %u cleared lower cells, %u extension pixels; %llu observable upper-art overwrites\n",selective,holes,lowerzero,extension,upper_overwrites);
    const unsigned sizes[][2]={{640,456},{1920,1080},{2560,1440}};
    for(unsigned j=0;j<3;j++){
        unsigned w=sizes[j][0],h=sizes[j][1];size_t n=(size_t)w*h;
        u32 *pixels=malloc(n*sizeof(u32)),*mask=calloc(n,sizeof(u32));CHECK(pixels&&mask);
        AvpJaguarFramebuffer host={w,h,pixels};
        for(unsigned a=0;a<8;a++){
            memset(mask,0,n*sizeof(u32));for(size_t i=0;i<n;i++)pixels[i]=bg;
            double angle=a*2.0*M_PI/8.0,fx=cos(angle),fy=sin(angle);
            overlay_tracker_blips_hires(&s,&host,0,0,fx,fy,-fy,fx,mask,w);
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                unsigned nx=(unsigned)((uint64_t)x*320/w),ny=(unsigned)((uint64_t)y*228/h);
                size_t i=(size_t)y*w+x;
                if(ny>=14 && foreground(&s,nx,ny-14)>=0){CHECK(!mask[i]&&pixels[i]==bg);hdchecks++;}
                else if(mask[i])hdvisible++;
            }
        }
        free(mask);free(pixels);
    }
    CHECK(hdvisible>0);
    printf("PASS: %llu native foreground checks, %llu visible native dynamic pixels; %llu HD foreground checks, %llu visible enhanced contact pixels\n",checks,visible,hdchecks,hdvisible);
    free(s.tracker_kill);free(s.tracker_base1);free(s.tracker_base2);free(s.tracker_ring);free(s.tracker_blips);free(s.tracker_basex);
    return 0;
}
