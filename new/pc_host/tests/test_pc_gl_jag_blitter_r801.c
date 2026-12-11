/* ROM-free native VIEW3D register stream. Reuse the independent existing
 * synthetic fixture without editing the original test or copying its code. */
#define main reference_view3d_main
#include "../../../tests/test_view3d_port_s25.c"
#undef main
#include "../src/pc_gl_jag_blitter_r801.h"
#include <assert.h>
#include <time.h>
#define FB 0x0b9600u
#define FW 320u
#define FH 228u
#define FP (FW*FH)
static AvpJB801Queue queue;
static JagBlitter expected[8192];
static size_t expected_n,shadow_n;
static uint8_t ram_before[sizeof sys.ram],ram_after[sizeof sys.ram];
static uint16_t initial[FP],actual[FP];
static uint64_t commands_total,pixels_total,actors_total,fills_total,shade_total;
static unsigned wall_types[16];
static void observe(void *ctx,const JagBlitter *b){
    (void)ctx;assert(expected_n<sizeof expected/sizeof expected[0]);
    expected[expected_n++]=*b;
}
static int hits_frame(uint32_t a,int w){a&=0xffffffu;return a<FB+FP*2u&&a+(uint32_t)w>FB;}
static uint32_t shadow_read(void *ctx,uint32_t a,int w){
    assert(!hits_frame(a,w));return bus_rd(ctx,a,w);
}
static void shadow_write(void *ctx,uint32_t a,uint32_t v,int w){
    Sys *s=ctx;assert(!hits_frame(a,w));
    if(a==0xf02238u&&!(v&0x80u)){
        assert(w==4&&shadow_n<expected_n);
        const JagBlitter *ref=&expected[shadow_n];
        /* Check real pointer readback at every subsequent command, not
         * just an observer replay of the already software-rendered frame. */
        assert(v==ref->cmd);
#define SAME(f) if(s->blit.f!=ref->f){fprintf(stderr,"R801 command %zu %s %x != %x\n",shadow_n,#f,(unsigned)s->blit.f,(unsigned)ref->f);abort();}
        SAME(a1_base);SAME(a1_flags);SAME(a1_pixel);SAME(a1_fpixel);SAME(a1_inc);SAME(a1_finc);
        SAME(a2_base);SAME(a2_flags);SAME(a2_pixel);SAME(count);SAME(patd);SAME(iinc);
#undef SAME
        if(!avp_jb801_capture(&queue,&s->blit,v)){
            fprintf(stderr,"R801 rejected native command %zu: cmd=%08x f1=%08x f2=%08x p2=%08x count=%08x\n",shadow_n,v,s->blit.a1_flags,s->blit.a2_flags,s->blit.a2_pixel,s->blit.count);abort();}
        shadow_n++;return;
    }
    bus_wr(ctx,a,v,w);
}
static void run_scene(AvpView3DState *st){
    AvpView3DBus bus={&sys,shadow_read,shadow_write};
    avp_view3d_stage0(st,&bus);avp_view3d_stage1(st,&bus);avp_view3d_stage2(st,&bus);
}
static void fixture(AvpGLPresent *g,AvpJB801GL *gl,unsigned v){
    AvpView3DState ref,shadow;
    lcg=1000u+v;build_scene(&ref);w32(0x7FB8u,v*0x0AAAAAABu);
    /* Nonzero initial memory exposes unfilled pixels, not just black. */
    for(unsigned i=0;i<FP;i++){initial[i]=(uint16_t)(i*1237u+v);sys.ram[FB+i*2u]=(uint8_t)(initial[i]>>8);sys.ram[FB+i*2u+1]=(uint8_t)initial[i];}
    memcpy(ram_before,sys.ram,sizeof ram_before);
    expected_n=0;sys.blit.on_blit=observe;
    render(&ref);assert(!ref.fault&&expected_n>320);
    memcpy(ram_after,sys.ram,sizeof ram_after);
    const uint32_t end1=sys.blit.a1_pixel,endf=sys.blit.a1_fpixel,end2=sys.blit.a2_pixel;
    lcg=1000u+v;build_scene(&shadow);w32(0x7FB8u,v*0x0AAAAAABu);memcpy(sys.ram,ram_before,sizeof ram_before);
    shadow_n=0;queue.width=FW;queue.height=FH;queue.frame_base=FB;
    run_scene(&shadow);assert(!shadow.fault&&shadow_n==expected_n&&queue.count==expected_n);
    assert(sys.blit.blits==0&&sys.blit.pixels_written==0);
    assert(sys.blit.a1_pixel==end1&&sys.blit.a1_fpixel==endf&&sys.blit.a2_pixel==end2);
    assert(!memcmp(sys.ram+FB,ram_before+FB,FP*2u));
    assert(!memcmp(sys.ram,ram_after,FB));
    assert(!memcmp(sys.ram+FB+FP*2u,ram_after+FB+FP*2u,sizeof sys.ram-FB-FP*2u));
    assert(!memcmp(&shadow,&ref,sizeof ref));
    /* Immutable input from before any VIEW3D CPU command preparation. */
    assert(avp_jb801_gl_sources(g,gl,ram_before,sizeof ram_before,sys.cart,sizeof sys.cart));
    assert(avp_jb801_gl_frame(g,gl,FW,FH,initial));
    assert(avp_jb801_gl_submit(g,gl,&queue));uint32_t errors=0;
    assert(avp_jb801_gl_readback(g,gl,actual,&errors));assert(!errors);
    for(unsigned i=0;i<FP;i++){
        unsigned ex=((unsigned)ram_after[FB+i*2u]<<8)|ram_after[FB+i*2u+1];
        if(actual[i]!=ex){for(size_t z=0;z<queue.count;z++){AvpJB801Command *c=&queue.commands[z]; unsigned px=i%FW,py=i/FW;if(px>=c->x&&px-c->x<c->w&&py>=c->y&&py-c->y<c->h){unsigned k=c->mode==1?px-c->x:py-c->y;unsigned sx=((c->fx+c->dx*k)>>16)&0x7fff,sy=((c->fy+c->dy*k)>>16)&0xfff;unsigned a=(c->base+2*(sy*c->src_width+sx))&0xffffff;fprintf(stderr,"match %zu mode %u k %u addr %x shade %d pattern %x old %x new %x\n",z,c->mode,k,a,(int)c->shade,c->pattern,a+1<sizeof ram_before?ram_before[a]*256u+ram_before[a+1]:0,a+1<sizeof ram_after?ram_after[a]*256u+ram_after[a+1]:0);}}fprintf(stderr,"R801 view %u pixel %u,%u: GPU %04x expected %04x\n",v,i%FW,i/FW,actual[i],ex);abort();}
    }
    commands_total+=queue.count;pixels_total+=queue.pixels_requested;
    for(size_t i=0;i<queue.count;i++){unsigned m=queue.commands[i].mode;if(m==0)fills_total++;else if(m==3)actors_total++;else shade_total++;}
    for(unsigned i=0;i<16;i++)wall_types[i]+=ref.wall_type_hits[i];
    if(v==0)printf("R801 first view: %zu native blits, %llu destination operations, %llu compact command/bin bytes\n",queue.count,(unsigned long long)queue.pixels_requested,(unsigned long long)gl->command_bytes);
    avp_jb801_queue_free(&queue);
}
static void reject_tests(void){
    AvpJB801Queue q={0};q.width=FW;q.height=FH;q.frame_base=FB;JagBlitter b={0};
    b.a1_flags=0x33820;b.a2_flags=0x14220;b.a2_base=FB;b.count=0x10010;b.patd=0x7800780078007800ull;
    const JagBlitter before=b;
    assert(!avp_jb801_capture(&q,&b,0xffffffffu));assert(!memcmp(&b,&before,sizeof b)&&!q.count);
    b.a2_pixel=319;assert(!avp_jb801_capture(&q,&b,0x41802801));assert(!q.count);
    b.a2_pixel=0;b.stop=4;assert(!avp_jb801_capture(&q,&b,0x41802801));b.stop=0;
    b.count=0;assert(!avp_jb801_capture(&q,&b,0x41802801));b.count=0x10010;
    b.a2_flags|=0x8000;assert(!avp_jb801_capture(&q,&b,0x41802801));b.a2_flags=0x14220;
    assert(avp_jb801_capture(&q,&b,0x10800));assert(q.count==1);avp_jb801_queue_free(&q);
}
static void source_proof_tests(void){
    AvpJB801Command c={.x=0,.y=0,.w=8,.h=1,.mode=1,.base=0x100000u,.src_width=128,.dx=65536};
    AvpJB801Queue q={.commands=&c,.count=1,.width=320,.height=228,.frame_base=FB};
    assert(avp_jb802_source_safe(&q,0)&&avp_jb802_source_safe(&q,1));
    c.base=FB;assert(!avp_jb802_source_safe(&q,0)&&!avp_jb802_source_safe(&q,1));
    c.base=FB+0x200000u;assert(avp_jb802_source_safe(&q,0)&&!avp_jb802_source_safe(&q,1));
    c.base=0xf02200u;assert(!avp_jb802_source_safe(&q,1));
    c.base=0xfffff8u;assert(!avp_jb802_source_safe(&q,0));
    c.base=FB-16;c.fx=0;c.dx=131072;assert(!avp_jb802_source_safe(&q,0));
    c.base=0x100000u;c.fx=7u*65536;c.dx=(uint32_t)-65536;assert(avp_jb802_source_safe(&q,1));
    uint32_t r=0x82601u;unsigned long long checked=0;
    for(unsigned i=0;i<20000;i++){
        r=r*1664525u+1013904223u;uint32_t start=r;
        r=r*1664525u+1013904223u;uint32_t delta=r;
        unsigned n=1+(i%320),mask=i&1?0x7fff:0xfff;uint32_t lo,hi;
        avp_jb802_axis(start,delta,n,mask,&lo,&hi);
        for(unsigned j=0;j<n;j++){uint32_t a=((start+delta*j)>>16)&mask;assert(a>=lo&&a<=hi);checked++;}
    }
    printf("R802 bounds: %llu sampled addresses covered; explicit framebuffer, mirrored alias, wrap and MMIO rejection PASS.\n",checked);
}
static void source_cache_tests(AvpGLPresent *g,AvpJB801GL *gl){
    uint8_t ram[8192]={0},cart[4096]={0};uint32_t e=0;uint16_t pixel[16];
    AvpJB801Command c={.x=0,.y=0,.w=4,.h=1,.mode=1,.base=0,.src_width=4,.dx=65536};
    AvpJB801Queue q={.commands=&c,.count=1,.width=4,.height=4,.frame_base=4096};
    ram[0]=0x12;ram[1]=0x34;
    assert(avp_jb801_gl_sources(g,gl,ram,sizeof ram,cart,sizeof cart));
    uint64_t up=gl->source_bytes,calls=gl->source_upload_calls;
    assert(avp_jb801_gl_sources(g,gl,ram,sizeof ram,cart,sizeof cart));
    assert(gl->source_bytes==up&&gl->source_upload_calls==calls);
    assert(avp_jb801_gl_frame(g,gl,4,4,NULL)&&avp_jb801_gl_submit(g,gl,&q));
    assert(avp_jb801_gl_readback(g,gl,pixel,&e)&&!e&&pixel[0]==0x1234);
    ram[1]=0x56;assert(avp_jb801_gl_sources(g,gl,ram,sizeof ram,cart,sizeof cart));
    assert(gl->source_bytes==up+4096&&gl->source_upload_calls==calls+1);
    assert(avp_jb801_gl_frame(g,gl,4,4,NULL)&&avp_jb801_gl_submit(g,gl,&q));
    assert(avp_jb801_gl_readback(g,gl,pixel,&e)&&!e&&pixel[0]==0x1256);
    /* Ensure covered illegal reads cannot evade the pre-submit proof. */
    AvpJB801Command bad[2]={c,{.x=0,.y=0,.w=4,.h=4,.mode=0,.pattern=0xffff}};bad[0].base=q.frame_base;q.commands=bad;q.count=2;
    uint64_t dispatches=gl->dispatches;assert(!avp_jb801_gl_submit(g,gl,&q)&&gl->dispatches==dispatches);
    q.commands=&c;q.count=1;c.base=0x800000u;cart[0]=0xab;cart[1]=0xcd;
    assert(avp_jb801_gl_sources(g,gl,ram,sizeof ram,cart,sizeof cart));
    assert(gl->source_bytes==up+8192&&gl->source_upload_calls==calls+2);
    assert(avp_jb801_gl_frame(g,gl,4,4,NULL)&&avp_jb801_gl_submit(g,gl,&q));
    assert(avp_jb801_gl_readback(g,gl,pixel,&e)&&!e&&pixel[0]==0xabcd);
    puts("R802 exact dirty RAM/cart pages, zero upload on unchanged snapshot, GPU clear/reuse and covered alias rejection PASS.");
}
int main(void){
    reject_tests();source_proof_tests();
    Display *d=XOpenDisplay(NULL);if(!d){fprintf(stderr,"R801 requires an X11 OpenGL 4.3 context\n");return 77;}
    int screen=DefaultScreen(d);Window win=XCreateSimpleWindow(d,RootWindow(d,screen),0,0,640,480,0,0,0);XMapWindow(d,win);XSync(d,False);
    AvpGLPresent g={0};AvpJB801GL gl={0};
    if(!avp_gl_open_r702(&g,d,win,screen)||!avp_gl_native_bind(&g,640,480)||!avp_jb801_gl_init(&g,&gl)){fprintf(stderr,"R801 OpenGL compute unavailable\n");return 77;}
    printf("R801 renderer: %s | GL %s\n",g.device,g.string(0x1f02));
    for(unsigned i=0;i<24;i++)fixture(&g,&gl,i);
    for(unsigned i=0;i<16;i++){assert(wall_types[i]);}assert(actors_total&&fills_total&&shade_total);
    printf("R801 PASS: 24 native VIEW3D command-only scenes, %llu exact CRY16 pixels, %llu commands (%llu pattern, %llu shaded world, %llu transparent objects), %llu destination operations; all 16 wall types.\n",(unsigned long long)24*FP,(unsigned long long)commands_total,(unsigned long long)fills_total,(unsigned long long)shade_total,(unsigned long long)actors_total,(unsigned long long)pixels_total);
    printf("R801 actual compute dispatches %llu; command/bin bytes %llu; source bytes %llu; CPU blitter runs in GPU scene capture: 0\n",(unsigned long long)gl.dispatches,(unsigned long long)gl.command_bytes,(unsigned long long)gl.source_bytes);
    source_cache_tests(&g,&gl);avp_jb801_gl_free(&gl);avp_gl_close_r702(&g);XDestroyWindow(d,win);XCloseDisplay(d);return 0;
}
