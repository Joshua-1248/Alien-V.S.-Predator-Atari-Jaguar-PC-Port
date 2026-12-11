/* R721 independently authored WGL adapter; system Windows SDK ABI only.
 * A private child HWND owns the pixel format; GDI parent is untouched. */
#ifndef AVP_GL_WGL_R721_H
#define AVP_GL_WGL_R721_H
#include <wchar.h>
static HMODULE avp_gl_wgl_library(void){
    static HMODULE lib;static int tried;
    if(!tried){wchar_t path[MAX_PATH];tried=1;UINT n=GetSystemDirectoryW(path,MAX_PATH);
        if(n&&n<MAX_PATH-16u){wcscat(path,L"\\opengl32.dll");lib=LoadLibraryW(path);}}
    return lib;
}
static AvpGLProc avp_gl_wgl_getproc(const unsigned char *name){
    HMODULE lib=avp_gl_wgl_library();if(!lib)return NULL;
    PROC (WINAPI *lookup)(LPCSTR)=(__typeof__(lookup))(void*)GetProcAddress(lib,"wglGetProcAddress");
    PROC proc=lookup?lookup((const char*)name):NULL;
    uintptr_t v=(uintptr_t)proc;
    if(v<=3u||v==UINTPTR_MAX)proc=GetProcAddress(lib,(const char*)name);
    return (AvpGLProc)(void*)proc;
}
static LRESULT CALLBACK avp_gl_wgl_window_proc(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(w,&ps);EndPaint(w,&ps);return 0;}
    return DefWindowProcW(w,m,a,b);
}
static void avp_gl_native_hide(AvpGLPresent *g){
    if(g->child&&IsWindowVisible(g->child))ShowWindow(g->child,SW_HIDE);
    g->active=0;
}
static void avp_gl_native_unbind(AvpGLPresent *g){if(g->wgl_make)g->wgl_make(NULL,NULL);}
static void avp_gl_native_close(AvpGLPresent *g){
    avp_gl_native_hide(g);
    if(g->ctx){avp_gl_native_unbind(g);g->wgl_delete((HGLRC)g->ctx);}
    if(g->dc&&g->child)ReleaseDC(g->child,g->dc);
    if(g->child)DestroyWindow(g->child);
}
static int avp_gl_wgl_parent_size_matches(HWND win,unsigned w,unsigned h){
    RECT r;
    return win&&w&&h&&w<=INT_MAX&&h<=INT_MAX&&GetClientRect(win,&r)&&
        (unsigned)(r.right-r.left)==w&&(unsigned)(r.bottom-r.top)==h;
}
#ifdef AVP_GL_GAMEPLAY_BUILD
/* Shared source-world draw uses the drawable's client size, never a
 * Linux-specific XWindowAttributes query. The WGL child keeps the pixel
 * format private, with the normal parent window as the size authority. */
