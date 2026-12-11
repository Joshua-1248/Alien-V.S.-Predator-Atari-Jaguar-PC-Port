#ifndef AVP_PC_X11_PRESENT_R597_H
#define AVP_PC_X11_PRESENT_R597_H
#include <X11/Xlib.h>
#include <poll.h>
#include <time.h>
#include <errno.h>
/* Timeout is NOT proof of pixmap idleness; caller retires it. */
static inline unsigned long long avp_x11_clock_r597(void)
{
    struct timespec ts;
    if(clock_gettime(CLOCK_MONOTONIC,&ts)!=0)return 0;
    return (unsigned long long)ts.tv_sec*1000000000ull+(unsigned long long)ts.tv_nsec;
}
static inline int avp_x11_wait_event_r597(Display *d,XEvent *event,
    Bool (*predicate)(Display *,XEvent *,XPointer),XPointer data,unsigned timeout_ms)
{
    const unsigned long long start=avp_x11_clock_r597();
    const unsigned long long budget=(unsigned long long)timeout_ms*1000000ull;
    for(;;){
        if(XCheckIfEvent(d,event,predicate,data))return 1;
        const unsigned long long now=avp_x11_clock_r597();
        if(!start || now<start || now-start>=budget)return 0;
        struct pollfd pfd={ConnectionNumber(d),POLLIN,0};
        int r=poll(&pfd,1,(int)((budget-(now-start)+999999ull)/1000000ull));
        if(r<0 && errno==EINTR)continue;
        if(r<=0 || (pfd.revents&(POLLERR|POLLHUP|POLLNVAL)))return 0;
    }
}
/* Server retains its references for queued Present work. Never write the
 * uncertain pixmap again; copying from it is read-only. */
static inline Pixmap avp_x11_retire_present_r597(Display *d,Window win,GC gc,
    Pixmap old,unsigned w,unsigned h,unsigned depth)
{
    Pixmap fresh=XCreatePixmap(d,win,w,h,depth);
    XCopyArea(d,old,win,gc,0,0,w,h,0,0);
    XFreePixmap(d,old);
    XFlush(d);
    return fresh;
}
/* Clear only the complement of the following opaque image upload. */
static inline void avp_x11_clear_before_upload_r597(Display *d,Drawable dst,GC gc,
    int enabled,int x,int y,unsigned w,unsigned h,unsigned iw,unsigned ih)
{
    if(!enabled || x<0 || y<0 || !iw || !ih || (unsigned)x>w || (unsigned)y>h ||
       iw>w-(unsigned)x || ih>h-(unsigned)y){
        XFillRectangle(d,dst,gc,0,0,w,h);return;
    }
    const unsigned left=(unsigned)x,top=(unsigned)y,right=left+iw,bottom=top+ih;
    if(top)XFillRectangle(d,dst,gc,0,0,w,top);
    if(bottom<h)XFillRectangle(d,dst,gc,0,(int)bottom,w,h-bottom);
    if(left)XFillRectangle(d,dst,gc,0,y,left,ih);
    if(right<w)XFillRectangle(d,dst,gc,(int)right,y,w-right,ih);
}
#endif
