/* Standalone native host diagnostic: synthetic DPI notification plus actual
 * client geometry, not a substitute for a physical multi-monitor test. */
#include "pc/win32_xlib_compat.h"
#include "../src/pc_win32_dpi_r724.h"
#include <assert.h>
#include <stdio.h>
static void check_configure(Display *d,HWND w){
    RECT r;assert(GetClientRect(w,&r));int seen=0;
    while(XPending(d)){
        XEvent e;assert(XNextEvent(d,&e)==0);
        if(e.type==ConfigureNotify)seen=e.xconfigure.width==r.right-r.left&&e.xconfigure.height==r.bottom-r.top;
    }
    assert(seen);
}
int main(void){
    Display *d=XOpenDisplay(NULL);assert(d);
    HWND w=XCreateSimpleWindow(d,NULL,0,0,400,300,0,0,0);assert(w);
    XMapWindow(d,w);
    while(XPending(d)){XEvent e;XNextEvent(d,&e);}
    RECT r;assert(GetWindowRect(w,&r));r.right+=37;r.bottom+=19;
    SendMessageA(w,0x02e0,MAKELONG(144,144),(LPARAM)&r);
    RECT got;assert(GetWindowRect(w,&got));assert(got.right-got.left==r.right-r.left&&got.bottom-got.top==r.bottom-r.top);
    check_configure(d,w);
    /* WM_SIZE's packed lParam is not authoritative. */
    SendMessageA(w,WM_SIZE,SIZE_RESTORED,MAKELONG(1,1));check_configure(d,w);
    XDestroyWindow(d,w);XCloseDisplay(d);puts("PASS: Win32 DPI message and physical client resize events");return 0;
}
