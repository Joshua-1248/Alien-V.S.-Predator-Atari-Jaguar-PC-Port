#ifndef AVP_GL_JAG_BLITTER_R801_H
#define AVP_GL_JAG_BLITTER_R801_H
/* Independently authored OpenGL 4.3 graphical TOM command backend.
 * Narrow AVP VIEW3D contract, NOT a general Jaguar MMIO/bus scheduler.
 * One invocation owns one CRY16 destination pixel; tile lists retain the
 * original command order. Sources are immutable byte-addressed RAM/cart
 * snapshots, disjoint from the framebuffer. No CPU destination raster.
 * GL ABI: https://registry.khronos.org/OpenGL/ ; register semantics from
 * this project's new/jaguar/hw/blitter_trm.c and avp_gpu/view3d.c.
 */
#include "pc_gl_present_r702.h"
#include "jaguar/blitter_trm.h"
#include <stddef.h>

#define JB801_TILE 16u
#define JB801_MAX_COMMANDS 65536u
#define JB801_MAX_LINKS (16u*1024u*1024u)
/* std430 scalar array, no struct padding assumed by the shader. */
typedef struct {
    uint32_t x,y,w,h,mode,base,fx,fy,dx,dy,src_width,shade,pattern;
} AvpJB801Command;
_Static_assert(sizeof(AvpJB801Command)==13u*4u,"command wire size");
typedef struct {
    AvpJB801Command *commands;
    size_t count,capacity;
    unsigned width,height;
    uint32_t frame_base;
    uint64_t pixels_requested;
} AvpJB801Queue;
static void avp_jb801_queue_free(AvpJB801Queue *q){free(q->commands);memset(q,0,sizeof(*q));}
static uint32_t avp_jb801_fixed(uint32_t xy,uint32_t frac,int high){
    unsigned sh=high?16u:0u;return ((xy>>sh)&65535u)*65536u+((frac>>sh)&65535u);
}
/* Exact pointer arithmetic for the three original graphical B_CMD values.
 * Commit neither the command nor the shadow registers on rejection.
 * No pixel iteration. Caller owns the shadow and the frame lifetime. */
static int avp_jb801_capture(AvpJB801Queue *q,JagBlitter *b,uint32_t cmd){
    if(!q||!b||!q->width||!q->height||q->width>8192u||q->height>4096u||
       q->count>=JB801_MAX_COMMANDS||q->frame_base&7u||b->stop||b->running||b->stopped||
       (b->a2_base&~7u)!=q->frame_base||jag_blitter_width(b->a2_flags)!=q->width)return 0;
    if(cmd!=0x00010800u&&cmd!=0x41802801u&&cmd!=0x49800801u)return 0;
    const unsigned inner=b->count&65535u,outer=b->count>>16;
    if(!inner||!outer||outer>4096u)return 0;
    const unsigned x=b->a2_pixel&65535u,y=b->a2_pixel>>16;
    if(x>=q->width||y>=q->height)return 0;
    const int fill=cmd==0x00010800u;
    const int horizontal=b->a1_flags==0x33820u&&b->a2_flags==0x14220u;
    const int vertical=b->a1_flags==0x73820u&&b->a2_flags==0x64220u;
    const int band=fill&&b->a1_flags==0x33820u&&b->a2_flags==0x4220u;
    if(!(horizontal||vertical||band)||(!fill&&outer!=1u)||(vertical&&fill)||
       (horizontal&&outer!=1u)|| (cmd==0x49800801u&&!vertical))return 0;
    uint32_t pattern=(uint32_t)b->patd&65535u;
    if((fill||cmd==0x49800801u)&&b->patd!=(uint64_t)pattern*UINT64_C(0x0001000100010001))return 0;
    unsigned w=vertical?1u:inner,h=vertical?inner:outer;
    if(w>q->width-x||h>q->height-y)return 0;
    if(band&&(x||inner!=q->width||(inner&3u)||(uint64_t)inner*outer>32767u))return 0;
    /* A2 non-phrase stepping is x+1 or y+1; phrase fill advances the
     * logical X by four per group (linear band, no outer step bits). */
    const uint32_t groups=band?inner*outer/4u:inner;
    AvpJB801Command c={x,y,w,h,fill?0u:(cmd==0x49800801u?3u:(vertical?2u:1u)),
        b->a1_base&~7u,avp_jb801_fixed(b->a1_pixel,b->a1_fpixel,0),
        avp_jb801_fixed(b->a1_pixel,b->a1_fpixel,1),
        avp_jb801_fixed(b->a1_inc,b->a1_finc,0),avp_jb801_fixed(b->a1_inc,b->a1_finc,1),
        jag_blitter_width(b->a1_flags),(uint32_t)(int32_t)(int8_t)(b->iinc>>16),pattern};
    if(q->count==q->capacity){size_t n=q->capacity?q->capacity*2u:256u;void *p=realloc(q->commands,n*sizeof(c));if(!p)return 0;q->commands=p;q->capacity=n;}
    q->commands[q->count++]=c;q->pixels_requested+=(uint64_t)w*h;
    /* Register readback matters for AVP's shaped walls. The fractional
     * accumulators wrap at 32 bits, just as the 16.16 address generator. */
    const uint32_t ex=c.fx+c.dx*groups,ey=c.fy+c.dy*groups;
    b->a1_pixel=(ey&0xffff0000u)|(ex>>16);b->a1_fpixel=(ey<<16)|(ex&65535u);
    b->a2_pixel=((y+(vertical?inner:0u))&65535u)<<16;
    b->a2_pixel|=(x+(band?inner*outer:(horizontal?inner:0u)))&65535u;
    b->cmd=cmd;
    return 1;
}
/* Tile list construction is proportional to span/tile intersections, not
 * destination pixels. Two passes preserve global command order per tile. */
