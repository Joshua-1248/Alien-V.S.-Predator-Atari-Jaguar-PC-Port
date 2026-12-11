/* Actual X11 draw/readback, missing-event timeout and queued-input test.
 * Present server ownership itself is not emulated by this fixture. */
#include "../src/pc_x11_present_r597.h"
#include <X11/Xutil.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static Bool wanted(Display *d,XEvent *e,XPointer unused)
{ (void)d;(void)unused;return e->type==ClientMessage && e->xclient.data.l[0]==1234; }
int main(void)
{
    Display *d=XOpenDisplay(NULL);assert(d);int s=DefaultScreen(d);
    unsigned depth=(unsigned)DefaultDepth(d,s);
    const unsigned w=2560,h=1440;
    Window win=XCreateSimpleWindow(d,RootWindow(d,s),0,0,w,h,0,0,0);
    XMapWindow(d,win);GC gc=XCreateGC(d,win,0,NULL);XSync(d,False);
    Pixmap a=XCreatePixmap(d,win,w,h,depth),b=XCreatePixmap(d,win,w,h,depth);
    const int rect[][4]={{0,0,2560,1440},{320,0,1920,1440},{0,171,2560,1097},{17,19,2500,1350},{0,0,2559,1439},{1279,719,1,1},{-3,0,2560,1440},{0,0,2561,1440},{0,0,0,1440}};
    size_t checked=0;
    for(unsigned k=0;k<sizeof(rect)/sizeof(rect[0]);k++){
        int x=rect[k][0],y=rect[k][1];unsigned iw=(unsigned)rect[k][2],ih=(unsigned)rect[k][3];
        for(int enabled=0;enabled<=1;enabled++){
            XSetForeground(d,gc,0x112233);XFillRectangle(d,a,gc,0,0,w,h);XFillRectangle(d,b,gc,0,0,w,h);
            XSetForeground(d,gc,BlackPixel(d,s));XFillRectangle(d,a,gc,0,0,w,h);
            avp_x11_clear_before_upload_r597(d,b,gc,enabled,x,y,w,h,iw,ih);
            /* Upload opaque patterned image, including black and nonblack. */
            if(iw&&ih){
                XImage *im=XCreateImage(d,DefaultVisual(d,s),depth,ZPixmap,0,NULL,iw,ih,32,0);assert(im);
                im->data=calloc((size_t)im->bytes_per_line,ih);assert(im->data);
                for(unsigned yy=0;yy<ih;yy++)for(unsigned xx=0;xx<iw;xx++)if((xx+yy)%7u==0)XPutPixel(im,xx,yy,0xaaff11u);
                XPutImage(d,a,gc,im,0,0,x,y,iw,ih);XPutImage(d,b,gc,im,0,0,x,y,iw,ih);XDestroyImage(im);
            }
            XSetForeground(d,gc,WhitePixel(d,s));XDrawString(d,a,gc,4,20,"HUD",3);XDrawString(d,b,gc,4,20,"HUD",3);
            XImage *ia=XGetImage(d,a,0,0,w,h,AllPlanes,ZPixmap),*ib=XGetImage(d,b,0,0,w,h,AllPlanes,ZPixmap);assert(ia&&ib);
            for(unsigned yy=0;yy<h;yy++)for(unsigned xx=0;xx<w;xx++)assert(XGetPixel(ia,xx,yy)==XGetPixel(ib,xx,yy));
            checked+=(size_t)w*h;XDestroyImage(ia);XDestroyImage(ib);
        }
    }
    /* Queue unrelated keyboard and client events, ensure timed wait doesn't
     * consume either, then exercise the event-success branch. */
    XEvent key={0},msg={0},out={0};key.xkey.type=KeyPress;key.xkey.keycode=38;key.xkey.display=d;key.xkey.window=win;
    msg.xclient.type=ClientMessage;msg.xclient.display=d;msg.xclient.window=win;msg.xclient.format=32;msg.xclient.data.l[0]=1234;
    XPutBackEvent(d,&key);
    unsigned long long start=avp_x11_clock_r597();
    assert(!avp_x11_wait_event_r597(d,&out,wanted,NULL,50));
    unsigned long long elapsed=avp_x11_clock_r597()-start;assert(elapsed>=45000000ull&&elapsed<1000000000ull);
    assert(XCheckTypedEvent(d,KeyPress,&out)&&out.xkey.keycode==38);
    XPutBackEvent(d,&msg);XPutBackEvent(d,&key);
    assert(avp_x11_wait_event_r597(d,&out,wanted,NULL,50));assert(out.xclient.data.l[0]==1234);
    assert(XCheckTypedEvent(d,KeyPress,&out)&&out.xkey.keycode==38);
    /* A fresh pixmap replaces the old XID, and the last image is copied to
     * the window. Actual pending Present refs are not tested by Xvfb. */
    XSetForeground(d,gc,0x55cc99);XFillRectangle(d,b,gc,0,0,w,h);
    Pixmap fresh=avp_x11_retire_present_r597(d,win,gc,b,w,h,depth);assert(fresh&&fresh!=b);
    XImage *last=XGetImage(d,win,0,0,w,h,AllPlanes,ZPixmap);assert(last);
    for(unsigned yy=0;yy<h;yy++)for(unsigned xx=0;xx<w;xx++)assert(XGetPixel(last,xx,yy)==0x55cc99u);
    XDestroyImage(last);XFreePixmap(d,fresh);XFreePixmap(d,a);XFreeGC(d,gc);XDestroyWindow(d,win);XCloseDisplay(d);
    printf("PASS %zu exact X11 pixels, nine geometries with optimization off/on; %u timeout-copy pixels; queued input preserved; wait %.3f ms\n",checked,w*h,(double)elapsed/1e6);
}
