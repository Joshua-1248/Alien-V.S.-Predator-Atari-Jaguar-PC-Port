/* R702 independently authored OpenGL/GLX presentation adapter.
 * Public Khronos OpenGL and GLX API/ABI only; no SDK, loader or driver code
 * copied or distributed. The system libGL is loaded on demand.
 * See https://registry.khronos.org/OpenGL/ and pc_gl_present_r702.md. */
#ifndef AVP_GL_PRESENT_R702_H
#define AVP_GL_PRESENT_R702_H
#ifdef _WIN32
#include "pc/win32_xlib_compat.h"
#define AVP_GL_CALL APIENTRY
#elif defined(__APPLE__) && defined(__OBJC__)
#import <Cocoa/Cocoa.h>
#include <dlfcn.h>
typedef void Display;
typedef NSView *Window;
#define AVP_GL_CALL
#elif defined(__APPLE__)
#error Native macOS OpenGL adapter requires an Objective-C translation unit
#else
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <dlfcn.h>
#define AVP_GL_CALL
#endif
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pc_gl_fg_dirty_r738.h"
/* Private ABI declarations: GL types use the published C ABI. */
typedef void *AvpGLContext;
typedef void *AvpGLConfig;
typedef void (AVP_GL_CALL *AvpGLProc)(void);
typedef struct {
    Display *d; Window win; AvpGLContext ctx;
    int attempted, ready, active, interval, has_swap;
    int gl_major_r820,gl_minor_r820;
    unsigned tex, vao, program, w, h, frames;
    char device[128];
    uint32_t *frame_copy;
    size_t frame_capacity;
    int frame_valid;
    uint64_t frame_upload_bytes, frame_uploads, frame_reuses, frame_partial_uploads;
    void (AVP_GL_CALL *pixelstore)(unsigned,int);
    AvpGLProc (*getproc)(const unsigned char *);
#ifdef _WIN32
    HWND child;
    HDC dc;
    BOOL (WINAPI *wgl_make)(HDC,HGLRC);
    BOOL (WINAPI *wgl_delete)(HGLRC);
    BOOL (WINAPI *wgl_interval)(int);
#elif defined(__APPLE__) && defined(__OBJC__)
    NSOpenGLView *child;
#else
    Bool (*make)(Display *,XID,AvpGLContext);
    void (*destroy)(Display *,AvpGLContext);
    void (*swap)(Display *,XID);
    void (*interval_ext)(Display *,XID,int);
    int (*interval_mesa)(unsigned);
#endif
    void (AVP_GL_CALL *viewport)(int,int,int,int);
    void (AVP_GL_CALL *clearcolor)(float,float,float,float);
    void (AVP_GL_CALL *clear)(unsigned);
    void (AVP_GL_CALL *gentex)(int,unsigned *);
    void (AVP_GL_CALL *bindtex)(unsigned,unsigned);
    void (AVP_GL_CALL *param)(unsigned,unsigned,int);
    void (AVP_GL_CALL *image)(unsigned,int,int,int,int,int,unsigned,unsigned,const void *);
    void (AVP_GL_CALL *subimage)(unsigned,int,int,int,int,int,unsigned,unsigned,const void *);
    unsigned (AVP_GL_CALL *createshader)(unsigned);
    void (AVP_GL_CALL *source)(unsigned,int,const char *const*,const int*);
    void (AVP_GL_CALL *compile)(unsigned);
    void (AVP_GL_CALL *shaderiv)(unsigned,unsigned,int*);
    void (AVP_GL_CALL *deleteshader)(unsigned);
    unsigned (AVP_GL_CALL *createprogram)(void);
    void (AVP_GL_CALL *attach)(unsigned,unsigned);
    void (AVP_GL_CALL *link)(unsigned);
    void (AVP_GL_CALL *programiv)(unsigned,unsigned,int*);
    void (AVP_GL_CALL *use)(unsigned);
    void (AVP_GL_CALL *genvao)(int,unsigned*);
    void (AVP_GL_CALL *bindvao)(unsigned);
    void (AVP_GL_CALL *draw)(unsigned,int,int);
    unsigned (AVP_GL_CALL *error)(void);
    const unsigned char *(AVP_GL_CALL *string)(unsigned);
} AvpGLPresent;
#ifdef _WIN32
#include "pc_gl_wgl_r721.h"
#elif defined(__APPLE__) && defined(__OBJC__)
#include "pc_gl_cocoa_r721.h"
#else
/* Keep libGL resident: Xlib/GLX registers display-close hooks. */
static void *avp_gl_library_r702(void){static void *lib;static int tried;
    if(!tried){tried=1;lib=dlopen("libGL.so.1",RTLD_NOW|RTLD_LOCAL);}return lib;}
