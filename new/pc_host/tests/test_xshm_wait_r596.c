#define _POSIX_C_SOURCE 200809L
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "pc/pc_xshm_compat.h"
#include <sys/ipc.h>
#include <sys/shm.h>
#include <assert.h>
#include <stdio.h>
#include "../src/pc_xshm_wait_r596.h"
int main(void){
    Display *d=XOpenDisplay(NULL);assert(d&&XShmQueryExtension(d));
    int sc=DefaultScreen(d);Window w=XCreateSimpleWindow(d,RootWindow(d,sc),0,0,64,64,0,0,0);
    GC gc=XCreateGC(d,w,0,NULL);XMapWindow(d,w);XSync(d,False);
    XShmSegmentInfo s={0};XImage *im=XShmCreateImage(d,DefaultVisual(d,sc),DefaultDepth(d,sc),ZPixmap,NULL,&s,64,64);assert(im);
    s.shmid=shmget(IPC_PRIVATE,im->bytes_per_line*im->height,IPC_CREAT|0600);assert(s.shmid>=0);
    s.shmaddr=shmat(s.shmid,NULL,0);assert(s.shmaddr!=(char*)-1);im->data=s.shmaddr;
    assert(XShmAttach(d,&s));XSync(d,False);shmctl(s.shmid,IPC_RMID,NULL);
    int type=XShmGetEventBase(d)+ShmCompletion,busy[2];unsigned fallback=0;
    for(unsigned i=0;i<64;i++){
        const unsigned long color=(i*0x10203u)&0xffffffu;
        for(int y=0;y<64;y++)for(int x=0;x<64;x++)XPutPixel(im,x,y,color);
        assert(XShmPutImage(d,w,gc,im,0,0,0,0,64,64,(i&1)?False:True));XFlush(d);
        XEvent input={0};input.type=ClientMessage;input.xclient.window=w;input.xclient.format=32;input.xclient.data.l[0]=123;XPutBackEvent(d,&input);
        busy[0]=1;busy[1]=0;
        int r=avp_xshm_wait_writer_r596(d,type,s.shmseg,0,busy,0);assert(!busy[0]);
        if(i&1){assert(r==1);fallback++;}
        XEvent e;assert(XCheckTypedEvent(d,ClientMessage,&e)&&e.xclient.data.l[0]==123);
        XImage *read=XGetImage(d,w,0,0,64,64,AllPlanes,ZPixmap);assert(read);
        assert(XGetPixel(read,0,0)==color&&XGetPixel(read,63,63)==color);XDestroyImage(read);
    }
    XShmDetach(d,&s);XSync(d,False);im->data=NULL;XDestroyImage(im);shmdt(s.shmaddr);XFreeGC(d,gc);XDestroyWindow(d,w);XCloseDisplay(d);
    printf("PASS 64 real XShm uploads, %u intentionally missing completion events recovered with server barrier; input and output preserved\n",fallback);
}