static int avp_jb801_bins(const AvpJB801Queue *q,uint32_t **out,size_t *words){
    if(!q||!q->count||!out||!words)return 0;
    unsigned tx=(q->width+15u)/16u,ty=(q->height+15u)/16u;
    size_t nt=(size_t)tx*ty;
    uint32_t *counts=calloc(nt,sizeof(*counts));if(!counts)return 0;
    size_t links=0;
    for(size_t i=0;i<q->count;i++){
        const AvpJB801Command *c=&q->commands[i];
        if(!c->w||!c->h||c->x>=q->width||c->y>=q->height||c->w>q->width-c->x||c->h>q->height-c->y){free(counts);return 0;}
        for(unsigned y=c->y/16u;y<=(c->y+c->h-1u)/16u;y++)for(unsigned x=c->x/16u;x<=(c->x+c->w-1u)/16u;x++){
            if(++links>JB801_MAX_LINKS){free(counts);return 0;}counts[(size_t)y*tx+x]++;
        }
    }
    size_t n=nt+1u+links;uint32_t *p=malloc(n*4u);if(!p){free(counts);return 0;}
    uint32_t pos=(uint32_t)nt+1u;
    for(size_t i=0;i<nt;i++){p[i]=pos;pos+=counts[i];counts[i]=p[i];}p[nt]=pos;
    for(size_t i=0;i<q->count;i++){
        const AvpJB801Command *c=&q->commands[i];
        for(unsigned y=c->y/16u;y<=(c->y+c->h-1u)/16u;y++)for(unsigned x=c->x/16u;x<=(c->x+c->w-1u)/16u;x++)p[counts[(size_t)y*tx+x]++]=(uint32_t)i;
    }
    free(counts);*out=p;*words=n;return 1;
}
/* A conservative source-ownership proof for the exact graphical subset.
 * Address generation is modulo 2^32, then masks the integer coordinate.
 * If an axis crosses its mask period, bound it by the entire axis instead
 * of inspecting individual texels. No CPU destination or source sampling.
 * A false result means unsupported/ambiguous, not necessarily a true alias. */
