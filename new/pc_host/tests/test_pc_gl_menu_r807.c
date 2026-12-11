/* R807 independent glyph/rectangle readback comparison, no retail assets. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include "../src/pc_gl_menu_r807.h"
static void fixture(AvpGLPresent *g,AvpGLMenuR807 *m,Display *d,Window win,GC gc,int s,unsigned w,unsigned h,unsigned variant){
    const unsigned long bg=0x294c75,black=BlackPixel(d,s),white=WhitePixel(d,s);
    Pixmap p=XCreatePixmap(d,win,w,h,DefaultDepth(d,s));assert(p);
    XSetForeground(d,gc,bg);XFillRectangle(d,p,gc,0,0,w,h);
    assert(avp_gl_native_bind(g,w,h));g->viewport(0,0,w,h);g->clearcolor(41.f/255,76.f/255,117.f/255,1);g->clear(0x4000);
    assert(avp_gl_menu_init_r807(g,m,d,win,gc,s));m->n=0;m->failed=0;m->white=0;
    int x=variant? -8:12,y=12;unsigned bw=w>500?480:w-24,bh=h-30;
    XSetForeground(d,gc,black);XFillRectangle(d,p,gc,x,y,bw,bh);avp_gl_menu_emit_r807(m,x,y,bw,bh,-1);
    XSetForeground(d,gc,white);m->white=1;
    const char *rows[]={"AVP Options","> Renderer: OpenGL (direct GPU gameplay)","Anisotropic Filtering: 16x", "0123456789 !@#$%^&*()_+-=[]{};:'\"<>,.?/|\\", "ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz"};
    for(unsigned i=0;i<sizeof rows/sizeof rows[0];i++){int yy=28+17*i;XDrawString(d,p,gc,36,yy,rows[i],strlen(rows[i]));avp_gl_menu_text_r807(m,36,yy,rows[i],strlen(rows[i]));}
    const char *clip="Clipped text";XDrawString(d,p,gc,(int)w-20,(int)h-2,clip,strlen(clip));avp_gl_menu_text_r807(m,(int)w-20,(int)h-2,clip,strlen(clip));
    /* Verify ordered overlap, not a pre-rasterized opaque rectangle. */
    XSetForeground(d,gc,black);XFillRectangle(d,p,gc,80,40,16,13);m->white=0;avp_gl_menu_emit_r807(m,80,40,16,13,-1);
    assert(avp_gl_menu_draw_r807(g,m,w,h));
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(readpix);
    uint32_t *pixels=malloc((size_t)w*h*4);assert(pixels);readpix(0,0,w,h,0x80e1,0x8367,pixels);assert(!g->error());
    XImage *im=XGetImage(d,p,0,0,w,h,AllPlanes,ZPixmap);assert(im);unsigned bad=0;
    for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++){unsigned a=pixels[(size_t)(h-1-j)*w+i]&0xffffffu,b=XGetPixel(im,i,j)&0xffffffu;if(a!=b){if(bad<10)fprintf(stderr,"Mismatch %u,%u GL %06x X11 %06x\n",i,j,a,b);bad++;}}
    assert(!bad);printf("PASS %ux%u: %u exact pixels; %zu glyph/rectangle commands\n",w,h,w*h,m->n);
    free(pixels);XDestroyImage(im);XFreePixmap(d,p);assert(avp_gl_native_swap(g));avp_gl_native_unbind(g);XSync(d,False);
}
int main(void){
    Display *d=XOpenDisplay(NULL);if(!d)return 77;int s=DefaultScreen(d);Window win=XCreateSimpleWindow(d,RootWindow(d,s),0,0,320,240,0,0,0);XMapWindow(d,win);XSync(d,False);
    GC gc=XCreateGC(d,win,0,NULL);assert(gc);AvpGLPresent g={0};AvpGLMenuR807 m={0};assert(avp_gl_open_r702(&g,d,win,s));
    fixture(&g,&m,d,win,gc,s,320,240,0);fixture(&g,&m,d,win,gc,s,320,240,0);assert(m.command_uploads==1&&m.command_reuses==1);fixture(&g,&m,d,win,gc,s,320,240,1);assert(m.atlas_uploads==1&&m.command_uploads==2);
    XResizeWindow(d,win,640,360);XSync(d,False);fixture(&g,&m,d,win,gc,s,640,360,0);assert(m.atlas_uploads==1&&m.draws==4);
    avp_gl_menu_forget_r807(&m);avp_gl_close_r702(&g);assert(avp_gl_open_r702(&g,d,win,s));fixture(&g,&m,d,win,gc,s,640,360,1);assert(m.atlas_uploads==1);
    avp_gl_menu_forget_r807(&m);avp_gl_close_r702(&g);XFreeGC(d,gc);XDestroyWindow(d,win);XCloseDisplay(d);puts("PASS menu atlas persistence and context recreation");return 0;
}