static int avp_gl_xerror_r702;
static int avp_gl_trap_r702(Display *d,XErrorEvent *e){(void)d;(void)e;avp_gl_xerror_r702=1;return 0;}
static int avp_gl_extension_r702(const char *s,const char *name){size_t n=strlen(name);if(!s)return 0;
    const char *start=s;
    while((s=strstr(s,name))){if((s==start||s[-1]==' ')&&(s[n]==' '||!s[n]))return 1;s+=n;}return 0;}
static void avp_gl_native_close(AvpGLPresent *g){
    if(g->ctx){g->make(g->d,0,NULL);g->destroy(g->d,g->ctx);XSync(g->d,False);}
}
static inline int avp_gl_native_drawable_size(AvpGLPresent *g,unsigned *w,unsigned *h){
    XWindowAttributes a;
    if(!g||!w||!h||!XGetWindowAttributes(g->d,g->win,&a)||a.width<=0||a.height<=0)return 0;
    *w=(unsigned)a.width;*h=(unsigned)a.height;return 1;
}
static int avp_gl_native_bind(AvpGLPresent *g,unsigned w,unsigned h){
    (void)w;(void)h;return g->make(g->d,g->win,g->ctx);
}
static void avp_gl_native_unbind(AvpGLPresent *g){g->make(g->d,0,NULL);}
static int avp_gl_native_swap(AvpGLPresent *g){g->swap(g->d,g->win);return 1;}
static void avp_gl_native_hide(AvpGLPresent *g){(void)g;}
static int avp_gl_native_interval(AvpGLPresent *g,int vsync){
    if(g->interval_ext){XSync(g->d,False);avp_gl_xerror_r702=0;XErrorHandler old=XSetErrorHandler(avp_gl_trap_r702);
        g->interval_ext(g->d,g->win,!!vsync);XSync(g->d,False);XSetErrorHandler(old);if(avp_gl_xerror_r702)return 0;}
    else if(g->interval_mesa&&g->interval_mesa(!!vsync))return 0;
    return 1;
}
#endif
static void avp_gl_close_r702(AvpGLPresent *g){
    avp_gl_native_close(g);free(g->frame_copy);memset(g,0,sizeof(*g));
}
static int avp_gl_set_interval(AvpGLPresent *g,int vsync){
    if(vsync&&!g->has_swap)return 0;
    if(g->interval!=!!vsync){if(!avp_gl_native_interval(g,vsync))return 0;g->interval=!!vsync;}
    return 1;
}
static unsigned avp_gl_shader_r702(AvpGLPresent *g,unsigned type,const char *src){
    unsigned sh=g->createshader(type);int ok=0;if(!sh)return 0;
    g->source(sh,1,&src,NULL);g->compile(sh);g->shaderiv(sh,0x8b81,&ok);
    if(!ok){
        typedef void (AVP_GL_CALL *AvpGLShaderLogR820)(unsigned,int,int*,char*);
        AvpGLShaderLogR820 log=(AvpGLShaderLogR820)g->getproc((const unsigned char*)"glGetShaderInfoLog");
        char msg[4096]={0};if(log)log(sh,(int)sizeof(msg)-1,NULL,msg);
        fprintf(stderr,"[OpenGL shader compile] type=0x%x: %s\n",type,msg[0]?msg:"no driver log");
        g->deleteshader(sh);return 0;
    }return sh;
}
static int avp_gl_open_r702(AvpGLPresent *g,Display *d,Window win,int screen){
    if(g->attempted)return g->ready;
    g->attempted=1;g->d=d;g->win=win;g->interval=-1;
#ifdef _WIN32
    (void)screen;
    if(!avp_gl_wgl_open(g))goto fail;
#elif defined(__APPLE__) && defined(__OBJC__)
    (void)screen;
    if(!avp_gl_cocoa_open(g))goto fail;
#else
    void *lib=avp_gl_library_r702();if(!lib)return 0;
    AvpGLConfig *(*choose)(Display*,int,const int*,int*)=NULL;
    int (*attrib)(Display*,AvpGLConfig,int,int*)=NULL;
    const char *(*extensions)(Display*,int)=NULL;
    AvpGLContext (*create)(Display*,AvpGLConfig,AvpGLContext,Bool,const int*)=NULL;
#define LOAD(f,n) do{*(void **)(&(f))=dlsym(lib,n);if(!(f))goto fail;}while(0)
    LOAD(choose,"glXChooseFBConfig");LOAD(attrib,"glXGetFBConfigAttrib");
    LOAD(extensions,"glXQueryExtensionsString");LOAD(g->getproc,"glXGetProcAddressARB");
    LOAD(g->make,"glXMakeCurrent");LOAD(g->destroy,"glXDestroyContext");LOAD(g->swap,"glXSwapBuffers");
#undef LOAD
    const char *ext=extensions(d,screen);
    if(!avp_gl_extension_r702(ext,"GLX_ARB_create_context")||!avp_gl_extension_r702(ext,"GLX_ARB_create_context_profile"))goto fail;
    create=(__typeof__(create))g->getproc((const unsigned char*)"glXCreateContextAttribsARB");if(!create)goto fail;
    XWindowAttributes wa;if(!XGetWindowAttributes(d,win,&wa))goto fail;
    int attrs[]={0x8010,1,0x8011,1,5,True,8,8,9,8,10,8,0},n=0;
    AvpGLConfig *configs=choose(d,screen,attrs,&n),config=NULL;
    for(int i=0;configs&&i<n;i++){int id=0;if(!attrib(d,configs[i],0x800b,&id)&&(VisualID)id==XVisualIDFromVisual(wa.visual)){config=configs[i];break;}}
    if(configs)XFree(configs);
    if(!config)goto fail;
    /* R820: direct world shaders require GLSL 4.00, and optional early
     * depth programs require 4.20. Do not rely on the driver returning a
     * newer context than the requested minimum (Mesa often does). */
    const int versions[][2]={{4,2},{4,0},{3,3}};
    int bound=0;
    for(unsigned i=0;i<sizeof(versions)/sizeof(versions[0]);i++){
        int ctxattrs[]={0x2091,versions[i][0],0x2092,versions[i][1],0x9126,1,0};
        XSync(d,False);avp_gl_xerror_r702=0;XErrorHandler old=XSetErrorHandler(avp_gl_trap_r702);
        g->ctx=create(d,config,NULL,True,ctxattrs);XSync(d,False);
        bound=g->ctx&&!avp_gl_xerror_r702&&g->make(d,win,g->ctx);XSync(d,False);
        if(bound&&!avp_gl_xerror_r702){XSetErrorHandler(old);break;}
        bound=0;if(g->ctx){g->make(d,0,NULL);g->destroy(d,g->ctx);g->ctx=NULL;XSync(d,False);}
        XSetErrorHandler(old);
    }
    if(!bound)goto fail;
    if(avp_gl_extension_r702(ext,"GLX_EXT_swap_control"))g->interval_ext=(__typeof__(g->interval_ext))g->getproc((const unsigned char*)"glXSwapIntervalEXT");
    if(avp_gl_extension_r702(ext,"GLX_MESA_swap_control"))g->interval_mesa=(__typeof__(g->interval_mesa))g->getproc((const unsigned char*)"glXSwapIntervalMESA");
    g->has_swap=!!(g->interval_ext||g->interval_mesa);
#endif
#define PROC(f,n) do{g->f=(__typeof__(g->f))g->getproc((const unsigned char*)n);if(!g->f)goto fail;}while(0)
    PROC(viewport,"glViewport");PROC(clearcolor,"glClearColor");PROC(clear,"glClear");
    PROC(gentex,"glGenTextures");PROC(bindtex,"glBindTexture");PROC(param,"glTexParameteri");
    PROC(image,"glTexImage2D");PROC(subimage,"glTexSubImage2D");PROC(pixelstore,"glPixelStorei");
    PROC(createshader,"glCreateShader");PROC(source,"glShaderSource");PROC(compile,"glCompileShader");PROC(shaderiv,"glGetShaderiv");PROC(deleteshader,"glDeleteShader");
    PROC(createprogram,"glCreateProgram");PROC(attach,"glAttachShader");PROC(link,"glLinkProgram");PROC(programiv,"glGetProgramiv");PROC(use,"glUseProgram");
    PROC(genvao,"glGenVertexArrays");PROC(bindvao,"glBindVertexArray");PROC(draw,"glDrawArrays");PROC(error,"glGetError");PROC(string,"glGetString");
#undef PROC
    const char *vs="#version 330 core\nout vec2 uv;\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=vec2(p.x,1.0-p.y);gl_Position=vec4(p*2.0-1.0,0,1);}";
    const char *fs="#version 330 core\nin vec2 uv;out vec4 c;uniform sampler2D frame;void main(){c=vec4(texture(frame,uv).rgb,1.0);}";
    unsigned vert=avp_gl_shader_r702(g,0x8b31,vs),frag=avp_gl_shader_r702(g,0x8b30,fs);if(!vert||!frag)goto fail;
    g->program=g->createprogram();g->attach(g->program,vert);g->attach(g->program,frag);g->link(g->program);g->deleteshader(vert);g->deleteshader(frag);
    int linked=0;g->programiv(g->program,0x8b82,&linked);if(!linked)goto fail;
    g->use(g->program);g->genvao(1,&g->vao);g->bindvao(g->vao);g->gentex(1,&g->tex);g->bindtex(0x0de1,g->tex);
    g->param(0x0de1,0x2800,0x2600);g->param(0x0de1,0x2801,0x2600);
    g->param(0x0de1,0x2802,0x812f);g->param(0x0de1,0x2803,0x812f);
    const unsigned char *renderer=g->string(0x1f01);snprintf(g->device,sizeof(g->device),"%s",renderer?(const char*)renderer:"Unknown GL renderer");
    if(g->error())goto fail;
    const unsigned char *version=g->string(0x1f02),*glsl=g->string(0x8b8c);
    if(version)sscanf((const char*)version,"%d.%d",&g->gl_major_r820,&g->gl_minor_r820);
    fprintf(stderr,"[OpenGL context] %s; GL %s; GLSL %s.\n",g->device,version?(const char*)version:"unknown",glsl?(const char*)glsl:"unknown");
    avp_gl_native_unbind(g);g->ready=1;return 1;
fail:
    avp_gl_close_r702(g);g->attempted=1;return 0;
}
/* R841: an all-black endpoint is independent of scanlines, vignette and
 * CRY. Do not link the large world program merely to draw black. */