static void avp_jb802_axis(uint32_t start,uint32_t delta,unsigned n,unsigned mask,uint32_t *lo,uint32_t *hi){
    const int64_t period=((int64_t)mask+1)*65536;
    int64_t a=start%(uint64_t)period;
    int64_t step=delta<=INT32_MAX?(int64_t)delta:(int64_t)delta-INT64_C(4294967296);
    int64_t z=a+step*(n-1u);
    if(z<0||z>=period){*lo=0;*hi=mask;return;}
    *lo=(uint32_t)((a<z?a:z)/65536);*hi=(uint32_t)((a>z?a:z)/65536);
}
static int avp_jb802_source_safe(const AvpJB801Queue *q,int retail){
    if(!q||!q->commands||!q->count||!q->width||!q->height||q->width>8192u||q->height>4096u||q->count>JB801_MAX_COMMANDS)return 0;
    const uint64_t fb=q->frame_base,end=fb+(uint64_t)q->width*q->height*2u;
    for(size_t i=0;i<q->count;i++){
        const AvpJB801Command *c=q->commands+i;
        if(c->mode>3u||!c->w||!c->h||c->x>=q->width||c->y>=q->height||c->w>q->width-c->x||c->h>q->height-c->y)return 0;
        if(!c->mode)continue;
        if(!c->src_width||c->src_width>32768u|| (c->mode==1u?c->h!=1u:c->w!=1u))return 0;
        const unsigned n=c->mode==1u?c->w:c->h;
        uint32_t xl,xh,yl,yh;
        avp_jb802_axis(c->fx,c->dx,n,0x7fffu,&xl,&xh);
        avp_jb802_axis(c->fy,c->dy,n,0xfffu,&yl,&yh);
        uint64_t low=(uint64_t)c->base+2u*((uint64_t)yl*c->src_width+xl),high=(uint64_t)c->base+2u*((uint64_t)yh*c->src_width+xh)+1u;
        if((low>>24)!=(high>>24))return 0;
        low&=0xffffffu;high&=0xffffffu;
        if(retail&&high>=0xf00000u)return 0; /* MMIO cannot be deferred. */
        if(retail&&low<0x800000u){
            uint64_t rh=high<0x800000u?high:0x7fffffu;
            if((low>>21)!=(rh>>21))return 0;
            uint64_t l=low&0x1fffffu,h=rh&0x1fffffu;
            if(l<end&&h>=fb)return 0;
        }else if(low<end&&high>=fb)return 0;
    }
    return 1;
}
static const char avp_jb801_compute[]=
"#version 430 core\n"
"layout(local_size_x=16,local_size_y=16) in;\n"
"layout(std430,binding=0) readonly buffer Ram {uint ram[];};\n"
"layout(std430,binding=1) readonly buffer Cart {uint cart[];};\n"
"layout(std430,binding=2) readonly buffer Commands {uint commands[];};\n"
"layout(std430,binding=3) readonly buffer Bins {uint bins[];};\n"
"layout(std430,binding=4) buffer Errors {uint flags;};\n"
"layout(r16ui,binding=0) uniform uimage2D frame;\n"
"uniform uint width,height,frame_base,ram_bytes,cart_bytes,retail_map,clear_frame;\n"
/* Jaguar bus bytes are big endian; the uploaded raw host uint storage on
 * little-endian Linux x86 is decoded by byte lane, not by CRY conversion. */
