/* Standalone Cocoa diagnostic; run on a logged-in Mac desktop. No ROM. */
#include "../src/pc_gl_present_r702.h"
#include <assert.h>
int main(void){@autoreleasepool {
    [NSApplication sharedApplication];
    NSWindow *win=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,320,240)
      styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    [win setReleasedWhenClosed:NO];[win makeKeyAndOrderFront:nil];
    NSView *view=[win contentView];AvpGLPresent g={0};
    if(!avp_gl_open_r702(&g,NULL,view,0)){[win close];[win release];puts("SKIP: OpenGL 4.1 core unavailable");return 77;}
    const uint32_t pixels[4]={0x123456,0xabcdef,0xff0000,0x00ff00};
    unsigned ww=0,wh=0;
    for(int i=0;i<2;i++){
        [win setContentSize:NSMakeSize(i?401:320,i?271:240)];
        assert(avp_gl_cocoa_drawable_size(&g,&ww,&wh));
        printf("Cocoa drawable %ux%u (backing scale %.2f)\n",ww,wh,(double)[win backingScaleFactor]);
        assert(!avp_gl_draw_r702(&g,pixels,2,2,ww+1,wh,4,5,0));
        assert(avp_gl_draw_r702(&g,pixels,2,2,ww,wh,4,5,0));
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g.getproc((const unsigned char*)"glReadPixels");
        uint32_t rb[4]={0};assert(readpix);readpix(4,(int)wh-7,2,2,0x80e1,0x8367,rb);
        assert(!g.error());for(unsigned j=0;j<2;j++)for(unsigned x=0;x<2;x++)assert((rb[(1-j)*2+x]&0xffffff)==pixels[j*2+x]);
        assert(avp_gl_native_swap(&g));avp_gl_native_unbind(&g);avp_gl_native_hide(&g);assert([g.child isHidden]);
        avp_gl_close_r702(&g);assert(!g.ready);assert(avp_gl_open_r702(&g,NULL,view,0));
    }
    assert(avp_gl_cocoa_drawable_size(&g,&ww,&wh));
    assert(avp_gl_present_r702(&g,pixels,2,2,ww,wh,4,5,0));
    printf("PASS: %s, Cocoa RGB readback and context recreation\n",g.device);
    avp_gl_close_r702(&g);[win close];[win release];return 0;
}}
