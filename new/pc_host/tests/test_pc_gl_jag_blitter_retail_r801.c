/* Local retail-ROM check; no cartridge or derived pixels are distributed.
 * Reuse the original reference harness, including its exact JRISC check. */
#define main view3d_reference_main
#include "../../../tools/jagref/view3d_port_check.c"
#undef main
#include "../src/pc_gl_jag_blitter_r801.h"
#include "jaguar/cry.h"
#include <assert.h>
#include <time.h>
#define W801 320u
#define H801 228u
#define N801 (W801*H801)
static JagMachine capture;
static AvpJB801Queue commands;
static uint16_t seed[N801],readback[N801];
static int frame_overlap(uint32_t a,int w){
    a&=0xffffffu;if(a>=0x800000u)return 0;
    a&=0x1fffffu;return a<commands.frame_base+N801*2u&&a+(uint32_t)w>commands.frame_base;
}
static uint32_t capture_read(void *ctx,uint32_t a,int w){
    if(frame_overlap(a,w)){fprintf(stderr,"retail capture read aliases GPU framebuffer at %08x\n",a);exit(1);}
    if(a>=0xf02200u&&a<0xf022a0u){uint32_t v=0;assert(w==4&&jag_blitter_read(&((JagMachine*)ctx)->blit,a-0xf02200u,&v));return v;}
    return brd(ctx,a,w);
}
static void capture_write(void *ctx,uint32_t a,uint32_t v,int w){
    JagMachine *m=ctx;
    if(frame_overlap(a,w)){fprintf(stderr,"retail capture write aliases GPU framebuffer at %08x\n",a);exit(1);}
    if(a>=0xf02200u&&a<0xf022a0u){
        if(a==0xf02238u&&!(v&0x80u)){
            if(!avp_jb801_capture(&commands,&m->blit,v)){fprintf(stderr,"retail unsupported B_CMD %08x, flags %08x/%08x, dst %08x pixel %08x count %08x stop %x\n",v,m->blit.a1_flags,m->blit.a2_flags,m->blit.a2_base,m->blit.a2_pixel,m->blit.count,m->blit.stop);exit(1);}
        }else assert(w==4&&jag_blitter_write(&m->blit,a-0xf02200u,v));
        return;
    }
    bwr(ctx,a,v,w);
}
static void state_from_machine(AvpView3DState *s,JagMachine *m){
    memset(s,0,sizeof(*s));int bank=(int)((m->gpu.flags>>14)&1u);
    memcpy(s->r,m->gpu.reg[bank],sizeof s->r);memcpy(s->alt,m->gpu.reg[bank^1],sizeof s->alt);
    s->remain=m->gpu.remain;s->divoff=(int)(m->gpu.divctrl&1u);s->sort_head=jagm_read32(m,AVP_VIEW3D_SORT_HEAD_ADDR);
}
/* Present CRY framebuffer directly, using a static RGB lookup table. The
 * lookup table is initialized once; no CPU framebuffer is converted. */