"uint read8(uint a){a &= 0xffffffu; if(retail_map!=0u && a<0x800000u)a &= 0x1fffffu; if(a>=frame_base && a-frame_base<width*height*2u){atomicOr(flags,1u);return 0u;}"
"if(a<ram_bytes)return (ram[a>>2u]>>((a&3u)*8u))&255u;"
"if(a>=0x800000u && a-0x800000u<cart_bytes){a-=0x800000u;return (cart[a>>2u]>>((a&3u)*8u))&255u;}if(retail_map!=0u){if(a>=0xf00000u)atomicOr(flags,2u);return 255u;}return 0u;}\n"
"void main(){uvec2 p=gl_GlobalInvocationID.xy;if(p.x>=width||p.y>=height)return;"
"uint tiles=(width+15u)/16u,t=gl_WorkGroupID.y*tiles+gl_WorkGroupID.x;"
"uint v=clear_frame!=0u?0u:imageLoad(frame,ivec2(p)).r;"
"for(uint i=bins[t+1u];i>bins[t];){--i;uint b=bins[i]*13u;"
"uint x=commands[b],y=commands[b+1u];if(p.x<x||p.y<y||p.x-x>=commands[b+2u]||p.y-y>=commands[b+3u])continue;"
"uint mode=commands[b+4u];if(mode==0u){v=commands[b+12u];break;}"
"uint k=mode==1u?p.x-x:p.y-y;"
"uint sx=((commands[b+6u]+commands[b+8u]*k)>>16u)&0x7fffu;"
"uint sy=((commands[b+7u]+commands[b+9u]*k)>>16u)&0xfffu;"
"uint a=commands[b+5u]+2u*(sy*commands[b+10u]+sx);"
"uint s=(read8(a)<<8u)|read8(a+1u);"
"if(mode!=3u)s=(s&0xff00u)|uint(clamp(int(s&255u)+int(commands[b+11u]),0,255));"
"if(mode!=3u||s!=commands[b+12u]){v=s;break;}}imageStore(frame,ivec2(p),uvec4(v));}\n";
typedef struct {
    unsigned program,ssbo[5],frame,width,height,retail_map,clear_pending;
    size_t ram_bytes,cart_bytes;
    uint8_t *source_shadow[2];size_t source_capacity[2];
    uint64_t source_reused_bytes,source_upload_calls;
    int locations[7];
    uint64_t command_bytes,dispatches,source_bytes;
    void (*genbuf)(int,unsigned*);void (*delbuf)(int,const unsigned*);
    void (*bindbuf)(unsigned,unsigned);void (*bufferdata)(unsigned,ptrdiff_t,const void*,unsigned);
    void (*subdata)(unsigned,ptrdiff_t,ptrdiff_t,const void*);
    void (*bufbase)(unsigned,unsigned,unsigned);void (*getbuf)(unsigned,ptrdiff_t,ptrdiff_t,void*);
    void (*dispatch)(unsigned,unsigned,unsigned);void (*barrier)(unsigned);
    void (*bindimage)(unsigned,unsigned,int,unsigned char,int,unsigned,unsigned);
    int (*uniformloc)(unsigned,const char*);void (*uniform1ui)(int,unsigned);
    void (*deleteprogram)(unsigned);void (*deletetex)(int,const unsigned*);
    void (*gettex)(unsigned,int,unsigned,unsigned,void*);
} AvpJB801GL;
static void avp_jb801_gl_free(AvpJB801GL *b){
    free(b->source_shadow[0]);free(b->source_shadow[1]);
    if(b->delbuf)b->delbuf(5,b->ssbo);
    if(b->frame&&b->deletetex)b->deletetex(1,&b->frame);
    if(b->program&&b->deleteprogram)b->deleteprogram(b->program);
    memset(b,0,sizeof(*b));
}
static int avp_jb801_gl_init(AvpGLPresent *g,AvpJB801GL *b){
    if(!g||!b||b->program)return 0;
    /* The raw byte upload contract below currently supports little-endian hosts. */
    uint32_t endian=1;if(*(const uint8_t*)&endian!=1u)return 0;
    const char *version=(const char*)g->string(0x1f02u);unsigned ma=0,mi=0;
    if(!version||sscanf(version,"%u.%u",&ma,&mi)!=2||ma<4u||(ma==4u&&mi<3u))return 0;
#define JLOAD(f,n) do{b->f=(__typeof__(b->f))g->getproc((const unsigned char*)n);if(!b->f)goto fail;}while(0)
    JLOAD(genbuf,"glGenBuffers");JLOAD(delbuf,"glDeleteBuffers");JLOAD(bindbuf,"glBindBuffer");JLOAD(bufferdata,"glBufferData");
    JLOAD(subdata,"glBufferSubData");JLOAD(bufbase,"glBindBufferBase");JLOAD(getbuf,"glGetBufferSubData");JLOAD(dispatch,"glDispatchCompute");JLOAD(barrier,"glMemoryBarrier");
    JLOAD(bindimage,"glBindImageTexture");JLOAD(uniformloc,"glGetUniformLocation");JLOAD(uniform1ui,"glUniform1ui");
    JLOAD(deleteprogram,"glDeleteProgram");JLOAD(deletetex,"glDeleteTextures");JLOAD(gettex,"glGetTexImage");
#undef JLOAD
    unsigned sh=g->createshader(0x91b9u);if(!sh)goto fail;
    const char *src=avp_jb801_compute;g->source(sh,1,&src,NULL);g->compile(sh);int ok=0;g->shaderiv(sh,0x8b81u,&ok);
    if(!ok){void (*log)(unsigned,int,int*,char*)=(__typeof__(log))g->getproc((const unsigned char*)"glGetShaderInfoLog");char msg[4096]={0};if(log)log(sh,sizeof msg,NULL,msg);fprintf(stderr,"R801 compute compile: %s\n",msg);g->deleteshader(sh);goto fail;}
    b->program=g->createprogram();g->attach(b->program,sh);g->link(b->program);g->deleteshader(sh);g->programiv(b->program,0x8b82u,&ok);if(!ok)goto fail;
    const char *names[]={"width","height","frame_base","ram_bytes","cart_bytes","retail_map","clear_frame"};
    for(unsigned i=0;i<7;i++){b->locations[i]=b->uniformloc(b->program,names[i]);if(b->locations[i]<0)goto fail;}
    b->genbuf(5,b->ssbo);g->gentex(1,&b->frame);if(g->error())goto fail;
    return 1;
fail:avp_jb801_gl_free(b);return 0;
}
/* Initial source memory may be uploaded once and reused for many queues.
 * No readback or software rendering is required by dispatch. Caller must
 * ensure the source snapshot remains valid for all queued commands. */
