/* Independently authored differential fixture, no ROM or graphics API needed. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <time.h>
#ifndef RESOLVER_SOURCE
#define RESOLVER_SOURCE "../src/pc_vulkan_layered_frame.c"
#endif
#include RESOLVER_SOURCE
static void setup(AvpVkLayeredFrame *f,unsigned w,unsigned h,unsigned variant)
{
    memset(f,0,sizeof(*f));
    f->layers.width=w;f->layers.height=h;
    f->layers.column_start=calloc(w+1,sizeof(uint32_t));
    f->layers.spans=calloc(w*2,sizeof(AvpVkWallLayerSpan));
    f->layers.rows=calloc((size_t)w*h*2,sizeof(uint16_t));
    f->geometry.data=calloc(1,32+(size_t)w*h*16);
    f->flats.data=calloc(1,32+(size_t)w*h*16);
    f->cry_lut=f->owned_cry_lut=calloc(65536,sizeof(uint32_t));
    assert(f->layers.column_start&&f->layers.spans&&f->layers.rows&&f->geometry.data&&f->flats.data&&f->cry_lut);
    for(unsigned s=0;s<2;s++){
        f->owned_words[s]=malloc(31*29*4);assert(f->owned_words[s]);
        f->pixels[s]=(AvpVkWallPixelSource){f->owned_words[s],31,29,s?AVP_WORLD_IMAGE_RGB8_ALPHA8:AVP_WORLD_IMAGE_CRY16_ALPHA8};
        for(unsigned i=0;i<31*29;i++)f->owned_words[s][i]=(i*73u&65535u)|(((i+variant+s)%5u?255u:0u)<<(s?24:16));
    }
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        uint8_t *p=f->flats.data+32+((size_t)y*w+x)*16;
        put32(p,(x+y+variant)%7==0?AVP_VK_FLAT_NO_IMAGE:(x+y)%2);
        put32(p+4,x%31);put32(p+8,y%29);put32(p+12,(uint32_t)((int)(x%511)-255));
    }
    unsigned si=0,ri=0;
    for(unsigned x=0;x<w;x++){
        f->layers.column_start[x]=si;
        for(unsigned j=0;j<2;j++){
            unsigned top=(x+j+variant)%h/3,bottom=h-(x+j)%h/4;
            f->layers.spans[si++]=(AvpVkWallLayerSpan){x,j,0,x%31,top,bottom,ri,(int)(x%511)-255,1.0f};
            for(unsigned y=top;y<bottom;y++)f->layers.rows[ri++]=(uint16_t)((y+variant+j)%29);
        }
    }
    f->layers.column_start[w]=si;f->layers.span_count=si;f->layers.row_count=ri;
}
static void cleanup(AvpVkLayeredFrame *f){free(f->layers.column_start);free(f->layers.spans);free(f->layers.rows);free(f->geometry.data);free(f->flats.data);free(f->owned_cry_lut);for(unsigned s=0;s<2;s++)free(f->owned_words[s]);}
static void compare(AvpVkLayeredFrame *f,unsigned y0,unsigned y1,int expected)
{
    AvpLayerResolveBand a={0},b={0};a.frame=b.frame=f;a.y0=b.y0=y0;a.y1=b.y1=y1;
    avp_layer_resolve_rows_legacy(&a);assert(a.ok==expected);
    size_t bytes=(size_t)f->layers.width*f->layers.height*16;
    uint8_t *ref=malloc(bytes);assert(ref);memcpy(ref,f->geometry.data+32,bytes);
    avp_layer_resolve_rows(&b);assert(b.ok==a.ok);
    if(a.ok){assert(!memcmp(ref+(size_t)y0*f->layers.width*16,f->geometry.data+32+(size_t)y0*f->layers.width*16,(size_t)(y1-y0)*f->layers.width*16));assert(a.masked==b.masked&&a.covered==b.covered&&a.active==b.active);assert(!memcmp(a.visible,b.visible,sizeof(a.visible)));assert(!memcmp(a.bounds,b.bounds,sizeof(a.bounds)));}
    free(ref);
}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(int argc,char **argv){
    (void)argv;
    if(argc==1){
    const unsigned dims[][2]={{1,1},{7,13},{31,45},{32,64},{33,65},{127,95},{320,240},{640,480},{1920,1080}};
    unsigned checks=0;
    for(unsigned k=0;k<sizeof(dims)/sizeof(dims[0]);k++)for(unsigned v=0;v<4;v++){
        AvpVkLayeredFrame f;unsigned w=dims[k][0],h=dims[k][1];setup(&f,w,h,v);compare(&f,0,h,1);checks++;
        if(h>=4)for(unsigned b=0;b<4;b++){compare(&f,h*b/4,h*(b+1)/4,1);checks++;}
        cleanup(&f);
    }
    for(unsigned i=0;i<8;i++){
        AvpVkLayeredFrame f;setup(&f,33,65,0);AvpVkWallLayerSpan *s=&f.layers.spans[0];
        switch(i){case 0:s->source_slot=AVP_WORLD_SCENE_IMAGE_SLOTS;break;case 1:s->source_x=31;break;case 2:s->cry_shade=256;break;case 3:f.layers.rows[s->row_offset]=29;break;case 4:f.pixels[0].encoding=99;break;case 5:f.owned_words[0][0]=127u<<16;break;case 6:f.pixels[0].height=0;break;case 7:f.pixels[0].words=NULL;break;}
        compare(&f,0,65,0);checks++;cleanup(&f);
    }
    /* R716: exercise negative shades, portable wire layout, empty wall lists,
     * malformed flat references, and NO_IMAGE with ignored payload fields. */
    for(unsigned v=0;v<10;v++){
        AvpVkLayeredFrame f;setup(&f,67,39,v);
        memset(f.layers.column_start,0,68*sizeof(uint32_t));
        f.layers.span_count=f.layers.row_count=0;
        uint8_t *p=f.flats.data+32;put32(p,0);put32(p+4,0);put32(p+8,0);put32(p+12,(uint32_t)-255);
        int valid=1;
        switch(v){
            case 0:break;
            case 1:put32(p+12,255);break;
            case 2:put32(p,AVP_VK_FLAT_NO_IMAGE);put32(p+4,UINT32_MAX);put32(p+8,UINT32_MAX);put32(p+12,UINT32_MAX);break;
            case 3:put32(p,AVP_WORLD_SCENE_IMAGE_SLOTS);valid=0;break;
            case 4:put32(p+4,31);valid=0;break;
            case 5:put32(p+8,29);valid=0;break;
            case 6:put32(p+12,(uint32_t)-256);valid=0;break;
            case 7:put32(p+12,256);valid=0;break;
            case 8:f.owned_words[0][0]=127u<<16;valid=0;break;
            case 9:free(f.owned_cry_lut);f.cry_lut=NULL;f.owned_cry_lut=NULL;valid=0;break;
        }
        compare(&f,0,39,valid);checks++;cleanup(&f);
    }
    printf("PASS %u resolver differential cases (geometry, coverage, bounds, invalid inputs)\n",checks);
    }
    AvpVkLayeredFrame f;setup(&f,1920,1080,1);double start=now();unsigned active=0;
    for(unsigned i=0;i<20;i++){AvpLayerResolveBand job={0};job.frame=&f;job.y1=1080;avp_layer_resolve_rows(&job);assert(job.ok);active=job.active;}
    printf("1080p mixed two-layer resolve: %.3f ms/call (20 calls), active=%u\n",(now()-start)*50,active);cleanup(&f);return 0;
}
