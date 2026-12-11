/* Native test: no ROM, no game objects. Run on a Windows desktop with a
 * 3.3-capable driver. Return 77 for unavailable OpenGL, not a pass. */
#include "../src/pc_gl_present_r702.h"
#include <assert.h>
#include "../src/pc_win32_dpi_r724.h"
int main(void){
    avp_win32_dpi_init_r724();
    HWND win=CreateWindowExW(0,L"STATIC",L"AVP WGL smoke",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        CW_USEDEFAULT,CW_USEDEFAULT,360,300,NULL,NULL,GetModuleHandleW(NULL),NULL);
    if(!win)return 1;
    RECT r;GetClientRect(win,&r);unsigned ww=(unsigned)r.right,wh=(unsigned)r.bottom;
    AvpGLPresent g={0};
    if(!avp_gl_open_r702(&g,NULL,win,0)){DestroyWindow(win);puts("SKIP: OpenGL 3.3 unavailable");return 77;}
    const uint32_t pixels[4]={0x123456,0xabcdef,0xff0000,0x00ff00};
    for(int i=0;i<2;i++){
        if(i){
            assert(SetWindowPos(win,NULL,0,0,421,317,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE));
            assert(GetClientRect(win,&r));ww=(unsigned)r.right;wh=(unsigned)r.bottom;
        }
        assert(!avp_gl_draw_r702(&g,pixels,2,2,ww+1,wh,4,5,0));
        assert(avp_gl_draw_r702(&g,pixels,2,2,ww,wh,4,5,0));
        RECT child;assert(GetClientRect(g.child,&child));assert((unsigned)child.right==ww&&(unsigned)child.bottom==wh);
        void (AVP_GL_CALL *readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g.getproc((const unsigned char*)"glReadPixels");
        uint32_t rb[4]={0};assert(readpix);readpix(4,(int)wh-7,2,2,0x80e1,0x8367,rb);
        assert(!g.error());for(unsigned j=0;j<2;j++)for(unsigned x=0;x<2;x++)assert((rb[(1-j)*2+x]&0xffffff)==pixels[j*2+x]);
        assert(avp_gl_native_swap(&g));avp_gl_native_unbind(&g);
        avp_gl_native_hide(&g);assert(!IsWindowVisible(g.child));
        HDC dc=GetDC(win);assert(dc);SetPixel(dc,0,0,RGB(18,52,86));assert(GetPixel(dc,0,0)==RGB(18,52,86));ReleaseDC(win,dc);
        avp_gl_close_r702(&g);assert(!g.ready);assert(avp_gl_open_r702(&g,NULL,win,0));
    }
    assert(avp_gl_present_r702(&g,pixels,2,2,ww,wh,4,5,0));
    printf("PASS: %s, WGL RGB readback, GDI fallback and context recreation\n",g.device);
    avp_gl_close_r702(&g);DestroyWindow(win);return 0;
}
