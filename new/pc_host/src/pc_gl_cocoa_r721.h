/* Independently authored macOS presentation adapter, for a main-thread
 * Cocoa host. Uses Apple system OpenGL 4.1 core (GLSL 330). No external
 * source or SDK redistribution. Requires Objective-C without ARC. */
#ifndef AVP_GL_COCOA_R721_H
#define AVP_GL_COCOA_R721_H
#if !defined(__OBJC__) || __has_feature(objc_arc)
#error Build this adapter as Objective-C without ARC
#endif
@interface AvpGLViewR721 : NSOpenGLView
@end
@implementation AvpGLViewR721
- (NSView *)hitTest:(NSPoint)point { (void)point; return nil; }
- (BOOL)acceptsFirstResponder { return NO; }
@end
static AvpGLProc avp_gl_cocoa_getproc(const unsigned char *name){
    static void *lib;
    if(!lib)lib=dlopen("/System/Library/Frameworks/OpenGL.framework/OpenGL",RTLD_NOW|RTLD_LOCAL);
    return lib?(AvpGLProc)dlsym(lib,(const char*)name):NULL;
}
static void avp_gl_native_hide(AvpGLPresent *g){[g->child setHidden:YES];g->active=0;}
static void avp_gl_native_unbind(AvpGLPresent *g){(void)g;[NSOpenGLContext clearCurrentContext];}
static void avp_gl_native_close(AvpGLPresent *g){
    if(g->child){avp_gl_native_hide(g);avp_gl_native_unbind(g);
        [[g->child openGLContext] clearDrawable];[g->child removeFromSuperview];[g->child release];}
}
/* Cocoa layout is in points; renderer sizes and offsets are in backing pixels.
 * Requery after resize or movement between displays with different scales. */
static int avp_gl_cocoa_drawable_size(AvpGLPresent *g,unsigned *w,unsigned *h){
    if(!g->child||!g->ctx||!w||!h||![NSThread isMainThread])return 0;
    NSRect b=[g->win bounds];
    if(!NSEqualRects([g->child frame],b))[g->child setFrame:b];
    NSRect pixels=[g->child convertRectToBacking:[g->child bounds]];
    CGFloat pw=NSWidth(pixels),ph=NSHeight(pixels);
    if(!(pw>=1.0&&ph>=1.0&&pw<=INT_MAX&&ph<=INT_MAX))return 0;
    *w=(unsigned)(pw+0.5);*h=(unsigned)(ph+0.5);return 1;
}
static int avp_gl_native_bind(AvpGLPresent *g,unsigned w,unsigned h){
    unsigned dw,dh;
    if(!avp_gl_cocoa_drawable_size(g,&dw,&dh)||dw!=w||dh!=h)return 0;
    NSOpenGLContext *ctx=(NSOpenGLContext*)g->ctx;[ctx update];[ctx makeCurrentContext];
    return [NSOpenGLContext currentContext]==ctx;
}
static int avp_gl_native_swap(AvpGLPresent *g){
    if(!g->child||!g->ctx)return 0;
    [g->child setHidden:NO];[(NSOpenGLContext*)g->ctx flushBuffer];return 1;
}
static int avp_gl_native_interval(AvpGLPresent *g,int vsync){
    int value=!!vsync,actual=-1;NSOpenGLContext *ctx=(NSOpenGLContext*)g->ctx;
    [ctx setValues:&value forParameter:NSOpenGLContextParameterSwapInterval];
    [ctx getValues:&actual forParameter:NSOpenGLContextParameterSwapInterval];return actual==value;
}
static int avp_gl_cocoa_open(AvpGLPresent *g){
    if(!g->win||![NSThread isMainThread])return 0;
    NSOpenGLPixelFormatAttribute attrs[]={NSOpenGLPFAOpenGLProfile,NSOpenGLProfileVersion4_1Core,
        NSOpenGLPFAColorSize,24,NSOpenGLPFAAlphaSize,8,NSOpenGLPFADoubleBuffer,NSOpenGLPFAAccelerated,0};
    NSOpenGLPixelFormat *pf=[[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];if(!pf)return 0;
    g->child=[[AvpGLViewR721 alloc] initWithFrame:[g->win bounds] pixelFormat:pf];[pf release];
    if(!g->child)return 0;
    [g->child setWantsBestResolutionOpenGLSurface:YES];
    [g->child setAutoresizingMask:NSViewWidthSizable|NSViewHeightSizable];
    [g->win addSubview:g->child];
    NSOpenGLContext *ctx=[g->child openGLContext];if(!ctx)return 0;
    g->ctx=ctx;[ctx makeCurrentContext];
    g->getproc=avp_gl_cocoa_getproc;g->has_swap=1;
    /* Keep the drawable visible until first upload, then allow the host
     * to hide it for software fallback. No app-level host is added here. */
    return [NSOpenGLContext currentContext]==ctx;
}
#endif