static int avp_gl_native_drawable_size(AvpGLPresent *g,unsigned *w,unsigned *h){
    RECT r;
    if(!g||!g->win||!w||!h||!GetClientRect(g->win,&r)||
       r.right<=r.left||r.bottom<=r.top)return 0;
    *w=(unsigned)(r.right-r.left);*h=(unsigned)(r.bottom-r.top);return 1;
}
#endif /* AVP_GL_GAMEPLAY_BUILD */
static int avp_gl_native_bind(AvpGLPresent *g,unsigned w,unsigned h){
    RECT r;
    /* Reject stale host dimensions rather than stretching/cropping the frame. */
    if(!g->child||!g->ctx||!avp_gl_wgl_parent_size_matches(g->win,w,h))return 0;
    if(!GetClientRect(g->child,&r))return 0;
    if((unsigned)(r.right-r.left)!=w||(unsigned)(r.bottom-r.top)!=h){
        if(!SetWindowPos(g->child,NULL,0,0,(int)w,(int)h,SWP_NOACTIVATE|SWP_NOZORDER)||!GetClientRect(g->child,&r))return 0;
        if((unsigned)(r.right-r.left)!=w||(unsigned)(r.bottom-r.top)!=h)return 0;
    }
    return !!g->wgl_make(g->dc,(HGLRC)g->ctx);
}
static int avp_gl_native_swap(AvpGLPresent *g){
    if(!g->child||!g->dc)return 0;
    if(!IsWindowVisible(g->child))ShowWindow(g->child,SW_SHOWNOACTIVATE);
    if(!SwapBuffers(g->dc)){
        const DWORD win32_error=GetLastError();
        fprintf(stderr,"[OpenGL Windows WGL] SwapBuffers failed (Win32=%lu); returning to GDI fallback.\n",
            (unsigned long)win32_error);
        avp_gl_native_hide(g);return 0;
    }
    return 1;
}
static int avp_gl_native_interval(AvpGLPresent *g,int vsync){return !g->wgl_interval||!!g->wgl_interval(!!vsync);}
static int avp_gl_wgl_has_extension(const char *list,const char *name){
    if(!list)return 0;
    size_t n=strlen(name);const char *start=list;
    while((list=strstr(list,name))){if((list==start||list[-1]==' ')&&(list[n]==' '||!list[n]))return 1;list+=n;}
    return 0;
}
static int avp_gl_wgl_open(AvpGLPresent *g){
    HMODULE lib=avp_gl_wgl_library();if(!lib||!g->win)return 0;
    HGLRC (WINAPI *legacy_create)(HDC)=(__typeof__(legacy_create))(void*)GetProcAddress(lib,"wglCreateContext");
    g->wgl_make=(__typeof__(g->wgl_make))(void*)GetProcAddress(lib,"wglMakeCurrent");
    g->wgl_delete=(__typeof__(g->wgl_delete))(void*)GetProcAddress(lib,"wglDeleteContext");
    if(!legacy_create||!g->wgl_make||!g->wgl_delete)return 0;
    static const wchar_t name[]=L"AVP_OpenGL_R721";HINSTANCE instance=GetModuleHandleW(NULL);
    WNDCLASSW wc={0};wc.style=CS_OWNDC;wc.lpfnWndProc=avp_gl_wgl_window_proc;wc.hInstance=instance;wc.lpszClassName=name;
    if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return 0;
    RECT r;if(!GetClientRect(g->win,&r))return 0;
    g->child=CreateWindowExW(0,name,L"",WS_CHILD|WS_CLIPSIBLINGS,0,0,r.right,r.bottom,g->win,NULL,instance,NULL);
    if(!g->child)return 0;
    g->dc=GetDC(g->child);if(!g->dc)return 0;
    PIXELFORMATDESCRIPTOR want={0},actual={0};want.nSize=sizeof(want);want.nVersion=1;
    want.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    want.iPixelType=PFD_TYPE_RGBA;want.cColorBits=24;want.iLayerType=PFD_MAIN_PLANE;
    int pf=ChoosePixelFormat(g->dc,&want);
    if(!pf||!DescribePixelFormat(g->dc,pf,sizeof(actual),&actual)||(actual.dwFlags&want.dwFlags)!=want.dwFlags||
       actual.iPixelType!=PFD_TYPE_RGBA||actual.cRedBits<8||actual.cGreenBits<8||actual.cBlueBits<8){
        fprintf(stderr,"[OpenGL Windows WGL] No compatible double-buffered RGBA pixel format (Win32=%lu).\n",
            (unsigned long)GetLastError());return 0;
    }
    if(!SetPixelFormat(g->dc,pf,&actual)){
        fprintf(stderr,"[OpenGL Windows WGL] SetPixelFormat failed (Win32=%lu).\n",
            (unsigned long)GetLastError());return 0;
    }
    HGLRC legacy=legacy_create(g->dc);if(!legacy)return 0;
    g->ctx=legacy;if(!g->wgl_make(g->dc,legacy)){
        fprintf(stderr,"[OpenGL Windows] wglMakeCurrent(legacy) failed: Win32=%lu.\n",
            (unsigned long)GetLastError());return 0;
    }
    g->getproc=avp_gl_wgl_getproc;
    /* Query the driver behind this HWND before requesting a core profile.
     * Windows' software-only OpenGL 1.1 implementation can otherwise look
     * indistinguishable from a missing NVIDIA/AMD/Intel device. */
    {
        typedef const unsigned char *(AVP_GL_CALL *GetString)(unsigned);
        GetString get_string=(GetString)g->getproc((const unsigned char*)"glGetString");
        const unsigned char *vendor=get_string?get_string(0x1f00):NULL;
        const unsigned char *device=get_string?get_string(0x1f01):NULL;
        const unsigned char *version=get_string?get_string(0x1f02):NULL;
        fprintf(stderr,"[OpenGL Windows WGL] Legacy driver: vendor=%s renderer=%s GL=%s.\n",
            vendor?(const char*)vendor:"unknown",device?(const char*)device:"unknown",
            version?(const char*)version:"unknown");
    }
    const char *(WINAPI *extensions)(HDC)=(__typeof__(extensions))g->getproc((const unsigned char*)"wglGetExtensionsStringARB");
    const char *(WINAPI *extensions_ext)(void)=(__typeof__(extensions_ext))g->getproc((const unsigned char*)"wglGetExtensionsStringEXT");
    const char *ext=extensions?extensions(g->dc):extensions_ext?extensions_ext():NULL;
    if(!avp_gl_wgl_has_extension(ext,"WGL_ARB_create_context")||
       !avp_gl_wgl_has_extension(ext,"WGL_ARB_create_context_profile")){
        fprintf(stderr,"[OpenGL Windows WGL] Driver does not expose WGL_ARB_create_context and core-profile creation; GL 3.3+ required.\n");
        return 0;
    }
    HGLRC (WINAPI *create)(HDC,HGLRC,const int*)=(__typeof__(create))g->getproc((const unsigned char*)"wglCreateContextAttribsARB");
    if(!create)return 0;
    /* Use the exact version order already requested by the Linux GLX
     * adapter. Direct GPU scenery requires GLSL 4.00; optional early-depth
     * draws require GL 4.2. 3.3 remains a presentation-only fallback. */
    static const int versions[][2]={{4,2},{4,0},{3,3}};
    HGLRC core=NULL;unsigned chosen=0;DWORD last_error=0;
    for(unsigned i=0;i<sizeof(versions)/sizeof(versions[0]);i++){
        const int attrs[]={0x2091,versions[i][0],0x2092,versions[i][1],0x9126,1,0};
        HGLRC candidate=create(g->dc,NULL,attrs);
        if(candidate&&g->wgl_make(g->dc,candidate)){
            core=candidate;chosen=i;break;
        }
        last_error=GetLastError();
        if(candidate)g->wgl_delete(candidate);
        /* A rejected context cannot be allowed to strand the legacy
         * bootstrap unbound before the next WGL attempt. */
        if(!g->wgl_make(g->dc,legacy))return 0;
    }
    if(!core){
        fprintf(stderr,"[OpenGL Windows WGL] No 4.2/4.0/3.3 core context (Win32=%lu).\n",
            (unsigned long)last_error);return 0;
    }
    g->ctx=core;g->wgl_delete(legacy);
    fprintf(stderr,"[OpenGL Windows WGL] Requested core context GL %d.%d.\n",
        versions[chosen][0],versions[chosen][1]);
    ext=extensions?extensions(g->dc):extensions_ext?extensions_ext():NULL;
    if(avp_gl_wgl_has_extension(ext,"WGL_EXT_swap_control"))g->wgl_interval=(__typeof__(g->wgl_interval))g->getproc((const unsigned char*)"wglSwapIntervalEXT");
    g->has_swap=!!g->wgl_interval;return 1;
}
#endif