static unsigned present_program,present_lut;
static int show_frame(AvpGLPresent *g,AvpJB801GL *gl){
    void (*active)(unsigned)=(__typeof__(active))g->getproc((const unsigned char*)"glActiveTexture");if(!active)return 0;
    if(!present_program){
    const char *vs="#version 430 core\nout vec2 uv;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=vec2(p.x,1-p.y);gl_Position=vec4(p*2-1,0,1);}";
    const char *fs="#version 430 core\nin vec2 uv;out vec4 color;layout(binding=0) uniform usampler2D frame;layout(binding=1) uniform sampler2D lut;void main(){uint c=texture(frame,uv).r;color=vec4(texelFetch(lut,ivec2(c&255u,c>>8u),0).rgb,1);}";
    unsigned v=avp_gl_shader_r702(g,0x8b31u,vs),f=avp_gl_shader_r702(g,0x8b30u,fs);if(!v||!f)return 0;
    unsigned program=g->createprogram();g->attach(program,v);g->attach(program,f);g->link(program);g->deleteshader(v);g->deleteshader(f);int ok=0;g->programiv(program,0x8b82,&ok);if(!ok)return 0;
    uint8_t *lut=malloc(65536u*3u);if(!lut)return 0;
    for(unsigned c=0;c<65536u;c++)avp_jaguar_cry16_to_rgb((uint16_t)c,lut+c*3u,lut+c*3u+1,lut+c*3u+2);
    
    unsigned t=0;g->gentex(1,&t);active(0x84c1u);g->bindtex(0x0de1u,t);g->pixelstore(0x0cf5u,1);g->image(0x0de1u,0,0x8051u,256,256,0,0x1907u,0x1401u,lut);free(lut);g->param(0x0de1u,0x2800u,0x2600u);g->param(0x0de1u,0x2801u,0x2600u);
    present_program=program;present_lut=t;}
    active(0x84c1u);g->bindtex(0x0de1u,present_lut);active(0x84c0u);g->bindtex(0x0de1u,gl->frame);g->use(present_program);g->bindvao(g->vao);g->viewport(0,0,640,456);g->draw(4,0,3);
    return !g->error()&&avp_gl_native_swap(g);
}
static void render_capture(AvpGLPresent *g,AvpJB801GL *gl,int verify,unsigned repeats,int sweep){
    AvpView3DState st,reference;
    if(verify){memcpy(&A,&BOOT,sizeof A);fix(&A);assert(!compare_view(0,&reference));}
    memcpy(&capture,&BOOT,sizeof BOOT);fix(&capture);state_from_machine(&st,&capture);
    commands.width=W801;commands.height=H801;commands.frame_base=jagm_read32(&capture,0x7fbcu);
    assert(commands.frame_base+N801*2u<=JAGM_RAM_SIZE&&!(commands.frame_base&7u));
    const uint64_t old_blits=capture.blit.blits,old_pixels=capture.blit.pixels_written;
    AvpView3DBus bus={&capture,capture_read,capture_write};
    avp_view3d_stage0(&st,&bus);avp_view3d_stage1(&st,&bus);avp_view3d_stage2(&st,&bus);
    assert(!st.fault&&commands.count>320&&capture.blit.blits==old_blits&&capture.blit.pixels_written==old_pixels);
    const uint32_t fb=commands.frame_base;
    assert(!memcmp(capture.ram+fb,BOOT.ram+fb,N801*2u));
    if(verify){assert(commands.count==nb);assert(!memcmp(&reference,&st,sizeof st));assert(!memcmp(capture.ram,B.ram,fb));assert(!memcmp(capture.ram+fb+N801*2u,B.ram+fb+N801*2u,JAGM_RAM_SIZE-fb-N801*2u));}
    if(verify)for(unsigned i=0;i<N801;i++)seed[i]=(uint16_t)((BOOT.ram[fb+i*2u]<<8)|BOOT.ram[fb+i*2u+1u]);
    gl->retail_map=1;
    assert(avp_jb801_gl_sources(g,gl,BOOT.ram,sizeof BOOT.ram,BOOT.rom,BOOT.rom_size));
    assert(avp_jb801_gl_frame(g,gl,W801,H801,verify?seed:NULL));
    if(!verify&&!sweep){
        void (*genq)(int,unsigned*)=(__typeof__(genq))g->getproc((const unsigned char*)"glGenQueries");
        void (*beginq)(unsigned,unsigned)=(__typeof__(beginq))g->getproc((const unsigned char*)"glBeginQuery");
        void (*endq)(unsigned)=(__typeof__(endq))g->getproc((const unsigned char*)"glEndQuery");
        void (*getq)(unsigned,unsigned,uint64_t*)=(__typeof__(getq))g->getproc((const unsigned char*)"glGetQueryObjectui64v");
        void (*delq)(int,const unsigned*)=(__typeof__(delq))g->getproc((const unsigned char*)"glDeleteQueries");
        assert(genq&&beginq&&endq&&getq&&delq);unsigned query=0;genq(1,&query);
        void (*finish)(void)=(__typeof__(finish))g->getproc((const unsigned char*)"glFinish");assert(finish);
        /* Warm up outside the measured interval. This is a benchmark-only
         * synchronization, not a per-frame rendering requirement. */
        assert(avp_jb801_gl_submit(g,gl,&commands));finish();
        struct timespec t0,t1;assert(!clock_gettime(CLOCK_MONOTONIC,&t0));beginq(0x88bfu,query);
        for(unsigned i=0;i<repeats;i++)assert(avp_jb801_gl_submit(g,gl,&commands));
        endq(0x88bfu);uint64_t ns=0;getq(query,0x8866u,&ns);delq(1,&query);finish();assert(!clock_gettime(CLOCK_MONOTONIC,&t1));
        double wall=(double)(t1.tv_sec-t0.tv_sec)*1e3+(double)(t1.tv_nsec-t0.tv_nsec)/1e6;
        /* Only a 4-byte diagnostic status is downloaded, not the frame. */
        uint32_t errors=0;gl->bindbuf(0x90d2u,gl->ssbo[4]);gl->getbuf(0x90d2u,0,4,&errors);assert(!errors&&!g->error());
        printf("R801 GPU-only repeated captured scene: %u timed dispatches (+1 warmup), %.3f ms mean wall time (CPU binning, streaming, GPU completion), %llu bytes initial sources, zero CPU reference renders or rendered-frame uploads/readbacks after entry.\n",repeats,wall/repeats,(unsigned long long)gl->source_bytes);
        if(ns && (double)ns/1e6<=wall*1.25)printf("R801 GPU timer: %.3f ms mean queue interval (includes streaming/barriers).\n",(double)ns/(1e6*repeats));
        else puts("R801 GPU timer invalid or unavailable; no GPU-time claim.");
    }else assert(avp_jb801_gl_submit(g,gl,&commands));
    if(verify){uint32_t errors=0;assert(avp_jb801_gl_readback(g,gl,readback,&errors)&&!errors);
        for(unsigned i=0;i<N801;i++){unsigned e=(B.ram[fb+i*2u]<<8)|B.ram[fb+i*2u+1u];if(readback[i]!=e){fprintf(stderr,"retail pixel %u,%u GPU=%04x reference=%04x\n",i%W801,i/W801,readback[i],e);exit(1);}}}
    assert(show_frame(g,gl));
    printf("R801 retail field %llu: %zu original graphical Blitter commands, %llu destination operations, %llu command/bin bytes, GPU output %s, CPU Blitter pixel loops during command capture: zero.\n",(unsigned long long)BOOT.frames,commands.count,(unsigned long long)commands.pixels_requested,(unsigned long long)gl->command_bytes,verify?"EXACT (72960 CRY16 words)":"submitted (no CPU oracle)");
    avp_jb801_queue_free(&commands);
}
int main(int argc,char **argv){
    int verify=1,sweep=0;unsigned repeats=1;
    if(argc>=4&&!strcmp(argv[argc-2],"--gpu-only")){char *end=NULL;unsigned long n=strtoul(argv[argc-1],&end,10);if(!end||*end||!n||n>10000u)return 2;repeats=(unsigned)n;verify=0;argc-=2;}
    if(argc>=4&&(!strcmp(argv[argc-2],"--camera-sweep")||!strcmp(argv[argc-2],"--gpu-camera-sweep"))){
        verify=!strcmp(argv[argc-2],"--camera-sweep");char *end=NULL;unsigned long n=strtoul(argv[argc-1],&end,10);if(!end||*end||!n||n>360u)return 2;repeats=(unsigned)n;sweep=1;argc-=2;}
    if(argc<2||argc>4){fprintf(stderr,"usage: %s AVP.jag [field=2199] [input] [--gpu-only repeats | --camera-sweep views | --gpu-camera-sweep views]\n",argv[0]);return 2;}
    unsigned field=argc>2?(unsigned)strtoul(argv[2],NULL,10):2199u;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    uint8_t *rom=malloc(4194304u);if(!rom||fread(rom,1,4194304u,f)!=4194304u||fgetc(f)!=EOF){fclose(f);return 2;}fclose(f);
    if(avp_view3d_rom_fingerprint(rom,4194304u)!=UINT64_C(0x1bcb3230db41aa47)){
        /* Strong SHA-256 is checked by the accompanying script. Use the
         * verified fingerprint here as an additional format guard. */
        fprintf(stderr,"R801 cartridge fingerprint mismatch: %016llx\n",(unsigned long long)avp_view3d_rom_fingerprint(rom,4194304u));return 2;}
    assert(!jagm_init(&BOOT,rom,4194304u));
    static const unsigned presses[]={950,1150,1400,1700,2000};
    while(BOOT.frames<field){uint32_t mask=0;
        for(unsigned i=0;i<5;i++)if(BOOT.frames>=presses[i]&&BOOT.frames<presses[i]+6u)mask=0x20000u;
        const char *p=argc>3?argv[3]:NULL;while(p&&*p&&*p!='-'){unsigned start,len;unsigned long mk;int used=0;if(sscanf(p,"%u:%u:%lx%n",&start,&len,&mk,&used)<3)break;if(BOOT.frames>=start&&BOOT.frames-start<len)mask|=(uint32_t)mk;p+=used;if(*p==',')p++;}
        jagm_set_pad(&BOOT,0,mask);jagm_run_frames(&BOOT,1);if(BOOT.halted){fprintf(stderr,"reference boot halted\n");return 1;}}
    if(!jagm_run_until_gpu_pc(&BOOT,0xf03000u,field,field+40u)){fprintf(stderr,"VIEW3D entry not reached\n");return 1;}
    Display *d=XOpenDisplay(NULL);if(!d)return 77;int screen=DefaultScreen(d);Window win=XCreateSimpleWindow(d,RootWindow(d,screen),0,0,640,456,0,0,0);XMapWindow(d,win);XSync(d,False);
    AvpGLPresent g={0};AvpJB801GL gl={0};if(!avp_gl_open_r702(&g,d,win,screen)||!avp_gl_native_bind(&g,640,456)||!avp_jb801_gl_init(&g,&gl)){fprintf(stderr,"OpenGL 4.3 compute unavailable\n");return 77;}
    printf("R802 retail renderer: %s\n",g.device);
    if(sweep){
        const uint32_t angle=jagm_read32(&BOOT,0x7fb8u);struct timespec a,b;
        clock_gettime(CLOCK_MONOTONIC,&a);
        for(unsigned i=0;i<repeats;i++){
            jagm_write32(&BOOT,0x7fb8u,angle+i*0x01000000u);
            render_capture(&g,&gl,verify,1,1);
        }
        uint32_t flags=0;gl.bindbuf(0x90d2u,gl.ssbo[4]);gl.getbuf(0x90d2u,0,4,&flags);assert(!flags&&!g.error());
        clock_gettime(CLOCK_MONOTONIC,&b);double ms=(b.tv_sec-a.tv_sec)*1e3+(b.tv_nsec-a.tv_nsec)/1e6;
        printf("R802 changing camera sweep: %u views, %llu bytes source uploads, %llu bytes unchanged source pages, %llu upload calls, %.3f ms/view (%s, includes swap).\n",repeats,(unsigned long long)gl.source_bytes,(unsigned long long)gl.source_reused_bytes,(unsigned long long)gl.source_upload_calls,ms/repeats,verify?"with CPU oracle":"no CPU raster oracle or framebuffer readback");
    }else render_capture(&g,&gl,verify,repeats,0);
    if(present_program)gl.deleteprogram(present_program);if(present_lut)gl.deletetex(1,&present_lut);
    avp_jb801_gl_free(&gl);avp_gl_close_r702(&g);XDestroyWindow(d,win);XCloseDisplay(d);free(rom);return 0;
}