static inline int avp_gl_black_draw_r841(AvpGLPresent *g,unsigned w,unsigned h,int vsync){
    if(!g||!g->ready||!w||!h||w>INT_MAX||h>INT_MAX||!avp_gl_native_bind(g,w,h))return 0;
    if(!avp_gl_set_interval(g,vsync))goto fail;
    void (AVP_GL_CALL *bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
    void (AVP_GL_CALL *disable)(unsigned)=(__typeof__(disable))g->getproc((const unsigned char*)"glDisable");
    void (AVP_GL_CALL *mask)(unsigned char,unsigned char,unsigned char,unsigned char)=(__typeof__(mask))g->getproc((const unsigned char*)"glColorMask");
    if(!bindfb||!disable||!mask)goto fail;
    bindfb(0x8d40,0);disable(0x0c11);mask(1,1,1,1);
    g->viewport(0,0,w,h);g->clearcolor(0,0,0,1);g->clear(0x4000);
    if(!g->error())return 1;
fail:
    avp_gl_native_unbind(g);return 0;
}
/* Draw the existing 0x00RRGGBB host pixels, without reordering or changing
 * the world, overlays, scanlines or gameplay. The packed GL type defines the
 * component mapping independent of byte endianness. */
static int avp_gl_draw_r702(AvpGLPresent *g,const uint32_t *pixels,unsigned w,unsigned h,unsigned ww,unsigned wh,int x,int y,int vsync){
    if(!g||!g->ready||!pixels||!w||!h||ww>INT_MAX||wh>INT_MAX||w>ww||h>wh||x<0||y<0||(unsigned)x>ww-w||(unsigned)y>wh-h)return 0;
    if(vsync&&!g->has_swap)return 0;
    if(!avp_gl_native_bind(g,ww,wh))return 0;
    if(!avp_gl_set_interval(g,vsync))goto fail;
    /* R755: bound the exact CPU snapshot to 32 MiB. Do not trust a
     * pointer identity: the presentation buffer is modified in place. */
    const int same=g->w==w&&g->h==h;
    const int cacheable=w<=8388608u/h;
    const size_t count=cacheable?(size_t)w*h:0;
    unsigned x0=0,y0=0,x1=w,y1=h;
    if(cacheable&&same&&g->frame_valid)
        avp_gl_art_dirty_r762(g->frame_copy,pixels,w,h,&x0,&y0,&x1,&y1);
    if(!same)g->image(0x0de1,0,0x8058,w,h,0,0x80e1,0x8367,pixels);
    else if(x1){
        /* R773: a single row does not consume an unpack stride. */
        if((x0==0&&x1==w)||y1-y0==1)g->subimage(0x0de1,0,x0,y0,x1-x0,y1-y0,0x80e1,0x8367,pixels+(size_t)y0*w+x0);
        else{
            g->pixelstore(0x0cf2,(int)w); /* GL_UNPACK_ROW_LENGTH */
            g->subimage(0x0de1,0,x0,y0,x1-x0,y1-y0,0x80e1,0x8367,pixels+(size_t)y0*w+x0);
            g->pixelstore(0x0cf2,0);
        }
    }
    if(x1){
        if(g->error())goto fail;
        g->frame_uploads++;
        g->frame_upload_bytes+=(uint64_t)(x1-x0)*(y1-y0)*4u;
        if(x1-x0!=w||y1-y0!=h)g->frame_partial_uploads++;
        if(cacheable){
            if(g->frame_capacity<count){
                uint32_t *p=realloc(g->frame_copy,count*sizeof(*p));
                if(p){g->frame_copy=p;g->frame_capacity=count;}
            }
            g->frame_valid=g->frame_capacity>=count;
            if(g->frame_valid){
                if(x0==0&&x1==w)memcpy(g->frame_copy+(size_t)y0*w,pixels+(size_t)y0*w,(size_t)(y1-y0)*w*4u);
                else for(unsigned j=y0;j<y1;j++)memcpy(g->frame_copy+(size_t)j*w+x0,pixels+(size_t)j*w+x0,(size_t)(x1-x0)*4u);
            }
        }else{free(g->frame_copy);g->frame_copy=NULL;g->frame_capacity=0;g->frame_valid=0;}
    }else g->frame_reuses++;
    g->w=w;g->h=h;
    /* R772: the unscissored fullscreen triangle covers every drawable
     * pixel when the frame fills it. Only margins require a black clear. */
    if(w!=ww||h!=wh){g->clearcolor(0,0,0,1);g->clear(0x4000);}
    g->viewport(x,(int)wh-y-(int)h,w,h);g->draw(4,0,3);
    if(g->error())goto fail;
    return 1;
fail: avp_gl_native_unbind(g);avp_gl_native_hide(g);g->w=g->h=0;g->frame_valid=0;return 0;
}
static int avp_gl_present_r702(AvpGLPresent *g,const uint32_t *pixels,unsigned w,unsigned h,unsigned ww,unsigned wh,int x,int y,int vsync){
    if(!avp_gl_draw_r702(g,pixels,w,h,ww,wh,x,y,vsync))return 0;
    int swapped=avp_gl_native_swap(g);avp_gl_native_unbind(g);if(!swapped){avp_gl_native_hide(g);return 0;}g->active=1;
    if(g->frames++==0)fprintf(stderr,"[OpenGL] First frame presented (%ux%u).\n",w,h);
    return 1;
}
#endif
