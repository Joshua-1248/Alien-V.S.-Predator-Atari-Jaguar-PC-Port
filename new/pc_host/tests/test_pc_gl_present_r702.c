/* Independently authored synthetic OpenGL test; no retail data. */
#include "../src/pc_gl_present_r702.h"
#include <assert.h>
static unsigned errors;
static int count_error(Display*d,XErrorEvent*e){(void)d;(void)e;++errors;return 0;}
static void check(AvpGLPresent *g,unsigned w,unsigned h,unsigned ww,unsigned wh,int x,int y,unsigned seed){
    uint32_t *pixels=malloc(w*h*4),*readback=malloc(ww*wh*4);assert(pixels&&readback);
    for(unsigned i=0;i<w*h;i++)pixels[i]=(i*0x1d20a3u+seed*0x290f71u)&0xffffffu;
    assert(avp_gl_draw_r702(g,pixels,w,h,ww,wh,x,y,0));
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(readpix);
    readpix(0,0,ww,wh,0x80e1,0x8367,readback);assert(!g->error());
    for(unsigned j=0;j<wh;j++)for(unsigned i=0;i<ww;i++){
        uint32_t expected=0;if(i>=(unsigned)x&&i<(unsigned)x+w&&j>=(unsigned)y&&j<(unsigned)y+h)expected=pixels[(j-y)*w+i-x];
        uint32_t actual=readback[(wh-1-j)*ww+i]&0xffffff;
        if(actual!=expected){fprintf(stderr,"mismatch %u,%u %06x != %06x\n",i,j,actual,expected);abort();}
    }
    g->swap(g->d,g->win);g->make(g->d,0,NULL);XSync(g->d,False);
    assert(!errors);assert(avp_gl_present_r702(g,pixels,w,h,ww,wh,x,y,0));XSync(g->d,False);assert(!errors);
    printf("PASS: %ux%u in %ux%u at %d,%d (%u exact RGB pixels)\n",w,h,ww,wh,x,y,ww*wh);
    free(pixels);free(readback);
}
int main(int argc,char **argv){Display*d=XOpenDisplay(NULL);assert(d);XSetErrorHandler(count_error);int s=DefaultScreen(d);
    Window win=XCreateSimpleWindow(d,RootWindow(d,s),0,0,320,240,0,0,0);XMapWindow(d,win);XSync(d,False);
    AvpGLPresent g={0};if(argc>1){assert(!avp_gl_open_r702(&g,d,win,s));assert(g.attempted&&!g.ready);assert(!avp_gl_open_r702(&g,d,win,s));puts("PASS: no GLX, nonfatal fallback");}
    else{assert(avp_gl_open_r702(&g,d,win,s));printf("GL renderer: %s, swap control: %d\n",g.device,g.has_swap);
        check(&g,320,240,320,240,0,0,1);check(&g,320,240,320,240,0,0,2);check(&g,200,150,320,240,60,45,3);
        XResizeWindow(d,win,480,270);XSync(d,False);check(&g,401,201,480,270,39,34,4);
        if(!g.has_swap){uint32_t pixel=0;assert(!avp_gl_draw_r702(&g,&pixel,1,1,480,270,0,0,1));puts("PASS: unavailable swap control falls back with VSync enabled");}
        GC gc=XCreateGC(d,win,0,NULL);XSetForeground(d,gc,0x345678);XFillRectangle(d,win,gc,0,0,480,270);XSync(d,False);XImage *im=XGetImage(d,win,0,0,1,1,AllPlanes,ZPixmap);assert(im&&XGetPixel(im,0,0)==0x345678);XDestroyImage(im);XFreeGC(d,gc);puts("PASS: X11 Software drawing while GL context is unbound");
        check(&g,480,270,480,270,0,0,5);avp_gl_close_r702(&g);assert(!g.ready&&!g.ctx);
        assert(avp_gl_open_r702(&g,d,win,s));check(&g,480,270,480,270,0,0,5);}
    avp_gl_close_r702(&g);XDestroyWindow(d,win);XCloseDisplay(d);assert(!errors);puts("PASS: clean shutdown");(void)argv;return 0;}
