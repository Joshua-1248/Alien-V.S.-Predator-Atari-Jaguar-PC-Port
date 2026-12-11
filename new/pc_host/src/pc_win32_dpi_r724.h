/* Independently authored Win32 DPI adapter. Public Microsoft Win32 ABI.
 * Runtime resolution retains compatibility with older system DLLs. */
#ifndef AVP_WIN32_DPI_R724_H
#define AVP_WIN32_DPI_R724_H
#include <windows.h>
#include <stdlib.h>
#include <string.h>
/* Opt in until native multi-monitor validation is available. Call before UI. */
static inline void avp_win32_dpi_init_r724(void){
    static int tried;
    if(tried)return;
    tried=1;
    const char *enable=getenv("AVP_WIN32_PER_MONITOR_DPI");
    if(!enable||strcmp(enable,"1"))return;
    HMODULE user=GetModuleHandleW(L"user32.dll");
    if(!user)return;
    BOOL (WINAPI *set_context)(HANDLE)=(__typeof__(set_context))(void*)GetProcAddress(user,"SetProcessDpiAwarenessContext");
    /* -4 = PER_MONITOR_AWARE_V2; -3 = PER_MONITOR_AWARE. Respect manifests. */
    if(set_context){
        if(set_context((HANDLE)(INT_PTR)-4)||GetLastError()==ERROR_ACCESS_DENIED)return;
        if(set_context((HANDLE)(INT_PTR)-3)||GetLastError()==ERROR_ACCESS_DENIED)return;
    }
    BOOL (WINAPI *set_system)(void)=(__typeof__(set_system))(void*)GetProcAddress(user,"SetProcessDPIAware");
    if(set_system)(void)set_system();
}
static inline BOOL avp_win32_adjust_client_r724(HWND wnd,RECT *r,DWORD style){
    HMODULE user=GetModuleHandleW(L"user32.dll");
    if(user){
        UINT (WINAPI *window_dpi)(HWND)=(__typeof__(window_dpi))(void*)GetProcAddress(user,"GetDpiForWindow");
        UINT (WINAPI *system_dpi)(void)=(__typeof__(system_dpi))(void*)GetProcAddress(user,"GetDpiForSystem");
        BOOL (WINAPI *adjust)(LPRECT,DWORD,BOOL,DWORD,UINT)=(__typeof__(adjust))(void*)GetProcAddress(user,"AdjustWindowRectExForDpi");
        UINT dpi=wnd&&window_dpi?window_dpi(wnd):system_dpi?system_dpi():0;
        if(dpi&&adjust){RECT tmp=*r;if(adjust(&tmp,style,FALSE,0,dpi)){*r=tmp;return TRUE;}}
    }
    return AdjustWindowRect(r,style,FALSE);
}
#endif
