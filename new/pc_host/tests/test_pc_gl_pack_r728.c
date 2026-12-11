/* Independently authored regression for R728 row-band packer. No GL context required. */
#undef NDEBUG
#include <assert.h>
#include <time.h>
#include "../src/pc_gl_world_r704.h"
static void wire32(uint8_t *p,uint32_t v){for(unsigned k=0;k<4;k++)p[k]=(uint8_t)(v>>(8*k));}
static uint32_t rng=0x12345678;
static uint32_t next(void){rng=rng*1664525u+1013904223u;return rng;}
static void pack(AvpGLWorld *s,AvpVkLayeredFrame *f,const char *threads,int expect){
    assert(setenv("AVP_HYBRID_SOURCE_THREADS",threads,1)==0);
    assert(avp_gl_world_pack_refs(s,f)==expect);
    if(!expect)assert(!s->geometry_valid);
}
static void match(AvpGLWorld *a,AvpGLWorld *b,AvpVkLayeredFrame *f){
    pack(a,f,"1",1);pack(b,f,"4",1);
    assert(a->geometry_valid==b->geometry_valid);
    assert(a->gx0==b->gx0&&a->gx1==b->gx1&&a->gy0==b->gy0&&a->gy1==b->gy1);
    assert(!memcmp(a->packed_refs,b->packed_refs,(size_t)f->layers.width*f->layers.height*8u));
    a->geometry_valid=b->geometry_valid=1;
    a->w=b->w=f->layers.width;a->h=b->h=f->layers.height;
}
static void fill(AvpVkLayeredFrame *f){
    size_t n=(size_t)f->layers.width*f->layers.height;
    for(size_t i=0;i<n;i++){
        uint8_t *p=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES+i*16;
        wire32(p,i%9?next()%AVP_WORLD_SCENE_IMAGE_SLOTS:UINT32_MAX);
        wire32(p+4,next()%8192);wire32(p+8,next()%8192);wire32(p+12,next()%511-255u);
    }
}
static unsigned exercise(unsigned w,unsigned h){
    AvpGLWorld a={0},b={0};AvpVkLayeredFrame f={0};unsigned cases=0;
    f.layers.width=w;f.layers.height=h;f.geometry.bytes=AVP_VK_FLAT_HEADER_BYTES+(size_t)w*h*16u;
    uint8_t *raw=malloc(f.geometry.bytes+1);assert(raw);f.geometry.data=raw+1;
    fill(&f);match(&a,&b,&f);cases++;match(&a,&b,&f);cases++;
    assert(b.geometry_valid&&b.gx1==0&&b.gy1==0);
    for(unsigned j=0;j<h;j++){
        unsigned x=j%w;uint8_t *p=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES+((size_t)j*w+x)*16+4;
        wire32(p,(avp_gl_world_le32(p)+1)%8192u);
        match(&a,&b,&f);assert(b.gx0==x&&b.gx1==x+1&&b.gy0==j&&b.gy1==j+1);cases++;
        if(h>100&&j>=7)break;
    }
    for(unsigned band=0;band<4;band++){
        unsigned y=(unsigned)((uint64_t)band*h/4u),x=w-1;
        uint8_t *p=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES+((size_t)y*w+x)*16;
        uint8_t save[16];memcpy(save,p,16);
        for(unsigned k=0;k<4;k++){
            wire32(p+k*4,k==0?AVP_WORLD_SCENE_IMAGE_SLOTS:k==3?256:8192);
            pack(&a,&f,"1",0);pack(&b,&f,"4",0);cases++;
            memcpy(p,save,16);match(&a,&b,&f);cases++;
        }
    }
    /* Across the first/last band and odd-width scalar tails. */
    uint8_t *p=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES+4;
    uint8_t *q=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES+((size_t)w*h-1)*16+4;
    wire32(p,(avp_gl_world_le32(p)+1)%8192u);if(q!=p)wire32(q,(avp_gl_world_le32(q)+1)%8192u);
    match(&a,&b,&f);assert(b.gx0==0&&b.gy0==0&&b.gx1==w&&b.gy1==h);cases++;
    free(raw);avp_gl_world_reset(&a);avp_gl_world_reset(&b);return cases;
}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void bench(unsigned w,unsigned h){
    AvpGLWorld a={0},b={0};AvpVkLayeredFrame f={0};f.layers.width=w;f.layers.height=h;
    f.geometry.bytes=AVP_VK_FLAT_HEADER_BYTES+(size_t)w*h*16;f.geometry.data=malloc(f.geometry.bytes);assert(f.geometry.data);fill(&f);match(&a,&b,&f);
    for(unsigned mode=0;mode<3;mode++){
        double elapsed[2]={0,0};
        for(unsigned i=0;i<30;i++){
            if(mode==1)for(unsigned j=0;j<h;j++){uint8_t *p=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES+((size_t)j*w+i%w)*16+4;wire32(p,(avp_gl_world_le32(p)+1)%8192u);}
            else if(mode==2)fill(&f);
            for(unsigned k=0;k<2;k++){
                unsigned j=k^(i&1u);AvpGLWorld *s=j?&b:&a;
                assert(setenv("AVP_HYBRID_SOURCE_THREADS",j?"4":"1",1)==0);
                double t=now();assert(avp_gl_world_pack_refs(s,&f));elapsed[j]+=now()-t;s->geometry_valid=1;
            }
            assert(!memcmp(a.packed_refs,b.packed_refs,(size_t)w*h*8));assert(a.gx0==b.gx0&&a.gx1==b.gx1&&a.gy0==b.gy0&&a.gy1==b.gy1);
        }
        printf("%ux%u %s 1 worker %.3f ms 4 workers %.3f ms (30 calls each)\n",w,h,mode==0?"unchanged":mode==1?"sparse":"dense",elapsed[0]*1000/30,elapsed[1]*1000/30);
    }
    free(f.geometry.data);avp_gl_world_reset(&a);avp_gl_world_reset(&b);
}
int main(int argc,char **argv){(void)argv;if(argc>1){bench(1920,1080);bench(2560,1440);return 0;}
    const unsigned dims[][2]={{1,1},{1,4},{3,5},{17,13},{127,95},{513,513},{1920,1080},{1921,1081}};unsigned n=0;
    for(unsigned i=0;i<sizeof dims/sizeof dims[0];i++)n+=exercise(dims[i][0],dims[i][1]);
    printf("PASS %u row-band differential, invalid-record and recovery cases\n",n);return 0;
}