/* Keep both address spaces resident. Compare source pages, upload only
 * coalesced changed page ranges; no GPU framebuffer readback. Shadow
 * bytes are exact, not hashes. A failed GL upload invalidates both banks. */
static int avp_jb802_source_bank(AvpGLPresent *g,AvpJB801GL *b,unsigned slot,const void *src,size_t n,size_t valid){
    const uint8_t *p=src;uint8_t *old=b->source_shadow[slot];
    if(b->source_capacity[slot]!=n){
        uint8_t *replacement=realloc(old,n);if(!replacement)return 0;
        b->source_shadow[slot]=old=replacement;b->source_capacity[slot]=n;valid=0;
    }
    b->bindbuf(0x90d2u,b->ssbo[slot]);
    if(valid!=n){b->bufferdata(0x90d2u,(ptrdiff_t)n,p,0x88e8u);if(g->error())return 0;
        memcpy(old,p,n);b->source_bytes+=n;b->source_upload_calls++;return 1;}
    size_t pos=0;while(pos<n){
        size_t len=n-pos<4096u?n-pos:4096u;
        if(!memcmp(old+pos,p+pos,len)){b->source_reused_bytes+=len;pos+=len;continue;}
        size_t begin=pos;pos+=len;
        while(pos<n){len=n-pos<4096u?n-pos:4096u;if(!memcmp(old+pos,p+pos,len))break;pos+=len;}
        b->subdata(0x90d2u,(ptrdiff_t)begin,(ptrdiff_t)(pos-begin),p+begin);
        if(g->error())return 0;memcpy(old+begin,p+begin,pos-begin);
        b->source_bytes+=pos-begin;b->source_upload_calls++;
    }return 1;
}
static int avp_jb801_gl_sources(AvpGLPresent *g,AvpJB801GL *b,const void *ram,size_t rn,const void *cart,size_t cn){
    if(!b->program||!ram||!cart||!rn||!cn||(rn&3u)||(cn&3u)||rn>0x800000u||cn>0x800000u)return 0;
    size_t oldrn=b->ram_bytes,oldcn=b->cart_bytes;b->ram_bytes=b->cart_bytes=0;
    if(!avp_jb802_source_bank(g,b,0,ram,rn,oldrn)||!avp_jb802_source_bank(g,b,1,cart,cn,oldcn))return 0;
    b->ram_bytes=rn;b->cart_bytes=cn;return 1;
}
static int avp_jb801_gl_frame(AvpGLPresent *g,AvpJB801GL *b,unsigned w,unsigned h,const uint16_t *initial){
    if(!b->program||!w||!h||w>8192u||h>4096u)return 0;
    if(!initial&&b->width==w&&b->height==h){b->clear_pending=1;return 1;}
    b->width=b->height=0;g->bindtex(0x0de1u,b->frame);g->pixelstore(0x0cf5u,1);
    g->image(0x0de1u,0,0x8234u,(int)w,(int)h,0,0x8d94u,0x1403u,initial);
    g->param(0x0de1u,0x2801u,0x2600u);g->param(0x0de1u,0x2800u,0x2600u);
    if(g->error())return 0;
    b->width=w;b->height=h;b->clear_pending=initial==NULL;return 1;
}
static int avp_jb801_gl_submit(AvpGLPresent *g,AvpJB801GL *b,const AvpJB801Queue *q){
    if(!q||!b->ram_bytes||!b->cart_bytes||(b->retail_map&&b->ram_bytes!=0x200000u)||q->width!=b->width||q->height!=b->height||
       (uint64_t)q->frame_base+(uint64_t)q->width*q->height*2u>b->ram_bytes)return 0;
    if(!avp_jb802_source_safe(q,b->retail_map))return 0;
    uint32_t *bins=NULL;size_t bn=0;if(!avp_jb801_bins(q,&bins,&bn))return 0;
    uint32_t zero=0;
    b->bindbuf(0x90d2u,b->ssbo[2]);b->bufferdata(0x90d2u,(ptrdiff_t)(q->count*sizeof(*q->commands)),q->commands,0x88e0u);
    b->bindbuf(0x90d2u,b->ssbo[3]);b->bufferdata(0x90d2u,(ptrdiff_t)(bn*4u),bins,0x88e0u);free(bins);
    b->bindbuf(0x90d2u,b->ssbo[4]);b->bufferdata(0x90d2u,4,&zero,0x88e0u);
    for(unsigned i=0;i<5u;i++)b->bufbase(0x90d2u,i,b->ssbo[i]);
    b->bindimage(0,b->frame,0,0,0,0x88bau,0x8234u);g->use(b->program);
const unsigned values[]={q->width,q->height,q->frame_base,(unsigned)b->ram_bytes,(unsigned)b->cart_bytes,b->retail_map,b->clear_pending};
    for(unsigned i=0;i<7;i++)b->uniform1ui(b->locations[i],values[i]);
    if(g->error())return 0;
    b->dispatch((q->width+15u)/16u,(q->height+15u)/16u,1);
    /* Image visibility to next compute dispatch, sampling, and diagnostic
     * readback. No glFinish, no synchronous readback in submission. */
    b->barrier(0x20u|0x8u|0x100u|0x200u|0x2000u);
    if(g->error())return 0;
    b->clear_pending=0;b->command_bytes+=q->count*sizeof(*q->commands)+bn*4u;b->dispatches++;return 1;
}
/* Diagnostic-only oracle. Source/frame alias flags must be checked before
 * claiming exact replay; the eventual production integration must prove
 * disjointness on the CPU before submitting instead of reading this back. */
static int avp_jb801_gl_readback(AvpGLPresent *g,AvpJB801GL *b,uint16_t *out,uint32_t *errors){
    if(!b->program||!out||!errors||!b->width||!b->height)return 0;
    b->bindbuf(0x90d2u,b->ssbo[4]);b->getbuf(0x90d2u,0,4,errors);
    g->bindtex(0x0de1u,b->frame);g->pixelstore(0x0d05u,1);b->gettex(0x0de1u,0,0x8d94u,0x1403u,out);
    return g->error()==0;
}
#endif
