/* Real GL integration: exact complete-frame upload cache, including recovery. */
#include "../src/pc_gl_present_r702.h"
#include <assert.h>
static uint64_t checked;
static unsigned errors;
static int count_error(Display*d,XErrorEvent*e){(void)d;(void)e;++errors;return 0;}
static void read_compare(AvpGLPresent*g,const uint32_t*p,unsigned w,unsigned h,unsigned ww,unsigned wh,int x,int y){
    uint32_t *r=malloc((size_t)ww*wh*4u);assert(r);
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(readpix);
    readpix(0,0,ww,wh,0x80e1,0x8367,r);assert(!g->error());
    for(unsigned j=0;j<wh;j++)for(unsigned i=0;i<ww;i++){
        uint32_t expected=0;if(i>=(unsigned)x&&i<(unsigned)x+w&&j>=(unsigned)y&&j<(unsigned)y+h)expected=p[(j-y)*w+i-x]&0xffffffu;
        if((r[(wh-1-j)*ww+i]&0xffffffu)!=expected){fprintf(stderr,"mismatch %u,%u expected %06x got %06x after %llu pixels, dimensions %u %u in %u %u\n",i,j,expected,r[(wh-1-j)*ww+i]&0xffffffu,(unsigned long long)checked,w,h,ww,wh);abort();}checked++;
    }
    free(r);assert(avp_gl_native_swap(g));avp_gl_native_unbind(g);XSync(g->d,False);assert(!errors);
}
static void frame(AvpGLPresent*g,const uint32_t*p,unsigned w,unsigned h,unsigned ww,unsigned wh,int x,int y,uint64_t bytes,int partial){
    uint64_t b=g->frame_upload_bytes,u=g->frame_uploads,r=g->frame_reuses,t=g->frame_partial_uploads;
    assert(avp_gl_draw_r702(g,p,w,h,ww,wh,x,y,0));
    assert(g->frame_upload_bytes-b==bytes);assert(g->frame_uploads-u==(bytes!=0));assert(g->frame_reuses-r==(bytes==0));assert(g->frame_partial_uploads-t==(unsigned)partial);
    assert(g->frame_valid&&g->frame_capacity>=(size_t)w*h&&!memcmp(g->frame_copy,p,(size_t)w*h*4u));
    read_compare(g,p,w,h,ww,wh,x,y);
}
static void (*original_subimage)(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);
static void inject_error(unsigned target,int level,int x,int y,int w,int h,unsigned format,unsigned type,const void*p){(void)target;original_subimage(0,level,x,y,w,h,format,type,p);}
int main(void){
    Display*d=XOpenDisplay(NULL);assert(d);XSetErrorHandler(count_error);int s=DefaultScreen(d);
    const unsigned ww=640,wh=480,w=401,h=201;Window win=XCreateSimpleWindow(d,RootWindow(d,s),0,0,ww,wh,0,0,0);XMapWindow(d,win);XSync(d,False);
    AvpGLPresent g={0};assert(avp_gl_open_r702(&g,d,win,s));printf("Renderer: %s\n",g.device);
    size_t n=(size_t)w*h;uint32_t*p=malloc(n*4u);assert(p);for(size_t i=0;i<n;i++)p[i]=(uint32_t)i*0x1d20a3u;
    frame(&g,p,w,h,ww,wh,30,40,n*4u,0);
    frame(&g,p,w,h,ww,wh,31,41,0,0); /* origin is not texture content */
    p[73*w+92]^=0xffffffu;frame(&g,p,w,h,ww,wh,30,40,4,1);
    p[73*w+92]^=0xffffffu;frame(&g,p,w,h,ww,wh,30,40,4,1); /* restore */
    p[40*w+30]^=0x1000000u;frame(&g,p,w,h,ww,wh,30,40,4,1); /* alpha still compared */
    for(unsigned j=60;j<65;j++)for(unsigned i=10;i<30;i++)p[j*w+i]^=0xabcdefu;
    frame(&g,p,w,h,ww,wh,30,40,20*5*4,1);
    for(unsigned j=80;j<83;j++)for(unsigned i=0;i<w;i++)p[j*w+i]^=0x123456u;
    frame(&g,p,w,h,ww,wh,30,40,w*3*4,1);
    p[0]^=1;p[n-1]^=1;frame(&g,p,w,h,ww,wh,30,40,n*4,0);
    p[100]^=1;original_subimage=g.subimage;g.subimage=inject_error;
    assert(!avp_gl_draw_r702(&g,p,w,h,ww,wh,30,40,0));assert(!g.frame_valid&&!g.w&&!g.h);g.subimage=original_subimage;
    frame(&g,p,w,h,ww,wh,30,40,n*4,0); /* failed partial upload -> full recovery */
    frame(&g,p,199,111,ww,wh,5,5,199*111*4,0);frame(&g,p,199,111,ww,wh,5,5,0,0);
    frame(&g,p,w,h,ww,wh,30,40,n*4,0);
    printf("Before context reset: %llu upload bytes, %llu uploads, %llu partial, %llu reuses\n",(unsigned long long)g.frame_upload_bytes,(unsigned long long)g.frame_uploads,(unsigned long long)g.frame_partial_uploads,(unsigned long long)g.frame_reuses);
    avp_gl_close_r702(&g);assert(!g.frame_copy&&!g.frame_valid&&!g.frame_capacity);assert(avp_gl_open_r702(&g,d,win,s));frame(&g,p,w,h,ww,wh,30,40,n*4,0);frame(&g,p,w,h,ww,wh,30,40,0,0);
    /* Measure a static 1080p scene with only a 32x32 HUD region changing.
     * Transfer bytes, not FPS or driver latency; window stays within Xvfb. */
    avp_gl_close_r702(&g);XResizeWindow(d,win,1920,1080);XSync(d,False);assert(avp_gl_open_r702(&g,d,win,s));uint32_t*big=calloc(1920u*1080u,4);assert(big);frame(&g,big,1920,1080,1920,1080,0,0,1920u*1080u*4,0);
    uint64_t begin=g.frame_upload_bytes;for(unsigned f=1;f<=12;f++){for(unsigned y=900;y<932;y++)for(unsigned x=120;x<152;x++)big[y*1920+x]=f*0x10203u;frame(&g,big,1920,1080,1920,1080,0,0,4096,1);}
    printf("1080p 12 HUD changes: baseline %llu bytes, actual %llu bytes\n",(unsigned long long)12*1920*1080*4,(unsigned long long)(g.frame_upload_bytes-begin));
    free(big);free(p);avp_gl_close_r702(&g);XDestroyWindow(d,win);XCloseDisplay(d);assert(!errors);printf("PASS: %llu exact RGB readback pixels, upload counters and recovery\n",(unsigned long long)checked);return 0;
}
