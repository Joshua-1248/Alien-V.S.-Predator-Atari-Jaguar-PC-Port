/* R807: independent GL menu glyph renderer. X11 supplies the existing core
 * font's immutable glyph artwork once; GL rasterizes all menu rectangles and
 * glyphs. No framebuffer readback or per-frame X11 menu bitmap. */
#ifndef AVP_GL_MENU_R807_H
#define AVP_GL_MENU_R807_H
#include "pc_gl_present_r702.h"
#include <stddef.h>
typedef struct { int32_t x,y,w,h,glyph,white,right,bottom; } AvpGLMenuRectR807;
typedef struct {
    AvpGLMenuRectR807 *cmd,*uploaded; size_t n,cap,uploaded_n,uploaded_cap;
    unsigned program,atlas,buffer,records;
    int cw,ch,left,top,advance[256],capture,failed,white,clip_right,clip_bottom;
    Font font;
    uint64_t draws,rects,bytes,atlas_uploads,command_uploads,command_reuses;
} AvpGLMenuR807;
static inline void avp_gl_menu_forget_r807(AvpGLMenuR807 *m){
    /* GL objects belong to the context, destroyed by the caller immediately. */
    free(m->cmd);free(m->uploaded);memset(m,0,sizeof *m);
}
static inline void avp_gl_menu_emit_r807(AvpGLMenuR807 *m,int x,int y,int w,int h,int glyph){
    if(m->failed||w<=0||h<=0)return;
    if(m->n>=32768u){m->failed=1;return;}
    if(m->n==m->cap){size_t cap=m->cap?m->cap*2:1024;
        void *p=realloc(m->cmd,cap*sizeof *m->cmd);if(!p){m->failed=1;return;}m->cmd=p;m->cap=cap;}
    m->cmd[m->n++]=(AvpGLMenuRectR807){x,y,w,h,glyph,m->white,m->clip_right,m->clip_bottom};
}
static inline void avp_gl_menu_text_r807(AvpGLMenuR807 *m,int x,int y,const char *text,int n){
    for(int i=0;i<n;i++){unsigned c=(unsigned char)text[i];
        if(c!=' ')avp_gl_menu_emit_r807(m,x+m->left,y-m->top,m->cw,m->ch,(int)c);
        x+=m->advance[c];}
}
static inline int avp_gl_menu_init_r807(AvpGLPresent *g,AvpGLMenuR807 *m,Display *d,Drawable target,GC gc,int screen){
    if(m->program)return 1;
    XGCValues values;if(!XGetGCValues(d,gc,GCFont,&values))return 0;
    XFontStruct *font=XQueryFont(d,XGContextFromGC(gc));if(!font)return 0;
    m->left=font->min_bounds.lbearing<0?font->min_bounds.lbearing:0;
    m->top=font->max_bounds.ascent>font->ascent?font->max_bounds.ascent:font->ascent;
    m->cw=font->max_bounds.rbearing-m->left;
    m->ch=m->top+(font->max_bounds.descent>font->descent?font->max_bounds.descent:font->descent);
    if(m->cw<=0||m->ch<=0||m->cw>64||m->ch>64){XFreeFontInfo(NULL,font,1);return 0;}
    unsigned aw=(unsigned)m->cw*16,ah=(unsigned)m->ch*16;
    Pixmap p=XCreatePixmap(d,target,aw,ah,DefaultDepth(d,screen));
    if(!p){XFreeFontInfo(NULL,font,1);return 0;}
    GC fg=XCreateGC(d,p,0,NULL);if(!fg){XFreePixmap(d,p);XFreeFontInfo(NULL,font,1);return 0;}
    XSetFont(d,fg,values.font);XSetForeground(d,fg,BlackPixel(d,screen));XFillRectangle(d,p,fg,0,0,aw,ah);
    XSetForeground(d,fg,WhitePixel(d,screen));
    for(unsigned c=0;c<256;c++){char ch=(char)c;m->advance[c]=XTextWidth(font,&ch,1);
        XDrawString(d,p,fg,(int)(c%16)*m->cw-m->left,(int)(c/16)*m->ch+m->top,&ch,1);}
    XFreeFontInfo(NULL,font,1);XFreeGC(d,fg);
    XImage *im=XGetImage(d,p,0,0,aw,ah,AllPlanes,ZPixmap);XFreePixmap(d,p);if(!im)return 0;
    uint8_t *atlas=malloc((size_t)aw*ah);if(!atlas){XDestroyImage(im);return 0;}
    unsigned long black=BlackPixel(d,screen);
    for(unsigned y=0;y<ah;y++)for(unsigned x=0;x<aw;x++)atlas[(size_t)y*aw+x]=XGetPixel(im,x,y)!=black?255:0;
    XDestroyImage(im);
    const char *vs="#version 330 core\nuniform isamplerBuffer rec;uniform int ww,wh;flat out ivec4 box;flat out ivec4 info;void main(){int i=gl_VertexID/6;box=texelFetch(rec,i*2);info=texelFetch(rec,i*2+1);const ivec2 p[6]=ivec2[6](ivec2(0,0),ivec2(1,0),ivec2(0,1),ivec2(0,1),ivec2(1,0),ivec2(1,1));vec2 q=vec2(box.xy+p[gl_VertexID%6]*box.zw);gl_Position=vec4(q.x*2.0/float(ww)-1.0,1.0-q.y*2.0/float(wh),0,1);}";
    const char *fs="#version 330 core\nuniform sampler2D atlas;uniform int wh,cw,ch;flat in ivec4 box;flat in ivec4 info;out vec4 color;void main(){ivec2 pos=ivec2(int(gl_FragCoord.x),wh-1-int(gl_FragCoord.y));if(pos.x>=info.z||pos.y>=info.w)discard;if(info.x>=0){ivec2 q=pos-box.xy;ivec2 a=ivec2(info.x%16*cw,info.x/16*ch)+q;if(texelFetch(atlas,a,0).r<0.5)discard;}color=vec4(vec3(float(info.y)),1);}";
    unsigned vert=avp_gl_shader_r702(g,0x8b31,vs),frag=avp_gl_shader_r702(g,0x8b30,fs),program=0,tex=0,buf=0,records=0;int ok=0;
    void (*active)(unsigned)=(__typeof__(active))g->getproc((const unsigned char*)"glActiveTexture");
    void (*genbuf)(int,unsigned*)=(__typeof__(genbuf))g->getproc((const unsigned char*)"glGenBuffers");
    void (*bindbuf)(unsigned,unsigned)=(__typeof__(bindbuf))g->getproc((const unsigned char*)"glBindBuffer");
    void (*texbuf)(unsigned,unsigned,unsigned)=(__typeof__(texbuf))g->getproc((const unsigned char*)"glTexBuffer");
    void (*delbuf)(int,const unsigned*)=(__typeof__(delbuf))g->getproc((const unsigned char*)"glDeleteBuffers");
    void (*deltex)(int,const unsigned*)=(__typeof__(deltex))g->getproc((const unsigned char*)"glDeleteTextures");
    void (*delprog)(unsigned)=(__typeof__(delprog))g->getproc((const unsigned char*)"glDeleteProgram");
    if(!vert||!frag||!active||!genbuf||!bindbuf||!texbuf||!delbuf||!deltex||!delprog)goto done;
    program=g->createprogram();g->attach(program,vert);g->attach(program,frag);g->link(program);g->programiv(program,0x8b82,&ok);if(!ok)goto done;ok=0;
    active(0x84c0);g->gentex(1,&tex);g->bindtex(0x0de1,tex);g->param(0x0de1,0x2800,0x2600);g->param(0x0de1,0x2801,0x2600);
    g->pixelstore(0x0cf5,1);g->image(0x0de1,0,0x8229,aw,ah,0,0x1903,0x1401,atlas);g->pixelstore(0x0cf5,4);
    genbuf(1,&buf);g->gentex(1,&records);if(!tex||!buf||!records||g->error())goto done;
    m->program=program;m->atlas=tex;m->buffer=buf;m->records=records;m->font=values.font;m->clip_right=m->clip_bottom=8192;m->atlas_uploads++;ok=1;
done:
    if(vert)g->deleteshader(vert);
    if(frag)g->deleteshader(frag);
    if(!ok){if(program&&delprog)delprog(program);if(tex&&deltex)deltex(1,&tex);if(records&&deltex)deltex(1,&records);if(buf&&delbuf)delbuf(1,&buf);}
    free(atlas);g->bindtex(0x0de1,g->tex);return ok;
}
static inline int avp_gl_menu_draw_r807(AvpGLPresent *g,AvpGLMenuR807 *m,unsigned w,unsigned h){
    if(!m->program||m->failed||!m->n||!w||!h||w>8192||h>8192)return 0;
    void (*active)(unsigned)=(__typeof__(active))g->getproc((const unsigned char*)"glActiveTexture");
    void (*bindbuf)(unsigned,unsigned)=(__typeof__(bindbuf))g->getproc((const unsigned char*)"glBindBuffer");
    void (*data)(unsigned,ptrdiff_t,const void*,unsigned)=(__typeof__(data))g->getproc((const unsigned char*)"glBufferData");
    void (*texbuf)(unsigned,unsigned,unsigned)=(__typeof__(texbuf))g->getproc((const unsigned char*)"glTexBuffer");
    void (*uniform)(int,int)=(__typeof__(uniform))g->getproc((const unsigned char*)"glUniform1i");
    int (*location)(unsigned,const char*)=(__typeof__(location))g->getproc((const unsigned char*)"glGetUniformLocation");
    void (*disable)(unsigned)=(__typeof__(disable))g->getproc((const unsigned char*)"glDisable");
    if(!active||!bindbuf||!data||!texbuf||!uniform||!location||!disable)return 0;
    disable(0x0c11);disable(0x0b71);disable(0x0be2);disable(0x0b44);
    g->use(m->program);g->bindvao(g->vao);g->viewport(0,0,w,h);
    active(0x84c0);g->bindtex(0x0de1,m->atlas);
    active(0x84c1);g->bindtex(0x8c2a,m->records);bindbuf(0x8c2a,m->buffer);
    int ok=0;
    const size_t bytes=m->n*sizeof *m->cmd;
    const int changed=m->uploaded_n!=m->n||!m->uploaded||memcmp(m->uploaded,m->cmd,bytes);
    if(changed){
        m->uploaded_n=0;data(0x8c2a,(ptrdiff_t)bytes,m->cmd,0x88e0);texbuf(0x8c2a,0x8d82,m->buffer);
        if(g->error())goto restore;
        if(m->uploaded_cap<m->n){void *p=realloc(m->uploaded,bytes);if(p){m->uploaded=p;m->uploaded_cap=m->n;}}
        if(m->uploaded_cap>=m->n){memcpy(m->uploaded,m->cmd,bytes);m->uploaded_n=m->n;}
        m->bytes+=bytes;m->command_uploads++;
    }else m->command_reuses++;
#define MU(name,value) uniform(location(m->program,#name),(int)(value))
    MU(atlas,0);MU(rec,1);MU(ww,w);MU(wh,h);MU(cw,m->cw);MU(ch,m->ch);
#undef MU
    g->draw(4,0,(int)m->n*6);ok=!g->error();
restore:
    bindbuf(0x8c2a,0);g->bindtex(0x8c2a,0);active(0x84c0);g->bindtex(0x0de1,g->tex);g->use(g->program);
    if(g->error())ok=0;
    if(ok){m->draws++;m->rects+=m->n;}else m->uploaded_n=0;return ok;
}
#endif
