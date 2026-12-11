/* R703 source-backed opaque wall diagnostic. Independently authored OpenGL
 * adapter using existing project wall wire and CRY/RGB sampling contract.
 * No external renderer code or GL SDK dependencies. See pc_gl_wall_r703.md. */
#ifndef AVP_GL_WALL_R703_H
#define AVP_GL_WALL_R703_H
#include "pc_gl_present_r702.h"
#include "pc/pc_vulkan_wall_pixel_oracle.h"
#include <stddef.h>

static inline uint32_t avp_gl_wall_word(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
/* Draw into the existing window back buffer, no swap. Caller owns context
 * and dimensions; on failure must discard the frame. This is not yet a
 * gameplay path. All allocations are local to the diagnostic pass. */
static inline int avp_gl_wall_draw_r703(AvpGLPresent *g,const uint8_t *wire,size_t bytes,
    const AvpVkWallPixelSource src[AVP_WORLD_SCENE_IMAGE_SLOTS],const uint32_t *lut){
    if(!g||!g->ready||!src||!avp_vk_wall_projection_validate(wire,bytes))return 0;
    unsigned w=avp_gl_wall_word(wire+8),h=avp_gl_wall_word(wire+12),stride=avp_gl_wall_word(wire+16);
    unsigned used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0}; size_t total=0;
    XWindowAttributes wa;
    if(!XGetWindowAttributes(g->d,g->win,&wa)||w>(unsigned)wa.width||h>(unsigned)wa.height)return 0;
    for(unsigned x=0;x<w;x++){
        const uint8_t *r=wire+32+(size_t)x*stride;
        if(!avp_gl_wall_word(r))continue;
        unsigned s=avp_gl_wall_word(r+4),enc=avp_gl_wall_word(r+40);
        if(!src[s].words||src[s].width!=avp_gl_wall_word(r+32)||src[s].height!=avp_gl_wall_word(r+36)||src[s].encoding!=enc||(enc==1&&!lut))return 0;
        if(used[s])continue;
        size_t n=(size_t)src[s].width*src[s].height;
        if(n>16u*1024u*1024u||total>32u*1024u*1024u-n)return 0;
        total+=n;used[s]=1;
        /* Conservative opaque-only gate; even unused transparent texels
         * are rejected rather than silently drawing an incomplete wall. */
        unsigned shift=enc==1?16:24;
        for(size_t i=0;i<n;i++)if(((src[s].words[i]>>shift)&255u)!=255u)return 0;
    }
    if(!g->make(g->d,g->win,g->ctx))return 0;
    int ok=0,maxwords=0,maxtex=0;unsigned prog=0,vs=0,fs=0,buf=0,tex[3]={0};uint32_t *words=NULL;
    void (*genbuf)(int,unsigned*),(*bindbuf)(unsigned,unsigned),(*bufferdata)(unsigned,ptrdiff_t,const void*,unsigned),(*texbuf)(unsigned,unsigned,unsigned);
    void (*deletebuf)(int,const unsigned*),(*deletetex)(int,const unsigned*),(*deleteprog)(unsigned),(*active)(unsigned),(*uniform)(int,int),(*getint)(unsigned,int*);
    int (*location)(unsigned,const char*);
#define GLW(f,n) do{f=(__typeof__(f))g->getproc((const unsigned char*)n);if(!f)goto unbind;}while(0)
    GLW(genbuf,"glGenBuffers");GLW(bindbuf,"glBindBuffer");GLW(bufferdata,"glBufferData");GLW(texbuf,"glTexBuffer");
    GLW(deletebuf,"glDeleteBuffers");GLW(deletetex,"glDeleteTextures");GLW(deleteprog,"glDeleteProgram");GLW(active,"glActiveTexture");
    GLW(uniform,"glUniform1i");GLW(location,"glGetUniformLocation");GLW(getint,"glGetIntegerv");
#undef GLW
    getint(0x8c2b,&maxwords);getint(0x0d33,&maxtex);
    if(maxwords<=0||bytes/4>(size_t)maxwords||maxtex<256)goto done;
    for(unsigned s=0;s<AVP_WORLD_SCENE_IMAGE_SLOTS;s++)if(used[s]&&(src[s].width>(unsigned)maxtex||src[s].height>(unsigned)maxtex))goto done;
    words=malloc(bytes);if(!words)goto done;
    for(size_t i=0;i<bytes/4;i++)words[i]=avp_gl_wall_word(wire+4*i);
    /* R791: submit clipped wall rectangles, not one fullscreen raster pass
     * per material. The existing column wire drives vertex generation on
     * the GPU; no CPU pixel surface or per-pixel geometry is required for
     * v1/v2. v3 may carry exact high-resolution row corrections. */
    const char *v="#version 330 core\n"
      "uniform usamplerBuffer geom; uniform int slot;"
      "uint word(int i){return texelFetch(geom,i).r;}"
      "void main(){int x=gl_VertexID/6,k=gl_VertexID%6;int b=8+x*int(word(4)/4u);"
      "if(word(b)==0u||word(b+1)!=uint(slot)){gl_Position=vec4(-2,-2,0,1);return;}"
      "int dx=(k==1||k==2||k==4)?1:0;int dy=(k==2||k==4||k==5)?1:0;"
      "float px=float(x+dx),py=float(dy==0?word(b+3):word(b+4));"
      "gl_Position=vec4(2.0*px/float(word(2))-1.0,1.0-2.0*py/float(word(3)),0,1);}";
    const char *f="#version 330 core\n"
      "uniform usamplerBuffer geom; uniform usampler2D art; uniform usampler2D cry; uniform int slot; out vec4 color;\n"
      "uint word(int i){return texelFetch(geom,i).r;}\n"
      "void main(){int ver=int(word(1)); int x=int(gl_FragCoord.x), y=int(word(3))-1-int(gl_FragCoord.y);"
      "int b=8+x*int(word(4)/4u); if(word(b)==0u||word(b+1)!=uint(slot))discard;"
      "int top=int(word(b+3)), bottom=int(word(b+4)); if(y<top||y>=bottom)discard;"
      "int n=2*(y-int(word(b+5))+32768)+1, ph=int(word(b+6)), th=int(word(b+9));"
      "int row=th>128?n*th/(2*ph):clamp(n*128/(2*ph),0,127)*th/128; row=clamp(row,0,th-1);"
      "if(ver==3&&word(b+12)!=0u){int k=y-top;row=int((word(int(word(b+12))+k/2)>>((k&1)*16))&65535u);}"
      "uint raw=texelFetch(art,ivec2(int(word(b+7)),row),0).r; uint rgb=raw;"
      "if(word(b+10)==1u){int shade=ver>=2?int(word(b+11)):0;int l=clamp(int(raw&255u)+shade,0,255);rgb=texelFetch(cry,ivec2(l,int((raw>>8u)&255u)),0).r;}"
      "color=vec4(float((rgb>>16u)&255u),float((rgb>>8u)&255u),float(rgb&255u),255.0)/255.0;}";
    vs=avp_gl_shader_r702(g,0x8b31,v);fs=avp_gl_shader_r702(g,0x8b30,f);if(!vs||!fs)goto done;
    prog=g->createprogram();if(!prog)goto done;g->attach(prog,vs);g->attach(prog,fs);g->link(prog);int linked=0;g->programiv(prog,0x8b82,&linked);if(!linked)goto done;
    g->use(prog);g->bindvao(g->vao);
    int loc=location(prog,"slot"),geom=location(prog,"geom"),art=location(prog,"art"),cry=location(prog,"cry");if(loc<0||geom<0||art<0||cry<0)goto done;
    uniform(geom,0);uniform(art,1);uniform(cry,2);
    genbuf(1,&buf);bindbuf(0x8c2a,buf);bufferdata(0x8c2a,(ptrdiff_t)bytes,words,0x88e0);
    g->gentex(3,tex);active(0x84c0);g->bindtex(0x8c2a,tex[0]);texbuf(0x8c2a,0x8236,buf);
    active(0x84c2);g->bindtex(0x0de1,tex[2]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
    uint32_t zero=0;g->image(0x0de1,0,0x8236,lut?256:1,lut?256:1,0,0x8d94,0x1405,lut?lut:&zero);
    active(0x84c1);g->bindtex(0x0de1,tex[1]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
    g->viewport(0,0,w,h);g->clearcolor(0,0,0,1);g->clear(0x4000);
    for(unsigned s=0;s<AVP_WORLD_SCENE_IMAGE_SLOTS;s++)if(used[s]){
        g->image(0x0de1,0,0x8236,src[s].width,src[s].height,0,0x8d94,0x1405,src[s].words);
        uniform(loc,(int)s);g->draw(4,0,(int)(6u*w));
    }
    ok=!g->error();
done:
    free(words);g->use(g->program);if(prog)deleteprog(prog);if(vs)g->deleteshader(vs);if(fs)g->deleteshader(fs);
    deletetex(3,tex);if(buf)deletebuf(1,&buf);active(0x84c0);g->bindtex(0x0de1,g->tex);
    if(g->error())ok=0;
    if(ok)return 1; /* bound for readback, caller unbinds */
unbind:
    g->make(g->d,0,NULL);return 0;
}
#endif
