/* R703 ROM-free GPU source-wall readback vs existing project CPU oracle. */
#include "../src/pc_gl_wall_r703.h"
#include <assert.h>
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static void check(AvpGLPresent *g,unsigned w,unsigned h,unsigned ver,int empty){
    unsigned stride=ver==1?44:48;AvpVkWallProjectionStream wire={0};
    wire.bytes=wire.capacity=32+(size_t)w*stride;wire.data=calloc(1,wire.bytes);assert(wire.data);
    put(wire.data,AVP_VK_WALL_PROJECTION_MAGIC);put(wire.data+4,ver==1?1:2);put(wire.data+8,w);put(wire.data+12,h);put(wire.data+16,stride);put(wire.data+20,32);
    AvpVkWallPixelSource src[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};uint32_t *lut=malloc(65536*4);assert(lut);
    for(unsigned i=0;i<65536;i++)lut[i]=(i*0x190d17u)&0xffffff;
    const unsigned widths[]={16,128,7},heights[]={64,128,720},encs[]={2,1,2};
    for(unsigned s=0;s<3;s++){size_t n=(size_t)widths[s]*heights[s];uint32_t *p=malloc(n*4);assert(p);
        for(size_t i=0;i<n;i++)p[i]=(encs[s]==1?0xff0000u:0xff000000u)|((i*0x1b2d43u+s*0x2107u)&(encs[s]==1?65535u:0xffffffu));
        src[s+5]=(AvpVkWallPixelSource){p,widths[s],heights[s],encs[s]};}
    unsigned count=0;
    for(unsigned x=0;x<w&&!empty;x++){if(x%13==0)continue;unsigned s=x%3;uint8_t *r=wire.data+32+(size_t)x*stride;
        unsigned top=14+x%5,bottom=h-33-x%7,base=32768-(x%2?7:0),projected=h+7;
        /* Keep some identical high-res phases to exercise v3 exact maps. */
        if(s==2){top=14;bottom=h-33;base=32768;projected=h;}
        put(r,1);put(r+4,s+5);put(r+8,1);put(r+12,top);put(r+16,bottom);put(r+20,base);put(r+24,projected);put(r+28,x%widths[s]);put(r+32,widths[s]);put(r+36,heights[s]);put(r+40,encs[s]);
        if(stride==48&&s==1)put(r+44,(uint32_t)((int)(x%3==1?x%2*255:0)-127));
        count++;
    }
    put(wire.data+24,count);assert(avp_vk_wall_projection_validate(wire.data,wire.bytes));
    uint32_t mapped=0,rows=0;if(ver==3){assert(avp_vk_wall_projection_upgrade_exact_rows(&wire,&mapped,&rows));assert(mapped&&rows);}
    assert(avp_gl_wall_word(wire.data+4)==ver);
    size_t n=(size_t)w*h*4;uint8_t *raw=malloc(n),*flip=malloc(n),*expected=malloc(n);assert(raw&&flip&&expected);
    assert(avp_vk_wall_pixel_oracle_make(wire.data,wire.bytes,src,lut,37,expected,n));
    assert(avp_gl_wall_draw_r703(g,wire.data,wire.bytes,src,lut));
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(readpix);
    readpix(0,0,w,h,0x1908,0x1401,raw);assert(!g->error());
    for(unsigned y=0;y<h;y++)memcpy(flip+(size_t)y*w*4,raw+(size_t)(h-1-y)*w*4,w*4);
    uint32_t errors=0;for(size_t i=0;i<n;i+=4)if(memcmp(flip+i,expected+i,3)){if(errors<3)fprintf(stderr,"mismatch at %zu: %02x%02x%02x vs %02x%02x%02x\n",i/4,flip[i],flip[i+1],flip[i+2],expected[i],expected[i+1],expected[i+2]);errors++;}assert(!errors);
    g->make(g->d,0,NULL);
    assert(!avp_gl_wall_draw_r703(g,wire.data,wire.bytes-1,src,lut));
    if(!empty){assert(!avp_gl_wall_draw_r703(g,wire.data,wire.bytes,src,NULL));src[6].height--;assert(!avp_gl_wall_draw_r703(g,wire.data,wire.bytes,src,lut));src[6].height++;
        uint32_t *p=(uint32_t*)src[5].words;uint32_t saved=p[0];p[0]&=0xffffff;assert(!avp_gl_wall_draw_r703(g,wire.data,wire.bytes,src,lut));p[0]=saved;}
    printf("PASS v%u %ux%u %u active columns %u mapped columns %u mapped rows %zu exact RGB pixels\n",ver,w,h,count,mapped,rows,n/4);
    /* Ensure ordinary R702 presenter still works after world pass. */
    uint32_t px=0x123456,rb=0;assert(avp_gl_draw_r702(g,&px,1,1,w,h,0,0,0));readpix(0,h-1,1,1,0x80e1,0x8367,&rb);assert((rb&0xffffff)==px);g->make(g->d,0,NULL);
    assert(avp_gl_present_r702(g,&px,1,1,w,h,0,0,0));
    for(unsigned s=5;s<8;s++)free((void*)src[s].words);
    free(lut);free(raw);free(flip);free(expected);avp_vk_wall_projection_destroy(&wire);
}
int main(void){Display *d=XOpenDisplay(NULL);assert(d);int s=DefaultScreen(d);Window win=XCreateSimpleWindow(d,RootWindow(d,s),0,0,400,1080,0,0,0);XMapWindow(d,win);XSync(d,False);AvpGLPresent g={0};assert(avp_gl_open_r702(&g,d,win,s));printf("GL renderer: %s\n",g.device);
    check(&g,160,240,1,0);check(&g,320,480,2,0);check(&g,320,1080,3,0);check(&g,160,240,1,1);avp_gl_close_r702(&g);XDestroyWindow(d,win);XCloseDisplay(d);puts("PASS invalid-input rejection and R702 presentation restoration");return 0;}
