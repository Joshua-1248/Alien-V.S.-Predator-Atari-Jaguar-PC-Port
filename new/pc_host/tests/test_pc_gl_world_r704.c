#include "../../jaguar/avp_gpu/tracker_geometry_r848.h"
/* Synthetic scene based on the project's R358 source visibility contract.
 * No retail art or ROM; actual OpenGL readback against independent source oracle. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <time.h>
#include "../src/pc_gl_world_r704.h"
#if defined(__linux__)
#include "../src/pc_gl_direct_world_r792.h"
#endif
#include "jaguar/avp_gpu/state.h"
#include "../../jaguar/avp_gpu/automap_gpu_glyph_r839.h"
#if defined(__linux__)
#include "jaguar/avp_gpu/thermal_vision.h"
#include "../../jaguar/avp_gpu/actor_heat_r606.h"
#include <float.h>
#include <math.h>
#endif
#include "jaguar/avp_gpu/texture_filter.h"
#include "jaguar/avp_gpu/hires_alpha_blend.h"
#include "jaguar/avp_gpu/host_distance.h"
#include "jaguar/avp_gpu/maze2_column.h"
#include "pc/pc_crosshair.h"
#include "pc/pc_vignette.h"
/* Match the R358 fixture's deterministic retail shade stubs. */
int avp_gpu_retail_wall_intensity_delta(double d){(void)d;return -12;}
int avp_gpu_retail_flat_intensity_delta(double d){(void)d;return -30;}
static double seconds(void){
#ifdef _WIN32
    LARGE_INTEGER now,freq;assert(QueryPerformanceCounter(&now)&&QueryPerformanceFrequency(&freq));
    return (double)now.QuadPart/(double)freq.QuadPart;
#else
    struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;
#endif
}
static inline int reference_pack(AvpGLWorld *s,const AvpVkLayeredFrame *f){
    const unsigned w=f->layers.width,h=f->layers.height;
    const size_t n=(size_t)w*h,bytes=n*8u;
    if(!n||n>AVP_VK_FLAT_MAX_BYTES/16u||AVP_WORLD_SCENE_IMAGE_SLOTS>=65535u)return 0;
    int comparable=s->geometry_valid&&s->w==w&&s->h==h;
    if(s->packed_capacity<bytes){
        uint16_t *p=realloc(s->packed_refs,bytes);if(!p){s->geometry_valid=0;return 0;}
        s->packed_refs=p;s->packed_capacity=bytes;comparable=0;
    }
    /* Only a completed driver upload establishes a comparison baseline. */
    s->geometry_valid=0;
    s->gx0=comparable?w:0;s->gy0=comparable?h:0;
    s->gx1=comparable?0:w;s->gy1=comparable?0:h;
    const uint8_t *p=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES;
    for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++,p+=16u){
        const uint32_t slot=avp_gl_world_le32(p),x=avp_gl_world_le32(p+4),
            y=avp_gl_world_le32(p+8),shade=avp_gl_world_le32(p+12);
        if((slot!=AVP_VK_FLAT_NO_IMAGE&&slot>=AVP_WORLD_SCENE_IMAGE_SLOTS)||
           x>=8192u||y>=8192u||(shade>255u&&shade<UINT32_MAX-254u))return 0;
        uint16_t r[4]={(uint16_t)slot,(uint16_t)x,(uint16_t)y,(uint16_t)(shade+255u)};
        uint16_t *d=s->packed_refs+((size_t)j*w+i)*4u;
        if(comparable&&!memcmp(d,r,sizeof(r)))continue;
        memcpy(d,r,sizeof(r));
        if(comparable){
            if(i<s->gx0)s->gx0=i;
            if(j<s->gy0)s->gy0=j;
            if(i+1u>s->gx1)s->gx1=i+1u;
            if(j+1u>s->gy1)s->gy1=j+1u;
        }
    }
    if(comparable&&s->gx1==0)s->geometry_valid=1;
    return 1;
}
static void wire32(uint8_t *p,uint32_t v){for(unsigned k=0;k<4;k++)p[k]=(uint8_t)(v>>(8*k));}
static uint32_t rng711=0x28123456u;
static uint32_t next711(void){rng711=rng711*1664525u+1013904223u;return rng711;}
static void pack_compare(AvpGLWorld *a,AvpGLWorld *b,AvpVkLayeredFrame *f){
    int x=reference_pack(a,f),y=avp_gl_world_pack_refs(b,f);assert(x==y);
    assert(a->geometry_valid==b->geometry_valid);
    if(x){
        assert(a->gx0==b->gx0&&a->gy0==b->gy0&&a->gx1==b->gx1&&a->gy1==b->gy1);
        assert(!memcmp(a->packed_refs,b->packed_refs,(size_t)f->layers.width*f->layers.height*8u));
        a->geometry_valid=b->geometry_valid=1;a->w=b->w=f->layers.width;a->h=b->h=f->layers.height;
    }
}
static void pack_tests711(void){
    AvpGLWorld a={0},b={0};AvpVkLayeredFrame f={0};
    uint8_t *raw=malloc(AVP_VK_FLAT_HEADER_BYTES+17u*13u*16u+1);assert(raw);f.geometry.data=raw+1;
    unsigned cases=0;
    for(unsigned w=1;w<=17;w++)for(unsigned h=1;h<=13;h++){
        f.layers.width=w;f.layers.height=h;uint8_t *p=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES;
        size_t n=(size_t)w*h;
        for(size_t j=0;j<n;j++){wire32(p+16*j,j%7?next711()%AVP_WORLD_SCENE_IMAGE_SLOTS:UINT32_MAX);wire32(p+16*j+4,next711()%8192u);wire32(p+16*j+8,next711()%8192u);wire32(p+16*j+12,(next711()%511u)-255u);}
        pack_compare(&a,&b,&f);cases++;pack_compare(&a,&b,&f);cases++;
        for(unsigned z=0;z<8;z++){size_t j=next711()%n;wire32(p+16*j+4,next711()%8192u);pack_compare(&a,&b,&f);cases++;}
        const uint32_t invalid[4][4]={{92,65535,0xfffffffeu,0x80000000u},{8192,UINT32_MAX,0x80000000u,65536},{8192,UINT32_MAX,0x80000000u,65536},{256,0xffffff00u,0x80000000u,65536}};
        for(unsigned k=0;k<4;k++)for(unsigned v=0;v<4;v++){
            size_t j=next711()%n;uint8_t *q=p+16*j+4*k;uint8_t save[4];memcpy(save,q,4);wire32(q,invalid[k][v]);
            assert(!reference_pack(&a,&f));assert(!avp_gl_world_pack_refs(&b,&f));assert(!a.geometry_valid&&!b.geometry_valid);cases++;
            memcpy(q,save,4);pack_compare(&a,&b,&f);cases++;
        }
    }
    free(raw);avp_gl_world_reset(&a);avp_gl_world_reset(&b);
    printf("R711 pack differential: %u cases exact (unaligned wire, odd widths, invalid fields, dirty bounds, recovery)\n",cases);
    f.layers.width=1920;f.layers.height=1080;size_t n=(size_t)1920*1080;
    f.geometry.data=malloc(AVP_VK_FLAT_HEADER_BYTES+n*16u);assert(f.geometry.data);
    uint8_t *p=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES;
    for(size_t j=0;j<n;j++){wire32(p+16*j,j%92u);wire32(p+16*j+4,j%128u);wire32(p+16*j+8,(j/128u)%128u);wire32(p+16*j+12,(j%511u)-255u);}
    pack_compare(&a,&b,&f);
    for(unsigned mode=0;mode<2;mode++){
        double totals[2]={0,0};for(unsigned rep=0;rep<40;rep++){
            if(mode)for(unsigned j=0;j<1080;j++)wire32(p+16*((size_t)j*1920+rep*13u)+4,rep);
            for(unsigned k=0;k<2;k++){unsigned which=k^(rep&1u);AvpGLWorld *c=which?&b:&a;double t=seconds();int ok=which?avp_gl_world_pack_refs(c,&f):reference_pack(c,&f);totals[which]+=seconds()-t;assert(ok);c->geometry_valid=1;}
        }
        assert(!memcmp(a.packed_refs,b.packed_refs,n*8u));
        printf("R711 BENCH 1920x1080 %s: scalar %.3f ms, selected %.3f ms (40 calls each)\n",mode?"sparse changes":"unchanged",totals[0]*25,totals[1]*25);
    }
    avp_gl_world_reset(&a);avp_gl_world_reset(&b);free(f.geometry.data);
}
typedef struct {const uint8_t *qconv;unsigned fixed;} HudTestR799;
static uint32_t hud_test_ink_r799(void *opaque,uint32_t bg,uint16_t ink){
    HudTestR799 *c=opaque;return c->fixed?avp_jaguar_rmw_fixed_hue_xrgb8888(bg,ink,c->qconv,131072u):avp_jaguar_rmw_xrgb8888(bg,ink,c->qconv,131072u);
}
static void read_compare(AvpGLPresent *g,const uint32_t *expected,unsigned w,unsigned h,
 unsigned dw,unsigned dh,unsigned ww,unsigned wh,unsigned x,unsigned y,const AvpGLWorldEffects *effects){
    void (AVP_GL_CALL *readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(readpix);
    uint32_t *rb=malloc((size_t)ww*wh*4u);assert(rb);
    readpix(0,0,ww,wh,0x80e1,0x8367,rb);assert(!g->error());
    unsigned errors=0;
    uint32_t *scaled=malloc((size_t)dw*dh*4u);assert(scaled);
    for(unsigned j=0;j<dh;j++)for(unsigned i=0;i<dw;i++)scaled[(size_t)j*dw+i]=expected[(size_t)(j*h/dh)*w+i*w/dw]&0xffffffu;
    if(effects){
        if(effects->crosshair_unit){
            int u=effects->crosshair_unit;
            for(unsigned j=0;j<dh;j++)for(unsigned i=0;i<dw;i++){
                uint32_t rgb;
                if(avp_pc_hybrid_reticle_pixel(u,(int)i-effects->crosshair_x,(int)j-effects->crosshair_y,&rgb))scaled[(size_t)j*dw+i]=rgb;
            }
        }
        AvpPcVignetteMask mask={0};avp_pc_vignette_apply(&mask,scaled,dw,dw,dh,0,0,dw,dh,effects->vignette);avp_pc_vignette_destroy(&mask);
        avp_scanline_apply(&effects->scan,scaled,dw,dw,dh);
    }
    for(unsigned j=0;j<wh;j++)for(unsigned i=0;i<ww;i++){
        uint32_t want=0;
        if(i>=x&&i<x+dw&&j>=y&&j<y+dh)want=scaled[(size_t)(j-y)*dw+(i-x)]&0xffffffu;
        uint32_t got=rb[(size_t)(wh-1u-j)*ww+i]&0xffffffu;
        if(got!=want){if(errors<4)fprintf(stderr,"pixel %u,%u got %06x expected %06x\n",i,j,got,want);errors++;}
    }
    assert(errors==0);free(rb);free(scaled);
}
/* Exercise the exact production program, not a separate diagnostic shader.
 * Temporarily bind a filtered record texture; invalidate uniforms before
 * returning to the regular AVFL/complete-frame API. */
static void bilinear_draw_test_r785(AvpGLPresent *g,AvpGLWorld *cache,const AvpGLBilinearR785 *records,
 const uint32_t *expected,unsigned w,unsigned h,unsigned ww,unsigned wh,const uint32_t *art,unsigned tw,unsigned th,unsigned encoding,unsigned slot,
 const uint32_t *art2,unsigned tw2,unsigned th2,unsigned encoding2,unsigned slot2){
 uint32_t *black=calloc((size_t)w*h,4);assert(black);const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
        assert(avp_gl_complete_draw_r783(g,cache,black,w,h,w,h,ww,wh,17,21,0,NULL));
        unsigned tex[3]={0};g->gentex(3,tex);assert(tex[0]&&tex[1]&&tex[2]);
        const unsigned widths[]={w,tw,256},heights[]={h,th,256};const void *data[]={records,art,lut};
        for(unsigned j=0;j<3;j++){
            cache->dispatch.active(0x84c0+j);g->bindtex(0x0de1,tex[j]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
            g->image(0x0de1,0,j?0x8236:0x8d70,widths[j],heights[j],0,j?0x8d94:0x8d99,0x1405,data[j]);
        }
        g->use(cache->program);g->bindvao(g->vao);cache->dispatch.uniform(cache->uniform_location[AVP_GL_UNI_mode],AVP_GL_BILINEAR_MODE_R785);
        cache->dispatch.uniform(cache->uniform_location[AVP_GL_UNI_slot],slot);cache->dispatch.uniform(cache->uniform_location[AVP_GL_UNI_encoding],encoding);
        assert(!g->error());g->draw(4,0,3);assert(!g->error());
        if(art2){cache->dispatch.active(0x84c1);g->bindtex(0x0de1,tex[1]);g->image(0x0de1,0,0x8236,tw2,th2,0,0x8d94,0x1405,art2);
            cache->dispatch.uniform(cache->uniform_location[AVP_GL_UNI_slot],slot2);cache->dispatch.uniform(cache->uniform_location[AVP_GL_UNI_encoding],encoding2);g->draw(4,0,3);assert(!g->error());}
        read_compare(g,expected,w,h,w,h,ww,wh,17,21,NULL);
        cache->dispatch.deletetex(3,tex);cache->dispatch.active(0x84c0);g->bindtex(0x0de1,g->tex);g->use(g->program);
        memset(cache->uniform_valid,0,sizeof(cache->uniform_valid));assert(!g->error());avp_gl_native_unbind(g);
 free(black);
}
/* Mixed CRY/RGB footprints, changing weights, padded destination and voids. */
static void footprint_compare_r789(void){
    enum {W=1920,H=1080,P=W+3,T=64};
    AvpVkLayeredFrame *f=calloc(1,sizeof(*f));assert(f);
    uint32_t *world=malloc((size_t)P*H*4),*art[2];
    uint8_t *rgb=malloc(T*T*3);uint16_t *cry=malloc(T*T*2);
    assert(world&&rgb&&cry);
    f->filtered_records=malloc((size_t)W*H*sizeof(*f->filtered_records));assert(f->filtered_records);
    f->layers.width=W;f->layers.height=H;f->geometry.pixels=W*H;
    f->geometry.source_slots=f->slots.used_count=2;f->cry_lut=avp_world_gpu_shared_cry_lut_r776();assert(f->cry_lut);
    for(unsigned k=0;k<2;k++){
        art[k]=malloc(T*T*4);assert(art[k]);f->pixels[k]=(AvpVkWallPixelSource){art[k],T,T,k+1};
        for(unsigned j=0;j<T*T;j++){
            cry[j]=(uint16_t)(j*31337u+0x9a45u);rgb[3*j]=(uint8_t)(j*197u);rgb[3*j+1]=(uint8_t)(j*59u);rgb[3*j+2]=(uint8_t)(j*109u);
            art[k][j]=k?(0xff000000u|((uint32_t)rgb[3*j]<<16)|((uint32_t)rgb[3*j+1]<<8)|rgb[3*j+2]):(0xff0000u|cry[j]);
        }
    }
    for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
        AvpGLBilinearR785 *r=&f->filtered_records[(size_t)y*W+x];
        unsigned k=(x/480u+y/180u)&1u;int shade=(int)(y%128u)-64;
        double u=((double)x/16.0+0.5)/T,v=((double)y/16.0+0.5)/T;
        AvpGpuRgbImage im={.width=T,.height=T,.rgb=rgb,.cry16=k?NULL:cry};
        if(x%97u==96u){*r=(AvpGLBilinearR785){0,0,0,AVP_GL_BILINEAR_VOID_R785};world[(size_t)y*P+x]=0;continue;}
        assert(avp_gl_bilinear_record_r785(r,k,T,T,u,v,1,shade));
        unsigned alpha=0;world[(size_t)y*P+x]=avp_filter_sample_prepared(&im,NULL,u,v,(AvpFilterPlan){0,1,1,0,0},1,shade,f->cry_lut,&alpha)|0xa5000000u;assert(alpha==255u);
        f->geometry.source_pixels++;
    }
    uint32_t errors;assert(avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&!errors);
    world[0]^=1;world[P+1]^=1;assert(!avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&errors==2);world[0]^=1;world[P+1]^=1;
    AvpGLBilinearR785 save=f->filtered_records[1];
    f->filtered_records[1].weights=1025u;assert(!avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&errors==UINT32_MAX);
    f->filtered_records[1]=save;f->filtered_records[1].x=T;assert(!avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&errors==UINT32_MAX);f->filtered_records[1]=save;
    uint32_t saved=art[0][0];art[0][0]&=65535u;assert(!avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&errors==UINT32_MAX);art[0][0]=saved;
#ifndef _WIN32
    const char *old=getenv("AVP_HYBRID_SOURCE_THREADS");char *saved_env=old?strdup(old):NULL;assert(!old||saved_env);
    for(unsigned mode=1;mode<=4;mode+=3){
        assert(!setenv("AVP_HYBRID_SOURCE_THREADS",mode==1?"1":"4",1));
        assert(avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&!errors);
        for(unsigned band=0;band<4;band++)world[(size_t)(H*band/4)*P+7]^=1u;
        assert(!avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&errors==4);
        for(unsigned band=0;band<4;band++)world[(size_t)(H*band/4)*P+7]^=1u;
        for(unsigned band=0;band<4;band++){
            size_t i=(size_t)(H*(band+1)/4-1)*W+9;
            AvpGLBilinearR785 tmp=f->filtered_records[i];f->filtered_records[i].weights=1025u;
            assert(!avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&errors==UINT32_MAX);
            f->filtered_records[i]=tmp;
        }
        assert(avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,NULL));
    }
    double serial=0,parallel=0;
    for(unsigned iter=0;iter<7;iter++)for(unsigned pass=0;pass<2;pass++){
        unsigned mode=(iter+pass)&1u;
        assert(!setenv("AVP_HYBRID_SOURCE_THREADS",mode?"4":"1",1));
        double start=seconds();assert(avp_gl_filtered_frame_matches_world_r787(f,world,P,W,H,&errors)&&!errors);
        double elapsed=seconds()-start;if(mode)parallel+=elapsed;else serial+=elapsed;
    }
    printf("R790: %u independent Software pixels, 1/4 worker equality, cross-band errors and malformed records PASS; serial %.3f ms, parallel %.3f ms (synthetic 1080p, mean of seven)\n",W*H,serial*1000/7,parallel*1000/7);
    if(saved_env){assert(!setenv("AVP_HYBRID_SOURCE_THREADS",saved_env,1));free(saved_env);}
    else assert(!unsetenv("AVP_HYBRID_SOURCE_THREADS"));
#else
    puts("R790: serial filtered comparison PASS");
#endif
    free(art[0]);free(art[1]);free(rgb);free(cry);free(world);avp_vk_layered_frame_dispose(f);free(f);
}
static void compact_compare_r791(void){
    const unsigned dims[]={1,2,7,2048,2508,4096};unsigned tests=0;
    for(unsigned wi=0;wi<6;wi++)for(unsigned hi=0;hi<6;hi++)for(unsigned i=0;i<1024;i++){
        unsigned w=dims[wi],h=dims[hi];
        unsigned x=i%3u==0?w-1u:next711()%w,y=i%3u==1?h-1u:next711()%h;
        unsigned X=i&1u?x:(x+1u)%w,Y=i&2u?y:(y+1u)%h;
        unsigned m=((i%AVP_WORLD_SCENE_IMAGE_SLOTS)<<9u)|(i%511u);
        AvpGLBilinearR785 r={x|(X<<16u),y|(Y<<16u),(i%1025u)|(((i*13u)%1025u)<<11u),m};
        AvpGLBilinearCompactR791 c;assert(avp_gl_bilinear_compact_r791(&r,w,h,&c));
        unsigned xx=c.a&4095u,yy=(c.a>>12u)&4095u;
        unsigned XX=c.a&(1u<<24u)?xx:(xx+1u)%w,YY=c.a&(1u<<25u)?yy:(yy+1u)%h;
        assert((xx|(XX<<16u))==r.x&&(yy|(YY<<16u))==r.y);
        assert((c.b&0x3fffffu)==r.weights&&((c.a>>26u)|((c.b>>22u)<<6u))==r.material);tests++;
    }
    AvpGLBilinearCompactR791 c={1,2};AvpGLBilinearR785 r={0,0,0,255};
    assert(!avp_gl_bilinear_compact_r791(&r,4097,1,&c)&&c.a==1&&c.b==2);
    r.x=2u<<16u;assert(!avp_gl_bilinear_compact_r791(&r,3,1,&c));r.x=0;
    r.weights=1025u;assert(!avp_gl_bilinear_compact_r791(&r,1,1,&c));
    r.weights=0;r.material=511u;assert(!avp_gl_bilinear_compact_r791(&r,1,1,&c));
    r.material=AVP_GL_BILINEAR_VOID_R785;assert(avp_gl_bilinear_compact_r791(&r,0,0,&c));
    assert(((c.a>>26u)|((c.b>>22u)<<6u))==65535u);
    printf("R791: %u compact record roundtrips and invalid/void guards PASS\n",tests);
}
static void bilinear_compare_r785(AvpGLPresent *g,AvpGLWorld *cache,unsigned ww,unsigned wh){
    static int tested; if(!tested){footprint_compare_r789();compact_compare_r791();tested=1;}
    enum {W=31,H=17,N=W*H,MAX_ART=128};
    AvpGLBilinearR785 records[N],sentinel={1,2,3,4};
    uint32_t expected[N],black[N]={0},art[MAX_ART];
    uint8_t rgb[MAX_ART*3];uint16_t cry[MAX_ART];
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    unsigned checks=0,draws=0;
    AvpGLBilinearR785 bad=sentinel;
    assert(!avp_gl_bilinear_record_r785(&bad,0,0,1,0,0,0,0));
    assert(!avp_gl_bilinear_record_r785(&bad,92,1,1,0,0,0,0));
    assert(!avp_gl_bilinear_record_r785(&bad,0,1,1,NAN,0,0,0));
    assert(!avp_gl_bilinear_record_r785(&bad,0,1,1,0,INFINITY,0,0));
    assert(!avp_gl_bilinear_record_r785(&bad,0,1,1,1e99,0,0,0));
    assert(!avp_gl_bilinear_record_r785(&bad,0,1,1,0,0,0,256));
    assert(!memcmp(&bad,&sentinel,sizeof(bad)));
    assert(sizeof(AvpGLBilinearR785)==16u);
    for(unsigned i=0;i<MAX_ART;i++){
        cry[i]=(uint16_t)(i*31337u+0x9a45u);
        rgb[i*3]=(uint8_t)(i*197u);rgb[i*3+1]=(uint8_t)(i*59u);rgb[i*3+2]=(uint8_t)(i*109u);
    }
    const unsigned dims[][2]={{1,1},{7,9},{8,16},{13,5},{1,13},{13,1}};
    for(unsigned d=0;d<sizeof(dims)/sizeof(dims[0]);d++)for(unsigned encoding=1;encoding<=2;encoding++)for(int wrap=0;wrap<=1;wrap++){
        unsigned tw=dims[d][0],th=dims[d][1];
        AvpGpuRgbImage image={0};image.width=tw;image.height=th;image.rgb=rgb;image.cry16=encoding==1?cry:NULL;
        for(unsigned i=0;i<tw*th;i++)art[i]=encoding==1?(0xff0000u|cry[i]):(0xff000000u|((uint32_t)rgb[i*3]<<16u)|((uint32_t)rgb[i*3+1]<<8u)|rgb[i*3+2]);
        for(unsigned i=0;i<N;i++){
            double u=((int)(next711()%8193u)-4096)/2048.0,v=((int)(next711()%8193u)-4096)/2048.0;
            if(i<8u){const double edge[]={0.0,1.0,-0.5,1.5,0.5,0.4999999,0.5000001,-0.00001};u=edge[i];v=edge[7-i];}
            int shade=i<4u?(int[]){-255,255,-1,0}[i]:(int)(next711()%511u)-255;
            assert(avp_gl_bilinear_record_r785(&records[i],3,tw,th,u,v,wrap,shade));
            unsigned alpha;expected[i]=avp_filter_sample_prepared(&image,NULL,u,v,(AvpFilterPlan){0,1,1,0,0},wrap,shade,lut,&alpha);
            assert(alpha==255u);uint32_t oracle=0;AvpGLBilinearR785 r=records[i];
            assert(avp_world_gpu_opaque_bilinear(art,tw,th,(AvpWorldImageEncoding)encoding,lut,r.x&65535u,r.x>>16u,r.y&65535u,r.y>>16u,r.weights&2047u,r.weights>>11u,shade,&oracle));assert(oracle==expected[i]);checks++;
        }
        bilinear_draw_test_r785(g,cache,records,expected,W,H,ww,wh,art,tw,th,encoding,3,NULL,0,0,0,0);draws++;
        /* Rejected records leave the cleared target black. */
        records[0].material=AVP_GL_BILINEAR_VOID_R785;records[1].weights=1025u;records[2].x=tw;records[3].material=(4u<<9u)|255u;records[4].material=(3u<<9u)|511u;
        for(unsigned i=0;i<5;i++)expected[i]=0;
        /* One transparent source texel: every affected quad must discard. */
        art[0]&=encoding==1?0xffffu:0xffffffu;
        for(unsigned i=5;i<N;i++){
            AvpGLBilinearR785 r=records[i];unsigned xs[2]={r.x&65535u,r.x>>16u},ys[2]={r.y&65535u,r.y>>16u};
            if((!xs[0]||!xs[1])&&(!ys[0]||!ys[1]))expected[i]=0;
        }
        bilinear_draw_test_r785(g,cache,records,expected,W,H,ww,wh,art,tw,th,encoding,3,NULL,0,0,0,0);draws++;
        assert(avp_gl_complete_draw_r783(g,cache,black,W,H,W,H,ww,wh,17,21,0,NULL));
        read_compare(g,black,W,H,W,H,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
    }
    printf("R785: %u CPU software/oracle comparisons, %u filtered GPU readbacks (%u pixels), %u recovery draws PASS\n",checks,draws,draws*N,draws/2);
}
static void (AVP_GL_CALL *stereo_real_draw_r784)(unsigned,int,int);
static unsigned stereo_draw_calls_r784,stereo_fail_on_r784;
static void AVP_GL_CALL stereo_bad_draw_r784(unsigned mode,int first,int count){
    stereo_real_draw_r784(mode,first,count);
    if(++stereo_draw_calls_r784==stereo_fail_on_r784)stereo_real_draw_r784(0xffffffffu,first,count);
}
/* Check both eyes, inner/outer black bars, global scan phase and local vignette. */
static void stereo_compare_r784(AvpGLPresent *g,AvpGLWorld *cache,unsigned ww,unsigned wh){
    const unsigned dw=203,dh=157,x=17,y=21,w=19,h=13;
    assert(ww>=x+dw&&wh>=y+dh);
    uint32_t a[w*h],b[w*h];
    for(unsigned i=0;i<w*h;i++){a[i]=((i*104729u)^0x5316aau)&0xffffffu;b[i]=((i*8191u)^0xefa537u)|0x80000000u;}
    uint32_t *ref=malloc((size_t)dw*dh*4u);assert(ref);
    unsigned cases=0;
    for(unsigned aspect=0;aspect<3u;aspect++)for(unsigned style=0;style<12u;style++){
        const AvpPcVrRect eyes[2]={avp_pc_vr_preview_rect(dw,dh,0,aspect),avp_pc_vr_preview_rect(dw,dh,1,aspect)};
        AvpGLWorldEffects e={0};e.scan=(AvpPcScanlines){1,style,3,5,48,2};e.vignette=style%2?87:0;
        memset(ref,0,(size_t)dw*dh*4u);
        avp_pc_vr_preview_blit_fit(a,w,h,ref,dw,dh,0,aspect);
        avp_pc_vr_preview_blit_fit(b,w,h,ref,dw,dh,1,aspect);
        for(unsigned k=0;k<2;k++){
            AvpPcVignetteMask mask={0};AvpPcVrRect r=eyes[k];
            avp_pc_vignette_apply(&mask,ref,dw,dw,dh,r.x,r.y,r.w,r.h,e.vignette);avp_pc_vignette_destroy(&mask);
        }
        avp_scanline_apply(&e.scan,ref,dw,dw,dh);
        assert(avp_gl_stereo_draw_r784(g,cache,a,b,w,h,dw,dh,ww,wh,x,y,0,eyes,&e));
        read_compare(g,ref,dw,dh,dw,dh,ww,wh,x,y,NULL);avp_gl_native_unbind(g);cases++;
        assert(avp_gl_complete_draw_r783(g,cache,a,w,h,dw,dh,ww,wh,x,y,0,&e));
        read_compare(g,a,w,h,dw,dh,ww,wh,x,y,&e);avp_gl_native_unbind(g);cases++;
    }
    AvpPcVrRect bad[2]={{0,0,dw,dh},{0,0,dw,dh}};
    assert(!avp_gl_stereo_draw_r784(g,cache,a,b,w,h,dw,dh,ww,wh,x,y,0,bad,NULL));
    assert(!avp_gl_stereo_draw_r784(g,cache,a,NULL,w,h,dw,dh,ww,wh,x,y,0,bad,NULL));
    const AvpPcVrRect valid[2]={avp_pc_vr_preview_rect(dw,dh,0,1),avp_pc_vr_preview_rect(dw,dh,1,1)};
    for(unsigned failure=1;failure<=2;failure++){
        stereo_real_draw_r784=g->draw;stereo_draw_calls_r784=0;stereo_fail_on_r784=failure;g->draw=stereo_bad_draw_r784;
        assert(!avp_gl_stereo_draw_r784(g,cache,a,b,w,h,dw,dh,ww,wh,x,y,0,valid,NULL));
        g->draw=stereo_real_draw_r784;assert(stereo_draw_calls_r784==failure);
        /* The rejected pair is never swapped; a complete-frame recovery must
         * clear the partially rendered backbuffer and reset eye scan offsets. */
        assert(avp_gl_complete_draw_r783(g,cache,b,w,h,dw,dh,ww,wh,x,y,0,NULL));
        read_compare(g,b,w,h,dw,dh,ww,wh,x,y,NULL);avp_gl_native_unbind(g);cases++;
    }
    free(ref);printf("R784: %u exact stereo and following mono readbacks, all aspect/scan styles, per-eye vignette, bars and both-eye fault recovery PASS\n",cases);
}
/* Small artificial budget exercises eviction without allocating large GL objects. */
static unsigned deleted725[16],delete_count725;
static void AVP_GL_CALL fake_delete725(int n,const unsigned *names){
    assert(n==1&&delete_count725<16);deleted725[delete_count725++]=*names;
}
static void cache_budget725(void){
    AvpGLWorld s={0};AvpVkLayeredFrame f={0};unsigned used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    for(unsigned i=0;i<4;i++){
        s.slot[i].tex=i+1;s.slot[i].w=4;s.slot[i].h=4;s.slot[i].art_id=i+1;s.slot[i].copy=malloc(64);assert(s.slot[i].copy);
    }
    used[0]=1;f.pixels[0].width=f.pixels[0].height=4;
    s.slot[1].hidden_frames=8;s.slot[2].hidden_frames=3;s.slot[3].hidden_frames=UINT_MAX;
    delete_count725=0;avp_gl_world_trim_art(&s,&f,used,64,128,fake_delete725);
    assert(delete_count725==2&&deleted725[0]==4&&deleted725[1]==2);
    assert(s.slot[0].tex==1&&s.slot[2].tex==3&&s.slot[2].hidden_frames==4);
    assert(s.art_retained_bytes==128&&s.art_evictions==2);
    f.pixels[0].width=8;avp_gl_world_trim_art(&s,&f,used,128,128,fake_delete725);
    assert(delete_count725==4&&deleted725[2]==1&&deleted725[3]==3&&s.art_retained_bytes==128);
    for(unsigned i=0;i<4;i++)assert(!s.slot[i].tex&&!s.slot[i].copy&&!s.slot[i].art_id);
    avp_gl_world_reset(&s);assert(!s.art_retained_bytes&&!s.art_evictions);
    puts("R725 budget: PASS oldest hidden eviction, saturated age, visible resize, reset");
}
/* Independent captured scene storage, exact positive and negative cases. */
static void r732_reuse_test(AvpVkLayeredFrame *f,const AvpWorldScenePacket *a,AvpAvpGpuState *state)
{
    AvpWorldScenePacket b={0};assert(avp_world_scene_init(&b,a->width,a->height));
    memcpy(&b,a,offsetof(AvpWorldScenePacket,maze));
    b.maze_capacity=(size_t)a->map_width*a->map_height*8u;b.maze=malloc(b.maze_capacity);assert(b.maze);
    memcpy(b.maze,a->maze,b.maze_capacity);
    memcpy(b.columns,a->columns,(size_t)a->width*sizeof(*b.columns));
    memcpy(b.hits,a->hits,(size_t)a->width*a->hit_capacity_per_column*sizeof(*b.hits));
    uint8_t *geometry=f->geometry.data;
    assert(avp_vk_layered_frame_reuse_exact(f,a,&b,state));
    assert(f->geometry.data==geometry);
    b.camera_y+=0.125;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.camera_y=a->camera_y;
    b.fog_distance_mode^=1;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.fog_distance_mode=a->fog_distance_mode;
    b.flat_rotation[1]^=1;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.flat_rotation[1]=a->flat_rotation[1];
    b.maze[0]^=1;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.maze[0]^=1;
    b.columns[0].ready=0;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.columns[0].ready=a->columns[0].ready;
    b.columns[0].count=AVP_WORLD_SCENE_MAX_HITS+1;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.columns[0].count=a->columns[0].count;
    b.hits[0].texture_fraction+=0.125;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.hits[0]=a->hits[0];
    b.image[10].width++;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));b.image[10]=a->image[10];
    state->panel_tex[10].cry16[0]^=1;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));state->panel_tex[10].cry16[0]^=1;
    state->panel_tex[11].rgb[0]^=1;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));state->panel_tex[11].rgb[0]^=1;
    state->panel_tex[11].alpha[0]^=255;assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));state->panel_tex[11].alpha[0]^=255;
    AvpVkPackedArtEntry *snapshot=f->shared_art[10];f->shared_art[10]=NULL;
    assert(!avp_vk_layered_frame_reuse_exact(f,a,&b,state));f->shared_art[10]=snapshot;
    b.hits[a->hit_capacity_per_column-1].wall^=1;
    assert(avp_vk_layered_frame_reuse_exact(f,a,&b,state));
    uint8_t *old=state->panel_tex[11].rgb,*copy=malloc(128u*128u*3u);assert(copy);memcpy(copy,old,128u*128u*3u);
    state->panel_tex[11].rgb=copy;assert(avp_vk_layered_frame_reuse_exact(f,a,&b,state));
    assert(f->upload_images[11].rgb==copy);state->panel_tex[11].rgb=old;
    assert(avp_vk_layered_frame_reuse_exact(f,a,&b,state));free(copy);
    assert(f->geometry.data==geometry);
    avp_world_scene_destroy(&b);
    printf("R732 exact tape reuse: PASS %ux%u, 12 rejection cases, identical/reallocated art and unused hit storage\n",a->width,a->height);
}
static void r733_parity_test(AvpVkLayeredFrame *f,uint32_t *world,unsigned w,unsigned h)
{
    uint32_t errors;int reuse;
    const size_t n=(size_t)w*h;
    assert(!f->verified_world);
    assert(avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&!errors&&!reuse);
    assert(avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&!errors&&reuse);
    uint32_t *padded=calloc((size_t)(w+3)*h,sizeof(*padded));assert(padded);
    for(unsigned y=0;y<h;y++)memcpy(padded+(size_t)y*(w+3),world+(size_t)y*w,w*4u);
    assert(avp_vk_layered_frame_cached_world_matches(f,padded,w+3,w,h,&errors,&reuse)&&!errors&&reuse);
    free(padded);
    world[n-1]^=0x01000000u;
    assert(avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&!errors&&!reuse);
    assert(avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&!errors&&reuse);
    world[n-1]^=0x01000000u;world[n/2]^=1u;
    assert(!avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&errors==1&&!reuse&&!f->verified_world);
    world[n/2]^=1u;
    assert(avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&!errors&&!reuse);
    f->geometry.bytes--;
    assert(!avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&errors==UINT32_MAX&&!reuse);
    f->geometry.bytes++;
    assert(!avp_vk_layered_frame_cached_world_matches(f,world,w-1,w,h,&errors,&reuse)&&errors==UINT32_MAX&&!reuse);
    assert(avp_vk_layered_frame_cached_world_matches(f,world,w,w,h,&errors,&reuse)&&!errors&&reuse);
    printf("R733 snapshot parity: PASS %ux%u, exact/padded reuse, high-byte fallback, RGB mismatch, recertification, malformed input\n",w,h);
}
/* R734: restore only to a new incomplete capture; a miss must not modify
 * the destination or leave borrowed rays marked complete. */
static void r734_raster_test(AvpVkLayeredFrame *f,const AvpWorldScenePacket *scene,
                             AvpAvpGpuState *state,const uint32_t *expected)
{
    AvpWorldScenePacket a=*scene,b={0};a.occlusion_enabled=1;
    assert(avp_world_scene_init(&b,a.width,a.height));
    memcpy(&b,&a,offsetof(AvpWorldScenePacket,maze));b.occlusion_enabled=0;
    b.maze_capacity=(size_t)a.map_width*a.map_height*8u;
    b.maze=malloc(b.maze_capacity);assert(b.maze);memcpy(b.maze,a.maze,b.maze_capacity);
    const size_t n=(size_t)a.width*a.height;
    uint32_t *world=malloc(n*sizeof(*world));assert(world);
    memset(world,0xa5,n*sizeof(*world));
#define REJECT734() do { \
    assert(!avp_vk_layered_frame_restore_world_exact(f,&a,&b,state,world,n)); \
    assert(!b.occlusion_enabled&&!avp_world_scene_complete(&b)); \
    for(size_t i=0;i<n;i++)assert(world[i]==0xa5a5a5a5u); \
} while(0)
    b.camera_x+=.125;REJECT734();b.camera_x=a.camera_x;
    b.maze[6]^=1;REJECT734();b.maze[6]^=1;
    b.window_pairs[0][0]^=1;REJECT734();b.window_pairs[0][0]^=1;
    b.fog_distance_mode^=1;REJECT734();b.fog_distance_mode=a.fog_distance_mode;
    b.image[10].width++;REJECT734();b.image[10]=a.image[10];
    /* R737: an artwork rejection must not copy even one cached hit. */
    const size_t ray_bytes=(size_t)b.width*b.hit_capacity_per_column*sizeof(*b.hits);
    memset(b.hits,0x5a,ray_bytes);
    state->panel_tex[10].cry16[0]^=1;REJECT734();state->panel_tex[10].cry16[0]^=1;
    for(size_t i=0;i<ray_bytes;i++)assert(((const unsigned char*)b.hits)[i]==0x5a);

    state->panel_tex[11].alpha[0]^=255;REJECT734();state->panel_tex[11].alpha[0]^=255;
    for(size_t i=0;i<ray_bytes;i++)assert(((const unsigned char*)b.hits)[i]==0x5a);
    a.occlusion_enabled=0;REJECT734();a.occlusion_enabled=1;
    uint32_t *snapshot=f->verified_world;f->verified_world=NULL;REJECT734();f->verified_world=snapshot;
    assert(!avp_vk_layered_frame_restore_world_exact(f,&a,&b,state,world,n-1));
    assert(!avp_world_scene_complete(&b));
    assert(avp_vk_layered_frame_restore_world_exact(f,&a,&b,state,world,n));
    assert(avp_world_scene_complete(&b)&&b.occlusion_enabled);
    assert(!memcmp(world,expected,n*sizeof(*world)));
    assert(avp_vk_layered_frame_reuse_exact(f,&a,&b,state));
    /* R735: selected replacement sources must prove their own art bytes,
     * not the backing retail panels or their address. Test independent RGB,
     * CRY and alpha storage through the real source-selection function. */
    AvpGpuRgbImage replacements[AVP_WORLD_SCENE_PANELS]={0};
    const int enabled=1;
    replacements[10]=state->panel_tex[10];replacements[11]=state->panel_tex[11];
    const size_t count=128u*128u;
    replacements[10].cry16=malloc(count*2u);
    replacements[11].rgb=malloc(count*3u);
    replacements[11].alpha=malloc(count);
    assert(replacements[10].cry16&&replacements[11].rgb&&replacements[11].alpha);
    memcpy(replacements[10].cry16,state->panel_tex[10].cry16,count*2u);
    memcpy(replacements[11].rgb,state->panel_tex[11].rgb,count*3u);
    memcpy(replacements[11].alpha,state->panel_tex[11].alpha,count);
    assert(!state->host_world_tex&&!state->host_world_tex_enabled);
    state->host_world_tex=replacements;state->host_world_tex_enabled=&enabled;
    memset(b.columns,0,(size_t)b.width*sizeof(*b.columns));b.occlusion_enabled=0;
    memset(world,0xa5,n*sizeof(*world));
    replacements[10].cry16[count-1]^=1;REJECT734();replacements[10].cry16[count-1]^=1;
    replacements[11].rgb[count*3u-1]^=1;REJECT734();replacements[11].rgb[count*3u-1]^=1;
    replacements[11].alpha[count-1]^=255;REJECT734();replacements[11].alpha[count-1]^=255;
    replacements[11].width++;REJECT734();replacements[11].width--;
    assert(avp_vk_layered_frame_restore_world_exact(f,&a,&b,state,world,n));
    assert(!memcmp(world,expected,n*sizeof(*world)));
    assert(f->images[11]==&replacements[11]);
    state->host_world_tex=NULL;state->host_world_tex_enabled=NULL;
    assert(avp_vk_layered_frame_reuse_exact(f,&a,&b,state));
    free(replacements[10].cry16);free(replacements[11].rgb);free(replacements[11].alpha);
    printf("R735 selected replacement art: PASS %ux%u, 4 mutation/replacement rejections and exact restore\n",a.width,a.height);
    free(world);avp_world_scene_destroy(&b);
#undef REJECT734
    printf("R734 pre-raster restore: PASS %ux%u, 10 rejection cases, exact image and rays\n",a.width,a.height);
}
/* R765: observe real GL calls and poison the drawable before each draw.
 * A stale small viewport must not prevent clearing margins. Test 1:1 and
 * single-axis scaling independently, including the post-processing path. */
static void (AVP_GL_CALL *r765_real_viewport)(int,int,int,int);
static void (AVP_GL_CALL *r765_real_clear)(unsigned);
static unsigned r765_viewports,r765_clears;
static void (AVP_GL_CALL *r772_real_enable)(unsigned), (AVP_GL_CALL *r772_real_disable)(unsigned);
static unsigned r772_enables,r772_disables;
static void (AVP_GL_CALL *r772_real_draw)(unsigned,int,int);
static void AVP_GL_CALL r772_bad_draw(unsigned mode,int first,int count){
    r772_real_draw(mode,first,count);r772_real_draw(0xffffffffu,first,count);
}
/* R817: inject an error through the actual instanced draw entry point. */
static AvpGLProc (*r817_real_getproc)(const unsigned char *);
static void (AVP_GL_CALL *r817_real_instanced)(unsigned,int,int,int);
static unsigned r817_injected;
static void AVP_GL_CALL r817_bad_instanced(unsigned mode,int first,int count,int instances){
    r817_real_instanced(mode,first,count,instances);
    r817_real_instanced(0xffffffffu,first,count,instances);r817_injected++;
}
static AvpGLProc r817_inject_proc(const unsigned char *name){
    AvpGLProc p=r817_real_getproc(name);
    if(p&&!strcmp((const char*)name,"glDrawArraysInstanced")){
        r817_real_instanced=(__typeof__(r817_real_instanced))p;
        return (AvpGLProc)r817_bad_instanced;
    }
    return p;
}
static void r817_begin_inject(AvpGLPresent *g){r817_real_getproc=g->getproc;r817_injected=0;g->getproc=r817_inject_proc;}
static void r817_end_inject(AvpGLPresent *g){g->getproc=r817_real_getproc;assert(r817_injected>0);}
static void AVP_GL_CALL r772_enable(unsigned cap){if(cap==0x0c11)r772_enables++;r772_real_enable(cap);}
static void AVP_GL_CALL r772_disable(unsigned cap){if(cap==0x0c11)r772_disables++;r772_real_disable(cap);}
static void AVP_GL_CALL r765_viewport(int x,int y,int w,int h){
    ++r765_viewports;r765_real_viewport(x,y,w,h);
}
static void AVP_GL_CALL r765_clear(unsigned mask){++r765_clears;r765_real_clear(mask);}
static void r765_poison(AvpGLPresent *g,unsigned ww,unsigned wh){
    assert(avp_gl_native_bind(g,ww,wh));
    r765_real_viewport(1,1,1,1);
    g->clearcolor(1,0,1,1);r765_real_clear(0x4000);assert(!g->error());
    avp_gl_native_unbind(g);
    r765_viewports=r765_clears=r772_enables=r772_disables=0;
}
static void r765_axes_test(AvpGLPresent *g,AvpGLWorld *cache,AvpVkLayeredFrame *f,
    const AvpHybridOverlay *overlay,const uint32_t *expected,unsigned w,unsigned h,unsigned ww,unsigned wh){
    r765_real_viewport=g->viewport;r765_real_clear=g->clear;
    g->viewport=r765_viewport;g->clear=r765_clear;
    r772_real_enable=cache->dispatch.enable;r772_real_disable=cache->dispatch.disable;
    cache->dispatch.enable=r772_enable;cache->dispatch.disable=r772_disable;
    unsigned skipped=0;
    const unsigned dims[][4]={{w,h,9,13},{w,157,11,17},{203,h,19,23},
        {203,157,17,21},{w,11,31,29},{7,h,27,31},{ww,wh,0,0}};
    unsigned cases=0;
    for(unsigned effects=0;effects<2;effects++)for(unsigned i=0;i<sizeof(dims)/sizeof(dims[0]);i++){
        const unsigned *d=dims[i];AvpGLWorldEffects e={0};
        if(effects){e.scan=(AvpPcScanlines){1,10,3,5,48,2};e.vignette=57;
            e.crosshair_x=d[0]/2;e.crosshair_y=d[1]/2;e.crosshair_unit=2;}
        r765_poison(g,ww,wh);
        assert(avp_gl_world_draw(g,cache,f,overlay,d[0],d[1],ww,wh,d[2],d[3],0,&e));
        const unsigned needs_clear=d[0]!=ww||d[1]!=wh||!f->validated_build||f->geometry.source_pixels!=f->geometry.pixels;
        assert(r765_viewports==1&&r765_clears==needs_clear);
        assert(r772_enables==1&&r772_disables==2);skipped+=!needs_clear;
        void (AVP_GL_CALL *getbool)(unsigned,unsigned char*)=(__typeof__(getbool))g->getproc((const unsigned char*)"glGetBooleanv");
        unsigned char scissor=1;assert(getbool);getbool(0x0c11,&scissor);assert(!scissor&&!g->error());
        read_compare(g,expected,w,h,d[0],d[1],ww,wh,d[2],d[3],&e);
        avp_gl_native_unbind(g);cases++;
    }
    r765_poison(g,ww,wh);
    assert(avp_gl_draw_r702(g,expected,w,h,ww,wh,13,17,0));
    assert(r765_viewports==1&&r765_clears==1);
    read_compare(g,expected,w,h,w,h,ww,wh,13,17,NULL);avp_gl_native_unbind(g);cases++;
    uint32_t *full=malloc((size_t)ww*wh*4u);assert(full);
    for(size_t i=0;i<(size_t)ww*wh;i++)full[i]=(uint32_t)(i*104729u)&0xffffffu;
    r765_poison(g,ww,wh);
    assert(avp_gl_draw_r702(g,full,ww,wh,ww,wh,0,0,0));
    assert(r765_viewports==1&&r765_clears==0);
    read_compare(g,full,ww,wh,ww,wh,ww,wh,0,0,NULL);avp_gl_native_unbind(g);cases++;free(full);
    r765_poison(g,ww,wh);
    assert(avp_gl_world_draw(g,cache,f,overlay,w,h,ww,wh,13,17,0,NULL));
    assert(r765_viewports==1&&r765_clears==1&&r772_enables==1&&r772_disables==2);
    read_compare(g,expected,w,h,w,h,ww,wh,13,17,NULL);avp_gl_native_unbind(g);cases++;
    /* A private upload-layer fixture changes one covered source pixel
     * into a hole, then restores it. Keep the coverage count consistent
     * and its preexisting slot scissor conservative. */
    assert(f->validated_build&&f->geometry.source_pixels==f->geometry.pixels);
    const size_t count=(size_t)w*h;
    size_t at=0;while(at<count&&(overlay->foreground[at]>>24u))at++;
    assert(at<count);
    uint8_t *wire=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES+at*16u;
    uint8_t saved[4];memcpy(saved,wire,4);assert(avp_gl_world_le32(wire)!=AVP_VK_FLAT_NO_IMAGE);
    uint32_t *hole=malloc(count*4u);assert(hole);memcpy(hole,expected,count*4u);hole[at]=0;
    memset(wire,0xff,4);f->geometry.source_pixels--;
    r765_poison(g,ww,wh);
    assert(avp_gl_world_draw(g,cache,f,overlay,ww,wh,ww,wh,0,0,0,NULL));
    assert(r765_clears==1&&r772_enables==1&&r772_disables==2);
    read_compare(g,hole,w,h,ww,wh,ww,wh,0,0,NULL);avp_gl_native_unbind(g);cases++;
    memcpy(wire,saved,4);f->geometry.source_pixels++;free(hole);
    r765_poison(g,ww,wh);
    assert(avp_gl_world_draw(g,cache,f,overlay,ww,wh,ww,wh,0,0,0,NULL));
    assert(r765_clears==0&&r772_enables==1&&r772_disables==2);
    read_compare(g,expected,w,h,ww,wh,ww,wh,0,0,NULL);avp_gl_native_unbind(g);cases++;skipped++;
    /* Fail after issuing actual draw calls with scissor enabled. The
     * failure must restore state before the next fallback presentation. */
    r765_poison(g,ww,wh);r772_real_draw=g->draw;g->draw=r772_bad_draw;
    assert(!avp_gl_world_draw(g,cache,f,overlay,w,h,ww,wh,0,0,0,NULL));
    g->draw=r772_real_draw;assert(r772_enables==1&&r772_disables==2);
    assert(avp_gl_native_bind(g,ww,wh));
    void (AVP_GL_CALL *getbool)(unsigned,unsigned char*)=(__typeof__(getbool))g->getproc((const unsigned char*)"glGetBooleanv");
    unsigned char scissor=1;assert(getbool);getbool(0x0c11,&scissor);assert(!scissor&&!g->error());avp_gl_native_unbind(g);
    r765_poison(g,ww,wh);
    assert(avp_gl_draw_r702(g,expected,w,h,ww,wh,13,17,0));
    assert(r765_clears==1);read_compare(g,expected,w,h,w,h,ww,wh,13,17,NULL);avp_gl_native_unbind(g);cases++;
    puts("R772: full-viewport hole clear, coverage restore, injected draw failure and fallback recovery PASS");
    cache->dispatch.enable=r772_real_enable;cache->dispatch.disable=r772_real_disable;
    g->viewport=r765_real_viewport;g->clear=r765_real_clear;
    printf("R772: %u exact axis/clear/scissor fixtures, %llu RGB pixels, %u native clears avoided plus one fallback clear, single scissor enable per native draw\n",cases,(unsigned long long)cases*ww*wh,skipped);
}
/* R768: exact 16-bit reciprocal remainder, including every numerator that
 * the shader can produce for all legal periods. */
static void r768_scan_arithmetic(void){
    uint64_t count=0;
    for(unsigned p=2;p<=32;p++){
        unsigned reciprocal=65536u/p,bias=((8192u+p-1u)/p)*p;
        assert(bias>=8192u&&bias<8192u+p&&bias%p==0);
        for(unsigned n=0;n<65536u;n++){
            unsigned r=n-((n*reciprocal)>>16u)*p;
            if(r>=p)r-=p;
            assert(r==n%p);count++;
        }
    }
    printf("R768: %llu exact reciprocal remainder cases\n",(unsigned long long)count);
}
/* All pairs of 8-bit channels at every legal blend weight. */
static void r771_blend_arithmetic(void){
    uint64_t count=0;
    for(unsigned w=0;w<=256;w++)for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++){
        unsigned iw=256-w,aa=(a<<16)|(b<<8)|(255-a),bb=(b<<16)|(a<<8)|(255-b);
        unsigned rb=((aa&0xff00ffu)*iw+(bb&0xff00ffu)*w+0x800080u)>>8;
        unsigned g=((aa&0xff00u)*iw+(bb&0xff00u)*w+0x8000u)>>8;
        unsigned expected=(((a*iw+b*w+128)>>8)<<16)|(((b*iw+a*w+128)>>8)<<8)|(((255-a)*iw+(255-b)*w+128)>>8);
        assert(((rb&0xff00ffu)|(g&0xff00u))==expected);count++;
    }
    printf("R771: %llu exact packed RGB blend cases\n",(unsigned long long)count);
}
static unsigned ratio_test_r769(unsigned p,unsigned src,unsigned dst,unsigned recip){
    unsigned q=(p*recip)>>16u;return q+(p*src-q*dst>=dst);
}
static void r769_ratio_arithmetic(void){
    uint64_t count=0;
    const unsigned sources[]={1,7,127,320,608,960,1024,1920,2560,3840,4095,7680,8191,8192};
    for(unsigned dst=1;dst<=8192;dst++)for(unsigned i=0;i<sizeof(sources)/sizeof(sources[0]);i++){
        unsigned src=sources[i],recip=avp_gl_world_ratio_r769(src,dst);
        for(unsigned p=0;p<dst;p++){
            assert(ratio_test_r769(p,src,dst,recip)==p*src/dst);count++;
        }
    }
    for(unsigned i=0;i<2000000;i++){
        unsigned src=1+next711()%8192,dst=1+next711()%8192,p=next711()%dst;
        assert(ratio_test_r769(p,src,dst,avp_gl_world_ratio_r769(src,dst))==p*src/dst);count++;
    }
    printf("R769: %llu exact Q16 ratio cases (including every vignette numerator and viewport size)\n",(unsigned long long)count);
}
static void r769_ratio_draws(AvpGLPresent *g,AvpGLWorld *cache,const AvpVkLayeredFrame *f,
    const AvpHybridOverlay *overlay,const uint32_t *expected,unsigned w,unsigned h,unsigned ww,unsigned wh){
    unsigned cases=0;
    const unsigned ds[]={1,2,3,7,11,17,31,63,64,65,95,127,128,129,157,203,255,256,257,319};
    for(unsigned i=0;i<sizeof(ds)/sizeof(ds[0]);i++)for(unsigned j=0;j<3;j++){
        unsigned dw=1+(ds[i]-1)%(ww-2),dh=1+(ds[(i*7+j*3)%20]-1)%(wh-2);
        AvpGLWorldEffects e={0};e.vignette=j?1+(i*13+j*17)%100:0;
        if(j==2){e.scan=(AvpPcScanlines){1,i%12,3,5,48,2};e.crosshair_x=dw/2;e.crosshair_y=dh/2;e.crosshair_unit=1;}
        assert(avp_gl_world_draw(g,cache,f,overlay,dw,dh,ww,wh,1,1,0,&e));
        read_compare(g,expected,w,h,dw,dh,ww,wh,1,1,&e);avp_gl_native_unbind(g);cases++;
    }
    printf("R769: %u exact varied-ratio draw fixtures, %llu RGB pixels\n",cases,(unsigned long long)cases*ww*wh);
}
static AvpGLWorld *r769_initializing;
static unsigned r769_failed_program,r769_failed_textures[4];
static void (AVP_GL_CALL *r769_programiv_real)(unsigned,unsigned,int*);
static void AVP_GL_CALL r769_fail_link(unsigned program,unsigned pname,int *out){
    r769_programiv_real(program,pname,out);if(pname==0x8b82){assert(*out);r769_failed_program=program;*out=0;}
}
static int AVP_GL_CALL r769_fail_location(unsigned program,const char *name){
    (void)name;r769_failed_program=program;
    r769_failed_textures[0]=r769_initializing->geom;r769_failed_textures[1]=r769_initializing->foreground;
    r769_failed_textures[2]=r769_initializing->lut;r769_failed_textures[3]=r769_initializing->qconv;
    return -1;
}
static void r769_init_recovery(AvpGLPresent *g,const AvpVkLayeredFrame *f,const AvpHybridOverlay *overlay,
    const uint32_t *expected,unsigned w,unsigned h,unsigned ww,unsigned wh){
    AvpGLWorld s={0};r769_initializing=&s;
    assert(avp_gl_native_bind(g,ww,wh)&&avp_gl_world_dispatch_init(g,&s));
    unsigned char (AVP_GL_CALL *isprogram)(unsigned)=(__typeof__(isprogram))g->getproc((const unsigned char*)"glIsProgram");
    unsigned char (AVP_GL_CALL *istexture)(unsigned)=(__typeof__(istexture))g->getproc((const unsigned char*)"glIsTexture");
    assert(isprogram&&istexture);avp_gl_native_unbind(g);
    r769_programiv_real=g->programiv;g->programiv=r769_fail_link;
    assert(!avp_gl_world_draw(g,&s,f,overlay,w,h,ww,wh,0,0,0,NULL));g->programiv=r769_programiv_real;
    assert(!s.ready&&!s.program&&!s.geom&&!s.foreground&&!s.lut&&!s.qconv);
    assert(avp_gl_native_bind(g,ww,wh));assert(r769_failed_program&&!isprogram(r769_failed_program));avp_gl_native_unbind(g);
    __typeof__(s.dispatch.location) real_location=s.dispatch.location;s.dispatch.location=r769_fail_location;
    assert(!avp_gl_world_draw(g,&s,f,overlay,w,h,ww,wh,0,0,0,NULL));s.dispatch.location=real_location;
    assert(!s.ready&&!s.program&&!s.geom&&!s.foreground&&!s.lut&&!s.qconv);
    assert(avp_gl_native_bind(g,ww,wh));assert(r769_failed_program&&!isprogram(r769_failed_program));
    for(unsigned i=0;i<4;i++)assert(r769_failed_textures[i]&&!istexture(r769_failed_textures[i]));
    assert(!g->error());avp_gl_native_unbind(g);
    assert(avp_gl_world_draw(g,&s,f,overlay,w,h,ww,wh,0,0,0,NULL));
    read_compare(g,expected,w,h,w,h,ww,wh,0,0,NULL);
    const unsigned textures[]={s.geom,s.foreground,s.lut,s.qconv};
    s.dispatch.deletetex(4,textures);s.dispatch.deleteprogram(s.program);
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(s.slot[i].tex)s.dispatch.deletetex(1,&s.slot[i].tex);
    assert(!g->error());avp_gl_native_unbind(g);avp_gl_world_reset(&s);r769_initializing=NULL;
    puts("R769: link and uniform failure cleanup verified via GL object queries; exact retry draw PASS");
}
static void (AVP_GL_CALL *r773_fg_real_pixelstore)(unsigned,int);
static unsigned r773_fg_stride_calls;
static void AVP_GL_CALL r773_fg_pixelstore(unsigned name,int value){
    if(name==0x0cf2)r773_fg_stride_calls++;
    r773_fg_real_pixelstore(name,value);
}
/* Shared projection, independent software color reference, actual GL draw. */
static void flat_bilinear_compare_r785(AvpGLPresent *g,AvpGLWorld *cache,AvpWorldScenePacket *s,AvpAvpGpuState *state,unsigned ww,unsigned wh){
    unsigned w=s->width,h=s->height;const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    uint32_t art[2][256],*expected=malloc((size_t)w*h*4u);assert(expected);AvpWorldImageEncoding enc[2];
    for(unsigned i=0;i<2;i++)assert(avp_world_scene_pack_image(&state->panel_tex[12+i],art[i],256,&enc[i]));
    AvpGLFlatBilinearR785 f={0};assert(!avp_gl_flat_bilinear_build_r785(s,&f));
    unsigned oldmode=s->filter_mode,oldmask=s->filter_mask,oldaf=s->anisotropic_taps,rot1=s->flat_rotation[1],rot2=s->flat_rotation[2];
    s->filter_mode=2;s->filter_mask|=1u<<AVP_FILTER_GEOMETRY;s->anisotropic_taps=2;assert(!avp_gl_flat_bilinear_build_r785(s,&f));s->anisotropic_taps=0;
    unsigned pixels=0;
    for(unsigned rotation=0;rotation<4;rotation++){
        s->flat_rotation[1]=rotation;s->flat_rotation[2]=(rotation+1)&3u;
        assert(avp_gl_flat_bilinear_build_r785(s,&f));assert(f.count==(size_t)w*h&&f.source_slots==2);assert(!avp_gl_flat_bilinear_build_r785(s,&f));unsigned active=0;
        for(unsigned y=0;y<h;y++){
            double row=((double)y+0.5)*228.0/h,depth=0.0;int row_ok=avp_host_flat_row_depth(row,s->draw_distance_mode,&depth);
            double left=(0.5-(double)w*0.5)/s->focal+s->stereo_shift,step=1.0/s->focal;
            double wx=s->camera_x+(s->forward_x+s->right_x*left)*depth,wy=s->camera_y+(s->forward_y+s->right_y*left)*depth;
            double dx=s->right_x*step*depth,dy=s->right_y*step*depth;
            for(unsigned x=0;x<w;x++,wx+=dx,wy+=dy){
                size_t i=(size_t)y*w+x;AvpGLBilinearR785 r=f.records[i];expected[i]=0;
                if(!row_ok||wx<0||wy<0||wx>=s->map_width||wy>=s->map_height){assert(r.material==AVP_GL_BILINEAR_VOID_R785);continue;}
                unsigned cx=(unsigned)wx,cy=(unsigned)wy,id=s->maze[((size_t)cy*s->map_width+cx)*8u+(row<114.0?4u:5u)],slot=s->flat_image[id];
                if(slot>=AVP_WORLD_SCENE_PANELS){assert(r.material==AVP_GL_BILINEAR_VOID_R785);continue;}
                assert(slot==12||slot==13);assert((r.material>>9u)==slot);
                double ux=wx-cx,uy=wy-cy,u=ux,v=uy;
                switch(s->flat_rotation[id]){case 1:u=uy;v=1.0-ux;break;case 2:u=1.0-ux;v=1.0-uy;break;case 3:u=1.0-uy;v=ux;break;}
                int shade=avp_host_fog_shade_delta(avp_gpu_retail_flat_intensity_delta(avp_host_fog_distance(depth,s->fog_distance_mode)),s->disable_fog);
                assert((int)(r.material&511u)-255==shade);unsigned alpha;
                expected[i]=avp_filter_sample_prepared(&state->panel_tex[slot],NULL,u,v,(AvpFilterPlan){0,1,1,0,0},1,shade,lut,&alpha);assert(alpha==255);
                uint32_t oracle;assert(avp_world_gpu_opaque_bilinear(art[slot-12],16,16,enc[slot-12],lut,r.x&65535u,r.x>>16u,r.y&65535u,r.y>>16u,r.weights&2047u,r.weights>>11u,shade,&oracle)&&oracle==expected[i]);active++;
            }
        }
        assert(active==f.source_pixels);pixels+=active;
        bilinear_draw_test_r785(g,cache,f.records,expected,w,h,ww,wh,art[0],16,16,enc[0],12,art[1],16,16,enc[1],13);avp_gl_flat_bilinear_dispose_r785(&f);
    }
    s->filter_mode=oldmode;s->filter_mask=oldmask;s->anisotropic_taps=oldaf;s->flat_rotation[1]=rot1;s->flat_rotation[2]=rot2;
    free(expected);printf("R785: %u projected flat pixels, 4 two-material GPU readbacks, all 4 rotations PASS\n",pixels);
}
/* R786: actual shared layered projection, CPU color reference and GL readback.
 * Nearest span geometry independently supplies the visible intervals; the
 * fractional V reference below follows each moving door's source shift. */
/* R787: emulate a driver failure reported after touching geometry storage. */
static void (AVP_GL_CALL *r787_image_real)(unsigned,int,int,int,int,int,unsigned,unsigned,const void *);
static void (AVP_GL_CALL *r787_subimage_real)(unsigned,int,int,int,int,int,unsigned,unsigned,const void *);
static void AVP_GL_CALL r787_image_fail(unsigned t,int l,int in,int w,int h,int b,unsigned f,unsigned ty,const void *p){
    r787_image_real(t,l,in,w,h,b,f,ty,p);
    if(in==0x8d70||in==0x823c)r787_image_real(0,l,in,w,h,b,f,ty,p);
}
static void AVP_GL_CALL r787_subimage_fail(unsigned t,int l,int x,int y,int w,int h,unsigned f,unsigned ty,const void *p){
    r787_subimage_real(t,l,x,y,w,h,f,ty,p);
    if((f==0x8d99||f==0x8228)&&ty==0x1405)r787_subimage_real(0,l,x,y,w,h,f,ty,p);
}
#if defined(__linux__)
/* Independent point-sample color reference using exact CPU source rows,
 * nearest floor projection and original depth rules. The existing hybrid
 * layered oracle is painter-only; it cannot certify a near/far inversion. */
static int point_color_r795(const AvpVkWallPixelSource *src,unsigned x,unsigned y,int shade,const uint32_t *lut,uint32_t *out){
    assert(src->words&&x<src->width&&y<src->height);
    uint32_t raw=src->words[(size_t)y*src->width+x];
    unsigned alpha=(raw>>(src->encoding==AVP_WORLD_IMAGE_CRY16_ALPHA8?16:24))&255u;
    assert(alpha==0||alpha==255);if(!alpha)return 0;
    if(src->encoding==AVP_WORLD_IMAGE_CRY16_ALPHA8){int v=(int)(raw&255u)+shade;if(v<0)v=0;if(v>255)v=255;*out=lut[(raw&0xff00u)|(unsigned)v]&0xffffffu;}
    else {assert(src->encoding==AVP_WORLD_IMAGE_RGB8_ALPHA8);*out=raw&0xffffffu;}
    return 1;
}
static void point_reference_r795(const AvpWorldScenePacket *s,const AvpVkLayeredFrame *ref,const uint32_t *lut,uint32_t *out){
    for(unsigned y=0;y<s->height;y++)for(unsigned x=0;x<s->width;x++){
        uint32_t c=0,at;AvpVkFlatTexel flat;
        assert(avp_vk_flat_projection_get(ref->flats.data,ref->flats.bytes,x,y,&flat));
        if(flat.slot!=AVP_VK_FLAT_NO_IMAGE&&point_color_r795(&ref->pixels[flat.slot],flat.source_x,flat.source_y,flat.cry_shade,lut,&at))c=at;
        float closest=INFINITY;
        for(unsigned j=ref->layers.column_start[x];j<ref->layers.column_start[x+1];j++){
            const AvpVkWallLayerSpan *p=&ref->layers.spans[j];
            if(y<p->top||y>=p->bottom)continue;
            float depth=p->distance<.001f?.001f:p->distance;
            if(s->occlusion_enabled&&depth>closest)continue;
            if(point_color_r795(&ref->pixels[p->source_slot],p->source_x,ref->layers.rows[p->row_offset+y-p->top],p->cry_shade,lut,&at)){
                c=at;closest=depth;
            }
        }
        out[(size_t)y*s->width+x]=c;
    }
}
#endif
#if defined(__linux__)
/* R829: final production shader against independent retail TOM packing. */
static void vision_compare_r829(AvpGLPresent *g,unsigned ww,unsigned wh){
    static const unsigned dims[][2]={{319,229},{320,228},{641,361},{1920,1080},{2560,1440}};
    uint8_t *q=malloc(131072u);assert(q);
    for(unsigned i=0;i<131072u;i++)q[i]=(uint8_t)((i*73u)^(i>>8u)^(i>>16u));
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    AvpGLWorld c={0};unsigned long long compared=0;unsigned cases=0;
    for(unsigned d=0;d<sizeof(dims)/sizeof(*dims);d++){
        unsigned w=dims[d][0],h=dims[d][1],dw=ww-17u,dh=wh-19u;
        size_t n=(size_t)w*h;uint32_t *src=malloc(n*4u),*bottom=malloc(n*4u),*pre=malloc(n*4u),*ref=malloc(n*4u);
        uint32_t *ops=calloc(320u*228u*4u,4u);unsigned cw=w-18u,left=9u;
        uint32_t *crop=malloc((size_t)cw*h*4u);assert(src&&bottom&&pre&&ref&&ops&&crop);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            uint32_t v=next711()&0xffffffu;src[(size_t)y*w+x]=v;bottom[(size_t)(h-1u-y)*w+x]=v|0xff000000u;
        }
        assert(g->make(g->d,g->win,g->ctx));unsigned tex=0;g->gentex(1,&tex);assert(tex);
        g->bindtex(0x0de1,tex);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
        g->image(0x0de1,0,0x8058,w,h,0,0x80e1,0x8367,bottom);assert(!g->error());avp_gl_native_unbind(g);
        for(unsigned mode=2;mode<=6;mode+=4)for(unsigned full=0;full<2;full++)for(unsigned hc=0;hc<3;hc++){
            AvpGLWorldEffects e={0};e.vision_mode_r829=mode;e.vision_full_r829=full;e.qconv=q;e.qconv_size=131072u;
            e.clut=(AvpDamagePresentationBlend){0x2711u,0x7121u,137u};
            if(!hc&&!full)e.clut=(AvpDamagePresentationBlend){0,0,256};
            e.crosshair_x=dw/2;e.crosshair_y=dh/2;e.crosshair_unit=1;e.vignette=25;
            memcpy(pre,src,n*4u);avp_gl_world_clut_reference(pre,n,e.clut,q,131072u,lut);
            if(hc==1){
                e.hud_ops=ops;e.hud_word_count=320u*228u*4u;e.hud_width=cw;e.hud_left=left;
                for(unsigned i=0;i<320u*228u;i++)ops[4u*i]=i%5u==0?0x80000000u|((i*7654321u)&0xffffffu):0;
                for(unsigned y=0;y<h;y++)for(unsigned x=0;x<cw;x++){
                    uint32_t a=ops[4u*((size_t)(y*228u/h)*320u+x*320u/cw)];
                    if(a&0x80000000u)pre[(size_t)y*w+left+x]=a&0xffffffu;
                }
            }else if(hc==2){
                e.hud_compat_rgb=crop;e.hud_width=cw;e.hud_left=left;
                for(unsigned y=0;y<h;y++)for(unsigned x=0;x<cw;x++){
                    uint32_t v=next711()&0xffffffu;crop[(size_t)y*cw+x]=v;pre[(size_t)y*w+x+left]=v;
                }
            }
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                unsigned a=x,b=x;
                if(!full){unsigned i=x*(mode==6?320u:160u)/w;a=(mode==6?2u*i+1u:4u*i+1u)*w/640u;b=mode==6?a:(4u*i+3u)*w/640u;if(a>=w)a=w-1;if(b>=w)b=w-1;}
                uint32_t r=pre[(size_t)y*w+a],z=pre[(size_t)y*w+b];
                uint16_t v=avp_jaguar_rgb_to_cry_qconv(r>>16,r>>8,r,q,131072u),u=avp_jaguar_rgb_to_cry_qconv(z>>16,z>>8,z,q,131072u);
                ref[(size_t)y*w+x]=mode==6?avp_jaguar_vmode_rgb16(v):avp_jaguar_vmode_rgb24(v,u);
            }
            assert(avp_gl_gpu_frame_draw_r793(g,&c,tex,w,h,lut,dw,dh,ww,wh,5,7,0,&e));
            read_compare(g,ref,w,h,dw,dh,ww,wh,5,7,&e);avp_gl_native_unbind(g);compared+=(uint64_t)dw*dh;cases++;
        }
        AvpGLWorldEffects e={0};assert(avp_gl_gpu_frame_draw_r793(g,&c,tex,w,h,lut,dw,dh,ww,wh,5,7,0,&e));
        read_compare(g,src,w,h,dw,dh,ww,wh,5,7,&e);c.dispatch.deletetex(1,&tex);avp_gl_native_unbind(g);compared+=(uint64_t)dw*dh;cases++;
        free(src);free(bottom);free(pre);free(ref);free(ops);free(crop);
    }
    printf("R829 TOM VMODE: %u cases, %llu output pixel comparisons, zero differences\n",cases,compared);avp_gl_world_reset(&c);free(q);
}
/* R831: exercise the production final shader with independently constructed
 * sidecar inputs. This deliberately does NOT certify the absent live sidecar
 * producers. The reference is the existing CPU vision compositor. */
static void vision_enhanced_compare_r831(AvpGLPresent *g,unsigned ww,unsigned wh){
    static const unsigned dims[][2]={{319,229},{320,228},{641,361},{1920,1080},{2560,1440}};
    static const unsigned styles[][2]={{0,1},{0,2},{0,3},{2,0},{3,0},{2,2},{3,3}};
    uint8_t *q=malloc(131072u);assert(q);
    for(unsigned i=0;i<131072u;i++)q[i]=(uint8_t)((i*73u)^(i>>8u)^(i>>16u));
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    AvpGLWorld c={0};unsigned long long compared=0;unsigned cases=0;
    const int large=getenv("AVP_TEST_R858_FAST")!=NULL||getenv("AVP_TEST_R865_FAST")!=NULL||getenv("AVP_TEST_WIDE_R850")!=NULL||getenv("AVP_TEST_VISION_R831_FULL")!=NULL||getenv("AVP_TEST_MAP_R834")!=NULL||getenv("AVP_TEST_TERMINAL_R837")!=NULL;
    for(unsigned di=0;di<sizeof(dims)/sizeof(*dims);di++){
        if(large&&di<3u)continue;
        const unsigned w=dims[di][0],h=dims[di][1],dw=w<ww?w:ww,dh=h<wh?h:wh;
        const size_t n=(size_t)w*h;uint32_t *src=malloc(n*4u),*bottom=malloc(n*4u),*pre=malloc(n*4u),*ref=malloc(n*4u),*mask=malloc(n*4u),*heat=malloc(n*4u),*side=malloc(n*8u);
        float *depth=malloc(n*4u);uint32_t *ops=calloc(320u*228u*4u,4u);assert(src&&bottom&&pre&&ref&&mask&&heat&&side&&depth&&ops);
        for(unsigned i=0;i<320u*228u;i++)if(i%17u==0u)ops[i*4u]=0x80000000u|((i*7654321u)&0xffffffu);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            const size_t k=(size_t)y*w+x,b=(size_t)(h-1u-y)*w+x;
            uint32_t v=next711()&0xffffffu;src[k]=v;bottom[b]=v|0xff000000u;
            mask[k]=(x/7u+y/5u)%4u!=0u;heat[k]=mask[k]&&((x+y)%3u==0u)?((uint32_t)((x+y)%255u+1u)<<24u)|v:0u;
            if(mask[k]&&(x+y)%131u==0u)heat[k]=1u; /* historical malformed record clamps high-byte underflow */
            const unsigned hx=x*320u/w,hy=y*228u/h;uint32_t hud=ops[4u*((size_t)hy*320u+hx)];
            /* R833: GPU sidecar contains only world/actor/weapon data, not
             * HUD. Reference protects HUD independently of its RGB value. */
            side[2u*b]=(mask[k]?1u:0u)|(heat[k]?2u:0u)|((heat[k]>>24u)<<8u);
            if(hud&0x80000000u){mask[k]=1u;heat[k]=0u;v=hud&0xffffffu;}
            pre[k]=v;
            switch((x+y)%11u){case 0:depth[k]=FLT_MAX;break;case 1:depth[k]=0.0f;break;case 2:depth[k]=-1.0f;break;case 3:depth[k]=NAN;break;case 4:depth[k]=INFINITY;break;default:depth[k]=0.1f+(float)(next711()%65001u)/10000.0f;break;}
            memcpy(side+2u*b+1u,depth+k,4u);
        }
        assert(g->make(g->d,g->win,g->ctx));unsigned tex[2]={0};g->gentex(2,tex);assert(tex[0]&&tex[1]);
        g->bindtex(0x0de1,tex[0]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);g->image(0x0de1,0,0x8058,w,h,0,0x80e1,0x8367,bottom);
        g->bindtex(0x0de1,tex[1]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);g->image(0x0de1,0,0x823c,w,h,0,0x8228,0x1405,side);assert(!g->error());avp_gl_native_unbind(g);
        for(unsigned full=0;full<2;full++)for(unsigned st=0;st<sizeof(styles)/sizeof(*styles);st++)for(unsigned dm=0;dm<(styles[st][0]==3u?5u:1u);dm++){
            if(large&&(st<5u||(st==6u&&dm!=4u)))continue;
            AvpGLWorldEffects e={0};e.vision_mode_r829=6;e.vision_full_r829=full;e.qconv=q;e.qconv_size=131072u;e.vision_sidecar_r831=tex[1];e.vision_bg_r831=styles[st][0];e.vision_heat_r831=styles[st][1];e.vision_distance_r831=dm;
            e.hud_ops=ops;e.hud_word_count=320u*228u*4u;e.hud_width=w;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                unsigned a=full?x:(2u*(x*320u/w)+1u)*w/640u;if(a>=w)a=w-1u;
                uint32_t rgb=pre[(size_t)y*w+a];ref[(size_t)y*w+x]=avp_jaguar_vmode_rgb16(avp_jaguar_rgb_to_cry_qconv(rgb>>16,rgb>>8,rgb,q,131072u));
            }
            if(e.vision_bg_r831){if(full)avp_predator_background_composite_full(ref,mask,depth,w,h,e.vision_bg_r831,dm);else if(e.vision_bg_r831==3u)avp_predator_infrared_background_composite_depth_rgb16(ref,mask,depth,w,h,dm);else avp_predator_background_composite_rgb16(ref,mask,w,h,e.vision_bg_r831);}
            if(e.vision_heat_r831){if(full)avp_thermal_composite_full(heat,ref,n,e.vision_heat_r831);else avp_thermal_composite_vmode(heat,ref,w,h,6,e.vision_heat_r831);}
            assert(avp_gl_gpu_frame_draw_r793(g,&c,tex[0],w,h,lut,dw,dh,ww,wh,0,0,0,&e));
            read_compare(g,ref,w,h,dw,dh,ww,wh,0,0,&e);avp_gl_native_unbind(g);compared+=(uint64_t)dw*dh;cases++;
        }
        /* Invalid enhancement requests cannot bypass the live safety gate. */
        AvpGLWorldEffects e={0};e.qconv=q;e.qconv_size=131072u;e.vision_mode_r829=6;e.vision_heat_r831=1;
        assert(!avp_gl_gpu_frame_draw_r793(g,&c,tex[0],w,h,lut,dw,dh,ww,wh,0,0,0,&e));
        e.vision_sidecar_r831=tex[1];e.vision_mode_r829=2;assert(!avp_gl_gpu_frame_draw_r793(g,&c,tex[0],w,h,lut,dw,dh,ww,wh,0,0,0,&e));
        e.vision_mode_r829=6;e.vision_bg_r831=1;assert(!avp_gl_gpu_frame_draw_r793(g,&c,tex[0],w,h,lut,dw,dh,ww,wh,0,0,0,&e));
        /* Return to ordinary direct rendering without stale enhancement state. */
        memset(&e,0,sizeof e);assert(avp_gl_gpu_frame_draw_r793(g,&c,tex[0],w,h,lut,dw,dh,ww,wh,0,0,0,&e));read_compare(g,src,w,h,dw,dh,ww,wh,0,0,&e);compared+=(uint64_t)dw*dh;cases++;
        c.dispatch.deletetex(2,tex);avp_gl_native_unbind(g);free(src);free(bottom);free(pre);free(ref);free(mask);free(heat);free(side);free(depth);free(ops);
    }
    printf("R831 enhanced RGB16 final compositor: %u cases, %llu sampled output pixel comparisons, zero differences; synthetic sidecars only\n",cases,compared);avp_gl_world_reset(&c);free(q);
}
/* R832: compare real MRT outputs to independent nearest wall-layer oracle. */
static void vision_sidecar_r832(AvpGLPresent *g,unsigned ww,unsigned wh){
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    uint32_t art[3][128*128];
    for(unsigned i=0;i<128*128;i++){art[0][i]=0xff303030u;art[1][i]=0xff303030u;art[2][i]=0x00303030u;}
    AvpVkWallPixelSource src[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    for(unsigned k=0;k<3;k++)src[10+k]=(AvpVkWallPixelSource){art[k],128,128,2};
    AvpGLDirectCacheR792 c={0};
    void (*gettex)(unsigned,int,unsigned,unsigned,void*)=(__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");
    void (*bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(gettex&&bindfb&&readpix);
    size_t comparisons=0,covered=0,foreground=0,weapon_writes=0,composited=0,heat_checks=0,hot=0;
    AvpGLWorld effect_cache={0};uint8_t *qconv=malloc(131072u);assert(qconv);
    for(unsigned i=0;i<131072u;i++)qconv[i]=(uint8_t)((i*73u)^(i>>8u)^(i>>16u));
    for(unsigned phase=0;phase<24;phase++){
        unsigned w=phase<12?64:97,h=phase<12?117:73,n=w*h;
        unsigned mode=phase%3,opaque=(phase/3)%2,occlusion=mode==2||((phase/6)%2);
        AvpWorldScenePacket s={0};assert(avp_world_scene_init(&s,w,h));
        s.map_width=s.map_height=8;s.maze_capacity=512;s.maze=calloc(1,512);assert(s.maze);
        s.camera_x=s.camera_y=3.5;s.forward_x=s.right_y=1;s.focal=w/2.0;s.occlusion_enabled=occlusion;
        for(unsigned i=0;i<256;i++){s.flat_image[i]=AVP_WORLD_SCENE_INVALID_SLOT;s.wall_image[i]=11;s.wall_window_pair[i]=0;}
        s.flat_image[1]=s.flat_image[2]=10;for(unsigned i=0;i<64;i++){s.maze[i*8+4]=1;s.maze[i*8+5]=2;}
        s.window_pair_loaded[0]=1;for(unsigned i=0;i<128;i++){s.window_pairs[0][2*i]=(uint8_t)-28;s.window_pairs[0][2*i+1]=36;}
        for(unsigned k=0;k<3;k++)s.image[10+k]=(AvpWorldImageMeta){128,128,2};
        unsigned portal=(3u<<3)|1u;s.wall_image[portal]=opaque?10:12;
        for(unsigned x=0;x<w;x++){
            double near=.53+(x%7)*.017,far=1.7+(x%9)*.053;
            if(x%4!=0)assert(avp_world_scene_hit(&s,x,near,.3171,portal,0,0,0,3,h-4));
            if(x%5!=0)assert(avp_world_scene_hit(&s,x,far,.7139,0,0,0,1,2,h-3));
            avp_world_scene_end_column(&s,x,far);
        }
        AvpVkWallLayers layers={0};assert(avp_vk_wall_layers_build(&s,&layers));
        uint32_t *expected=calloc(n*2u,4),*got=malloc(n*8u),*color=malloc(n*4u),*other=malloc(n*4u);assert(expected&&got&&color&&other);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            float d=FLT_MAX;
            for(unsigned j=layers.column_start[x];j<layers.column_start[x+1];j++){
                const AvpVkWallLayerSpan *sp=&layers.spans[j];if(y<sp->top||y>=sp->bottom||sp->source_slot==12)continue;d=sp->distance;
            }
            if(d!=FLT_MAX)covered++;
            memcpy(&expected[2*((h-1-y)*w+x)+1],&d,4);
        }
        if(mode){s.filter_mask=1u<<AVP_FILTER_GEOMETRY;s.filter_mode=AVP_TEXFILTER_BILINEAR;s.anisotropic_taps=mode==2?16:1;}
        AvpGLDirectWireR792 wire={0};assert(avp_gl_direct_wire_r792(&s,src,lut,&wire));
        c.vision_capture_r832=1;c.exact_reference_order=phase%2;c.native_reference_order=phase%2;
        assert(avp_gl_direct_draw_impl_r793(g,&c,&s,&wire,0,0,ww,wh,1));assert(c.vision_valid_r832);
        g->bindtex(0x0de1,c.vision_tex_r832);gettex(0x0de1,0,0x8228,0x1405,got);assert(!g->error());
        bindfb(0x8ca8,c.fb);readpix(0,0,w,h,0x80e1,0x8367,color);bindfb(0x8ca8,0);
        for(unsigned i=0;i<n;i++)if(got[2*i]!=expected[2*i]||got[2*i+1]!=expected[2*i+1]){fprintf(stderr,"R832 phase %u pixel %u,%u: %08x %08x != %08x %08x\n",phase,i%w,h-1-i/w,got[2*i],got[2*i+1],expected[2*i],expected[2*i+1]);assert(0);}
        c.vision_capture_r832=0;assert(avp_gl_direct_draw_impl_r793(g,&c,&s,&wire,0,0,ww,wh,1));assert(!c.vision_valid_r832);
        bindfb(0x8ca8,c.fb);readpix(0,0,w,h,0x80e1,0x8367,other);bindfb(0x8ca8,0);assert(!g->error());assert(!memcmp(color,other,n*4));
        AvpGLActorCommandsR793 a={.scene=&s};unsigned char ink[32];for(unsigned i=0;i<16;i++){ink[2*i]=i%2?0x80:0;ink[2*i+1]=i%2?(uint8_t)(i*13u):0;}
        const unsigned species[]={AC_HUMAN,AC_PREDATOR,AC_AQUEEN,AC_ALIEN,AC_ACRAWL,AC_FACEHUG,AC_EGG,AC_COCOON};
        AvpAmp amp={0};amp.creature=species[phase%8];amp.animseq=phase%6==0?AS_DEATH:AS_STAND;
        unsigned style=1+phase/8;double distance=0.75+phase*.91;
        AvpActorHeatR606 hp=avp_actor_heat_prepare_r606(&amp,distance,style);
        avp_gl_actor_heat_r833(&a,hp.temperature,hp.transmission,hp.cinematic);
        assert(avp_gl_actor_emit_r793(&a,2,w-2,5,h-5,0,16,ink,5.0,3.0,.1));assert(avp_gl_direct_attach_actors_r793(&wire,&a));
        c.vision_capture_r832=1;assert(avp_gl_direct_draw_impl_r793(g,&c,&s,&wire,0,0,ww,wh,1));assert(c.vision_valid_r832);
        g->bindtex(0x0de1,c.vision_tex_r832);gettex(0x0de1,0,0x8228,0x1405,got);assert(!g->error());
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            int row=(int)floor(((double)y+.5-5.0)/3.0);unsigned i=2*((h-1-y)*w+x);
            if(x>=2&&x<w-2&&y>=5&&y<h-5&&row>=0&&row<16&&(row&1)&&.1<s.columns[x].wall_depth){uint32_t col=lut[((unsigned)ink[row*2]<<8)|ink[row*2+1]];unsigned q=style==2?avp_thermal_intensity(&amp,distance,col):avp_thermal_heat_intensity(&amp,distance,col);
                expected[i]=q?3u|((q+1u)<<8u):1u;expected[i+1]=0x7f7fffffu;foreground++;hot+=q!=0;}
            if(got[i]!=expected[i]||got[i+1]!=expected[i+1]){fprintf(stderr,"R832 actor phase %u pixel %u,%u: %08x %08x != %08x %08x\n",phase,x,y,got[i],got[i+1],expected[i],expected[i+1]);assert(0);}
        }
        heat_checks+=n;
        avp_gl_direct_wire_free_r792(&wire);assert(avp_gl_direct_wire_r792(&s,src,lut,&wire));
        AvpGLActorCommandsR793 b={.scene=&s};avp_gl_actor_heat_r833(&b,hp.temperature,hp.transmission,hp.cinematic);
        assert(avp_gl_actor_emit_r793(&b,2,w-2,5,h-5,0,16,ink,5.0,3.0,.1));
        uint8_t rgb4[4*4*3],alpha4[16];const uint8_t av[]={0,1,127,128,254,255};
        for(unsigned j=0;j<16;j++){rgb4[j*3]=j*31+phase;rgb4[j*3+1]=j*53+phase*3;rgb4[j*3+2]=j*71;alpha4[j]=av[j%6];}
        AvpGpuRgbImage image={4,4,rgb4,NULL,alpha4};
        AvpAmp nearamp=amp;nearamp.animseq=phase%2?AS_STAND:AS_DEATH;
        AvpActorHeatR606 nh=avp_actor_heat_prepare_r606(&nearamp,2.1,style);
        avp_gl_actor_heat_r833(&b,nh.temperature,nh.transmission,nh.cinematic);
        int linear=phase%2;double sx=w/4.0,sy=h/4.0;
        assert(avp_gl_actor_image_r797(&b,0,w,0,h,&image,0,4,0,4,0,0,sx,sy,.05,0,linear));
        assert(avp_gl_direct_attach_actors_r793(&wire,&b));
        assert(avp_gl_direct_draw_impl_r793(g,&c,&s,&wire,0,0,ww,wh,1));
        g->bindtex(0x0de1,c.vision_tex_r832);gettex(0x0de1,0,0x8228,0x1405,got);assert(!g->error());
        AvpFilterPlan plan={0,1,(unsigned)linear,0,0};
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned al=0;uint32_t col=avp_filter_sample_prepared(&image,NULL,((x+.5)/sx)/4.0,((y+.5)/sy)/4.0,plan,0,0,lut,&al);
            unsigned i=2*((h-1-y)*w+x);
            if(al){unsigned q=al<128?0:style==2?avp_thermal_intensity(&nearamp,2.1,col):avp_thermal_heat_intensity(&nearamp,2.1,col);expected[i]=q?3u|((q+1u)<<8u):1u;expected[i+1]=0x7f7fffffu;hot+=q!=0;}
            if(got[i]!=expected[i]||got[i+1]!=expected[i+1]){fprintf(stderr,"R833 RGBA phase %u pixel %u,%u alpha %u: %08x != %08x\n",phase,x,y,al,got[i],expected[i]);assert(0);}
        }
        heat_checks+=n;
        /* Real indexed first-person writes must protect even opaque black,
         * and leave holes untouched. No assumption based on RGB equality. */
        AvpGLFpCommandsR794 fp={.width=w,.height=h,.cw=w};
        uint8_t pic[81*61],pal[208][3]={{0}};
        for(unsigned i=0;i<sizeof(pic);i++)pic[i]=(i%3u)?1u:0u;
        assert(avp_gl_fp_emit_r794(&fp,pic,sizeof(pic),81,61,pal,208,87,120,0));
        assert(avp_gl_direct_attach_fp_r794(&wire,&fp));
        assert(avp_gl_direct_draw_impl_r793(g,&c,&s,&wire,0,0,ww,wh,1));assert(c.vision_valid_r832);
        g->bindtex(0x0de1,c.vision_tex_r832);gettex(0x0de1,0,0x8228,0x1405,got);assert(!g->error());
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            int sx=(int)(x*320u/w)-87,sy=(int)(y*228u/h)-120;unsigned i=2*((h-1-y)*w+x);
            if(sx>=0&&sx<81&&sy>=0&&sy<61&&pic[sy*81+sx]){expected[i]=1;expected[i+1]=0x7f7fffffu;weapon_writes++;}
            assert(got[i]==expected[i]&&got[i+1]==expected[i+1]);
        }
        bindfb(0x8ca8,c.fb);readpix(0,0,w,h,0x80e1,0x8367,color);bindfb(0x8ca8,0);assert(!g->error());
        uint32_t *mask=malloc(n*4u),*rgb=malloc(n*4u),*heat=malloc(n*4u);float *depth=malloc(n*4u);assert(mask&&rgb&&depth&&heat);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){unsigned i=y*w+x,j=(h-1-y)*w+x;mask[i]=expected[j*2]&1u;heat[i]=(expected[j*2]&2u)?((expected[j*2]>>8u)<<24u):0;memcpy(depth+i,expected+j*2+1,4);}
        avp_gl_native_unbind(g);
        /* Feed the GPU-generated attachment directly into R831, without
         * uploading the CPU oracle or downloading data in the draw path. */
        for(unsigned style=2;style<=3;style++)for(unsigned full=0;full<2;full++){
            AvpGLWorldEffects e={0};e.vision_mode_r829=6;e.vision_full_r829=full;e.qconv=qconv;e.qconv_size=131072u;
            e.vision_sidecar_r831=c.vision_tex_r832;e.vision_bg_r831=style;e.vision_heat_r831=1+phase/8;e.vision_distance_r831=phase%5u;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                unsigned sx=full?x:(2u*(x*320u/w)+1u)*w/640u;if(sx>=w)sx=w-1;
                uint32_t v=color[(h-1-y)*w+sx];rgb[y*w+x]=avp_jaguar_vmode_rgb16(avp_jaguar_rgb_to_cry_qconv(v>>16,v>>8,v,qconv,131072u));
            }
            if(full)avp_predator_background_composite_full(rgb,mask,depth,w,h,style,e.vision_distance_r831);
            else if(style==3u)avp_predator_infrared_background_composite_depth_rgb16(rgb,mask,depth,w,h,e.vision_distance_r831);
            else avp_predator_background_composite_rgb16(rgb,mask,w,h,style);
            if(full)avp_thermal_composite_full(heat,rgb,n,e.vision_heat_r831);
            else avp_thermal_composite_vmode(heat,rgb,w,h,6,e.vision_heat_r831);
            assert(avp_gl_gpu_frame_draw_r793(g,&effect_cache,c.tex[2],w,h,lut,w,h,ww,wh,0,0,0,&e));
            read_compare(g,rgb,w,h,w,h,ww,wh,0,0,&e);avp_gl_native_unbind(g);composited+=n;
        }
        free(mask);free(rgb);free(depth);free(heat);
        avp_gl_direct_wire_free_r792(&wire);avp_vk_wall_layers_dispose(&layers);avp_world_scene_destroy(&s);free(expected);free(got);free(color);free(other);comparisons+=n;
    }
    avp_gl_world_reset(&effect_cache);free(qconv);
    printf("R833 actor heat: %zu pixel metadata comparisons, %zu nonzero heat writes; all species, three styles, native CRY, RGBA alpha, overlaps, weapon clearing PASS\n",heat_checks,hot);
    printf("R832 GPU sidecar: 24 configurations, %zu scenery distance, %zu actor coverage, %zu color comparisons; %zu covered wall pixels, %zu foreground writes; PASS\n",comparisons,comparisons,comparisons,covered,foreground);
    printf("R832 first-person coverage: %zu comparisons, %zu weapon writes; actual GPU sidecar -> R831 background and heat compositor: %zu output pixel comparisons, PASS\n",comparisons,weapon_writes,composited);fflush(stdout);
}

/* R833 coverage differential: no HUD bits in the input sidecar. Compare
 * enhanced output against the original VMODE output plus an independent
 * CPU coverage oracle. Equal-color opaque writes and ordered/scope ink
 * must suppress recoloring even when RGB does not visibly change. */
static void vision_hud_coverage_r833(AvpGLPresent *g,unsigned ww,unsigned wh){
    enum{W=197,H=137,L=7,CW=183,TW=31,TH=23,TX=18,TY=16,N=W*H};
    uint32_t *src=malloc(N*4u),*side=malloc(N*8u),*mask=malloc(N*4u),*heat=malloc(N*4u),*ref=malloc(N*4u),*screen=malloc((size_t)ww*wh*4u),*ops=calloc(320u*228u*4u,4u),*ink=malloc(TW*TH*8u);uint8_t *qconv=malloc(131072u);
    assert(src&&side&&mask&&heat&&ref&&screen&&ops&&ink&&qconv);
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    for(unsigned i=0;i<131072u;i++)qconv[i]=(uint8_t)((i*73u)^(i>>8u)^(i>>16u));
    for(unsigned i=0;i<N;i++){src[i]=0xff506070u;side[2*i]=i%3u?3u|(129u<<8u):0u;side[2*i+1]=0x7f7fffffu;}
    for(unsigned i=0;i<320u*228u;i++)if(i%13u==0u)ops[4*i]=0x80506070u;else if(i%17u==0u){ops[4*i]=1u<<24;ops[4*i+1]=0x22ccu;}
    unsigned tex[2];assert(g->make(g->d,g->win,g->ctx));g->gentex(2,tex);
    g->bindtex(0x0de1,tex[0]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);g->image(0x0de1,0,0x8058,W,H,0,0x80e1,0x8367,src);
    g->bindtex(0x0de1,tex[1]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);g->image(0x0de1,0,0x823c,W,H,0,0x8228,0x1405,side);assert(!g->error());avp_gl_native_unbind(g);
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(readpix);
    AvpGLWorld c={0};unsigned cases=0,covered=0;
    for(unsigned linear=0;linear<2;linear++)for(unsigned scope=0;scope<2;scope++)for(unsigned full=0;full<2;full++)for(unsigned fixed=0;fixed<2;fixed++){
        for(unsigned i=0;i<TW*TH;i++)if(scope){double a=i%5u==0u?0.0:i%3u==0u?1.0:0.25;uint64_t v;memcpy(&v,&a,8);ink[2*i]=(uint32_t)v;ink[2*i+1]=(uint32_t)(v>>32);}else ink[i]=i%5u==0u?0u:(i%4u+1u)|(3u<<3);
        AvpGLWorldEffects e={0};e.vision_mode_r829=6;e.vision_full_r829=full;e.qconv=qconv;e.qconv_size=131072u;e.hud_ops=ops;e.hud_word_count=320u*228u*4u;e.hud_width=CW;e.hud_left=L;e.hud_filter=linear;e.hud_fixed=fixed;e.tracker_ops=ink;e.tracker_w=scope?TW*2u:TW;e.tracker_h=TH;e.tracker_x=TX;e.tracker_y=TY;e.tracker_ink=0x22ccu|(scope?65536u:0u);
        assert(avp_gl_gpu_frame_draw_r793(g,&c,tex[0],W,H,lut,W,H,ww,wh,0,0,0,&e));
        readpix(0,0,ww,wh,0x80e1,0x8367,screen);assert(!g->error());avp_gl_native_unbind(g);
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
            unsigned i=y*W+x,b=(H-1-y)*W+x;ref[i]=screen[(size_t)(wh-1-y)*ww+x]&0xffffffu;
            int touched=0;
            if(x>=L&&x<L+CW){
                if(!linear)touched=ops[4u*((y*228u/H)*320u+(x-L)*320u/CW)]!=0u;
                else {double tx=((double)(x-L)+.5)*320.0/CW-.5,ty=((double)y+.5)*228.0/H-.5;int nx=(int)floor(tx),ny=(int)floor(ty);double fx=tx-nx,fy=ty-ny;
                    for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int xx=nx+dx,yy=ny+dy;if(xx>=0&&xx<320&&yy>=0&&yy<228&&(dx?fx:1-fx)*(dy?fy:1-fy)>0.0&&ops[4u*((unsigned)yy*320u+(unsigned)xx)])touched=1;}}
                if(x>=L+TX&&x<L+TX+TW&&y>=TY&&y<TY+TH&&((y-TY)*TW+x-L-TX)%5u!=0u)touched=1;
            }
            mask[i]=touched||(side[2*b]&1u);heat[i]=!touched&&(side[2*b]&2u)?129u<<24u:0u;covered+=touched;
        }
        e.vision_sidecar_r831=tex[1];e.vision_bg_r831=2;e.vision_heat_r831=2;
        if(full){avp_predator_background_composite_full(ref,mask,NULL,W,H,2,0);avp_thermal_composite_full(heat,ref,N,2);}
        else{avp_predator_background_composite_rgb16(ref,mask,W,H,2);avp_thermal_composite_vmode(heat,ref,W,H,6,2);}
        assert(avp_gl_gpu_frame_draw_r793(g,&c,tex[0],W,H,lut,W,H,ww,wh,0,0,0,&e));read_compare(g,ref,W,H,W,H,ww,wh,0,0,&e);avp_gl_native_unbind(g);cases++;
    }
    c.dispatch.deletetex(2,tex);avp_gl_world_reset(&c);free(src);free(side);free(mask);free(heat);free(ref);free(screen);free(ops);free(ink);free(qconv);
    printf("R833 HUD coverage: %u configurations, %u pixel comparisons, %u actual HUD writes, point/bilinear, fixed hue, ordered ink and scope, native/full PASS\n",cases,cases*N,covered);
}
/* R834: compare GPU map sampling against independent CPU Q32.32
 * iteration, including signed deltas, hatch completion, marker overlap,
 * nonintegral host scaling, centered HUD, and fixed-hue ink. */
static void map_native_reference_r841(uint32_t *ref,unsigned w,unsigned h,unsigned cw,unsigned left,const uint32_t *inks,int linear,HudTestR799 *ht){
    const size_t N=320u*228u;
    if(!linear){for(unsigned y=0;y<h;y++)for(unsigned x=0;x<cw;x++){uint32_t *c=ref+(size_t)y*w+left+x;uint16_t ink=inks[(size_t)(y*228u/h)*320u+x*320u/cw];if(ink)*c=hud_test_ink_r799(ht,*c,ink);}return;}
    uint32_t *before=malloc(N*4),*after=malloc(N*4),*crop=malloc((size_t)cw*h*4);AvpHudRmwOps *replay=calloc(N,sizeof(*replay));assert(before&&after&&crop&&replay);
    for(unsigned y=0;y<h;y++)memcpy(crop+(size_t)y*cw,ref+(size_t)y*w+left,cw*4);
    for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){size_t i=y*320u+x;before[i]=crop[((2u*y+1u)*h/456u)*cw+(2u*x+1u)*cw/640u];after[i]=before[i];if(inks[i]){avp_gpu_hud_replay_record(replay,i,(uint16_t)inks[i]);after[i]=hud_test_ink_r799(ht,before[i],(uint16_t)inks[i]);}}
    avp_filter_hud_replay(crop,cw,h,before,after,replay,hud_test_ink_r799,ht,NULL,0);
    for(unsigned y=0;y<h;y++)memcpy(ref+(size_t)y*w+left,crop+(size_t)y*cw,cw*4);
    free(before);free(after);free(crop);free(replay);
}
static void automap_packet_r834(AvpGLPresent *g,unsigned ww,unsigned wh){
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    uint8_t *qc=malloc(131072u);uint32_t *ops=calloc(320u*228u*4u,4);assert(qc&&ops);
    for(unsigned i=0;i<131072u;i++)qc[i]=(uint8_t)(i*73u^(i>>8));
    AvpGLWorld cache={0};size_t checks=0,covered=0;
    const int full=getenv("AVP_TEST_TRACKER_R846")!=NULL;
    const int dummy=full&&getenv("AVP_TEST_TRACKER_ONLY_R846")!=NULL;
    const int combined=full||getenv("AVP_TEST_MAP_R841")!=NULL;
    const int glyph_mode=combined||getenv("AVP_TEST_MAP_R839")!=NULL;
    if(combined){uint32_t black=0;assert(g->make(g->d,g->win,g->ctx));g->clearcolor(1,0.5,0.25,1);g->clear(0x4000);avp_gl_native_unbind(g);assert(avp_gl_black_draw_r841(g,ww,wh,0));read_compare(g,&black,1,1,ww,wh,ww,wh,0,0,NULL);avp_gl_native_unbind(g);printf("R841 shader-free black endpoint PASS\n");}
    const unsigned sizes[][2]={{641,361},{1920,1080},{2560,1440}};
    for(unsigned res=0;res<3;res++){
        unsigned w=sizes[res][0],h=sizes[res][1],cw=h*4u/3u,left=(w-cw)/2u;
        if(w>ww||h>wh)continue;
        unsigned mx=18,my=21,mw=128,mh=80,tx=(mx*cw+319)/320,ty=(my*h+227)/228;
        unsigned tw=((mx+mw)*cw+319)/320-tx,th=((my+mh)*h+227)/228-ty;
        size_t words=((9232u+4u*th+mw*mh+511u)/512u)*512u,n=(size_t)w*h;
        uint32_t *packet=calloc(words,4),*src=malloc(n*4),*ref=malloc(n*4);assert(packet&&src&&ref);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)src[(size_t)(h-1-y)*w+x]=0xff000000u|(((y*w+x)*2654435761u)&0xffffffu);
        unsigned tex;assert(g->make(g->d,g->win,g->ctx));g->gentex(1,&tex);g->bindtex(0x0de1,tex);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);g->image(0x0de1,0,0x8058,w,h,0,0x80e1,0x8367,src);assert(!g->error());avp_gl_native_unbind(g);
        packet[0]=mx;packet[1]=my;packet[2]=mw;packet[3]=mh;
        for(unsigned i=0;i<8192u;i++)packet[16+i]=i*2654435761u;
        for(unsigned i=0;i<1024u;i++)packet[8208+i]=i%3u==0u?0x01000100u:0u;
        uint32_t *counts=calloc(mw*mh,4);assert(counts);
        if(glyph_mode){
            const unsigned char patterns[6][7]={{14,17,17,31,17,17,17},{14,17,17,17,21,18,13},{31,16,16,30,16,16,16},{31,16,16,30,16,16,31},{17,27,21,21,17,17,17},{30,17,17,30,16,16,16}};
            uint32_t cmd[150];
            for(unsigned i=0;i<150u;i++){
                int gx=i<15?7:(int)((i*37u)%(mw+5u))-5,gy=i<15?7:(int)((i*53u)%(mh+7u))-7;
                unsigned type=i<15?6u:i%7u;cmd[i]=avp_map_glyph_pack_r839(gx,gy,type);
                for(int yy=0;yy<(type==6u?2:7);yy++)for(int xx=0;xx<(type==6u?2:5);xx++)
                    if(gx+xx>=0&&gy+yy>=0&&gx+xx<(int)mw&&gy+yy<(int)mh&&(type==6u||(patterns[type][yy]&(16u>>xx))))counts[(gy+yy)*mw+gx+xx]++;
            }
            size_t used=avp_map_glyph_build_r839(packet,words,9232u+4u*th,mw,mh,cmd,150);assert(used&&used<words);words=used;
            for(unsigned y=0;y<mh;y++)for(unsigned x=0;x<mw;x++)assert(counts[y*mw+x]==avp_map_glyph_count_r839(packet,9232u+4u*th,x,y));
            assert(counts[7u*mw+7u]>=15u);
        }else for(unsigned i=0;i<mw*mh;i++)counts[i]=packet[9232+4*th+i]=i%13u==0u?i%5u+1u:0u;
        if(dummy)packet[8]=0x846u;
        if(combined){size_t old=words;const size_t N=320u*228u,S=full?avp_tracker_words_r848(cw,h):N;unsigned ct=tx+3,cy=ty+5,ctw=tw/3,cth=th/3;words=((old+S+N+(size_t)ctw*cth+511u)/512u)*512u;packet=realloc(packet,words*4);assert(packet);memset(packet+old,0,(words-old)*4);packet[10]=old;packet[11]=old+S;packet[12]=ct|(cy<<16);packet[13]=ctw|(cth<<16);packet[14]=0x22ddu;packet[15]=old+S+(size_t)ctw*cth;
            for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){size_t i=y*320u+x;if(x>=mx&&x<mx+mw&&y>=my&&y<my+mh){if(!full&&(x+y)%7u<3u)packet[packet[10]+i]=0x13cdu;if((x*3+y)%11u<2u)packet[packet[15]+i]=0x55c3u;}}
            for(unsigned i=0;i<ctw*cth;i++)if(i%7u<3u)packet[packet[11]+i]=(1u+i%4u)|(2u<<3u);
            if(full){uint32_t *p=packet+old;avp_tracker_packet_init_r848(p,cw,h,0x13cdu,0x22ddu);
                uint8_t blocked[112*89]={0};
                for(unsigned yy=0;yy<89;yy++)for(unsigned xx=0;xx<112;xx++){unsigned k=(xx+yy)%9u;p[4+yy*112u+xx]=k<3u?0x55c3u:0u;blocked[yy*112u+xx]=(yy>=55u);}
                for(unsigned xx=16;xx<96;xx++){unsigned yy=40u+(xx%7u);p[4+yy*112u+xx]=0x22ddu;blocked[yy*112u+xx]=1;}
                avp_tracker_line_r848(p,cw,h,blocked,24.5,130.5,99.5,173.5,1);
                packet[10]|=0x80000000u;}

        }
        for(unsigned phase=0;phase<4;phase++){
            int64_t dx=phase&1? -INT64_C(3221225473):INT64_C(2147483651),dy=phase&2?INT64_C(1717986919):-INT64_C(429496731);
            packet[4]=(uint32_t)dx;packet[5]=(uint32_t)((uint64_t)dx>>32);packet[6]=(uint32_t)dy;packet[7]=(uint32_t)((uint64_t)dy>>32);
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)ref[(size_t)y*w+x]=src[(size_t)(h-1-y)*w+x]&0xffffffu;
            HudTestR799 ht={qc,phase&1u};
            for(unsigned y=0;y<th;y++){
                int64_t sx=(phase&1?INT64_C(500):INT64_C(-4))*INT64_C(4294967296)+(int64_t)y*INT64_C(922337203),sy=INT64_C(250)*INT64_C(4294967296)+(int64_t)y*INT64_C(2147483651);
                uint32_t *row=packet+9232u+4u*y;row[0]=(uint32_t)sx;row[1]=(uint32_t)((uint64_t)sx>>32);row[2]=(uint32_t)sy;row[3]=(uint32_t)((uint64_t)sy>>32);
                for(unsigned x=0;x<tw;x++,sx+=dx,sy+=dy){
                    int ix=(int)floor((double)sx/4294967296.0),iy=(int)floor((double)sy/4294967296.0);unsigned k=0;
                    if(ix>=0&&ix<512&&iy>=0&&iy<512){unsigned bi=(unsigned)iy*64u+(unsigned)ix/8u,hi=(unsigned)iy/8u*64u+(unsigned)ix/8u;unsigned bits=(packet[16+bi/4u]>>((bi&3u)*8u))&255u,hat=(packet[8208+hi/4u]>>((hi&3u)*8u))&255u;k=((bits|(hat?(17u<<(iy&3)):0u))&(128u>>(ix&7)))!=0u;}
                    unsigned gx=(x+tx)*320u/cw-mx,gy=(y+ty)*228u/h-my;assert(gx<mw&&gy<mh);k+=counts[gy*mw+gx];covered+=k!=0u;if(dummy)k=0;
                    uint32_t *c=ref+(size_t)(y+ty)*w+left+tx+x;while(k--)*c=hud_test_ink_r799(&ht,*c,0x22ccu);
                }
            }
            int linear=combined&&(phase&2u)&&g->gl_major_r820>=4;
            if(combined){if(full){const uint32_t *ink=packet+(packet[10]&0x7fffffffu);for(unsigned y=0;y<h;y++)for(unsigned x=0;x<cw;x++){
                uint32_t *c=ref+(size_t)y*w+left+x;*c=avp_tracker_composite_r849(ink,x,y,cw,h,linear,*c,hud_test_ink_r799,&ht);
            }}else map_native_reference_r841(ref,w,h,cw,left,packet+packet[10],linear,&ht);
                unsigned pos=packet[12],dim=packet[13],ctw=dim&65535u,cth=dim>>16;
                for(unsigned y=0;y<cth;y++)for(unsigned x=0;x<ctw;x++){uint32_t *p=ref+(size_t)(y+(pos>>16))*w+left+(pos&65535u)+x;unsigned tape=packet[packet[11]+y*ctw+x];while(tape){unsigned a=tape&7u,b=4u-a;uint32_t old=*p,full=hud_test_ink_r799(&ht,old,(uint16_t)packet[14]);*p=0;for(unsigned sh=0;sh<24;sh+=8)*p|=((((old>>sh)&255u)*b+((full>>sh)&255u)*a+2u)/4u)<<sh;tape>>=3u;}}
                map_native_reference_r841(ref,w,h,cw,left,packet+packet[15],linear,&ht);
            }
            AvpGLWorldEffects e={0};e.hud_filter=linear;e.qconv=qc;e.qconv_size=131072u;e.hud_ops=ops;e.hud_word_count=320u*228u*4u;e.hud_width=cw;e.hud_left=left;e.hud_fixed=ht.fixed;
            e.tracker_ops=packet;e.tracker_x=tx;e.tracker_y=ty;e.tracker_w=tw;e.tracker_h=th;e.tracker_ink=0x22ccu;e.map_words_r834=words;
            assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,w,h,lut,w,h,ww,wh,0,0,0,&e));read_compare(g,ref,w,h,w,h,ww,wh,0,0,&e);avp_gl_native_unbind(g);checks+=n;
        }
        printf("R%s %ux%u: packet %zu bytes vs %zu-byte coverage image, four signed projection cases PASS\n",combined?"841":glyph_mode?"839":"834",w,h,words*4,(size_t)tw*th*4);fflush(stdout);
        assert(g->make(g->d,g->win,g->ctx));cache.dispatch.deletetex(1,&tex);avp_gl_native_unbind(g);free(packet);free(src);free(ref);free(counts);
    }
    avp_gl_world_reset(&cache);free(qc);free(ops);assert(checks&&covered);if(full)printf("R849 compass-only GPU / CPU geometry and native filtering parity: %zu pixels, %s PASS\n",checks,dummy?"tracker-only packet":"combined map packet");printf("R%s GPU automap: %zu pixel comparisons, %zu covered map pixels, PASS\n",combined?"841":glyph_mode?"839":"834",checks,covered);
}
static void fog_notice_r842(AvpGLPresent *g,unsigned ww,unsigned wh){
    enum{W=320,H=228,T=32,N=W*H};
    AvpWorldScenePacket s={0};assert(avp_world_scene_init(&s,W,H));
    s.map_width=s.map_height=8;s.maze_capacity=512;s.maze=calloc(1,512);assert(s.maze);
    s.camera_x=s.camera_y=3.5;s.forward_x=s.right_y=1;s.focal=W/2.0;s.occlusion_enabled=1;
    for(unsigned i=0;i<256;i++){s.flat_image[i]=10;s.wall_image[i]=10;}
    for(unsigned i=0;i<64;i++){s.maze[i*8+4]=1;s.maze[i*8+5]=2;}
    for(unsigned x=0;x<W;x++){assert(avp_world_scene_hit(&s,x,1.2,(x+.371)/W,0,0,0,1,2,H-3));avp_world_scene_end_column(&s,x,1.2);}
    s.image[10]=(AvpWorldImageMeta){T,T,1};
    uint32_t raw[T*T],*rgb=malloc(N*4),*ref=malloc(N*4),*oracle=malloc(N*4);assert(rgb&&ref&&oracle);
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    AvpVkLayeredFrame art={0};art.pixels[10].words=raw;art.pixels[10].width=T;art.pixels[10].height=T;art.pixels[10].encoding=1;
    AvpGLDirectCacheR792 exact={0},native={0};AvpGLWorld out={0};
    unsigned maxdiff=0;size_t checks=0;const unsigned ys[]={7,20,80,210,255};
    void (*bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(bindfb&&readpix);
    for(unsigned i=0;i<sizeof ys/sizeof ys[0];i++)for(unsigned off=0;off<2;off++){
        for(unsigned j=0;j<T*T;j++)raw[j]=0xff0000u|0x8a00u|ys[i];
        s.disable_fog=off;s.filter_mask=1u<<AVP_FILTER_GEOMETRY;s.filter_mode=AVP_TEXFILTER_BILINEAR;s.anisotropic_taps=1;
        AvpGLDirectWireR792 a={0},b={0};assert(avp_gl_direct_wire_r792(&s,art.pixels,lut,&a));
        assert(avp_gl_direct_draw_impl_r793(g,&exact,&s,&a,0,0,ww,wh,1));
        bindfb(0x8ca8,exact.fb);readpix(0,0,W,H,0x80e1,0x8367,ref);bindfb(0x8ca8,0);
        s.anisotropic_taps=16;assert(avp_gl_direct_wire_r792(&s,art.pixels,lut,&b));
        assert(avp_gl_direct_draw_impl_r793(g,&native,&s,&b,0,0,ww,wh,1));
        bindfb(0x8ca8,native.fb);readpix(0,0,W,H,0x80e1,0x8367,rgb);bindfb(0x8ca8,0);assert(!g->error());
        for(unsigned j=0;j<N;j++)for(unsigned sh=0;sh<24;sh+=8){unsigned x=(rgb[j]>>sh)&255u,y=(ref[j]>>sh)&255u,d=x>y?x-y:y-x;if(d>maxdiff)maxdiff=d;assert(d<=2);checks++;}
        avp_gl_direct_wire_free_r792(&a);avp_gl_direct_wire_free_r792(&b);
    }
    printf("R842 constant CRY fog: %zu channel comparisons, max error %u (native filtered vs exact LUT)\n",checks,maxdiff);
    unsigned char font[64*19];for(unsigned j=0;j<sizeof font;j++)font[j]=(unsigned char)(j*47u+(j/64u)*11u);
    const unsigned colors[]={0x00ff00,0xffff00,0xb860ff};size_t pixels=0;
    for(unsigned sp=0;sp<3;sp++)for(unsigned kind=1;kind<=2;kind++)for(unsigned player=1;player<=64;player+=63)for(unsigned fade=0;fade<=128;fade+=128){
        AvpGLKillNoticeR842 notice;assert(avp_gl_kill_notice_r842(&notice,font,sizeof font,kind,player,sp==0,colors[sp]));
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++)oracle[y*W+x]=fade?0:rgb[(H-1-y)*W+x]&0xffffffu;
        char label[16];snprintf(label,sizeof label,"PLAYER %u",player);const char *lines[]={kind==1?"KILLED":"KILLED BY",label};
        for(unsigned line=0;line<2;line++){
            const char *t=lines[line];int pen=(sp==0?64:70)+(192-(int)strlen(t)*13)/2;
            for(;*t;t++,pen+=13){int glyph=*t>='A'&&*t<='Z'?*t-'A':*t>='0'&&*t<='9'?27+*t-'0':-1;if(glyph<0)continue;
                for(unsigned y=0;y<19;y++)for(unsigned x=0;x<12;x++){unsigned bit=(unsigned)glyph*13+x;if(font[y*64+bit/8]&(128u>>(bit&7)))oracle[((line?87:64)+y)*W+pen+x]=colors[sp];}
            }
        }
        AvpGLWorldEffects e={0};e.life_fade=fade;e.kill_notice_r842=&notice;
        assert(avp_gl_gpu_frame_draw_r793(g,&out,native.tex[2],W,H,lut,373,253,ww,wh,3,5,0,&e));
        read_compare(g,oracle,W,H,373,253,ww,wh,3,5,NULL);avp_gl_native_unbind(g);pixels+=373*253;
    }
    puts("R842 kill notice: all species, both directions, players 1 and 64, full black/normal fade PASS");printf("R842 kill notice: %zu pixel comparisons, zero differences\n",pixels);
    free(rgb);free(ref);free(oracle);
}
static void resident_large_r828(AvpGLPresent *g,unsigned ww,unsigned wh){
    enum{W=64,H=117,T=1024};
    const int growth=getenv("AVP_TEST_RESIDENT_R830")!=NULL;
    const unsigned textures=growth?5u:3u,steps=growth?9u:3u;
    AvpWorldScenePacket s={0};assert(avp_world_scene_init(&s,W,H));
    s.map_width=s.map_height=8;s.maze_capacity=512;s.maze=calloc(1,512);assert(s.maze);
    s.camera_x=s.camera_y=3.5;s.forward_x=s.right_y=1;s.focal=W/2.0;
    s.occlusion_enabled=1;s.filter_mask=1u<<AVP_FILTER_GEOMETRY;s.filter_mode=AVP_TEXFILTER_BILINEAR;s.anisotropic_taps=16;
    for(unsigned i=0;i<256;i++){s.flat_image[i]=AVP_WORLD_SCENE_INVALID_SLOT;s.wall_image[i]=10;}
    for(unsigned i=0;i<64;i++){s.maze[i*8+4]=1;s.maze[i*8+5]=2;}
    AvpAvpGpuState *state=calloc(1,sizeof(*state));assert(state);
    for(unsigned k=0;k<textures;k++){
        AvpGpuRgbImage *im=&state->panel_tex[10+k];im->width=T;im->height=T;im->rgb=malloc((size_t)T*T*3);assert(im->rgb);
        for(unsigned i=0;i<T*T;i++){im->rgb[i*3]=i*17u+k*31u;im->rgb[i*3+1]=(i>>10)*23u+k*57u;im->rgb[i*3+2]=i*47u+k*89u;}
        s.image[10+k]=(AvpWorldImageMeta){T,T,2};
    }
    AvpVkPackedArtCache ac={0};AvpGLDirectBankR798 bank={.retain_r823=1};AvpGLDirectCacheR792 c={0},ref={0};
    uint32_t rgb[W*H],z[W*H],rr[W*H],rz[W*H];
    uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};for(unsigned k=0;k<textures;k++)used[10+k]=1;
    AvpVkLayeredFrame f={0};assert(avp_gl_direct_art_r792(&s,state,used,&f,&ac));
    for(unsigned step=0;step<steps;step++){
        unsigned slot=10+(step<textures?step:step-textures);
        for(unsigned i=0;i<256;i++)s.wall_image[i]=slot;
        s.flat_image[1]=10;s.flat_image[2]=slot;
        memset(s.columns,0,W*sizeof(*s.columns));
        for(unsigned x=0;x<W;x++){assert(avp_world_scene_hit(&s,x,.8,(x+.371)/W,0,0,0,1,2,H-3));avp_world_scene_end_column(&s,x,.8);}
        const size_t oldwords=bank.words;const uint32_t *old=bank.data,*snapshot=c.art_copy;const uint64_t prev=c.native_layer_updates,alloc=c.native_array_allocs;
        AvpGLDirectWireR792 a={0},b={0};assert(avp_gl_direct_wire_cached_r798(&s,&f,&a,&bank));
        assert(avp_gl_direct_draw_impl_r793(g,&c,&s,&a,0,0,ww,wh,1));
        if(step&&step<textures){assert(bank.data==old&&bank.words-oldwords==(size_t)T*T);assert(c.art_copy==snapshot);
            if(!growth||step<4u)assert(c.native_array_allocs==alloc&&c.native_layer_updates==prev+1);
            else if(c.native_copy_support_r830>0&&c.native_views_support_r828>0){assert(c.native_array_allocs==alloc+1&&c.native_layer_updates==prev+1);assert(c.native_copied_layers_r830==4&&c.native_copied_levels_r830==44);}
        }else if(step>=textures){assert(bank.words==oldwords&&c.native_array_allocs==alloc&&c.native_layer_updates==prev);}
        assert(c.native_count==1&&c.native_groups[0].capacity>=4);
        void (*bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(bindfb&&readpix);
        bindfb(0x8ca8,c.fb);readpix(0,0,W,H,0x80e1,0x8367,rgb);readpix(0,0,W,H,0x1902,0x1405,z);bindfb(0x8ca8,0);
        assert(avp_gl_direct_wire_r792(&s,f.pixels,f.cry_lut,&b));assert(avp_gl_direct_draw_impl_r793(g,&ref,&s,&b,0,0,ww,wh,1));
        bindfb(0x8ca8,ref.fb);readpix(0,0,W,H,0x80e1,0x8367,rr);readpix(0,0,W,H,0x1902,0x1405,rz);bindfb(0x8ca8,0);
        for(unsigned j=0;j<W*H;j++){assert((rgb[j]&0xffffffu)==(rr[j]&0xffffffu));assert(z[j]==rz[j]);}
        assert(!g->error());avp_gl_direct_wire_free_r792(&a);avp_gl_direct_wire_free_r792(&b);
        printf("R828 1024x1024 resident growth step %u: %u RGB/depth comparisons, %llu allocations, %llu converted layers, %llu CPU prefix bytes avoided\n",step,W*H,(unsigned long long)c.native_array_allocs,(unsigned long long)c.native_layer_updates,(unsigned long long)bank.prefix_copy_avoided_r828);
    }
    if(getenv("AVP_TEST_RENDERER_SWITCH_R867")){
        const uint64_t saved_id=bank.id,saved_builds=bank.builds,saved_hits=bank.hits;
        const size_t saved_words=bank.words;const uint32_t *saved_data=bank.data;
        Display *d=g->d;Window win=g->win;int screen=DefaultScreen(d);
        avp_gl_direct_cache_forget_r792(&c);avp_gl_direct_cache_forget_r792(&ref);
        avp_gl_close_r702(g);assert(avp_gl_open_r702(g,d,win,screen));
        AvpGLDirectWireR792 a={0},b={0};
        assert(avp_gl_direct_wire_cached_r798(&s,&f,&a,&bank));
        assert(bank.id==saved_id&&bank.builds==saved_builds&&bank.hits==saved_hits+1);
        assert(bank.words==saved_words&&bank.data==saved_data);
        assert(avp_gl_direct_draw_impl_r793(g,&c,&s,&a,0,0,ww,wh,1));
        assert(c.art_uploads==1&&c.art_bytes==saved_words*4u&&c.bank_id==saved_id);
        void (*bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        assert(bindfb&&readpix);bindfb(0x8ca8,c.fb);readpix(0,0,W,H,0x80e1,0x8367,rgb);readpix(0,0,W,H,0x1902,0x1405,z);bindfb(0x8ca8,0);
        assert(avp_gl_direct_wire_r792(&s,f.pixels,f.cry_lut,&b));assert(avp_gl_direct_draw_impl_r793(g,&ref,&s,&b,0,0,ww,wh,1));
        bindfb(0x8ca8,ref.fb);readpix(0,0,W,H,0x80e1,0x8367,rr);readpix(0,0,W,H,0x1902,0x1405,rz);bindfb(0x8ca8,0);
        for(unsigned j=0;j<W*H;j++){assert((rgb[j]&0xffffffu)==(rr[j]&0xffffffu));assert(z[j]==rz[j]);}
        assert(!g->error());avp_gl_direct_wire_free_r792(&a);avp_gl_direct_wire_free_r792(&b);
        printf("R867 recreated context: %zu CPU bank bytes reused, %zu fresh GPU upload bytes, %u identical RGB/depth samples\n",saved_words*4u,saved_words*4u,W*H);
        avp_gl_native_unbind(g);avp_gl_direct_cache_forget_r792(&c);avp_gl_direct_cache_forget_r792(&ref);
        avp_gl_close_r702(g);avp_vk_layered_frame_dispose(&f);avp_vk_packed_art_cache_dispose(&ac);avp_gl_direct_bank_free_r798(&bank);
        for(unsigned k=0;k<textures;k++)free(state->panel_tex[10+k].rgb);
        free(state);avp_world_scene_destroy(&s);puts("R867 renderer switch PASS");fflush(stdout);exit(0);
    }
    if(growth){
        printf("R830 array growth: %llu copied layers, %llu copied mip levels, %llu GPU copy bytes; %u color and depth comparisons\n",(unsigned long long)c.native_copied_layers_r830,(unsigned long long)c.native_copied_levels_r830,(unsigned long long)c.native_copy_bytes_r830,steps*W*H);
        puts("R830 focused array growth PASS");fflush(stdout);exit(0);
    }
    assert(bank.prefix_copy_avoided_r828==(65536u*2u+3u*T*T)*4u);
    if(c.native_views_support_r828>0){assert(c.native_mip_layer_updates_r828==3&&c.native_mip_layers_avoided_r828==9);}
    printf("R828 selective mipmaps: %llu generated layers, %llu avoided\n",(unsigned long long)c.native_mip_layer_updates_r828,(unsigned long long)c.native_mip_layers_avoided_r828);
    puts("R828 focused resident growth PASS");fflush(stdout);exit(0);
}
#endif
static void wall_bilinear_compare_r786(AvpGLPresent *g,AvpGLWorld *cache,unsigned ww,unsigned wh){
    enum{W=64,H=117};
    AvpWorldScenePacket s={0};assert(avp_world_scene_init(&s,W,H));
    s.map_width=s.map_height=8;s.maze_capacity=512;s.maze=calloc(1,512);assert(s.maze);
    s.camera_x=s.camera_y=3.5;s.forward_x=s.right_y=1;s.focal=W/2.0;
    for(unsigned i=0;i<256;i++){s.flat_image[i]=AVP_WORLD_SCENE_INVALID_SLOT;s.wall_window_pair[i]=0;s.wall_image[i]=10+((i>>3)&1u);}
    s.flat_image[1]=10;s.flat_image[2]=11;
    for(unsigned i=0;i<64;i++){s.maze[i*8+4]=1;s.maze[i*8+5]=2;}
    s.window_pair_loaded[0]=1;
    for(unsigned i=0;i<128;i++){s.window_pairs[0][i*2]=(uint8_t)-28;s.window_pairs[0][i*2+1]=36;}
    AvpAvpGpuState *state=calloc(1,sizeof(*state));assert(state);
    uint32_t *art[2];AvpWorldImageEncoding enc[2];
    const unsigned widths[2]={128,257},heights[2]={128,193};
    for(unsigned k=0;k<2;k++){
        unsigned n=widths[k]*heights[k];AvpGpuRgbImage *im=&state->panel_tex[10+k];
        im->width=widths[k];im->height=heights[k];im->rgb=malloc(n*3);assert(im->rgb);
        if(!k){im->cry16=malloc(n*2);assert(im->cry16);}
        for(unsigned i=0;i<n;i++){im->rgb[i*3]=i*17u;im->rgb[i*3+1]=i*23u;im->rgb[i*3+2]=i*47u;if(im->cry16)im->cry16[i]=0x8a00u|(i*37u&255u);}
        art[k]=malloc(n*4);assert(art[k]);assert(avp_world_scene_pack_image(im,art[k],n,&enc[k]));
        s.image[10+k]=(AvpWorldImageMeta){widths[k],heights[k],enc[k]};
    }
    uint32_t *expected=malloc(W*H*4);assert(expected);const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    unsigned pixels=0,draws=0,types=0;
#if defined(__linux__)
    AvpGLDirectCacheR792 direct_cache={0};
#endif
    AvpVkPackedArtCache live_cache={0};
    AvpGLWorld *live_gpu=calloc(1,sizeof(*live_gpu));assert(live_gpu);
    uint8_t *qconv=malloc(131072u);assert(qconv);
    for(unsigned i=0;i<131072u;i++)qconv[i]=(uint8_t)((i*73u)^(i>>8u)^(i>>16u));
    AvpHybridOverlay live_overlay={0};assert(avp_hybrid_overlay_ensure(&live_overlay,W,H));
    uint32_t live_errors=0;unsigned live_draws=0;
    for(unsigned phase=0;phase<12;phase++){
        s.camera_x=3.5+.013*phase;s.camera_y=3.5-.017*phase;
        double angle=.137*phase;s.forward_x=cos(angle);s.forward_y=sin(angle);s.right_x=-s.forward_y;s.right_y=s.forward_x;
        s.flat_rotation[1]=phase&3;s.flat_rotation[2]=(phase+1)&3;
        s.draw_distance_mode=phase%5;s.fog_distance_mode=phase%4;s.disable_fog=phase%3==2;
        s.occlusion_enabled=(phase>=4);
        memset(s.columns,0,W*sizeof(*s.columns));
        for(unsigned x=0;x<W;x++){
            unsigned type=x%16,code=(type<<3)|((x/16&1)?128:0);double tc=(x/16&2)?.7139:.2871;
            if(phase&1)assert(avp_world_scene_hit(&s,x,.5,.3171,(3u<<3)|1u,0,0,0,3,H-4));
            assert(avp_world_scene_hit(&s,x,phase>=8?.5:((phase&2)?.36:.85),tc,code,10,0,1,2,H-3));
            avp_world_scene_end_column(&s,x,phase>=8?.5:((phase&2)?.36:.85));
        }
        s.filter_mode=0;s.filter_mask=0;s.anisotropic_taps=0;
        AvpVkWallLayers nearest={0};assert(avp_vk_wall_layers_build(&s,&nearest));
        s.filter_mode=AVP_TEXFILTER_BILINEAR;s.filter_mask=1u<<AVP_FILTER_GEOMETRY;
        AvpGLFlatBilinearR785 base={0},world={0};assert(avp_gl_flat_bilinear_build_r785(&s,&base));
        assert(avp_gl_world_bilinear_build_r786(&s,state,&world));assert(world.count==W*H&&world.source_slots==2);
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
            size_t i=y*W+x;AvpGLBilinearR785 r=base.records[i];expected[i]=0;
            if(r.material!=AVP_GL_BILINEAR_VOID_R785){unsigned k=(r.material>>9)-10;
                assert(k<2&&avp_world_gpu_opaque_bilinear(art[k],widths[k],heights[k],enc[k],lut,r.x&65535,r.x>>16,r.y&65535,r.y>>16,r.weights&2047,r.weights>>11,(int)(r.material&511)-255,&expected[i]));}
            float best=INFINITY;
            for(unsigned j=nearest.column_start[x];j<nearest.column_start[x+1];j++){
                const AvpVkWallLayerSpan *sp=&nearest.spans[j];if(y<sp->top||y>=sp->bottom)continue;
                unsigned type=(sp->wall_code>>3)&15,k=sp->source_slot-10;types|=1u<<type;
                /* Distances come from the original double hits, never float span depth. */
                int portal=(sp->wall_code&7u)==1u;
                double dist=portal?.5:(phase>=8?.5:((phase&2)?.36:.85)),tc=portal?.3171:((x/16&2)?.7139:.2871);
                if(s.occlusion_enabled&&(float)dist>best)continue;
                best=(float)dist;
                int wh=avp_gpu_maze2_project_wall_height(dist,H),top,bottom;
                assert(avp_gpu_maze2_centered_wall_bounds(H,wh,&top,&bottom));wh=bottom-top;
                int shift=0;
                int mt=avp_gpu_maze2_host_edge_y(top,wh,-28),mb=avp_gpu_maze2_host_edge_y(top,wh,36);
                if(type==7)shift=10;
                else if(type==8)shift=(int)y<avp_gpu_maze2_host_edge_y(top,wh,-10)?10:-10;
                else if((type==9||type==10)&&(int)y>=mt&&(int)y<mb)shift=10;
                else if(type==11&&(int)y>=mt&&(int)y<mb)shift=(int)y<avp_gpu_maze2_host_edge_y(top,wh,2)?10:-10;
                double f=tc*widths[k],rem=f-floor(f);if(sp->wall_code&128)rem=1-rem;
                double u=((double)sp->source_x+rem)/widths[k],v=((double)((int)y-top)+.5)/wh+shift/128.0;
                u=fmax(0,fmin(1,u));v=fmax(0,fmin(1,v));
                unsigned a;expected[i]=avp_filter_sample_prepared(&state->panel_tex[10+k],NULL,u,v,(AvpFilterPlan){0,1,1,0,0},0,sp->cry_shade,lut,&a);assert(a==255);
                assert(avp_gl_bilinear_record_r785(&r,10+k,widths[k],heights[k],u,v,0,sp->cry_shade));pixels++;
            }
            assert(!memcmp(&r,&world.records[i],sizeof(r)));
        }
#if defined(__linux__)
        {AvpVkWallPixelSource sources[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
        for(unsigned k=0;k<2;k++)sources[10+k]=(AvpVkWallPixelSource){art[k],widths[k],heights[k],enc[k]};
        AvpGLDirectWireR792 direct={0};assert(avp_gl_direct_wire_r792(&s,sources,lut,&direct));
        assert(!avp_gl_direct_wire_r792(&s,sources,lut,&direct));
        const uint32_t *world_bank=direct.world_art;const size_t bank_words=direct.count-direct.scene_words;
        assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));
        uint32_t *rb=malloc(W*H*4);assert(rb);
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");assert(readpix);
        readpix(0,0,W,H,0x80e1,0x8367,rb);assert(!g->error());unsigned bad=0;
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
            uint32_t a=rb[(H-1-y)*W+x]&0xffffffu,e=expected[y*W+x];if(a!=e){if(bad<10){AvpGLBilinearR785 r=world.records[y*W+x],f=base.records[y*W+x];fprintf(stderr,"R792 phase %u (%u,%u) %06x != %06x record %08x %08x %08x %08x isflat %d\n",phase,x,y,a,e,r.x,r.y,r.weights,r.material,!memcmp(&r,&f,sizeof(r)));}bad++;}}
        printf("R792 phase %u: %zu spans, %zu scene bytes, %u pixel differences / %u\n",phase,direct.span_count,direct.scene_words*4,bad,W*H);
        assert(!bad);free(rb);avp_gl_native_unbind(g);
        /* R793: direct GPU FBO -> shared post effects, without RGB upload.
         * Use asymmetric scaling/bars so source orientation and integer
         * nearest mapping are checked as well as all scanline styles. */
        const unsigned dw=ww-17,dh=wh-19,ox=5,oy=7;
        AvpGLWorldEffects de={0};de.scan=(AvpPcScanlines){1,phase,2,3,55,1};
        de.vignette=30+phase*5;de.crosshair_x=dw/2;de.crosshair_y=dh/2;de.crosshair_unit=1+phase%3;
        if(phase%3){de.clut=(AvpDamagePresentationBlend){0x2711,0x7121,phase*19};de.qconv=qconv;de.qconv_size=131072;}
        uint32_t *effect_ref=malloc(W*H*4);assert(effect_ref);memcpy(effect_ref,expected,W*H*4);
        avp_gl_world_clut_reference(effect_ref,W*H,de.clut,qconv,131072,lut);
        uint64_t bytes=live_gpu->complete_upload_bytes,draws_before=live_gpu->gpu_frame_draws;
        if(phase==4){AvpGLWorldEffects invalid=de;invalid.qconv_size=131071;assert(!avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&invalid));}
        /* R806: two independent native fades, after CLUT and before host effects. */
        de.life_fade=phase==11?128u:phase*11u;
        de.vent_fade=phase==10?128u:phase*7u;
        for(unsigned i=0;i<W*H;i++)for(unsigned pass=0;pass<2;pass++){
            unsigned f=pass?de.vent_fade:de.life_fade,c=effect_ref[i];
            effect_ref[i]=((((c>>16)&255u)*(128u-f)/128u)<<16)|((((c>>8)&255u)*(128u-f)/128u)<<8)|((c&255u)*(128u-f)/128u);
        }
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&de));
        read_compare(g,effect_ref,W,H,dw,dh,ww,wh,ox,oy,&de);
        if(phase==0){
            /* Overlay-only RGB upload must preserve ALL non-panel backbuffer pixels. */
            uint32_t *pre=malloc((size_t)ww*wh*4u),*post=malloc((size_t)ww*wh*4u);assert(pre&&post);
            uint32_t panel[17*13];for(unsigned i=0;i<17*13;i++)panel[i]=i&1?0xffffffu:0u;
            readpix(0,0,ww,wh,0x80e1,0x8367,pre);assert(!g->error());
            assert(avp_gl_world_draw_r783(g,live_gpu,NULL,NULL,panel,17,13,17,13,ww,wh,3,5,0,NULL,0,0,0,1,0,NULL));
            readpix(0,0,ww,wh,0x80e1,0x8367,post);assert(!g->error());
            for(unsigned y=0;y<wh;y++)for(unsigned x=0;x<ww;x++){
                unsigned i=(wh-1-y)*ww+x;uint32_t want=(x>=3&&x<20&&y>=5&&y<18)?panel[(y-5)*17+x-3]:pre[i];
                assert((post[i]&0xffffffu)==(want&0xffffffu));
            }
            free(pre);free(post);bytes+=sizeof panel;
            puts("R806: compact opaque overlay preserves all other backbuffer pixels");
        }
        de.life_fade=de.vent_fade=0;avp_gl_native_unbind(g);
        assert(live_gpu->complete_upload_bytes==bytes&&live_gpu->gpu_frame_draws==draws_before+1);
        /* Alternate external and CPU source on same cache, ensuring no
         * contamination of cached foreground or damage LUT ownership. */
        assert(avp_gl_complete_draw_r783(g,live_gpu,expected,W,H,dw,dh,ww,wh,ox,oy,0,NULL));
        read_compare(g,expected,W,H,dw,dh,ww,wh,ox,oy,NULL);avp_gl_native_unbind(g);
        free(effect_ref);
        /* Native AAF columns: independent scalar depth and transparency oracle.
         * Deliberately overlap in painter order (not actor-depth order), and
         * include portal ties, solid-column rejection, clipped sprite rows,
         * zero CRY holes and opaque black. */
        AvpGLActorCommandsR793 acmd={.scene=&s};
        uint32_t *actor_ref=malloc(W*H*4);assert(actor_ref);memcpy(actor_ref,expected,W*H*4);
        static const double depths[]={.73,.5,.35,.15,.41};
        for(unsigned a=0;a<5;a++){
            int x0=2+a*3,x1=W-3-a*2,y0=3+a*2,y1=H-4-a*3,top=-20+(int)a;
            double origin=H*.5+a*.375,scale=2.3+a*.237;
            unsigned char cry[112];for(unsigned j=0;j<56;j++){unsigned c=j%7==0?0:j%9==0?0x8000:0x4a00u+(j*23+a*19)%256;cry[j*2]=c>>8;cry[j*2+1]=c;}
            assert(avp_gl_actor_emit_r793(&acmd,x0,x1,y0,y1,top,56,cry,origin,scale,depths[a]));
            for(int x=x0;x<x1;x++)if(depths[a]<s.columns[x].wall_depth)for(int y=y0;y<y1;y++){
                int row=(int)floor(((double)y+0.5-origin)/scale)-top;if(row<0||row>=56)continue;
                unsigned c=((unsigned)cry[row*2]<<8)|cry[row*2+1];if(!c)continue;
                int blocked=0;if(s.occlusion_enabled)for(unsigned j=nearest.column_start[x];j<nearest.column_start[x+1];j++){
                    const AvpVkWallLayerSpan *sp=&nearest.spans[j];if(y>=(int)sp->top&&y<(int)sp->bottom&&(float)depths[a]>=sp->distance){blocked=1;break;}}
                if(!blocked)actor_ref[y*W+x]=lut[c];
            }
        }
        {uint32_t *actor_owned=acmd.art;size_t actor_words=acmd.words;
        assert(acmd.count&&avp_gl_direct_attach_actors_r793(&direct,&acmd));
        assert(direct.actor_art==actor_owned&&direct.actor_words==actor_words&&!acmd.art&&!acmd.count&&!acmd.words);}
        assert(!avp_gl_direct_attach_actors_r793(&direct,&acmd));
        assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));
        read_compare(g,actor_ref,W,H,W,H,ww,wh,0,wh-H,NULL);avp_gl_native_unbind(g);
        printf("R793 actors phase %u: %zu spans, %zu source texels; %u exact composed pixels\n",phase,direct.sprite_count,direct.actor_words,W*H);
        /* R794: native indexed USE and OVER objects share the compact
         * scene stream; inverse point mapping independent of GPU shader. */
        unsigned cw=phase%2?W-11u:W,left=(W-cw)/2;
        AvpGLFpCommandsR794 fp={.width=W,.height=H,.cw=cw,.left=left};
        uint8_t palette[208][3],picture[201*97];
        for(unsigned i=0;i<208;i++){palette[i][0]=i*57u;palette[i][1]=i*31u;palette[i][2]=i*13u;}
        memset(palette[1],0,3); /* opaque black index must not discard */
        assert(!avp_gl_fp_emit_r794(&fp,picture,0,201,97,palette,16,-12,100,1));
        for(unsigned a=0;a<3;a++){
            int sw=201-(int)a*2,sh=97-(int)a*3,nx=(int)a*80-39,ny=83+(int)a*37;
            int four=a<2;size_t stride=four?(sw+1)/2:sw,n=stride*sh;
            for(size_t j=0;j<n;j++)picture[j]=(uint8_t)(j*31+a*19+phase*3);
            assert(avp_gl_fp_emit_r794(&fp,picture,n,sw,sh,palette,four?16:208,nx,ny,four));
            for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                int sx=(int)floor(((double)x-left)*320/cw)-nx,sy=y*228/H-ny;
                if(sx<0||sx>=sw||sy<0||sy>=sh)continue;
                unsigned ix=four?(picture[sy*stride+sx/2]>>((sx&1)?0:4))&15:picture[sy*stride+sx];
                if(ix&&ix<(four?16u:208u))actor_ref[y*W+x]=((uint32_t)palette[ix][0]<<16)|((uint32_t)palette[ix][1]<<8)|palette[ix][2];
            }
        }
        uint32_t *fp_owned=fp.art;size_t fp_words=fp.words;
        assert(fp.count==3&&avp_gl_direct_attach_fp_r794(&direct,&fp));
        assert(direct.fp_art==fp_owned&&direct.fp_words==fp_words&&!fp.art&&!fp.words&&!fp.count);
        assert(!avp_gl_direct_attach_fp_r794(&direct,&fp));
        assert(direct.world_art==world_bank&&direct.count-direct.scene_words==bank_words);
        assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));
        read_compare(g,actor_ref,W,H,W,H,ww,wh,0,wh-H,NULL);avp_gl_native_unbind(g);
        /* R795: repeat with identical foreground sources; independent banks
         * must not reupload, even though scene commands are streamed. */
        uint64_t sb=direct_cache.scene_bytes,su=direct_cache.scene_uploads,sr=direct_cache.scene_reuses,sa=direct_cache.scene_bytes_avoided;
        uint64_t ab=direct_cache.foreground_bytes[0],fb=direct_cache.foreground_bytes[1],
            ar=direct_cache.foreground_reuses[0],fr=direct_cache.foreground_reuses[1];
        assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));
        read_compare(g,actor_ref,W,H,W,H,ww,wh,0,wh-H,NULL);avp_gl_native_unbind(g);
        assert(ab==direct_cache.foreground_bytes[0]&&fb==direct_cache.foreground_bytes[1]);
        assert(ar+1==direct_cache.foreground_reuses[0]&&fr+1==direct_cache.foreground_reuses[1]);
        assert(direct_cache.scene_bytes==sb&&direct_cache.scene_uploads==su&&direct_cache.scene_reuses==sr+1&&direct_cache.scene_bytes_avoided==sa+direct.scene_words*4);
        if(phase==0){
            uint32_t *cmd=direct.words+direct.fp_start;uint32_t save=cmd[8];cmd[8]=(uint32_t)direct.fp_words;
            assert(!avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));cmd[8]=save;
            const uint64_t actor_bytes=direct_cache.foreground_bytes[0],weapon_bytes=direct_cache.foreground_bytes[1];
            direct.fp_art[cmd[9]+1]^=0xabcdefu;
            assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));avp_gl_native_unbind(g);
            assert(direct_cache.foreground_bytes[0]==actor_bytes&&direct_cache.foreground_bytes[1]==weapon_bytes+direct.fp_words*4);
            direct.fp_art[cmd[9]+1]^=0xabcdefu;
            assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));
            read_compare(g,actor_ref,W,H,W,H,ww,wh,0,wh-H,NULL);avp_gl_native_unbind(g);
            assert(direct_cache.foreground_bytes[0]==actor_bytes&&direct_cache.foreground_bytes[1]==weapon_bytes+direct.fp_words*4);
            assert(direct_cache.weapon_bank_hits_r842>=1);
            const uint64_t hits=direct_cache.weapon_bank_hits_r842,bytes=direct_cache.foreground_bytes[1];
            for(unsigned n=0;n<12;n++){
                direct.fp_art[cmd[9]+1]^=0xabcdefu;
                assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));
                if(n&1u)read_compare(g,actor_ref,W,H,W,H,ww,wh,0,wh-H,NULL);
                avp_gl_native_unbind(g);
            }
            assert(direct_cache.weapon_bank_hits_r842==hits+12&&direct_cache.foreground_bytes[1]==bytes);
            puts("R842 alternate weapon banks: 12 switches, zero repeat uploads, original image comparisons PASS");
            if(getenv("AVP_TEST_WEAPON_R842")){fflush(stdout);exit(0);}
        }
        printf("R795 foreground phase %u: actor %zu words, weapon %zu words; repeated draw no source upload\n",phase,direct.actor_words,direct.fp_words);
        /* Destination-dependent HUD ink after damage, with opaque override,
         * multi-ink order, fixed hue, centered HUD, and texture cache reuse. */
        uint32_t *ops=calloc(320u*228u*4u,4),*href=malloc(W*H*4);assert(ops&&href);
        for(unsigned i=0;i<320u*228u;i++){
            unsigned n=(i*19u+phase)%7u;
            ops[i*4]=n<<24;if((i+phase)%11u==0)ops[i*4]|=0x80000000u|((i*0x12347u)&0xffffffu);
            for(unsigned j=0;j<n;j++)ops[i*4+1+j/2]|=((i*573u+j*1571u+phase*31u)&65535u)<<((j&1u)*16u);
        }
        AvpGLWorldEffects he=de;he.hud_ops=ops;he.hud_word_count=320u*228u*4u;he.hud_left=left;he.hud_width=cw;he.hud_fixed=phase&1u;
        he.qconv=qconv;he.qconv_size=131072u;
        for(unsigned repeat=0;repeat<3;repeat++){
            if(repeat==2){for(unsigned x=0;x<320u;x++)ops[4u*(100u*320u+x)]=0x80000000u|0x123456u;}
            memcpy(href,actor_ref,W*H*4);avp_gl_world_clut_reference(href,W*H,he.clut,qconv,131072,lut);
            for(unsigned y=0;y<H;y++)for(unsigned x=left;x<left+cw;x++){
                const uint32_t *v=ops+4u*((y*228u/H)*320u+(x-left)*320u/cw);uint32_t *c=href+y*W+x;
                if(v[0]&0x80000000u)*c=v[0]&0xffffffu;
                for(unsigned j=0;j<((v[0]>>24)&7u);j++){
                    uint16_t ink=(uint16_t)(v[1+j/2]>>((j&1u)*16u));
                    *c=he.hud_fixed?avp_jaguar_rmw_fixed_hue_xrgb8888(*c,ink,qconv,131072u):avp_jaguar_rmw_xrgb8888(*c,ink,qconv,131072u);
                }
            }
            uint64_t prev=live_gpu->hud_upload_bytes,reuses=live_gpu->hud_reuses;
            if(repeat==0){AvpGLWorldEffects invalid=he;invalid.hud_word_count--;assert(!avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&invalid));}
            assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&he));
            read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&he);avp_gl_native_unbind(g);
            if(repeat==1)assert(prev==live_gpu->hud_upload_bytes&&reuses+1==live_gpu->hud_reuses);
            if(repeat==2)assert(live_gpu->hud_upload_bytes-prev==320u*16u);
        }
        /* R799: independent Software native-ink filtering reference.
         * Test pure ink, opaque override, override followed by ink, empty
         * coverage, same-color opaque skip, and centered crop boundaries. */
        const size_t native_n=320u*228u;
        uint32_t *before=malloc(native_n*4u),*after=malloc(native_n*4u),*crop=malloc(cw*H*4u);
        AvpHudRmwOps *replay=calloc(native_n,sizeof(*replay));assert(before&&after&&crop&&replay);
        HudTestR799 ht={qconv,he.hud_fixed};he.hud_filter=1;
        memcpy(href,actor_ref,W*H*4);avp_gl_world_clut_reference(href,W*H,he.clut,qconv,131072,lut);
        for(unsigned y=0;y<H;y++)memcpy(crop+y*cw,href+y*W+left,cw*4u);
        for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){
            size_t i=y*320u+x;uint32_t *v=ops+4*i;
            before[i]=crop[((2u*y+1u)*H/456u)*cw+(2u*x+1u)*cw/640u];
            if((i+phase)%5u==0){memset(v,0,16);}
            if((i+phase)%13u==0){memset(v,0,16);v[0]=0x80000000u|before[i];}
            uint32_t c=(v[0]&0x80000000u)?v[0]&0xffffffu:before[i];
            for(unsigned j=0;j<((v[0]>>24u)&7u);j++){
                uint16_t ink=(uint16_t)(v[1+j/2]>>((j&1u)*16u));
                avp_gpu_hud_replay_record(replay,i,ink);c=hud_test_ink_r799(&ht,c,ink);
            }
            after[i]=c;
        }
        avp_filter_hud_replay(crop,cw,H,before,after,replay,hud_test_ink_r799,&ht,NULL,0);
        for(unsigned y=0;y<H;y++)memcpy(href+y*W+left,crop+y*cw,cw*4u);
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&he));
        read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&he);avp_gl_native_unbind(g);
        printf("R799 filtered HUD phase %u: %u source pixels, %u output pixels match Software ink replay\n",phase,W*H,dw*dh);
        /* R821: a CPU-composited HUD crop must replace only the centered
         * region after CLUT, preserving the GPU scenery at both sides and
         * applying the same final host effects. No double CLUT on the crop. */
        AvpGLWorldEffects hc=de;hc.hud_compat_rgb=crop;hc.hud_left=left;hc.hud_width=cw;
        AvpGLWorldEffects invalid_crop=hc;invalid_crop.hud_width=W+1;
        assert(!avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&invalid_crop));
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&hc));
        read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&hc);avp_gl_native_unbind(g);
        printf("R821 HUD compatibility phase %u: %u output pixels match Software-composited crop\n",phase,dw*dh);
        /* R824: exact ordered coverage applied after the native HUD. */
        const unsigned tx=cw/12,ty=H/2,tw=cw/3,th=H/3;
        uint32_t *tracker=calloc((size_t)tw*th,4u);assert(tracker);
        he.tracker_ops=tracker;he.tracker_x=tx;he.tracker_y=ty;he.tracker_w=tw;he.tracker_h=th;he.tracker_ink=0x22ccu;
        uint32_t *tracker_row=malloc(tw*4u);assert(tracker_row);memcpy(tracker_row,href+ty*W+left+tx,tw*4u);
        for(unsigned yy=0;yy<th;yy++)for(unsigned xx=0;xx<tw;xx++){
            unsigned seed=yy*tw+xx;uint32_t tape=0;
            for(unsigned j=0;j<seed%11u;j++)tape|=(1u+(seed+j*3u)%4u)<<(3u*j);
            tracker[seed]=tape;uint32_t *c=href+(ty+yy)*W+left+tx+xx;
            for(;tape;tape>>=3u){unsigned a=tape&7u,b=4u-a;uint32_t full=hud_test_ink_r799(&ht,*c,(uint16_t)he.tracker_ink);
                *c=(((((*c>>16)&255u)*b+((full>>16)&255u)*a+2u)/4u)<<16)|(((((*c>>8)&255u)*b+((full>>8)&255u)*a+2u)/4u)<<8)|(((*c&255u)*b+(full&255u)*a+2u)/4u);}
        }
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&he));
        read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&he);avp_gl_native_unbind(g);
        printf("R824 tracker phase %u: %u output pixels match ordered coverage ink, no HUD crop readback\n",phase,dw*dh);
        uint64_t tracker_bytes=live_gpu->tracker_bytes_r826,tracker_reuses=live_gpu->tracker_reuses_r826;
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&he));
        read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&he);avp_gl_native_unbind(g);
        assert(live_gpu->tracker_bytes_r826==tracker_bytes&&live_gpu->tracker_reuses_r826==tracker_reuses+1);
        memset(tracker,0,tw*4u);memcpy(href+ty*W+left+tx,tracker_row,tw*4u);
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&he));
        read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&he);avp_gl_native_unbind(g);
        assert(live_gpu->tracker_bytes_r826==tracker_bytes+tw*4u);
        printf("R826 tracker phase %u: identical coverage zero bytes, changed row %u bytes, parity PASS\n",phase,tw*4u);
        free(tracker_row);free(tracker);he.tracker_ops=NULL;
        /* R827 scope uses exact double coverage, including ties-to-even. */
        uint32_t *scope=calloc((size_t)tw*th*2u,4u);assert(scope);
        for(unsigned yy=0;yy<H;yy++)memcpy(href+yy*W+left,crop+yy*cw,cw*4u);
        he.tracker_ops=scope;he.tracker_w=2u*tw;he.tracker_ink=0x10000u|0x22ccu;
        for(unsigned yy=0;yy<th;yy++)for(unsigned xx=0;xx<tw;xx++){
            unsigned i=yy*tw+xx;double a=i%7u==0?0.5:i%7u==1?1.0:i%7u==2?0.0:(double)(i%997u)/997.0;
            uint64_t bits;memcpy(&bits,&a,sizeof bits);scope[2u*i]=(uint32_t)bits;scope[2u*i+1u]=(uint32_t)(bits>>32u);
            uint32_t *c=href+(ty+yy)*W+left+tx+xx,full=hud_test_ink_r799(&ht,*c,(uint16_t)he.tracker_ink);
            if(a>0.0)*c=a>=1.0?full:((uint32_t)lrint(((*c>>16)&255u)*(1.0-a)+((full>>16)&255u)*a)<<16)|((uint32_t)lrint(((*c>>8)&255u)*(1.0-a)+((full>>8)&255u)*a)<<8)|(uint32_t)lrint((*c&255u)*(1.0-a)+(full&255u)*a);
        }
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&he));
        read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&he);avp_gl_native_unbind(g);
        printf("R827 Predator AWA phase %u: %u output pixels match double coverage ink\n",phase,dw*dh);
        free(scope);he.tracker_ops=NULL;
        free(before);free(after);free(crop);free(replay);
        /* A subsequent non-HUD direct draw must not inherit HUD data. */
        memcpy(href,actor_ref,W*H*4);avp_gl_world_clut_reference(href,W*H,de.clut,qconv,131072,lut);
        assert(avp_gl_gpu_frame_draw_r793(g,live_gpu,direct_cache.tex[2],W,H,lut,dw,dh,ww,wh,ox,oy,0,&de));
        read_compare(g,href,W,H,dw,dh,ww,wh,ox,oy,&de);avp_gl_native_unbind(g);
        printf("R794 phase %u: three native FP objects, exact %u weapon pixels; three HUD readbacks and no-HUD transition PASS\n",phase,W*H);
        free(ops);free(href);avp_gl_fp_free_r794(&fp);
        free(actor_ref);avp_gl_actor_commands_free_r793(&acmd);avp_gl_direct_wire_free_r792(&direct);
        assert(avp_gl_direct_wire_r792(&s,sources,lut,&direct));
        acmd.scene=&s;actor_ref=malloc(W*H*4);assert(actor_ref);memcpy(actor_ref,expected,W*H*4);
        uint8_t rgb[13*17*3],alpha[13*17];uint16_t cry_image[13*17];
        for(unsigned a=0;a<5;a++){
            for(unsigned j=0;j<13*17;j++){
                rgb[j*3]=(uint8_t)(j*37+a*13);rgb[j*3+1]=(uint8_t)(j*53+a*29);rgb[j*3+2]=(uint8_t)(j*7+a*47);
                alpha[j]=(uint8_t)(j%7==0?0:j%5==0?255:(j*13+a*31)%256);cry_image[j]=(uint16_t)(0x4a00+(j*29+a*31)%256);
            }
            AvpGpuRgbImage im={13,17,rgb,a==1||a==4?cry_image:NULL,a==0?NULL:alpha};
            int x0=2+a*3,x1=W-3-a*2,y0=3+a*2,y1=H-4-a*3,left=-7,right=6,top=-9,bottom=8;
            double cx=W*.5+a*.33,oy=H*.5-a*.29,sx=2.37+a*.21,sy=2.71+a*.17;
            const int bilinear=a!=2,mirror=a%2;
            AvpFilterImage mip={0};AvpGpuRgbImage view=im;AvpFilterPlan plan={0,1,(unsigned)bilinear,0,0};
            uint8_t mip_rgb[13*17*3],mip_alpha[13*17];
            if(a==2){
                /* A deliberately minified mip, in both QCONV CRY and RGB forms.
                 * Compare the actual GPU sampling against the original chain. */
                assert(avp_filter_image_build(&mip,&im,phase%2?qconv:NULL,phase%2?131072u:0u));
                plan.level=2;const AvpFilterMip *m=&mip.mip[plan.level];assert(mip.levels>plan.level);
                view.width=(int)m->width;view.height=(int)m->height;view.rgb=mip_rgb;view.alpha=mip_alpha;view.cry16=m->cry;
                for(size_t i=0;i<(size_t)m->width*m->height;i++){
                    unsigned al=m->rgba[i*4+3];mip_alpha[i]=(uint8_t)al;
                    for(unsigned c=0;c<3;c++)mip_rgb[3*i+c]=(uint8_t)(al?(unsigned)m->rgba[4*i+c]*255u/al:0u);
                }
            }
            assert(avp_gl_actor_image_r797(&acmd,x0,x1,y0,y1,&view,left,right,top,bottom,cx,oy,sx,sy,depths[a],mirror,bilinear));
            for(int x=x0;x<x1;x++)if(depths[a]<s.columns[x].wall_depth)for(int y=y0;y<y1;y++){
                int blocked=0;if(s.occlusion_enabled)for(unsigned j=nearest.column_start[x];j<nearest.column_start[x+1];j++){
                    const AvpVkWallLayerSpan *sp=&nearest.spans[j];if(y>=(int)sp->top&&y<(int)sp->bottom&&(float)depths[a]>=sp->distance){blocked=1;break;}}
                if(blocked)continue;
                double u=(((double)x+.5-cx)/sx-left)/(right-left),v=(((double)y+.5-oy)/sy-top)/(bottom-top);if(mirror)u=1.-u;
                unsigned al;uint32_t c=avp_filter_sample_prepared(&im,plan.level?&mip:NULL,u,v,plan,0,0,lut,&al);
                actor_ref[y*W+x]=avp_gpu_hires_alpha_blend(actor_ref[y*W+x],c,al);
            }
            avp_filter_image_destroy(&mip);
        }
        {uint32_t *actor_owned=acmd.art;size_t actor_words=acmd.words;
        assert(acmd.count&&avp_gl_direct_attach_actors_r793(&direct,&acmd));
        assert(direct.actor_art==actor_owned&&direct.actor_words==actor_words&&!acmd.art&&!acmd.count&&!acmd.words);}
        uint64_t copies=direct_cache.actor_gpu_copy_bytes;
        for(unsigned repeat=0;repeat<2;repeat++){
            uint64_t prev=direct_cache.foreground_bytes[0];
            assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&direct,0,0,W,H));
            read_compare(g,actor_ref,W,H,W,H,ww,wh,0,wh-H,NULL);avp_gl_native_unbind(g);
            if(repeat)assert(prev==direct_cache.foreground_bytes[0]);
        }
        assert(direct_cache.actor_gpu_copy_bytes>copies);
        printf("R800 filtered actors phase %u: %u exact pixels across two draws, RGB/CRY, mip source, alpha, mirror, depth, persistent art and ownership transfer PASS\n",phase,2*W*H);
        free(actor_ref);avp_gl_actor_commands_free_r793(&acmd);avp_gl_direct_wire_free_r792(&direct);
        unsigned ashift=enc[0]==1?16:24;uint32_t save=art[0][0];art[0][0]=(save&~(255u<<ashift))|(127u<<ashift);
        assert(!avp_gl_direct_wire_r792(&s,sources,lut,&direct)&&!direct.words);art[0][0]=save;}
#endif
        bilinear_draw_test_r785(g,cache,world.records,expected,W,H,ww,wh,art[0],widths[0],heights[0],enc[0],10,art[1],widths[1],heights[1],enc[1],11);draws++;
        /* R787: normal production frame builder, geometry upload, material
         * scissor, overlay and effects, rather than direct test GL bindings. */
        AvpVkLayeredFrame live={0};assert(avp_gl_filtered_frame_build_r787(&s,state,&live,&live_cache));
        assert(avp_gl_filtered_frame_ready_r787(&live));
        assert(!avp_vk_layered_frame_ready_for_present(&live));
        assert(!avp_vk_layered_frame_build(&s,state,&live));
        assert(!memcmp(live.filtered_records,world.records,sizeof(*world.records)*W*H));
        assert(avp_gl_filtered_frame_matches_world_r787(&live,expected,W,W,H,&live_errors)&&!live_errors);
        expected[0]^=1;assert(!avp_gl_filtered_frame_matches_world_r787(&live,expected,W,W,H,&live_errors)&&live_errors==1);expected[0]^=1;
        memcpy(live_overlay.world,expected,W*H*4);
        AvpGLWorldEffects effects={0};effects.vignette=phase*7;effects.crosshair_unit=1;effects.crosshair_x=61;effects.crosshair_y=57;
        effects.scan=(AvpPcScanlines){1,phase%12,3,5,48,phase};
        if(phase&1){
            effects.clut=(AvpDamagePresentationBlend){0,0x7121,256};effects.qconv=qconv;effects.qconv_size=131072;
            avp_gl_world_clut_reference(live_overlay.world,W*H,effects.clut,qconv,131072,live.cry_lut);
        }
        for(unsigned i=0;i<W*H;i++)expected[i]=i%17==phase?0xf04015u:live_overlay.world[i];
        assert(avp_hybrid_overlay_finish(&live_overlay,expected,W,75));
        for(unsigned pass=0;pass<2;pass++){
            unsigned dw=pass?131:W,dh=pass?179:H;
            if(phase==0){
                r787_image_real=g->image;r787_subimage_real=g->subimage;
                if(pass)g->subimage=r787_subimage_fail;else g->image=r787_image_fail;
                assert(!avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,dw,dh,ww,wh,17,21,0,&effects,99u));
                g->image=r787_image_real;g->subimage=r787_subimage_real;
                assert(!live_gpu->filtered_geometry&&!live_gpu->geometry_valid&&!live_gpu->w&&!live_gpu->h);
                assert(avp_gl_complete_draw_r783(g,live_gpu,expected,W,H,dw,dh,ww,wh,17,21,0,&(AvpGLWorldEffects){.scan=effects.scan,.vignette=effects.vignette,.crosshair_x=effects.crosshair_x,.crosshair_y=effects.crosshair_y,.crosshair_unit=effects.crosshair_unit}));
                read_compare(g,expected,W,H,dw,dh,ww,wh,17,21,&effects);avp_gl_native_unbind(g);live_draws++;
            }
            assert(avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,dw,dh,ww,wh,17,21,0,&effects,99u));
            assert(live_gpu->filtered_geometry&&!live_gpu->geometry_valid&&!live_gpu->geometry_tape_serial);
            read_compare(g,expected,W,H,dw,dh,ww,wh,17,21,&effects);avp_gl_native_unbind(g);live_draws++;
        }
        /* R788: immutable filtered tape, exact raw world snapshot, retained
         * GPU storage and pre-raster restore. Preserve the tinted foreground
         * fixture separately from the untinted world reference. */
        uint32_t *raw=malloc(W*H*4),*restored=malloc(W*H*4);assert(raw&&restored);
        for(unsigned i=0;i<W*H;i++){
            const AvpGLBilinearR785 r=live.filtered_records[i];raw[i]=0;
            if(r.material!=AVP_GL_BILINEAR_VOID_R785){
                unsigned k=(r.material>>9)-10;
                assert(avp_world_gpu_opaque_bilinear(art[k],widths[k],heights[k],enc[k],lut,r.x&65535u,r.x>>16u,r.y&65535u,r.y>>16u,r.weights&2047u,r.weights>>11u,(int)(r.material&511u)-255,&raw[i]));
            }
        }
        int reuse=-1;
        assert(avp_gl_filtered_frame_cached_matches_r788(&live,raw,W,W,H,&live_errors,&reuse)&&!reuse&&!live_errors);
        assert(avp_gl_filtered_frame_cached_matches_r788(&live,raw,W,W,H,&live_errors,&reuse)&&reuse&&!live_errors);
        assert(!avp_vk_layered_frame_cached_world_matches(&live,raw,W,W,H,&live_errors,&reuse));
        raw[0]^=1;assert(!avp_gl_filtered_frame_cached_matches_r788(&live,raw,W,W,H,&live_errors,&reuse)&&!reuse&&live_errors==1&&!live.verified_world);raw[0]^=1;
        assert(avp_gl_filtered_frame_cached_matches_r788(&live,raw,W,W,H,&live_errors,&reuse)&&!reuse);
        AvpWorldScenePacket b={0};assert(avp_world_scene_init(&b,W,H));
        memcpy(&b,&s,offsetof(AvpWorldScenePacket,maze));b.maze_capacity=s.maze_capacity;b.maze=malloc(b.maze_capacity);assert(b.maze);
        memcpy(b.maze,s.maze,b.maze_capacity);memcpy(b.columns,s.columns,W*sizeof(*b.columns));memcpy(b.hits,s.hits,(size_t)W*s.hit_capacity_per_column*sizeof(*b.hits));
        assert(avp_gl_filtered_frame_reuse_r788(&live,&s,&b,state));
        assert(!avp_vk_layered_frame_reuse_exact(&live,&s,&b,state));
        b.camera_x+=.01;assert(!avp_gl_filtered_frame_reuse_r788(&live,&s,&b,state));b.camera_x=s.camera_x;
        b.maze[6]^=1;assert(!avp_gl_filtered_frame_reuse_r788(&live,&s,&b,state));b.maze[6]^=1;
        b.hits[0].texture_fraction+=.01;assert(!avp_gl_filtered_frame_reuse_r788(&live,&s,&b,state));b.hits[0]=s.hits[0];
        state->panel_tex[10].cry16[0]^=1;assert(!avp_gl_filtered_frame_reuse_r788(&live,&s,&b,state));state->panel_tex[10].cry16[0]^=1;
        memset(b.columns,0,W*sizeof(*b.columns));b.occlusion_enabled=0;memset(restored,0xa5,W*H*4);
        b.maze[6]^=1;assert(!avp_gl_filtered_frame_restore_r788(&live,&s,&b,state,restored,W*H));b.maze[6]^=1;
        for(unsigned i=0;i<W*H;i++)assert(restored[i]==0xa5a5a5a5u);
        assert(!avp_vk_layered_frame_restore_world_exact(&live,&s,&b,state,restored,W*H));
        if(s.occlusion_enabled){assert(avp_gl_filtered_frame_restore_r788(&live,&s,&b,state,restored,W*H));assert(!memcmp(restored,raw,W*H*4));assert(avp_gl_filtered_frame_reuse_r788(&live,&s,&b,state));}
        else assert(!avp_gl_filtered_frame_restore_r788(&live,&s,&b,state,restored,W*H));
        avp_world_scene_destroy(&b);free(raw);free(restored);
        const uint64_t serial=1000u+phase*2u;
        const uint64_t uploads=live_gpu->geometry_uploads,bytes=live_gpu->geometry_bytes;
        assert(live.filtered_compact);
        if(phase==0){r787_image_real=g->image;g->image=r787_image_fail;
            assert(!avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial));
            g->image=r787_image_real;assert(!live_gpu->filtered_geometry&&!live_gpu->w&&!live_gpu->h);}
        assert(avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial));
        assert(live_gpu->filtered_geometry==2&&live_gpu->geometry_bytes==bytes+W*H*8u);
        read_compare(g,expected,W,H,W,H,ww,wh,17,21,&effects);avp_gl_native_unbind(g);
        assert(live_gpu->geometry_uploads==uploads+1&&live_gpu->geometry_tape_serial==serial);
        assert(avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial));
        read_compare(g,expected,W,H,W,H,ww,wh,17,21,&effects);avp_gl_native_unbind(g);
        assert(live_gpu->geometry_uploads==uploads+1&&live_gpu->geometry_tape_serial==serial);
        assert(avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial+1));
        read_compare(g,expected,W,H,W,H,ww,wh,17,21,&effects);avp_gl_native_unbind(g);
        assert(live_gpu->geometry_uploads==uploads+2&&live_gpu->geometry_bytes==bytes+W*H*16u);
        if(phase==0){
            r787_subimage_real=g->subimage;g->subimage=r787_subimage_fail;
            assert(!avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial+2));
            g->subimage=r787_subimage_real;assert(!live_gpu->filtered_geometry&&!live_gpu->w&&!live_gpu->h);
            assert(avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial+2));
            read_compare(g,expected,W,H,W,H,ww,wh,17,21,&effects);avp_gl_native_unbind(g);live_draws++;
            AvpGLBilinearCompactR791 *saved=live.filtered_compact;live.filtered_compact=NULL;
            assert(avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial+3));
            assert(live_gpu->filtered_geometry==1);read_compare(g,expected,W,H,W,H,ww,wh,17,21,&effects);avp_gl_native_unbind(g);live_draws++;
            live.filtered_compact=saved;
            assert(avp_gl_world_draw_tape_r774(g,live_gpu,&live,&live_overlay,W,H,ww,wh,17,21,0,&effects,serial+3));
            assert(live_gpu->filtered_geometry==2);read_compare(g,expected,W,H,W,H,ww,wh,17,21,&effects);avp_gl_native_unbind(g);live_draws++;
        }
        avp_vk_layered_frame_dispose(&live);
        /* The nearest upload after a filtered frame has the same size but
         * must allocate RGBA16UI again, never reinterpret the bilinear tape. */
        s.filter_mode=0;s.filter_mask=0;
        AvpVkLayeredFrame nearest_live={0};assert(avp_vk_layered_frame_build_cached(&s,state,&nearest_live,&live_cache));
        uint8_t *rgba=malloc(W*H*4);assert(rgba);assert(avp_vk_layered_frame_oracle_make(&nearest_live,AVP_VK_WALL_PIXEL_RGBA8,rgba,W*H*4));
        for(unsigned i=0;i<W*H;i++)expected[i]=((uint32_t)rgba[4*i]<<16)|((uint32_t)rgba[4*i+1]<<8)|rgba[4*i+2];
        free(rgba);memcpy(live_overlay.world,expected,W*H*4);assert(avp_hybrid_overlay_finish(&live_overlay,expected,W,75));
        assert(avp_gl_world_draw_tape_r774(g,live_gpu,&nearest_live,&live_overlay,W,H,ww,wh,17,21,0,NULL,99u));
        assert(!live_gpu->filtered_geometry&&live_gpu->geometry_valid);read_compare(g,expected,W,H,W,H,ww,wh,17,21,NULL);avp_gl_native_unbind(g);live_draws++;
#if defined(__linux__)
        /* R795: GPU-first original point sampling. The existing independent
         * nearest layered oracle retains exact native/high-res row choices. */
        {AvpGLDirectWireR792 point={0};
        assert(avp_gl_direct_wire_r792(&s,nearest_live.pixels,lut,&point)&&!point.bilinear);
        point_reference_r795(&s,&nearest_live,lut,expected);
        assert(avp_gl_direct_draw_r792(g,&direct_cache,&s,&point,0,0,W,H));
        read_compare(g,expected,W,H,W,H,ww,wh,0,wh-H,NULL);avp_gl_native_unbind(g);
        avp_gl_direct_wire_free_r792(&point);
        printf("R795 point phase %u: %u exact pixels\n",phase,W*H);
        /* Separate cache: changing binary coverage must not contaminate
         * subsequent opaque artwork or retained foreground sources. */
        if(phase==0||phase==7){
            AvpGLDirectCacheR792 masked_cache={0};
            AvpVkLayeredFrame masked=nearest_live;
            uint32_t *alpha_art[2];
            for(unsigned k=0;k<2;k++){
                size_t n=(size_t)widths[k]*heights[k];unsigned shift=enc[k]==1?16:24;
                alpha_art[k]=malloc(n*4);assert(alpha_art[k]);memcpy(alpha_art[k],art[k],n*4);
                for(size_t j=0;j<n;j++)if((j+k)%3==0)alpha_art[k][j]&=~(255u<<shift);
                masked.pixels[10+k].words=alpha_art[k];
            }
            assert(avp_gl_direct_wire_r792(&s,masked.pixels,lut,&point));
            point_reference_r795(&s,&masked,lut,expected);
            assert(avp_gl_direct_draw_r792(g,&masked_cache,&s,&point,0,0,W,H));
            read_compare(g,expected,W,H,W,H,ww,wh,0,wh-H,NULL);avp_gl_native_unbind(g);
            avp_gl_direct_wire_free_r792(&point);
            unsigned shift=enc[0]==1?16:24;alpha_art[0][0]|=127u<<shift;
            assert(!avp_gl_direct_wire_r792(&s,masked.pixels,lut,&point)&&!point.words);
            alpha_art[0][0]&=~(255u<<shift);
            s.filter_mask=1u<<AVP_FILTER_GEOMETRY;s.filter_mode=AVP_TEXFILTER_BILINEAR;
            assert(!avp_gl_direct_wire_r792(&s,masked.pixels,lut,&point)&&!point.words);
            s.filter_mode=AVP_TEXFILTER_NEAREST_MIP;
            assert(!avp_gl_direct_wire_r792(&s,masked.pixels,lut,&point)&&!point.words);
            s.filter_mode=0;s.filter_mask=0;
            /* Inject error to destroy the independent cache and ensure
             * a subsequent real frame cannot reuse failed foreground data. */
            assert(avp_gl_direct_wire_r792(&s,masked.pixels,lut,&point));
            r817_begin_inject(g);
            assert(!avp_gl_direct_draw_r792(g,&masked_cache,&s,&point,0,0,W,H));r817_end_inject(g);
            assert(!masked_cache.prog&&!masked_cache.art_copy);
            avp_gl_direct_wire_free_r792(&point);free(alpha_art[0]);free(alpha_art[1]);
            printf("R795 point binary coverage phase %u: %u exact pixels; partial alpha and unsupported filtering rejected\n",phase,W*H);
        }
        }
#endif
        avp_vk_layered_frame_dispose(&nearest_live);
        s.filter_mode=AVP_TEXFILTER_BILINEAR;s.filter_mask=1u<<AVP_FILTER_GEOMETRY;

        avp_gl_flat_bilinear_dispose_r785(&base);avp_gl_flat_bilinear_dispose_r785(&world);avp_vk_wall_layers_dispose(&nearest);
    }
    assert(types==65535u);
#if defined(__linux__)
    assert(direct_cache.frames==86&&direct_cache.program_builds==1&&direct_cache.art_uploads==1&&direct_cache.art_reuses==85);
    printf("R793: %llu direct GPU-world effects frames (including 12 CPU HUD crops)\n",(unsigned long long)live_gpu->gpu_frame_draws);assert(live_gpu->gpu_frame_draws==132);
    printf("R792: %llu frames, %llu streamed scene bytes, %llu art uploads, %llu art reuses, %llu program builds\n",(unsigned long long)direct_cache.frames,(unsigned long long)direct_cache.scene_bytes,(unsigned long long)direct_cache.art_uploads,(unsigned long long)direct_cache.art_reuses,(unsigned long long)direct_cache.program_builds);
    printf("R812: %llu partial scene uploads, %llu dirty ranges, %llu additional bytes avoided\n",(unsigned long long)direct_cache.scene_partial_uploads,(unsigned long long)direct_cache.scene_partial_ranges,(unsigned long long)direct_cache.scene_partial_bytes_avoided);
    if(getenv("AVP_TEST_SCOPE_R827")){puts("R827 focused AWA comparisons PASS");fflush(stdout);exit(0);}
    static unsigned highres_done=0;
    if(!highres_done++){
        const unsigned dims[4][2]={{480,360},{2560,1440},{641,361},{320,228}};
        AvpVkPackedArtCache ac={0};AvpGLDirectBankR798 bank={0};uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};used[10]=used[11]=1;
        unsigned long long compared=0;
        for(unsigned phase=0;phase<4;phase++){
            unsigned w=dims[phase][0],h=dims[phase][1];size_t n=(size_t)w*h;
            AvpWorldScenePacket hs={0};assert(avp_world_scene_init(&hs,w,h));
            memcpy(&hs,&s,offsetof(AvpWorldScenePacket,maze));hs.width=w;hs.height=h;hs.focal=w/2.0;
            hs.maze_capacity=512;hs.maze=malloc(512);assert(hs.maze);memcpy(hs.maze,s.maze,512);
            hs.camera_x=3.219+.071*phase;hs.camera_y=3.617-.029*phase;double angle=.431+.13*phase;
            hs.forward_x=cos(angle);hs.forward_y=sin(angle);hs.right_x=-hs.forward_y;hs.right_y=hs.forward_x;
            for(unsigned x=0;x<w;x++){
                double tc=(x+.371)/w,dist=.68+.31*tc;
                assert(avp_world_scene_hit(&hs,x,dist,tc,(x%16)*8,10,0,1,2,h-3));avp_world_scene_end_column(&hs,x,dist);
            }
            if(phase==2){state->panel_tex[10].cry16[0]^=15u;art[0][0]^=15u;}
            AvpVkLayeredFrame af={0};assert(avp_gl_direct_art_r792(&hs,state,used,&af,&ac));
            assert(!af.filtered_records&&!af.geometry.data&&!af.layers.spans);
            for(unsigned k=0;k<2;k++)assert(!memcmp(af.pixels[10+k].words,art[k],(size_t)widths[k]*heights[k]*4));
            AvpGLDirectWireR792 wire={0},unpacked={0};
            uint64_t prevhits=bank.hits,prevbuilds=bank.builds;
            assert(!avp_vk_layered_frame_art_id_r775(&af,10)&&avp_gl_direct_art_id_r798(&af,10));
            assert(avp_gl_direct_wire_cached_r798(&hs,&af,&wire,&bank)&&wire.world_borrowed);
            assert(bank.hits-prevhits==(phase==1||phase==3)&&bank.builds-prevbuilds==(phase==0||phase==2));
            assert(wire.bank_id&&wire.bank_id==bank.id);
            assert(avp_gl_direct_wire_r792(&hs,af.pixels,af.cry_lut,&unpacked));
            assert(wire.count==unpacked.count&&wire.scene_words==unpacked.scene_words&&
                !memcmp(wire.words,unpacked.words,wire.scene_words*4u)&&
                !memcmp(wire.world_art,unpacked.world_art,bank.words*4u));
            avp_gl_direct_wire_free_r792(&unpacked);
            AvpVkLayeredFrame no_proof=af;memset(no_proof.shared_art,0,sizeof(no_proof.shared_art));
            assert(avp_gl_direct_wire_cached_r798(&hs,&no_proof,&unpacked,&bank)&&!unpacked.world_borrowed);
            assert(!memcmp(wire.world_art,unpacked.world_art,bank.words*4u));assert(!unpacked.bank_id);
            /* A non-proven draw clears the GPU identity, even if the bytes match. */
            assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&unpacked,0,0,ww,wh,1));assert(!direct_cache.bank_id);
            avp_gl_direct_wire_free_r792(&unpacked);
            if(phase==2){r817_begin_inject(g);assert(!avp_gl_direct_draw_r792(g,&direct_cache,&hs,&wire,0,0,ww,wh));r817_end_inject(g);assert(!direct_cache.prog);}
            assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
            void (*bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
            void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
            uint32_t *rb=malloc(n*4);assert(rb&&bindfb&&readpix);bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);assert(!g->error());avp_gl_native_unbind(g);
            AvpGLFlatBilinearR785 ref={0};assert(avp_gl_world_bilinear_build_r786(&hs,state,&ref));unsigned bad=0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                AvpGLBilinearR785 r=ref.records[(size_t)y*w+x];uint32_t e=0;
                if(r.material!=AVP_GL_BILINEAR_VOID_R785){unsigned k=(r.material>>9)-10;assert(k<2&&avp_world_gpu_opaque_bilinear(art[k],widths[k],heights[k],enc[k],lut,r.x&65535,r.x>>16,r.y&65535,r.y>>16,r.weights&2047,r.weights>>11,(int)(r.material&511)-255,&e));}
                uint32_t a=rb[(size_t)(h-1-y)*w+x]&0xffffffu;if(a!=e){if(bad<5)fprintf(stderr,"R792 highres %ux%u at %u,%u: %06x != %06x\n",w,h,x,y,a,e);bad++;}
            }
            printf("R792 highres %ux%u: %zu spans, %zu scene bytes, %u differences / %zu\n",w,h,wire.span_count,wire.scene_words*4,bad,n);assert(!bad);compared+=n;
            /* Compare native wide source filtering and exact GPU blending. */
            uint32_t *fp_ref=malloc(n*4);assert(fp_ref);
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)fp_ref[(size_t)y*w+x]=rb[(size_t)(h-1-y)*w+x]&0xffffffu;
            const unsigned cw=avp_host_wide_center_width(h);
            AvpGLFpCommandsR794 fp={.width=w,.height=h,.cw=cw,.left=(w-cw)/2u,.bilinear=1};
            uint8_t pix[201*97],pal[208][3];
            for(unsigned k=0;k<208;k++){pal[k][0]=k*57u;pal[k][1]=k*31u;pal[k][2]=k*13u;}memset(pal[1],0,3);
            for(unsigned k=0;k<3;k++){
                int four=k<2,sw=201-(int)k*2,sh=97-(int)k*3,nx=-79+(int)k*93,ny=75+(int)k*37;
                size_t bytes=(four?(sw+1)/2:sw)*(size_t)sh;
                for(size_t j=0;j<bytes;j++)pix[j]=(uint8_t)(j*31u+k*19u+phase*3u);
                assert(avp_gl_fp_emit_r794(&fp,pix,bytes,sw,sh,pal,four?16:208,nx,ny,four));
                avp_gpu_fp_wide_blit_bilinear(fp_ref,w,h,pix,bytes,sw,sh,pal,four?16:208,nx,ny,four);
            }
            {uint32_t *fp_owned=fp.art;size_t fp_words=fp.words;
            assert(fp.count==3&&avp_gl_direct_attach_fp_r794(&wire,&fp));
            assert(wire.fp_art==fp_owned&&wire.fp_words==fp_words&&!fp.art&&!fp.words&&!fp.count);}
            uint64_t prior_bank_bytes=direct_cache.bank_compare_avoided;
            uint64_t prevcopy=direct_cache.fp_gpu_copy_bytes;size_t copied=0;
            for(unsigned k=0;k<3;k++){const uint32_t *p=fp.cmd+k*12;copied+=(size_t)(p[1]-p[0])*(p[3]-p[2])*4u;}
            for(unsigned repeat=0;repeat<2;repeat++){
                uint64_t prev=direct_cache.foreground_bytes[1];
                assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);assert(!g->error());avp_gl_native_unbind(g);
                unsigned err=0;for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                    uint32_t a=rb[(size_t)(h-1-y)*w+x]&0xffffffu,e=fp_ref[(size_t)y*w+x];
                    if(a!=e){if(err<5)fprintf(stderr,"R796 FP %ux%u at %u,%u: %06x != %06x\n",w,h,x,y,a,e);err++;}}
                printf("R796 filtered weapons %ux%u repeat %u: %zu exact pixel comparisons, %u differences, %zu GPU-only copy bytes\n",w,h,repeat,n,err,copied);assert(!err);
                if(repeat)assert(prev==direct_cache.foreground_bytes[1]);
            }
            assert(direct_cache.fp_gpu_copy_bytes-prevcopy==2*copied);
            assert(direct_cache.bank_compare_avoided-prior_bank_bytes==2u*bank.words*4u);
            printf("R799 immutable bank: %zu redundant comparison bytes avoided across two draws\n",2u*bank.words*4u);
            uint32_t *badcmd=wire.words+wire.fp_start;uint32_t save=badcmd[1];badcmd[1]=w+1;assert(!avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));badcmd[1]=save;
            avp_gl_fp_free_r794(&fp);avp_gl_direct_wire_free_r792(&wire);
            /* R798: non-wide native OP list is resolved before filtering. */
            prevhits=bank.hits;assert(avp_gl_direct_wire_cached_r798(&hs,&af,&wire,&bank));assert(bank.hits==prevhits+1);
            assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
            bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);assert(!g->error());avp_gl_native_unbind(g);
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)fp_ref[(size_t)y*w+x]=rb[(size_t)(h-1-y)*w+x]&0xffffffu;
            uint32_t *before=malloc(320u*228u*4u),*after=malloc(320u*228u*4u);assert(before&&after);
            memset(before,0xff,320u*228u*4u);memcpy(after,before,320u*228u*4u);
            fp=(AvpGLFpCommandsR794){.width=w,.height=h,.cw=w,.bilinear=2};
            for(unsigned k=0;k<3;k++){
                int four=k<2,sw=201-(int)k*2,sh=97-(int)k*3,nx=-79+(int)k*103,ny=75+(int)k*37;
                size_t stride=four?(sw+1)/2:sw,bytes=stride*(size_t)sh;
                for(size_t j=0;j<bytes;j++)pix[j]=(uint8_t)(j*31u+k*19u+phase*3u);
                assert(avp_gl_fp_emit_r794(&fp,pix,bytes,sw,sh,pal,four?16:208,nx,ny,four));
                for(int y=0;y<sh;y++)for(int x=0;x<sw;x++){
                    int xx=nx+x,yy=ny+y;if(xx<0||xx>=320||yy<0||yy>=228)continue;
                    unsigned pi=four?((pix[(size_t)y*stride+x/2]>>((x&1)?0:4))&15u):pix[(size_t)y*stride+x];
                    if(pi&&pi<(four?16u:208u))after[(size_t)yy*320u+xx]=((uint32_t)pal[pi][0]<<16)|((uint32_t)pal[pi][1]<<8)|pal[pi][2];
                }
            }
            {uint32_t *fp_owned=fp.art;size_t fp_words=fp.words;
            assert(fp.count==3&&avp_gl_direct_attach_fp_r794(&wire,&fp));
            assert(wire.fp_art==fp_owned&&wire.fp_words==fp_words&&!fp.art&&!fp.words&&!fp.count);}
            avp_filter_native_overlay(fp_ref,w,h,before,after);
            free(before);free(after);
            for(unsigned repeat=0;repeat<2;repeat++){
                uint64_t prev=direct_cache.foreground_bytes[1];
                assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);assert(!g->error());avp_gl_native_unbind(g);
                unsigned err=0;for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                    uint32_t a=rb[(size_t)(h-1-y)*w+x]&0xffffffu,e=fp_ref[(size_t)y*w+x];
                    if(a!=e){if(err<5)fprintf(stderr,"R798 native FP %ux%u at %u,%u: %06x != %06x\n",w,h,x,y,a,e);err++;}}
                printf("R798 combined native weapons %ux%u repeat %u: %zu exact pixel comparisons, %u differences\n",w,h,repeat,n,err);assert(!err);
                if(repeat)assert(prev==direct_cache.foreground_bytes[1]);
            }
            wire.words[wire.fp_start+12+11]^=4u;assert(!avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));wire.words[wire.fp_start+12+11]^=4u;
            avp_gl_fp_free_r794(&fp);avp_gl_direct_wire_free_r792(&wire);
            /* R822: mixed native + RGBA replacement weapons, odd viewport,
             * clipped authored bounds and zero/partial/full alpha. */
            for(unsigned mode=0;mode<2;mode++){
                assert(avp_gl_direct_wire_cached_r798(&hs,&af,&wire,&bank));
                assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);assert(!g->error());avp_gl_native_unbind(g);
                for(unsigned yy=0;yy<h;yy++)for(unsigned xx=0;xx<w;xx++)fp_ref[(size_t)yy*w+xx]=rb[(size_t)(h-1-yy)*w+xx]&0xffffffu;
                fp=(AvpGLFpCommandsR794){.width=w,.height=h,.cw=cw,.left=(w-cw)/2u,.bilinear=(int)mode};
                uint8_t rgb822[67*53*3],al822[67*53];AvpGpuRgbImage im822={67,53,rgb822,NULL,al822};
                for(unsigned z=0;z<67*53;z++){rgb822[z*3]=z*53u;rgb822[z*3+1]=z*17u;rgb822[z*3+2]=z*19u;al822[z]=z%7==0?0:z%5==0?255:z*23u;}
                assert(avp_gl_fp_emit_r794(&fp,pix,201u*97u,201,97,pal,208,-37,83,0));
                if(mode)avp_gpu_fp_wide_blit_bilinear(fp_ref,w,h,pix,201u*97u,201,97,pal,208,-37,83,0);
                else avp_gpu_fp_wide_blit(fp_ref,w,h,pix,201u*97u,201,97,pal,208,-37,83,0);
                for(int z=0;z<2;z++){
                    int sw=203-z*17,sh=96-z*3,nx=-31+z*109,ny=100+z*37;
                    assert(avp_gl_fp_image_r822(&fp,&im822,sw,sh,nx,ny));
                    double left=((double)w-cw)*0.5,sx=(double)cw/320.0,sy=(double)h/228.0;
                    int x0=(int)floor(left+nx*sx),x1=(int)ceil(left+(nx+sw)*sx),y0=(int)floor(ny*sy),y1=(int)ceil((ny+sh)*sy);
                    if(x0<0)x0=0;
                    if(y0<0)y0=0;
                    if(x1>(int)w)x1=w;
                    if(y1>(int)h)y1=h;
                    for(int yy=y0;yy<y1;yy++)for(int xx=x0;xx<x1;xx++){
                        double u=(((double)xx+0.5-left)/sx-nx)/sw,v=(((double)yy+0.5)/sy-ny)/sh;
                        unsigned a;uint32_t col=avp_filter_sample_prepared(&im822,NULL,u,v,(AvpFilterPlan){0,1,mode,0,0},0,0,lut,&a);
                        fp_ref[(size_t)yy*w+xx]=avp_gpu_hires_alpha_blend(fp_ref[(size_t)yy*w+xx],col,a);
                    }
                }
                assert(avp_gl_direct_attach_fp_r794(&wire,&fp));
                assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);assert(!g->error());avp_gl_native_unbind(g);
                unsigned err=0;for(unsigned yy=0;yy<h;yy++)for(unsigned xx=0;xx<w;xx++){
                    uint32_t a=rb[(size_t)(h-1-yy)*w+xx]&0xffffffu,e=fp_ref[(size_t)yy*w+xx];if(a!=e){if(err<5)fprintf(stderr,"R822 FP %ux%u at %u,%u: %06x != %06x\n",w,h,xx,yy,a,e);err++;}}
                printf("R822 RGBA weapons %ux%u mode %u: %zu comparisons, %u differences\n",w,h,mode,n,err);assert(!err);
                avp_gl_fp_free_r794(&fp);avp_gl_direct_wire_free_r792(&wire);
            }
            free(fp_ref);avp_gl_flat_bilinear_dispose_r785(&ref);
            if(phase==1){
                /* R795: full-resolution original point projection, with
                 * native and higher-resolution source textures. */
                hs.filter_mode=0;hs.filter_mask=0;
                AvpVkLayeredFrame point_ref={0};
                memcpy(point_ref.pixels,af.pixels,sizeof(point_ref.pixels));
                assert(avp_vk_flat_projection_build(&hs,&point_ref.flats));
                assert(avp_vk_wall_layers_build(&hs,&point_ref.layers));
                uint32_t *point_pixels=malloc(n*4);assert(point_pixels);
                point_reference_r795(&hs,&point_ref,af.cry_lut,point_pixels);
                prevbuilds=bank.builds;assert(avp_gl_direct_wire_cached_r798(&hs,&af,&wire,&bank)&&!wire.bilinear&&bank.builds==prevbuilds+1);
                assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);assert(!g->error());avp_gl_native_unbind(g);
                unsigned errors=0;
                for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                    uint32_t a=rb[(size_t)(h-1-y)*w+x]&0xffffffu,e=point_pixels[(size_t)y*w+x];
                    if(a!=e){if(errors<5)fprintf(stderr,"R795 highres point %ux%u at %u,%u: %06x != %06x\n",w,h,x,y,a,e);errors++;}
                }
                printf("R795 highres point %ux%u: %zu exact pixel comparisons, %u differences\n",w,h,n,errors);assert(!errors);
                free(point_pixels);avp_gl_direct_wire_free_r792(&wire);avp_vk_wall_layers_dispose(&point_ref.layers);avp_vk_flat_projection_dispose(&point_ref.flats);
                hs.filter_mode=AVP_TEXFILTER_BILINEAR;hs.filter_mask=1u<<AVP_FILTER_GEOMETRY;
                prevbuilds=bank.builds;assert(avp_gl_direct_wire_cached_r798(&hs,&af,&wire,&bank)&&wire.bilinear&&bank.builds==prevbuilds+1);
                avp_gl_direct_wire_free_r792(&wire);
            }
            if(phase<=2){
                hs.occlusion_enabled=1;hs.filter_mask=1u<<AVP_FILTER_GEOMETRY;hs.anisotropic_taps=16;
                for(unsigned mode=1;mode<=2;mode++){
                    hs.filter_mode=mode;
                    assert(avp_gl_native_filter_r803(&hs));
                    assert(avp_gl_direct_wire_r792(&hs,af.pixels,af.cry_lut,&wire));
                    /* R814: compare every meaningful span word against exact
                     * bilinear preparation; only unused fields may differ. */
                    AvpGLSpanCommandsR792 ns={0},es={0};
                    AvpWorldScenePacket exact_scene=hs;exact_scene.anisotropic_taps=1;exact_scene.filter_mode=AVP_TEXFILTER_BILINEAR;
                    assert(avp_gl_span_commands_r792(&hs,&ns)&&avp_gl_span_commands_r792(&exact_scene,&es));
                    assert(ns.count==es.count&&ns.count==wire.span_count&&!memcmp(ns.used,es.used,sizeof(ns.used)));
                    size_t omitted=0;
                    for(size_t j=0;j<ns.count;j++){
                        AvpGLSpanR792 a=ns.spans[j],b=es.spans[j];
                        assert(!a.xpair&&!a.xweight);omitted+=(b.xpair||b.xweight);
                        b.xpair=b.xweight=0;assert(!memcmp(&a,&b,sizeof(a)));
                    }
                    assert(omitted>0);
                    printf("R814 native mode %u %ux%u: %zu span footprints skipped, %zu nonzero legacy pairs/weights omitted; remaining command words exact\n",mode,w,h,ns.count,omitted);
                    avp_gl_span_commands_dispose_r792(&ns);avp_gl_span_commands_dispose_r792(&es);
                    uint64_t prev=direct_cache.native_builds,vertices_before=direct_cache.native_wall_vertices,full_before=direct_cache.native_wall_vertices_full;
                    assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                    assert(direct_cache.native_builds>=prev&&direct_cache.native_builds<=prev+(mode==1));
                    assert(direct_cache.native_span_visits>0&&direct_cache.native_span_visits_full>=direct_cache.native_span_visits);
                    assert(direct_cache.native_count&&direct_cache.native_effective_af>1.0f);
                    bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);bindfb(0x8ca8,0);
                    size_t colored=0;for(size_t j=0;j<n;j++)colored+=(rb[j]&0xffffffu)!=0;assert(colored>n/2);
                    /* Compare the new depth-first specialized shader and grouped
                     * span submission against the original R803 GPU draw order. */
                    assert(direct_cache.native_flat_prog&&direct_cache.native_early_flat_draws&&direct_cache.native_wall_prog&&direct_cache.native_instanced_draws);
                    assert(direct_cache.native_wall_opaque_prog&&direct_cache.native_opaque_draws);
                    uint32_t *reference=malloc(n*4),*depth=malloc(n*4),*olddepth=malloc(n*4);assert(reference&&depth&&olddepth);
                    bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x1902,0x1405,depth);bindfb(0x8ca8,0);
                    uint64_t vertices=direct_cache.native_wall_vertices-vertices_before,full=direct_cache.native_wall_vertices_full-full_before;assert(vertices<full);
                    size_t covered=0;for(size_t j=0;j<n;j++)covered+=depth[j]!=UINT32_MAX;assert(covered);
                    direct_cache.native_reference_order=1;
                    assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                    bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,reference);readpix(0,0,w,h,0x1902,0x1405,olddepth);bindfb(0x8ca8,0);
                    size_t rgbbad=0,zbad=0;for(size_t j=0;j<n;j++){rgbbad+=(reference[j]&0xffffffu)!=(rb[j]&0xffffffu);zbad+=depth[j]!=olddepth[j];}
                    printf("R808 native mode %u %ux%u: %zu RGB and depth comparisons, %zu RGB / %zu depth differences; wall vertices %llu / %llu full-group vertices, wall depth coverage %zu pixels\n",mode,w,h,n,rgbbad,zbad,(unsigned long long)vertices,(unsigned long long)full,covered);
                    assert(!rgbbad&&!zbad);direct_cache.native_reference_order=0;
                    if(phase==0&&mode==1){
                        /* Poison unused fields; neither native shader may read them. */
                        for(size_t j=0;j<wire.span_count;j++){
                            uint32_t *span=wire.words+wire.words[7]+15*j;
                            assert(!span[8]&&!span[9]);span[8]=0xffffffffu;span[9]=0xdeadbeefu;
                        }
                        for(int order=0;order<2;order++){
                            direct_cache.native_reference_order=order;
                            assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                            bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,reference);readpix(0,0,w,h,0x1902,0x1405,olddepth);bindfb(0x8ca8,0);
                            for(size_t j=0;j<n;j++){assert((reference[j]&0xffffffu)==(rb[j]&0xffffffu));assert(depth[j]==olddepth[j]);}
                        }
                        for(size_t j=0;j<wire.span_count;j++){
                            uint32_t *span=wire.words+wire.words[7]+15*j;span[8]=span[9]=0;
                        }
                        direct_cache.native_reference_order=0;
                        assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                        printf("R814 poisoned unused fields: %zu RGB/depth comparisons across both shader paths, zero differences\n",2*n);
                    }
                    if(phase==0&&mode==1){
                        /* Exercise two separated changes; compare GPU tape and output with full upload. */
                        uint32_t original[2];size_t idx[2]={8+10*(h/4)+8,wire.words[7]+7};
                        assert(wire.span_count&&idx[1]>idx[0]+128);
                        for(unsigned k=0;k<2;k++){original[k]=wire.words[idx[k]];wire.words[idx[k]]=original[k]==(uint32_t)-100?100u:(uint32_t)-100;}
                        uint64_t part=direct_cache.scene_partial_uploads,ranges=direct_cache.scene_partial_ranges,bytes=direct_cache.scene_bytes;
                        assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                        assert(direct_cache.scene_partial_uploads==part+1&&direct_cache.scene_partial_ranges==ranges+2&&direct_cache.scene_bytes==bytes+8);
                        void (*bindbuf)(unsigned,unsigned)=(__typeof__(bindbuf))g->getproc((const unsigned char*)"glBindBuffer");
                        void (*getbuf)(unsigned,ptrdiff_t,ptrdiff_t,void*)=(__typeof__(getbuf))g->getproc((const unsigned char*)"glGetBufferSubData");
                        uint32_t *readback=malloc(wire.scene_words*4);assert(bindbuf&&getbuf&&readback);
                        bindbuf(0x8c2a,direct_cache.buf[0]);getbuf(0x8c2a,0,(ptrdiff_t)(wire.scene_words*4),readback);bindbuf(0x8c2a,0);
                        assert(!memcmp(readback,wire.words,wire.scene_words*4));free(readback);
                        bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);readpix(0,0,w,h,0x1902,0x1405,depth);bindfb(0x8ca8,0);
                        direct_cache.cached_scene_words=0;bytes=direct_cache.scene_bytes;
                        assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                        assert(direct_cache.scene_bytes==bytes+wire.scene_words*4);
                        bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,reference);readpix(0,0,w,h,0x1902,0x1405,olddepth);bindfb(0x8ca8,0);
                        for(size_t j=0;j<n;j++){assert((reference[j]&0xffffffu)==(rb[j]&0xffffffu));assert(depth[j]==olddepth[j]);}
                        for(unsigned k=0;k<2;k++)wire.words[idx[k]]=original[k];
                        assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                        assert(!g->error());
                        printf("R812: two dirty words, 8/%zu bytes uploaded; GPU tape exact; %zu RGB/depth comparisons vs full upload\n",wire.scene_words*4,n);
                    }
                    free(reference);free(depth);free(olddepth);

                    void (*gettex)(unsigned,int,unsigned,unsigned,void*)=(__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");
                    void (*getparam)(unsigned,unsigned,float*)=(__typeof__(getparam))g->getproc((const unsigned char*)"glGetTexParameterfv");assert(gettex&&getparam);
                    for(unsigned j=0;j<direct_cache.native_count;j++){
                        AvpGLNativeGroupR803 *a=&direct_cache.native_groups[j];g->bindtex(0x8c1a,a->tex);
                        float afvalue=0;getparam(0x8c1a,0x84fe,&afvalue);assert(afvalue==direct_cache.native_effective_af);
                        size_t count=(size_t)a->w*a->h*a->capacity;uint32_t *base=malloc(count*4);assert(base);gettex(0x8c1a,0,0x80e1,0x8367,base);
                        for(unsigned k=0;k<2;k++)if(a->layers[10+k]>=0){size_t off=(size_t)a->layers[10+k]*a->w*a->h;for(size_t z=0;z<(size_t)a->w*a->h;z++){uint32_t raw=art[k][z],expected=enc[k]==1?lut[raw&65535u]:raw;assert((base[off+z]&0xffffffu)==(expected&0xffffffu));}}
                        free(base);unsigned mw=a->w>1?a->w/2:1,mh=a->h>1?a->h/2:1;
                        uint32_t *mip=calloc((size_t)mw*mh*a->capacity,4);assert(mip);gettex(0x8c1a,1,0x80e1,0x8367,mip);size_t nz=0;for(size_t z=0;z<(size_t)mw*mh*a->capacity;z++)nz+=(mip[z]&0xffffffu)!=0;assert(nz);free(mip);g->bindtex(0x8c1a,0);
                    }
                    assert(!g->error());avp_gl_native_unbind(g);avp_gl_direct_wire_free_r792(&wire);
                    printf("R803 GPU filter mode %u: requested 16x, actual %.1fx, %zu/%zu colored pixels, %u texture array groups, GPU mipmaps and base conversion PASS\n",mode,direct_cache.native_effective_af,colored,n,direct_cache.native_count);
                }
                if(phase==0){
                    /* R809: overlapping near windows and far walls, some
                     * in the same array; force a fully invisible layer, then
                     * restore it. Verify both color and actual depth and that
                     * unchanged arrays never regenerate their mip chain. */
                    memset(hs.columns,0,w*sizeof(*hs.columns));
                    for(unsigned x=0;x<w;x++){
                        const double tc=(x+.371)/w;
                        assert(avp_world_scene_hit(&hs,x,.55,tc,3u<<3,0,0,0,2,h-3));
                        assert(avp_world_scene_hit(&hs,x,.7,tc,(x&1)?8u:0u,0,0,1,2,h-3));
                        avp_world_scene_end_column(&hs,x,.7);
                    }
                    uint32_t *transparent=malloc((size_t)widths[1]*heights[1]*4),*color=malloc(n*4),*zbuf=malloc(n*4),*refcolor=malloc(n*4),*refz=malloc(n*4);assert(transparent&&color&&zbuf&&refcolor&&refz);
                    for(size_t i=0;i<(size_t)widths[1]*heights[1];i++)transparent[i]=art[1][i]&0xffffffu;
                    AvpVkWallPixelSource sources[AVP_WORLD_SCENE_IMAGE_SLOTS];memcpy(sources,af.pixels,sizeof(sources));
                    hs.filter_mode=AVP_TEXFILTER_BILINEAR;
                    for(unsigned step=0;step<3;step++){
                        sources[11].words=step==1?transparent:af.pixels[11].words;
                        assert(avp_gl_direct_wire_r792(&hs,sources,af.cry_lut,&wire));
                        assert(wire.span_count>w);
                        const uint64_t alloc=direct_cache.native_array_allocs,updates=direct_cache.native_layer_updates,mips=direct_cache.native_mipmap_builds,opaque=direct_cache.native_opaque_draws,cutout=direct_cache.native_cutout_draws;
                        assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));
                        assert(direct_cache.native_opaque_draws>opaque);
                        if(step){assert(direct_cache.native_array_allocs==alloc&&direct_cache.native_layer_updates==updates+1&&direct_cache.native_mipmap_builds==mips+1);}
                        if(step==1)assert(direct_cache.native_cutout_draws>cutout);else assert(direct_cache.native_cutout_draws==cutout);
                        bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,color);readpix(0,0,w,h,0x1902,0x1405,zbuf);bindfb(0x8ca8,0);
                        direct_cache.native_reference_order=1;assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&wire,0,0,ww,wh,1));direct_cache.native_reference_order=0;
                        bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,refcolor);readpix(0,0,w,h,0x1902,0x1405,refz);bindfb(0x8ca8,0);
                        size_t covered=0;for(size_t i=0;i<n;i++){assert((color[i]&0xffffffu)==(refcolor[i]&0xffffffu));assert(zbuf[i]==refz[i]);covered+=zbuf[i]!=UINT32_MAX;}
                        assert(covered>0);assert(!g->error());avp_gl_native_unbind(g);avp_gl_direct_wire_free_r792(&wire);
                        printf("R809 portal coverage step %u: %zu RGB and depth comparisons; %zu covered pixels, %llu converted layers / %llu array allocations / %llu mip builds\n",step,n,covered,(unsigned long long)(direct_cache.native_layer_updates-updates),(unsigned long long)(direct_cache.native_array_allocs-alloc),(unsigned long long)(direct_cache.native_mipmap_builds-mips));
                    }
                    free(transparent);free(color);free(zbuf);free(refcolor);free(refz);
                }
                hs.anisotropic_taps=0;hs.filter_mode=AVP_TEXFILTER_BILINEAR;
            }
            /* R817: full-screen fragment-fetch reference versus instanced wall
             * and flat strips, both occlusion modes and both exact filters. */
            uint32_t *r815_rgb=malloc(n*4),*r815_z=malloc(n*4),*r815_old=malloc(n*4);assert(r815_rgb&&r815_z&&r815_old);
            for(unsigned filter=0;filter<2;filter++)for(unsigned occ=0;occ<2;occ++){
                AvpWorldScenePacket exact=hs;exact.anisotropic_taps=1;exact.occlusion_enabled=occ;
                exact.filter_mask=filter?(1u<<AVP_FILTER_GEOMETRY):0;exact.filter_mode=filter?AVP_TEXFILTER_BILINEAR:0;
                AvpGLDirectWireR792 ew={0};assert(avp_gl_direct_wire_r792(&exact,af.pixels,af.cry_lut,&ew)&&!ew.native_filter&&ew.gpu_rows&&ew.gpu_wall_x==(int)filter);
                uint64_t verts=direct_cache.exact_wall_vertices,full=direct_cache.exact_wall_vertices_full,early=direct_cache.exact_depth_first_frames;
                assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&exact,&ew,0,0,ww,wh,1));
                assert(direct_cache.exact_wall_vertices-verts==ew.span_count*4u&&direct_cache.exact_wall_vertices_full-full==ew.span_count*6u);
                assert(direct_cache.exact_depth_first_frames-early==occ);
                bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,r815_rgb);readpix(0,0,w,h,0x1902,0x1405,r815_z);bindfb(0x8ca8,0);
                AvpGLDirectWireR792 cpu={0};assert(avp_gl_direct_wire_impl_r798(&exact,af.pixels,af.cry_lut,&cpu,NULL,NULL,1)&&!cpu.gpu_rows&&!cpu.gpu_wall_x);
                direct_cache.exact_reference_order=1;assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&exact,&cpu,0,0,ww,wh,1));direct_cache.exact_reference_order=0;
                avp_gl_direct_wire_free_r792(&cpu);
                bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);readpix(0,0,w,h,0x1902,0x1405,r815_old);bindfb(0x8ca8,0);assert(!g->error());
                size_t covered=0;for(size_t j=0;j<n;j++){assert((rb[j]&0xffffffu)==(r815_rgb[j]&0xffffffu));assert(r815_old[j]==r815_z[j]);covered+=r815_z[j]!=UINT32_MAX;}
                assert(occ?covered>0:covered==0);
                printf("R819 GPU row projection/wall X footprint exact filter %u occlusion %u %ux%u: %zu RGB/depth comparisons, zero differences; %zu / %zu wall vertices, %zu covered pixels\n",filter,occ,w,h,n,ew.span_count*4u,ew.span_count*6u,covered);
                avp_gl_direct_wire_free_r792(&ew);
            }
            free(r815_rgb);free(r815_z);free(r815_old);
            if(phase==0){
                /* R823: a turn can hide a source without evicting its bank
                 * or mip chain. Compare the retained-bank sequence against
                 * the compact-bank sequence, including different dimensions. */
                AvpGLDirectBankR798 retained={.retain_r823=1};
                uint32_t *colors=malloc(4*n*4u),*depths=malloc(4*n*4u),*z=malloc(n*4u);assert(colors&&depths&&z);
                hs.filter_mode=AVP_TEXFILTER_NEAREST_MIP;hs.anisotropic_taps=16;hs.occlusion_enabled=1;
                hs.filter_mask=1u<<AVP_FILTER_GEOMETRY;
                for(unsigned reference=0;reference<2;reference++)for(unsigned step=0;step<4;step++){
                    unsigned slot=step==2?11:10;
                    for(unsigned k=0;k<256;k++)hs.wall_image[k]=slot;
                    hs.flat_image[1]=slot;hs.flat_image[2]=step==1?11:slot;
                    uint64_t uploads=direct_cache.art_uploads,builds=direct_cache.native_builds,bytes=direct_cache.art_bytes,appends=direct_cache.art_append_uploads_r825;
                    size_t oldwords=direct_cache.art_words;
                    AvpGLDirectWireR792 rw={0};
                    assert(reference?avp_gl_direct_wire_r792(&hs,af.pixels,af.cry_lut,&rw):avp_gl_direct_wire_cached_r798(&hs,&af,&rw,&retained));
                    assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&rw,0,0,ww,wh,1));
                    if(!reference&&step==1){assert(direct_cache.art_append_uploads_r825==appends+1);assert(direct_cache.art_bytes-bytes==(direct_cache.art_words-oldwords)*4u);printf("R825 resident append: %zu suffix bytes, %zu prefix bytes avoided\n",(direct_cache.art_words-oldwords)*4u,oldwords*4u);}
                    if(!reference&&step>=2)assert(direct_cache.art_uploads==uploads&&direct_cache.native_builds==builds);
                    bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);readpix(0,0,w,h,0x1902,0x1405,z);bindfb(0x8ca8,0);
                    if(!reference){memcpy(colors+step*n,rb,n*4u);memcpy(depths+step*n,z,n*4u);}
                    else for(size_t j=0;j<n;j++){assert((colors[step*n+j]&0xffffffu)==(rb[j]&0xffffffu));assert(depths[step*n+j]==z[j]);}
                    avp_gl_direct_wire_free_r792(&rw);
                }
                assert(retained.builds==2&&retained.extended_r823==1&&retained.retained_views_r823==2);
                printf("R823 resident bank: %zu RGB/depth comparisons, two subset views reused without bank uploads or mip rebuilds\n",4*n);
                /* A near wall at 0.005 units exceeds the old 32768 guard
                 * at this resolution, but has a valid clipped span and UV. */
                memset(hs.columns,0,w*sizeof(*hs.columns));
                for(unsigned x=0;x<w;x++){
                    assert(avp_world_scene_hit(&hs,x,.005,(x+.371)/w,0,0,0,1,0,h));
                    avp_world_scene_end_column(&hs,x,.005);
                }
                AvpGLDirectWireR792 tall={0};assert(avp_gl_direct_wire_r792(&hs,af.pixels,af.cry_lut,&tall));
                assert(tall.span_count==w);
                for(size_t j=0;j<tall.span_count;j++)assert(tall.words[tall.words[7]+j*15+5]>32768u);
                for(unsigned order=0;order<2;order++){
                    direct_cache.native_reference_order=order;
                    assert(avp_gl_direct_draw_impl_r793(g,&direct_cache,&hs,&tall,0,0,ww,wh,1));
                    bindfb(0x8ca8,direct_cache.fb);readpix(0,0,w,h,0x80e1,0x8367,rb);readpix(0,0,w,h,0x1902,0x1405,z);bindfb(0x8ca8,0);
                    if(!order){memcpy(colors,rb,n*4u);memcpy(depths,z,n*4u);}
                    else for(size_t j=0;j<n;j++){assert((colors[j]&0xffffffu)==(rb[j]&0xffffffu));assert(depths[j]==z[j]&&z[j]!=UINT32_MAX);}
                }
                direct_cache.native_reference_order=0;avp_gl_direct_wire_free_r792(&tall);
                printf("R825 near-wall: %zu RGB/depth comparisons above 32768 projected pixels, full wall coverage\n",n);
                avp_gl_direct_bank_free_r798(&retained);free(colors);free(depths);free(z);assert(!g->error());avp_gl_native_unbind(g);
            }
            free(rb);avp_vk_layered_frame_dispose(&af);avp_world_scene_destroy(&hs);
        }
        state->panel_tex[10].cry16[0]^=15u;art[0][0]^=15u;
        assert(bank.builds==4&&bank.hits==14&&bank.bytes_avoided==14u*bank.words*4u);
        printf("R798 direct bank: %llu builds, %llu exact reuses, %llu packed bytes avoided; changed artwork, filter transitions and uncached sources PASS\n",
            (unsigned long long)bank.builds,(unsigned long long)bank.hits,(unsigned long long)bank.bytes_avoided);
        avp_gl_direct_bank_free_r798(&bank);avp_vk_packed_art_cache_dispose(&ac);
        printf("R792 highres: %llu pixels, resize, artwork mutation, draw failure and rebuild PASS\n",compared);
    }
    /* Destroy resources before forgetting the test cache; context otherwise
     * remains available for the other renderer fixtures. */
    assert(g->make(g->d,g->win,g->ctx));
    void (*db)(int,const unsigned*)=(__typeof__(db))g->getproc((const unsigned char*)"glDeleteBuffers");
    void (*dt)(int,const unsigned*)=(__typeof__(dt))g->getproc((const unsigned char*)"glDeleteTextures");
    void (*df)(int,const unsigned*)=(__typeof__(df))g->getproc((const unsigned char*)"glDeleteFramebuffers");
    void (*dr)(int,const unsigned*)=(__typeof__(dr))g->getproc((const unsigned char*)"glDeleteRenderbuffers");
    void (*dp)(unsigned)=(__typeof__(dp))g->getproc((const unsigned char*)"glDeleteProgram");
    void (*dq)(int,const unsigned*)=(__typeof__(dq))g->getproc((const unsigned char*)"glDeleteQueries");
    for(unsigned i=0;i<direct_cache.native_count;i++){dt(1,&direct_cache.native_groups[i].tex);}
    if(direct_cache.native_fb){df(1,&direct_cache.native_fb);}
    db(4,direct_cache.buf);dt(6,direct_cache.tex);df(1,&direct_cache.fb);dr(1,&direct_cache.rb);dq(4,direct_cache.queries);dp(direct_cache.prog);if(direct_cache.native_flat_prog)dp(direct_cache.native_flat_prog);if(direct_cache.native_wall_prog)dp(direct_cache.native_wall_prog);if(direct_cache.native_wall_opaque_prog)dp(direct_cache.native_wall_opaque_prog);assert(!g->error());avp_gl_native_unbind(g);avp_gl_direct_cache_forget_r792(&direct_cache);
#endif
    puts("R788 filtered reuse: 12 phases, exact world snapshots, changed scene/art rejection, pre-raster restoration and 36 GL readbacks");
    AvpGLFlatBilinearR785 bad={0};s.occlusion_enabled=0;
    s.anisotropic_taps=2;assert(!avp_gl_world_bilinear_build_r786(&s,state,&bad));s.anisotropic_taps=0;
    s.filter_mode=AVP_TEXFILTER_NEAREST_MIP;assert(!avp_gl_world_bilinear_build_r786(&s,state,&bad));s.filter_mode=AVP_TEXFILTER_BILINEAR;
    AvpGpuRgbImage *im=&state->panel_tex[11];im->alpha=malloc((size_t)im->width*im->height);assert(im->alpha);
    memset(im->alpha,127,(size_t)im->width*im->height);assert(!avp_gl_world_bilinear_build_r786(&s,state,&bad));assert(!bad.records&&!bad.count);
    AvpVkLayeredFrame rejected={0};assert(!avp_gl_filtered_frame_build_r787(&s,state,&rejected,&live_cache));assert(!rejected.filtered_records&&!rejected.cry_lut);
    avp_vk_layered_frame_dispose(&rejected);

    memset(im->alpha,0,(size_t)im->width*im->height);assert(avp_gl_world_bilinear_build_r786(&s,state,&bad));assert(bad.source_slots==1);
    for(size_t i=0;i<bad.count;i++)assert(bad.records[i].material==AVP_GL_BILINEAR_VOID_R785||(bad.records[i].material>>9)==10);
    avp_gl_flat_bilinear_dispose_r785(&bad);
    /* Source-backed transparent walls/floors leave black voids, which must
     * use the distinct filtered void sentinel for a non-neutral CLUT. */
    AvpVkLayeredFrame holes={0};assert(avp_gl_filtered_frame_build_r787(&s,state,&holes,&live_cache));
    assert(holes.geometry.source_pixels<holes.geometry.pixels);
    /* Fully transparent source is not uploaded, but remains part of the
     * exact reuse proof: a later alpha edit may uncover it. */
    assert(holes.shared_art[11]&&holes.pixels[11].words&&!holes.slots.slots[11].used);
    assert(avp_gl_filtered_frame_reuse_r788(&holes,&s,&s,state));
    im->alpha[0]=255;assert(!avp_gl_filtered_frame_reuse_r788(&holes,&s,&s,state));im->alpha[0]=0;
    assert(avp_gl_filtered_frame_reuse_r788(&holes,&s,&s,state));

    for(unsigned i=0;i<W*H;i++){
        AvpGLBilinearR785 r=holes.filtered_records[i];uint32_t rgb=0;
        if(r.material!=AVP_GL_BILINEAR_VOID_R785)assert(avp_world_gpu_opaque_bilinear(art[0],widths[0],heights[0],enc[0],lut,r.x&65535u,r.x>>16u,r.y&65535u,r.y>>16u,r.weights&2047u,r.weights>>11u,(int)(r.material&511u)-255,&rgb));
        live_overlay.world[i]=rgb;
    }
    int reused_holes=0;
    assert(avp_gl_filtered_frame_cached_matches_r788(&holes,live_overlay.world,W,W,H,&live_errors,&reused_holes)&&!reused_holes);
    AvpGLWorldEffects tint={0};tint.clut=(AvpDamagePresentationBlend){0,0x7121,256};tint.qconv=qconv;tint.qconv_size=131072;
    /* Explicitly test a nonblack CLUT void; if a particular synthetic QCONV
     * choice maps black to black, pick the first nonblack endpoint. */
    for(unsigned c=1;!(avp_damage_blend_pixel(0,tint.clut,qconv,131072)&0xffffffu)&&c<=65535u;c++)tint.clut.current=c;
    assert(avp_damage_blend_pixel(0,tint.clut,qconv,131072)&0xffffffu);
    avp_gl_world_clut_reference(live_overlay.world,W*H,tint.clut,qconv,131072,holes.cry_lut);
    memcpy(expected,live_overlay.world,W*H*4);assert(avp_hybrid_overlay_finish(&live_overlay,expected,W,75));
    assert(avp_gl_world_draw_tape_r774(g,live_gpu,&holes,&live_overlay,W,H,ww,wh,17,21,0,&tint,0));
    read_compare(g,expected,W,H,W,H,ww,wh,17,21,&tint);avp_gl_native_unbind(g);live_draws++;
    assert(avp_gl_world_draw_tape_r774(g,live_gpu,&holes,&live_overlay,W,H,ww,wh,17,21,0,&tint,9999u));
    assert(live_gpu->filtered_geometry==2);read_compare(g,expected,W,H,W,H,ww,wh,17,21,&tint);avp_gl_native_unbind(g);live_draws++;
    avp_vk_layered_frame_dispose(&holes);

    s.image[10].width++;assert(!avp_gl_world_bilinear_build_r786(&s,state,&bad));s.image[10].width--;
    for(unsigned k=0;k<2;k++){AvpGpuRgbImage *t=&state->panel_tex[10+k];free(t->rgb);free(t->cry16);free(t->alpha);free(art[k]);}
    avp_vk_packed_art_cache_dispose(&live_cache);avp_hybrid_overlay_destroy(&live_overlay);
    avp_gl_world_reset(live_gpu);free(live_gpu);free(qconv);
    printf("R787: %u production filtered/nearest compositor readbacks, exact CPU parity and transactional rejection PASS\n",live_draws);
    free(state);free(expected);avp_world_scene_destroy(&s);
    printf("R786: %u projected wall span samples, %u exact composed GPU draws, all 16 wall types, alpha/AF guards, depth on/off and ties PASS\n",pixels,draws);
}
static void run(AvpGLPresent *g,AvpGLWorld *cache,unsigned w,unsigned h,unsigned ww,unsigned wh){
    AvpWorldScenePacket scene={0};assert(avp_world_scene_init(&scene,w,h));
    scene.map_width=scene.map_height=8u;scene.maze=calloc(64u,8u);assert(scene.maze);scene.maze_capacity=512u;
    for(unsigned i=0;i<64u;i++){scene.maze[i*8u+4u]=1;scene.maze[i*8u+5u]=2;}
    for(unsigned i=0;i<sizeof(scene.flat_image)/sizeof(scene.flat_image[0]);i++)scene.flat_image[i]=AVP_WORLD_SCENE_INVALID_SLOT;
    scene.flat_image[1]=12;scene.flat_image[2]=13;
    for(unsigned i=0;i<sizeof(scene.wall_image)/sizeof(scene.wall_image[0]);i++)scene.wall_image[i]=10;
    scene.wall_image[3u<<3u]=11;
    scene.image[10]=(AvpWorldImageMeta){128,128,AVP_WORLD_IMAGE_CRY16_ALPHA8};
    scene.image[11]=(AvpWorldImageMeta){128,128,AVP_WORLD_IMAGE_RGB8_ALPHA8};
    scene.image[12]=(AvpWorldImageMeta){16,16,AVP_WORLD_IMAGE_RGB8_ALPHA8};
    scene.image[13]=(AvpWorldImageMeta){16,16,AVP_WORLD_IMAGE_CRY16_ALPHA8};
    scene.window_pair_loaded[0]=1;scene.wall_window_pair[3u<<3u]=0;
    for(unsigned i=0;i<128;i++){scene.window_pairs[0][2*i]=(uint8_t)-18;scene.window_pairs[0][2*i+1]=18;}
    scene.camera_x=scene.camera_y=3.5;scene.forward_x=1;scene.right_y=1;scene.focal=w/2.0;
    for(unsigned x=0;x<w;x++){
        if(x%2==0)assert(avp_world_scene_hit(&scene,x,1.0,.50,3u<<3u,0,0,0,0,h));
        assert(avp_world_scene_hit(&scene,x,2.0,.25,1,0,0,1,0,h));avp_world_scene_end_column(&scene,x,2.0);
    }
    assert(avp_world_scene_complete(&scene));
    uint8_t *cry_rgb=malloc(128*128*3),*window_rgb=malloc(128*128*3),*alpha=malloc(128*128),*flat_rgb=malloc(16*16*3),*flat_cry_rgb=malloc(16*16*3);
    uint16_t *cry=malloc(128*128*2),*flat_cry=malloc(16*16*2);
    assert(cry_rgb&&window_rgb&&alpha&&flat_rgb&&flat_cry_rgb&&cry&&flat_cry);
    for(unsigned i=0;i<128*128;i++){
        cry[i]=(uint16_t)(0x9a80u+i%127u);alpha[i]=255;cry_rgb[i*3]=cry_rgb[i*3+1]=cry_rgb[i*3+2]=0x66;
        window_rgb[i*3]=(uint8_t)i;window_rgb[i*3+1]=(uint8_t)(i/128);window_rgb[i*3+2]=0x39;
    }
    for(unsigned j=0;j<64;j++)alpha[j*128+64]=0;
    for(unsigned i=0;i<16*16;i++){flat_rgb[i*3]=(uint8_t)(i*13);flat_rgb[i*3+1]=(uint8_t)(i*7);flat_rgb[i*3+2]=(uint8_t)(i*3);flat_cry[i]=(uint16_t)(0xa480+i%64);memset(flat_cry_rgb+3*i,0x55,3);}
    AvpAvpGpuState *state=calloc(1,sizeof(*state));assert(state);
    state->panel_tex[10]=(AvpGpuRgbImage){128,128,cry_rgb,cry,NULL};
    state->panel_tex[11]=(AvpGpuRgbImage){128,128,window_rgb,NULL,alpha};
    state->panel_tex[12]=(AvpGpuRgbImage){16,16,flat_rgb,NULL,NULL};
    state->panel_tex[13]=(AvpGpuRgbImage){16,16,flat_cry_rgb,flat_cry,NULL};
    uint32_t *expected=malloc((size_t)w*h*4u);uint8_t *rgba=malloc((size_t)w*h*4u);assert(expected&&rgba);
    AvpHybridOverlay overlay={0};assert(avp_hybrid_overlay_ensure(&overlay,w,h));
    AvpVkPackedArtCache art_cache={0};
    uint32_t prior_art_ids[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    for(unsigned pass=0;pass<4;pass++){
        AvpVkLayeredFrame f={0};
        if(pass==2)for(unsigned i=0;i<128*128;i++)window_rgb[3*i+2]^=0x75;
        if(pass==3)scene.camera_y+=0.125;
        const uint64_t hits_before=art_cache.hits,misses_before=art_cache.misses;
        assert(avp_vk_layered_frame_build_cached(&scene,state,&f,&art_cache));
        if(pass==0)r732_reuse_test(&f,&scene,state);
        for(unsigned slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++)if(f.pixels[slot].words){
            const uint32_t id=avp_vk_layered_frame_art_id_r775(&f,slot);assert(id);
            if(pass&&prior_art_ids[slot])assert((id!=prior_art_ids[slot])==(pass==2&&slot==11));
            prior_art_ids[slot]=id;
        }
        assert(!avp_vk_layered_frame_art_id_r775(&f,AVP_WORLD_SCENE_IMAGE_SLOTS));
        f.validated_build=0;assert(!avp_vk_layered_frame_art_id_r775(&f,10));f.validated_build=1;
        AvpVkLayeredFrame baseline={0};assert(avp_vk_layered_frame_build(&scene,state,&baseline));
        const uint32_t *canonical=avp_world_gpu_shared_cry_lut_r776();
        if(canonical)assert(f.cry_lut==canonical&&baseline.cry_lut==canonical&&!f.owned_cry_lut&&!baseline.owned_cry_lut);
        else assert(f.owned_cry_lut==f.cry_lut&&baseline.owned_cry_lut==baseline.cry_lut);
        uint32_t *private_lut=malloc(65536u*4u);assert(private_lut&&avp_world_gpu_build_cry_lut(private_lut,65536u));
        assert(!memcmp(f.cry_lut,private_lut,65536u*4u));free(private_lut);
        assert(f.geometry.bytes==baseline.geometry.bytes&&!memcmp(f.geometry.data,baseline.geometry.data,f.geometry.bytes));
        assert(!avp_vk_layered_frame_art_id_r775(&baseline,10));
        assert(f.slots.used_count==baseline.slots.used_count);
        for(unsigned slot=0;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++)if(baseline.pixels[slot].words){
            assert(f.pixels[slot].words&&f.pixels[slot].width==baseline.pixels[slot].width&&f.pixels[slot].height==baseline.pixels[slot].height);
            assert(!memcmp(f.pixels[slot].words,baseline.pixels[slot].words,(size_t)f.pixels[slot].width*f.pixels[slot].height*4u));
        }
        avp_vk_layered_frame_dispose(&baseline);
        if(pass==1)assert(art_cache.hits>hits_before&&art_cache.misses==misses_before);
        if(pass==2)assert(art_cache.hits>hits_before&&art_cache.misses==misses_before+1);
        assert(f.layers.portal_columns&&f.layers.window_columns&&f.masked_pixels&&f.wall_coverage_pixels&&f.slots.used_count>=3);
        assert(avp_vk_layered_frame_validate(&f));
        assert(avp_vk_layered_frame_oracle_make(&f,AVP_VK_WALL_PIXEL_RGBA8,rgba,(size_t)w*h*4u));
        for(size_t i=0;i<(size_t)w*h;i++){
            overlay.world[i]=((uint32_t)rgba[4*i]<<16)|((uint32_t)rgba[4*i+1]<<8)|rgba[4*i+2];
            expected[i]=i%13==pass?0x29abcfu:overlay.world[i];
        }
        assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
        uint32_t errors=0;assert(avp_vk_layered_frame_validated_tape_matches_world(&f,overlay.world,w,w,h,&errors)&&!errors);
        r733_parity_test(&f,overlay.world,w,h);
        r734_raster_test(&f,&scene,state,overlay.world);
        if(pass==0&&!cache->ready)r769_init_recovery(g,&f,&overlay,expected,w,h,ww,wh);
        unsigned prev_up=cache->uploads,prev_reuse=cache->reuses;
        unsigned prev_geom_up=cache->geometry_uploads,prev_geom_reuse=cache->geometry_reuses;
        unsigned prev_fg_up=cache->foreground_uploads,prev_fg_reuse=cache->foreground_reuses;
        unsigned dims[][6]={{w,h,ww,wh,0,0},{203,157,ww,wh,17,21},{7,11,ww,wh,190,100},{320,240,ww,wh,40,30}};
        const uint64_t serial=1u+pass;
        uint64_t skip_pack=cache->tape_pack_skips,skip_art=cache->tape_art_skips,skip_lut=cache->tape_lut_skips,skip_bytes=cache->tape_bytes_avoided;
        uint64_t source_bytes=(uint64_t)w*h*16u+65536u*4u;
        for(unsigned k=0;k<f.slots.used_count;k++){
            const AvpVkWallPixelSource *a=&f.pixels[f.slots.order[k]];
            source_bytes+=(uint64_t)a->width*a->height*4u;
        }
        const uint64_t cross_before=cache->cross_tape_art_skips,cross_bytes=cache->cross_tape_art_bytes;
        const uint64_t cross_lut_before=cache->cross_tape_lut_skips;
        const unsigned cross_lut_want=cache->lut_canonical&&cache->lut_copy&&cache->lut_tape_serial!=serial;
        unsigned cross_want=0;uint64_t bytes_want=0;
        for(unsigned i=0;i<f.slots.used_count;i++){
            unsigned k=f.slots.order[i];const AvpGLWorldTexture *t=&cache->slot[k];
            if(t->tex&&t->copy&&t->art_id&&t->art_id==avp_vk_layered_frame_art_id_r775(&f,k)){
                cross_want++;bytes_want+=(uint64_t)t->w*t->h*4u;
            }
        }
        if(pass==1||pass==3)assert(cross_want==f.slots.used_count);
        if(pass==2)assert(cross_want==f.slots.used_count-1u);
        for(unsigned k=0;k<4;k++){
            const unsigned *d=dims[k];
            assert(avp_gl_world_draw_tape_r774(g,cache,&f,&overlay,d[0],d[1],d[2],d[3],d[4],d[5],0,NULL,serial));
            read_compare(g,expected,w,h,d[0],d[1],d[2],d[3],d[4],d[5],NULL);
            avp_gl_native_unbind(g);
        }
        assert(cache->tape_pack_skips==skip_pack+3&&cache->tape_art_skips==skip_art+3*f.slots.used_count&&cache->tape_lut_skips==skip_lut+3);
        assert(cache->tape_bytes_avoided==skip_bytes+3*source_bytes);
        assert(cache->cross_tape_lut_skips==cross_lut_before+cross_lut_want);
        assert(cache->cross_tape_art_skips==cross_before+cross_want&&cache->cross_tape_art_bytes==cross_bytes+bytes_want);
        printf("R775 pass %u: %u cross-tape comparisons avoided (%llu bytes)\n",pass,cross_want,(unsigned long long)bytes_want);
        printf("R774 certified tape %ux%u pass %u: 4 exact frames, 3 geometry packs and %u art comparisons and 3 CRY comparisons avoided (%llu logical bytes)\n",w,h,pass,3*f.slots.used_count,(unsigned long long)(3*source_bytes));
        assert(cache->foreground_uploads==prev_fg_up+1&&cache->foreground_reuses==prev_fg_reuse+3);
        if(pass==1)assert(cache->uploads==prev_up&&cache->reuses-prev_reuse==4*f.slots.used_count);
        if(pass==2)assert(cache->uploads-prev_up==1);
        if(pass==1||pass==2)assert(cache->geometry_uploads==prev_geom_up&&cache->geometry_reuses-prev_geom_reuse==4);
        if(pass==0||pass==3)assert(cache->geometry_uploads-prev_geom_up==1&&cache->geometry_reuses-prev_geom_reuse==3);
        if(pass==0){
            /* Non-certified packets must never use the shortcut even if the
             * caller gives a serial. A failed GL submission invalidates all
             * tokens; a retry rechecks the source before establishing them. */
            skip_pack=cache->tape_pack_skips;skip_art=cache->tape_art_skips;skip_lut=cache->tape_lut_skips;
            for(unsigned phase=0;phase<4;phase++){
                f.validated_build=phase!=0;
                if(phase==2){r772_real_draw=g->draw;g->draw=r772_bad_draw;}
                int ok=avp_gl_world_draw_tape_r774(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL,serial);
                if(phase==2){
                    g->draw=r772_real_draw;assert(!ok&&!cache->geometry_tape_serial&&!cache->lut_tape_serial&&!cache->lut_canonical);
                    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)assert(!cache->slot[k].tape_serial&&!cache->slot[k].art_id);
                    /* The first art bind may have succeeded before the draw
                     * error. Only count the successful skip prefix. */
                    skip_pack=cache->tape_pack_skips;skip_art=cache->tape_art_skips;skip_lut=cache->tape_lut_skips;
                    continue;
                }
                assert(ok);read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
                assert(cache->tape_pack_skips==skip_pack&&cache->tape_art_skips==skip_art&&cache->tape_lut_skips==skip_lut);
            }
            f.validated_build=1;
            puts("R774: untrusted serial, renewed certification, injected draw error and exact retry PASS");
            r765_axes_test(g,cache,&f,&overlay,expected,w,h,ww,wh);r769_ratio_draws(g,cache,&f,&overlay,expected,w,h,ww,wh);
            if(canonical){
                /* A private table, even on a certified tape, must not alias
                 * the canonical GPU upload. Read every word after switching. */
                uint32_t *custom=malloc(65536u*4u),*out=malloc(65536u*4u);assert(custom&&out);
                memcpy(custom,canonical,65536u*4u);custom[0]^=0xffffffu;custom[65535]^=0xffffffu;
                AvpVkLayeredFrame alt=f;alt.cry_lut=alt.owned_cry_lut=custom;
                void (AVP_GL_CALL *gettex)(unsigned,int,unsigned,unsigned,void*)=
                    (__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");assert(gettex);
                uint64_t before=cache->cross_tape_lut_skips;
                for(unsigned phase=0;phase<4;phase++){
                    const AvpVkLayeredFrame *src=phase==1?&alt:&f;
                    assert(avp_gl_world_draw_tape_r774(g,cache,src,&overlay,203,157,ww,wh,17,21,0,NULL,1000u+phase));
                    cache->dispatch.active(0x84c2);g->bindtex(0x0de1,cache->lut);
                    gettex(0x0de1,0,0x8d94,0x1405,out);assert(!g->error()&&!memcmp(out,src->cry_lut,65536u*4u));
                    cache->dispatch.active(0x84c0);g->bindtex(0x0de1,g->tex);
                    assert(cache->lut_canonical==(phase!=1));
                    assert(cache->cross_tape_lut_skips==before+(phase==3));
                    if(phase!=1)read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);
                    avp_gl_native_unbind(g);
                }
                free(custom);free(out);
                puts("R776: canonical/private/canonical GL LUT transitions, 262144 exact words, cross-tape reuse PASS");
            }

        }
        /* malformed geometry and invalid foreground are rejected. */
        assert(!avp_gl_world_draw(g,cache,&f,&overlay,w,h,UINT_MAX,wh,0,0,0,NULL));
        assert(!avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,UINT_MAX,0,0,0,NULL));
        f.geometry.bytes--;assert(!avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,wh,0,0,0,NULL));f.geometry.bytes++;
        overlay.valid=0;assert(!avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,wh,0,0,0,NULL));overlay.valid=1;
        /* A real final-frame presenter draw after world must restore state. */
        uint32_t px=0x123456;assert(avp_gl_draw_r702(g,&px,1,1,ww,wh,0,0,0));read_compare(g,&px,1,1,1,1,ww,wh,0,0,NULL);avp_gl_native_unbind(g);
        if(pass==2){
            for(unsigned style=0;style<AVP_SCAN_STYLE_COUNT;style++){
                AvpGLWorldEffects e={0};e.scan=(AvpPcScanlines){1,style,1+style%5,2+style%7,35+style*5,style};
                e.vignette=style*9;e.crosshair_x=104+(int)style-6;e.crosshair_y=78;e.crosshair_unit=1+(int)style%3;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,&e));
                read_compare(g,expected,w,h,203,157,ww,wh,17,21,&e);avp_gl_native_unbind(g);
            }
            /* R766: coefficient cache changes and reuse, disabled settings,
             * both extremes of the valid period and phase, all styles. */
            for(unsigned style=0;style<AVP_SCAN_STYLE_COUNT;style++){
                const unsigned shapes[][4]={{1,1,1,31},{16,16,100,31},{16,1,67,0},{1,16,99,16},{8,7,50,14}};
                for(unsigned k=0;k<sizeof(shapes)/sizeof(shapes[0]);k++){
                    const unsigned *v=shapes[k];AvpGLWorldEffects e={0};
                    e.scan=(AvpPcScanlines){1,style,v[0],v[1],v[2],v[3]};
                    uint64_t old=cache->scan_cycle_uploads;
                    for(unsigned repeat=0;repeat<4;repeat++){
                        if(repeat==2)e.scan.enabled=0;
                        if(repeat==3)e.scan.enabled=1;
                        assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,&e));
                        assert(cache->scan_cycle_uploads==old+1);
                        read_compare(g,expected,w,h,203,157,ww,wh,17,21,&e);avp_gl_native_unbind(g);
                    }
                }
            }
            printf("R766: 240 exact scanline cycle/cache fixtures, %llu RGB pixels\n",240ull*ww*wh);
            /* R768: every period, all styles, varied phase and strength.
             * Include tiny and larger odd output dimensions, plus downsampling. */
            for(unsigned period=2;period<=32;period++)for(unsigned style=0;style<AVP_SCAN_STYLE_COUNT;style++){
                unsigned thickness=period>16?period-16:1;
                AvpGLWorldEffects e={0};e.scan=(AvpPcScanlines){1,style,thickness,period-thickness,1+(period*style+37)%100,(period+style*3)%32};
                unsigned dw=style%3==0?7:203,dh=style%3==0?11:157;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,dw,dh,ww,wh,17,21,0,&e));
                read_compare(g,expected,w,h,dw,dh,ww,wh,17,21,&e);avp_gl_native_unbind(g);
            }
            printf("R768: 372 all-period/all-style scanline fixtures, %llu RGB pixels\n",372ull*ww*wh);
            /* R767: every legal strength, odd/scaled viewport, combined effects,
             * no redundant uniform writes across disable/re-enable or resize. */
            for(unsigned strength=1;strength<=100;strength++){
                AvpGLWorldEffects e={0};e.vignette=strength;
                e.scan=(AvpPcScanlines){1,strength%AVP_SCAN_STYLE_COUNT,3,5,48,2};
                e.crosshair_x=101;e.crosshair_y=78;e.crosshair_unit=1;
                uint64_t old=cache->vignette_curve_uploads;
                for(unsigned repeat=0;repeat<4;repeat++){
                    e.vignette=repeat==2?0:strength;
                    unsigned dw=repeat==1?202:203,dh=repeat==1?156:157;
                    assert(avp_gl_world_draw(g,cache,&f,&overlay,dw,dh,ww,wh,17,21,0,&e));
                    assert(cache->vignette_curve_uploads==old+1);
                    read_compare(g,expected,w,h,dw,dh,ww,wh,17,21,&e);avp_gl_native_unbind(g);
                }
            }
            printf("R767: 400 exact vignette curve/cache fixtures, %llu RGB pixels\n",400ull*ww*wh);
            puts("PASS all 12 scanline styles, vignette strengths, and moving crosshair exact");
            const int centers[][2]={{101,78},{0,0},{202,156},{0,78},{101,156},{-3,78},{206,78},{-40,78},{101,200}};
            uint64_t area=cache->crosshair_scissor_pixels;
            for(int unit=1;unit<=3;unit++)for(unsigned c=0;c<sizeof(centers)/sizeof(centers[0]);c++){
                AvpGLWorldEffects e={0};e.crosshair_unit=unit;e.crosshair_x=centers[c][0];e.crosshair_y=centers[c][1];
                uint64_t want=0;
                for(int yy=0;yy<157;yy++)for(int xx=0;xx<203;xx++)
                    if(abs(xx-e.crosshair_x)<=5*unit&&abs(yy-e.crosshair_y)<=5*unit)want++;
                uint64_t prev=cache->crosshair_scissor_pixels;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,&e));
                assert(cache->crosshair_scissor_pixels-prev==want);
                read_compare(g,expected,w,h,203,157,ww,wh,17,21,&e);avp_gl_native_unbind(g);
            }
            printf("R712 reticle: 27 exact readbacks, %llu clipped pixels vs %u viewport pixels (offscreen draws omitted)\n",(unsigned long long)(cache->crosshair_scissor_pixels-area),27u*203u*157u);

            /* QCONV data is synthetic and changes mid-run to exercise exact
             * cache invalidation, independent of any retail ROM. */
            uint8_t *qconv=malloc(131072u);assert(qconv);
            for(unsigned i=0;i<131072u;i++)qconv[i]=(uint8_t)((i*73u)^(i>>8u)^(i>>16u));
            const AvpDamagePresentationBlend blends[]={
                {0,0x7121,256},{0x5035,0,0},{0,0x7f81,128},
                {0x7f81,0xa053,127},{0x3080,0x3080,17},{0x7121,0,255},
                {0xffff,0x1234,256},{0,0,256},{0,0x7121,256},
                {0x7f81,0xa053,1},{0x7f81,0xa053,63},{0x7f81,0xa053,64},
                {0x7f81,0xa053,129},{0x7f81,0xa053,192},{0x7f81,0xa053,254},{0,0,256}};
            const uint64_t reciprocal_expected=cache->clut_reciprocal_uploads+!cache->uniform_valid[AVP_GL_UNI_clut_reciprocal];
            for(unsigned b=0;b<sizeof(blends)/sizeof(blends[0]);b++){
                if(b==4)for(unsigned i=0;i<131072u;i++)qconv[i]^=0xa5;
                AvpGLWorldEffects e={0};e.clut=blends[b];e.qconv=qconv;e.qconv_size=131072u;
                e.scan=(AvpPcScanlines){1,b%12,3,5,48,b};e.vignette=33;
                e.crosshair_x=100;e.crosshair_y=78;e.crosshair_unit=2;
                for(size_t i=0;i<(size_t)w*h;i++)
                    overlay.world[i]=((uint32_t)rgba[4*i]<<16)|((uint32_t)rgba[4*i+1]<<8)|rgba[4*i+2];
                avp_gl_world_clut_reference(overlay.world,(size_t)w*h,e.clut,qconv,131072u,f.cry_lut);
                for(size_t i=0;i<(size_t)w*h;i++){
                    const uint32_t raw=((uint32_t)rgba[4*i]<<16)|((uint32_t)rgba[4*i+1]<<8)|rgba[4*i+2];
                    const uint32_t modified=avp_damage_blend_pixel(raw,e.clut,qconv,131072u);
                    assert(overlay.world[i]==modified);
                    expected[i]=i%13==b?0x29abcfu:modified;
                }
                assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
                const uint64_t pack_before=cache->tape_pack_skips,art_before=cache->tape_art_skips,lut_before=cache->tape_lut_skips;
                assert(avp_gl_world_draw_tape_r774(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,&e,serial));
                read_compare(g,expected,w,h,203,157,ww,wh,17,21,&e);
                assert(cache->tape_pack_skips==pack_before+(b!=0));
                assert(cache->tape_art_skips==art_before+(b!=0)*f.slots.used_count);
                assert(cache->tape_lut_skips==lut_before+(b!=0));
                if(avp_gl_world_clut_active(e.clut))assert(cache->qconv_copy&&!memcmp(cache->qconv_copy,qconv,131072u));
                assert(cache->clut_reciprocal_uploads==reciprocal_expected);
                if(b==0){
                    void (AVP_GL_CALL *getuniform)(unsigned,int,int*)=
                        (__typeof__(getuniform))g->getproc((const unsigned char*)"glGetUniformiv");assert(getuniform);
                    for(unsigned i=0;i<256;i++){
                        char name[64];snprintf(name,sizeof(name),"clut_reciprocal[%u]",i);
                        int loc=cache->dispatch.location(cache->program,name),actual=-1;assert(loc>=0);
                        getuniform(cache->program,loc,&actual);assert(actual==(i?(int)(65280u/i):0));
                    }
                    assert(!g->error());
                }
                avp_gl_native_unbind(g);
                if(b==0){e.qconv_size=131071u;assert(!avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,&e));}
            }
            puts("R770/R774: 256 actual GL reciprocal uniforms, 16 exact certified-tape CLUT draws, independent QCONV mutation and disable/re-enable reuse PASS");
            free(qconv);
            /* Small changing foreground rectangles must not sample stale
             * texels outside the uploaded box, even when downsampled. */
            for(unsigned b=0;b<4;b++){
                for(size_t i=0;i<(size_t)w*h;i++)expected[i]=overlay.world[i];
                if(b<3){unsigned sx=b==0?0:w-1u,sy=b==1?0:h-1u;
                    expected[(size_t)sy*w+sx]=overlay.world[(size_t)sy*w+sx]^0xffffffu;
                }
                assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
                uint64_t prev_fg=cache->foreground_bytes;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
                assert(cache->foreground_bytes-prev_fg==(b<3?4u:0u));
                read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
                prev_fg=cache->foreground_bytes;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,7,11,ww,wh,190,100,0,NULL));
                assert(cache->foreground_bytes==prev_fg);
                read_compare(g,expected,w,h,7,11,ww,wh,190,100,NULL);avp_gl_native_unbind(g);
            }
            /* R710: two fixed anchors hold the foreground box constant.
             * Exercise opaque changes, transparent clearing, and a multi-row
             * dirty box before shrinking the overlay to empty again. */
            for(size_t i=0;i<(size_t)w*h;i++)expected[i]=overlay.world[i];
            expected[0]^=0xffffffu;expected[(size_t)w*h-1u]^=0xffffffu;
            assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
            assert(avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,wh,0,0,0,NULL));
            read_compare(g,expected,w,h,w,h,ww,wh,0,0,NULL);avp_gl_native_unbind(g);
            size_t mid=(size_t)(h/2u)*w+w/2u;
            uint64_t fg_bytes=cache->foreground_bytes;
            unsigned fg_partial=cache->foreground_partial_uploads;
            r773_fg_real_pixelstore=cache->dispatch.pixelstore;cache->dispatch.pixelstore=r773_fg_pixelstore;
            for(unsigned q=0;q<4;q++){
                r773_fg_stride_calls=0;expected[mid]^=0xffffffu;
                if(q>=2)expected[mid+2u+w]^=0xffffffu;
                assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
                assert(avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,wh,0,0,0,NULL));
                assert(cache->foreground_bytes-fg_bytes==(q<2?4u:24u));
                assert(r773_fg_stride_calls==(q<2?0u:2u));
                assert(cache->foreground_partial_uploads==++fg_partial);
                fg_bytes=cache->foreground_bytes;
                read_compare(g,expected,w,h,w,h,ww,wh,0,0,NULL);avp_gl_native_unbind(g);
            }
            cache->dispatch.pixelstore=r773_fg_real_pixelstore;
            puts("R773 foreground: single-row stride omission and multi-row stride retention PASS");
            printf("R710 dirty foreground: 56 bytes vs %llu full-box bytes, opaque writes and transparent clears exact\n",(unsigned long long)w*h*4u*4u);
            for(size_t i=0;i<(size_t)w*h;i++)expected[i]=overlay.world[i];
            assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
            /* R758: actual draw/readback for a stationary row whose box
             * shrinks, grows and moves. Stale texels outside it must never
             * appear, including under inverse-nearest downsampling. */
            const unsigned yy=h/2u;
            const unsigned boxes[][2]={{2,w-2},{3,w-3},{3,w-2},{4,w-1},{4,w-1}};
            const unsigned want_bytes[]={0,0,4,4,4};
            uint64_t move_bytes=0,baseline_bytes=0;
            for(unsigned q=0;q<5;q++){
                memcpy(expected,overlay.world,(size_t)w*h*4u);
                for(unsigned xx=boxes[q][0];xx<boxes[q][1];xx++)expected[(size_t)yy*w+xx]^=0xffffffu;
                if(q==4)expected[(size_t)yy*w+w/2u]^=0x10101u;
                assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
                assert(overlay.min_x==boxes[q][0]&&overlay.max_x==boxes[q][1]&&overlay.min_y==yy&&overlay.max_y==yy+1);
                uint64_t prev=cache->foreground_bytes;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
                if(q){assert(cache->foreground_bytes-prev==want_bytes[q]);move_bytes+=want_bytes[q];baseline_bytes+=(boxes[q][1]-boxes[q][0])*4u;}
                read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
                prev=cache->foreground_bytes;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,7,11,ww,wh,190,100,0,NULL));
                assert(cache->foreground_bytes==prev);
                read_compare(g,expected,w,h,7,11,ww,wh,190,100,NULL);avp_gl_native_unbind(g);
            }
            printf("R758 moved foreground: 10 exact draws, %llu bytes across four updates (full-box equivalent %llu)\n",(unsigned long long)move_bytes,(unsigned long long)baseline_bytes);
            /* R759: bottom-edge resizing preserves the packed row layout.
             * Verify both upload traffic and actual CPU snapshot writes. */
            const unsigned x0=2,x1=w-2,y0=2;
            const unsigned ends[]={h-2,h/2,h/2+1,h/2+1,h-2};
            for(unsigned q=0;q<5;q++){
                memcpy(expected,overlay.world,(size_t)w*h*4u);
                for(unsigned sy=y0;sy<ends[q];sy++)for(unsigned sx=x0;sx<x1;sx++)
                    expected[(size_t)sy*w+sx]^=0xffffffu;
                if(q==3)expected[(size_t)(y0+1)*w+x0+1]^=0x10101u;
                assert(avp_hybrid_overlay_finish(&overlay,expected,w,100));
                assert(overlay.min_x==x0&&overlay.max_x==x1&&overlay.min_y==y0&&overlay.max_y==ends[q]);
                uint64_t prev=cache->foreground_bytes,cpu=cache->foreground_snapshot_bytes;
                assert(avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,wh,0,0,0,NULL));
                if(q){
                    uint64_t bytes=q==1?0:q==2?(uint64_t)(x1-x0)*4:q==3?4:(uint64_t)(ends[q]-y0-1)*(x1-x0)*4;
                    if(q==4){ /* restore changed interior pixel and extend bottom */
                        bytes=(uint64_t)(ends[q]-(y0+1))*(x1-x0)*4;
                    }
                    assert(cache->foreground_bytes-prev==bytes);
                    assert(cache->foreground_snapshot_bytes-cpu==bytes);
                }
                read_compare(g,expected,w,h,w,h,ww,wh,0,0,NULL);avp_gl_native_unbind(g);
                assert(cache->fg_valid);
                for(unsigned sy=y0;sy<ends[q];sy++)assert(!memcmp(cache->fg_copy+(size_t)(sy-y0)*(x1-x0),
                    overlay.foreground+(size_t)sy*w+x0,(x1-x0)*4u));
            }
            printf("R759 vertical foreground: 5 exact draws, shrink without CPU writes, growth and dirty writes exact\n");
            memcpy(expected,overlay.world,(size_t)w*h*4u);
            assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
            /* One changed reference must upload precisely one RGBA16UI
             * texel, including restoring the original reference. This is
             * a deliberate upload-layer fixture, not a valid scene edit. */
            size_t at=0;while(at<(size_t)w*h&&!expected[at])at++;
            assert(at<(size_t)w*h&&!overlay.changed);
            uint8_t *one=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES+at*16u;
            assert(avp_gl_world_le32(one)!=AVP_VK_FLAT_NO_IMAGE);
            uint8_t old_slot[4];memcpy(old_slot,one,4);
            uint32_t old_rgb=expected[at];
            uint64_t geom_bytes=cache->geometry_bytes;
            unsigned partial=cache->geometry_partial_uploads;
            memset(one,0xff,4);expected[at]=0;
            assert(avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,wh,0,0,0,NULL));
            assert(cache->geometry_bytes==geom_bytes+8u&&cache->geometry_partial_uploads==partial+1);
            read_compare(g,expected,w,h,w,h,ww,wh,0,0,NULL);avp_gl_native_unbind(g);
            memcpy(one,old_slot,4);expected[at]=old_rgb;
            assert(avp_gl_world_draw(g,cache,&f,&overlay,w,h,ww,wh,0,0,0,NULL));
            assert(cache->geometry_bytes==geom_bytes+16u&&cache->geometry_partial_uploads==partial+2);
            read_compare(g,expected,w,h,w,h,ww,wh,0,0,NULL);avp_gl_native_unbind(g);
            puts("PASS one-reference dirty upload and restore, exactly 8 bytes each; exact foreground reuse");
            /* Corrupt only the private upload test record. Restore the wire
             * before any subsequent use. The cache must force a fresh upload. */
            uint8_t *bad=f.geometry.data+AVP_VK_FLAT_HEADER_BYTES+12;
            uint8_t saved[4];memcpy(saved,bad,4);memset(bad,0x55,4);
            assert(!avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
            memcpy(bad,saved,4);
            unsigned prev=cache->geometry_uploads;
            assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
            assert(cache->geometry_uploads==prev+1);
            read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
            puts("PASS compact geometry reuse/invalidation, sparse foreground, zero foreground, stale-pixel exclusion");
            puts("PASS 10 CLUT blends, QCONV mutation, neutral reset, and combined effects exact");

            double t=seconds();unsigned n=12;void (AVP_GL_CALL *finish)(void)=(__typeof__(finish))g->getproc((const unsigned char*)"glFinish");assert(finish);
            uint64_t lookups=cache->uniform_lookups,writes=cache->uniform_writes,reuses=cache->uniform_reuses;
            uint64_t params=cache->texture_parameter_writes;
            uint64_t dispatch_lookups=cache->dispatch_lookups,limit_queries=cache->limit_queries;
            for(unsigned k=0;k<n;k++){assert(avp_gl_world_draw(g,cache,&f,&overlay,320,240,ww,wh,40,30,0,NULL));finish();avp_gl_native_unbind(g);}
            assert(lookups==AVP_GL_UNI_COUNT&&cache->uniform_lookups==lookups);
            assert(cache->texture_parameter_writes==params);
            assert(dispatch_lookups==11u&&cache->dispatch_lookups==dispatch_lookups);
            assert(limit_queries==1u&&cache->limit_queries==limit_queries);
            printf("R731 dispatch: %u cached draws, zero entry-point lookups and zero limit queries\n",n);
            printf("R712 texture state: %u cached submissions, zero sampler parameter writes\n",n);
            assert(cache->uniform_reuses-reuses>cache->uniform_writes-writes);
            printf("R709 cached submissions: %u draws, %llu lookups, %llu writes, %llu skipped writes\n",n,
                (unsigned long long)(cache->uniform_lookups-lookups),
                (unsigned long long)(cache->uniform_writes-writes),
                (unsigned long long)(cache->uniform_reuses-reuses));
            fprintf(stderr,"BENCH %ux%u -> 320x240, %u cached submissions %.3f ms/frame (GL finish; excludes CPU capture)\n",w,h,n,1000*(seconds()-t)/n);
        }
        /* Establish certified IDs after mutable diagnostic draws, then prove
         * a distinct immutable tape can reuse them with no extra uploads. */
        assert(avp_gl_world_draw_tape_r774(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL,100u+pass));
        read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
        if(pass==3){
            AvpVkPackedArtCache fresh={0};AvpVkLayeredFrame other={0};
            assert(avp_vk_layered_frame_build_cached(&scene,state,&other,&fresh));
            for(unsigned i=0;i<other.slots.used_count;i++){
                unsigned k=other.slots.order[i];uint32_t id=avp_vk_layered_frame_art_id_r775(&other,k);
                assert(id&&id!=prior_art_ids[k]);
            }
            avp_vk_packed_art_cache_dispose(&fresh); /* live frame still owns entries */
            uint64_t before=cache->cross_tape_art_skips;unsigned up=cache->uploads;
            assert(avp_gl_world_draw_tape_r774(g,cache,&other,&overlay,203,157,ww,wh,17,21,0,NULL,150));
            read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
            assert(cache->cross_tape_art_skips==before&&cache->uploads==up);
            avp_vk_layered_frame_dispose(&other);
            puts("R775 independent cache/disposal: new IDs, exact conservative comparison, no uploads PASS");
        }
        printf("PASS %ux%u pass %u: %u slots, %u masked pixels, 4 scaled/letterboxed frames exact, uploads %u reuse %u\n",w,h,pass,f.slots.used_count,f.masked_pixels,cache->uploads,cache->reuses);
        avp_vk_layered_frame_dispose(&f);
    }
    /* R783: alternate full RGB with source-world in the same GL context.
     * The full-frame upload must invalidate the sparse overlay snapshot.
     * Zero alpha is opaque here; varied nonzero alpha must not affect RGB. */
    {
        AvpVkLayeredFrame f={0};assert(avp_vk_layered_frame_build_cached(&scene,state,&f,&art_cache));
        uint32_t rgb[19*13];for(unsigned i=0;i<19*13;i++)rgb[i]=((i*104729u)&0xffffffu) | ((i%3u?0u:0xa5u)<<24u);
        const unsigned dims[][6]={{19,13,19,13,0,0},{19,13,203,157,17,21},{7,11,5,9,3,4},{19,13,ww,wh,0,0}};
        uint64_t bytes=cache->complete_upload_bytes;
        for(unsigned k=0;k<4;k++){
            const unsigned *d=dims[k];AvpGLWorldEffects e={0};
            e.scan=(AvpPcScanlines){1,10,3,5,48,2};e.vignette=57;
            e.crosshair_x=d[2]/2;e.crosshair_y=d[3]/2;e.crosshair_unit=2;
            assert(avp_gl_complete_draw_r783(g,cache,rgb,d[0],d[1],d[2],d[3],ww,wh,d[4],d[5],0,&e));
            assert(!cache->fg_valid);bytes+=(uint64_t)d[0]*d[1]*4u;
            assert(cache->complete_upload_bytes==bytes);
            read_compare(g,rgb,d[0],d[1],d[2],d[3],ww,wh,d[4],d[5],&e);avp_gl_native_unbind(g);
            assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
            read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
        }
        { AvpGLWorldEffects e={.cache_modal_rgb_r836=1};
          uint64_t b=cache->complete_upload_bytes,r=cache->modal_rgb_reuses_r836;
          for(unsigned k=0;k<6;k++){
            if(k==2)rgb[19*5+3]^=0xff;
            if(k==3){assert(avp_gl_complete_draw_r783(g,cache,expected,w,h,203,157,ww,wh,17,21,0,NULL));avp_gl_native_unbind(g);b+=(uint64_t)w*h*4u;}
            if(k==4){r772_real_draw=g->draw;g->draw=r772_bad_draw;
              assert(!avp_gl_complete_draw_r783(g,cache,rgb,19,13,203,157,ww,wh,17,21,0,&e));g->draw=r772_real_draw;
              assert(!cache->modal_rgb_valid_r836);r++;}
            assert(avp_gl_complete_draw_r783(g,cache,rgb,19,13,203,157,ww,wh,17,21,0,&e));
            if(k==0||k==3||k==4)b+=19u*13u*4u;else if(k==2)b+=19u*4u;else r++;
            assert(cache->complete_upload_bytes==b&&cache->modal_rgb_reuses_r836==r);
            assert(!cache->fg_valid&&cache->modal_rgb_valid_r836);
            read_compare(g,rgb,19,13,203,157,ww,wh,17,21,&e);avp_gl_native_unbind(g);
          }
          assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
          read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
          assert(!cache->modal_rgb_valid_r836);
          puts("R836 modal RGB: unchanged, dirty row, overwrite, failed draw, sparse restore PASS");
        }
        /* Same-size opaque upload must also invalidate old sparse content. */
        const uint32_t *same=expected;
        assert(cache->fg_w==w&&cache->fg_h==h&&cache->fg_valid);
        assert(avp_gl_complete_draw_r783(g,cache,same,w,h,203,157,ww,wh,17,21,0,NULL));
        assert(!cache->fg_valid);read_compare(g,same,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
        assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
        read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
        assert(!avp_gl_complete_draw_r783(g,cache,NULL,19,13,203,157,ww,wh,17,21,0,NULL));
        assert(!avp_gl_complete_draw_r783(g,cache,rgb,0,13,203,157,ww,wh,17,21,0,NULL));
        assert(!avp_gl_complete_draw_r783(g,cache,rgb,19,13,ww+1,157,ww,wh,0,0,0,NULL));
        r772_real_draw=g->draw;g->draw=r772_bad_draw;
        assert(!avp_gl_complete_draw_r783(g,cache,rgb,19,13,203,157,ww,wh,17,21,0,NULL));g->draw=r772_real_draw;
        assert(avp_gl_complete_draw_r783(g,cache,rgb,19,13,203,157,ww,wh,17,21,0,NULL));
        read_compare(g,rgb,19,13,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
        assert(avp_gl_world_draw(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL));
        read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
        avp_vk_layered_frame_dispose(&f);
        puts("R783: 12 complete/layered exact draws, opaque RGB, effects, resize, invalid input and injected draw recovery PASS");
        stereo_compare_r784(g,cache,ww,wh);
        bilinear_compare_r785(g,cache,ww,wh);
        flat_bilinear_compare_r785(g,cache,&scene,state,ww,wh);
        wall_bilinear_compare_r786(g,cache,ww,wh);
    }
    /* Alternate an actual wall source slot out of and back into visibility.
     * The alias has independent CRY bytes: edit the original while hidden,
     * and require a fresh upload only for that changed source. */
    const unsigned alias=w==32?14u:15u;
    uint16_t *alias_cry=malloc(128u*128u*2u);assert(alias_cry);memcpy(alias_cry,cry,128u*128u*2u);
    state->panel_tex[alias]=state->panel_tex[10];state->panel_tex[alias].cry16=alias_cry;
    scene.image[alias]=scene.image[10];
    unsigned uploads=cache->uploads;uint64_t bytes=cache->art_upload_bytes,returns=cache->art_return_reuses;
    uint64_t cross_hidden=cache->cross_tape_art_skips;
    uint32_t hidden_ids[2]={0};
    for(unsigned phase=0;phase<8;phase++){
        unsigned slot=(phase&1u)?alias:10u;
        if(phase==4)for(unsigned j=40;j<44;j++)for(unsigned i=20;i<24;i++)cry[j*128u+i]^=0x100u;
        for(unsigned i=0;i<sizeof(scene.wall_image)/sizeof(scene.wall_image[0]);i++)
            if(scene.wall_image[i]==10||scene.wall_image[i]==alias)scene.wall_image[i]=slot;
        AvpVkLayeredFrame f={0};assert(avp_vk_layered_frame_build_cached(&scene,state,&f,&art_cache));
        assert(f.slots.slots[slot].used&&!f.slots.slots[slot==10?alias:10].used);
        assert(avp_vk_layered_frame_oracle_make(&f,AVP_VK_WALL_PIXEL_RGBA8,rgba,(size_t)w*h*4u));
        for(size_t i=0;i<(size_t)w*h;i++)expected[i]=overlay.world[i]=((uint32_t)rgba[4*i]<<16)|((uint32_t)rgba[4*i+1]<<8)|rgba[4*i+2];
        assert(avp_hybrid_overlay_finish(&overlay,expected,w,75));
        unsigned before=cache->uploads;
        uint32_t id=avp_vk_layered_frame_art_id_r775(&f,slot);assert(id);
        if(phase>=2)assert((id!=hidden_ids[phase&1u])==(phase==4));
        hidden_ids[phase&1u]=id;
        uint64_t want=0;for(unsigned i=0;i<f.slots.used_count;i++){
            unsigned k=f.slots.order[i];const AvpGLWorldTexture *t=&cache->slot[k];
            if(t->tex&&t->copy&&t->art_id&&t->art_id==avp_vk_layered_frame_art_id_r775(&f,k))want++;
        }
        uint64_t old_cross=cache->cross_tape_art_skips;
        assert(avp_gl_world_draw_tape_r774(g,cache,&f,&overlay,203,157,ww,wh,17,21,0,NULL,200u+phase));
        assert(cache->cross_tape_art_skips==old_cross+want);
        read_compare(g,expected,w,h,203,157,ww,wh,17,21,NULL);avp_gl_native_unbind(g);
        assert(cache->uploads-before==(phase==1||phase==4));
        assert(cache->art_retained_bytes<=AVP_GL_WORLD_CACHE_CAP);
        avp_vk_layered_frame_dispose(&f);
    }
    assert(cache->uploads-uploads==2&&cache->art_upload_bytes-bytes==128u*128u*4u+4u*4u*4u);
    assert(cache->art_return_reuses-returns==5);
    printf("R775 hidden art: 8 exact draws, %llu cross-tape skips; changed hidden art rechecked\n",(unsigned long long)(cache->cross_tape_art_skips-cross_hidden));
    printf("R757 hidden art: 8 exact frames, %u uploads (%llu bytes), %llu returning-slot reuses; old visibility eviction requires 7 uploads (%u bytes)\n",
        cache->uploads-uploads,(unsigned long long)(cache->art_upload_bytes-bytes),
        (unsigned long long)(cache->art_return_reuses-returns),7u*128u*128u*4u);
    free(alias_cry);
    printf("TRANSFERS %ux%u: geometry uploads %u reuses %u bytes %llu; foreground uploads %u bytes %llu\n",
        w,h,cache->geometry_uploads,cache->geometry_reuses,(unsigned long long)cache->geometry_bytes,
        cache->foreground_uploads,(unsigned long long)cache->foreground_bytes);
    printf("R718 CPU packed-art: %llu hits, %llu misses, %llu avoided bytes\n",(unsigned long long)art_cache.hits,(unsigned long long)art_cache.misses,(unsigned long long)art_cache.packed_bytes_avoided);
    avp_vk_packed_art_cache_dispose(&art_cache);
    avp_hybrid_overlay_destroy(&overlay);free(expected);free(rgba);free(state);free(cry_rgb);free(window_rgb);free(alpha);free(flat_rgb);free(flat_cry_rgb);free(cry);free(flat_cry);avp_world_scene_destroy(&scene);
}
/* Exercise actual GL entry points with an injected missing symbol. */
static AvpGLProc (*r731_real_getproc)(const unsigned char *);
static AvpGLProc r731_missing_proc(const unsigned char *name){
    if(!strcmp((const char*)name,"glScissor"))return NULL;
    return r731_real_getproc(name);
}
static void r731_dispatch_test(AvpGLPresent *g,unsigned ww,unsigned wh){
    AvpGLWorld s={0};
    assert(avp_gl_native_bind(g,ww,wh));
    r731_real_getproc=g->getproc;g->getproc=r731_missing_proc;
    assert(!avp_gl_world_dispatch_init(g,&s));
    assert(!s.dispatch.context&&!s.dispatch.active&&!s.limit_queries);
    g->getproc=r731_real_getproc;
    assert(avp_gl_world_dispatch_init(g,&s));
    assert(s.dispatch.context==g->ctx&&s.dispatch.maxtex>=256&&s.limit_queries==1u);
    uint64_t lookups=s.dispatch_lookups;
    assert(avp_gl_world_dispatch_init(g,&s));
    assert(s.dispatch_lookups==lookups&&s.limit_queries==1u);
    avp_gl_world_reset(&s);
    assert(!s.dispatch.context&&!s.dispatch.active&&!s.dispatch_lookups&&!s.limit_queries);
    avp_gl_native_unbind(g);
    puts("R731 dispatch: missing symbol rejected, retry and reset PASS");
}
/* Run exactly the same source-world fixtures against each native drawable. */
#ifdef _WIN32
#include "../src/pc_win32_dpi_r724.h"
#endif
/* Actual integer texture readbacks, including failure recovery. */
static void (AVP_GL_CALL *r757_real_subimage)(unsigned,int,int,int,int,int,unsigned,unsigned,const void *);
static void AVP_GL_CALL r757_bad_subimage(unsigned target,int level,int x,int y,int w,int h,unsigned fmt,unsigned type,const void *p){
    (void)target;r757_real_subimage(0,level,x,y,w,h,fmt,type,p);
}
/* R761: observe actual GL calls without replacing their implementation. */
static void (AVP_GL_CALL *r761_real_image)(unsigned,int,int,int,int,int,unsigned,unsigned,const void *);
static unsigned r761_images,r761_subimages;
static void AVP_GL_CALL r761_image(unsigned target,int level,int internal,int w,int h,int border,unsigned fmt,unsigned type,const void *p){
    ++r761_images;r761_real_image(target,level,internal,w,h,border,fmt,type,p);
}
static void AVP_GL_CALL r761_subimage(unsigned target,int level,int x,int y,int w,int h,unsigned fmt,unsigned type,const void *p){
    ++r761_subimages;r757_real_subimage(target,level,x,y,w,h,fmt,type,p);
}
/* Perform the real resize, then deliberately raise an error. The next
 * upload rolls back to the old size; old cached dimensions are unsafe. */
static void AVP_GL_CALL r768_resize_error(unsigned target,int level,int internal,int w,int h,int border,unsigned fmt,unsigned type,const void *p){
    r761_real_image(target,level,internal,w,h,border,fmt,type,p);
    r761_real_image(0,level,internal,w,h,border,fmt,type,p);
}
static void (AVP_GL_CALL *r771_real_pixelstore)(unsigned,int);
static unsigned r771_pixelstore_calls;
static void AVP_GL_CALL r771_pixelstore(unsigned name,int value){
    r771_pixelstore_calls++;r771_real_pixelstore(name,value);
}
static void AVP_GL_CALL r770_fail_subimage(unsigned,int,int,int,int,int,unsigned,unsigned,const void *);
static void r773_fallback(AvpGLPresent *g,unsigned ww,unsigned wh){
    const unsigned w=320,h=240;const size_t n=(size_t)w*h;
    uint32_t *src=malloc(n*4u);assert(src);
    for(size_t i=0;i<n;i++)src[i]=(uint32_t)(i*0x13579bu)&0xffffffu;
    r771_real_pixelstore=g->pixelstore;g->pixelstore=r771_pixelstore;
    r757_real_subimage=g->subimage;
    const uint64_t bytes[]={0,0,4,12,24,0,1280,4,307200,307200,307200,0};
    const unsigned strides[]={0,0,0,0,2,0,0,0,0,0,0,0};
    /* First phase may be a resize from a previous fallback fixture. */
    g->frame_valid=0;g->w=g->h=0;
    for(unsigned phase=0;phase<12;phase++){
        unsigned fw=w,fh=h;
        if(phase==2)src[3]^=0xffffff;
        if(phase==3){src[100*w+15]^=1;src[100*w+17]^=2;}
        if(phase==4){src[101*w+15]^=1;src[102*w+17]^=2;}
        if(phase==6)for(unsigned x=0;x<w;x++)src[50*w+x]^=0x10203;
        if(phase==7)src[n-1]^=1;
        if(phase==8){
            src[19]^=1;g->subimage=r770_fail_subimage;
            assert(!avp_gl_draw_r702(g,src,w,h,ww,wh,0,0,0));
            assert(!g->frame_valid&&!g->w&&!g->h);g->subimage=r757_real_subimage;src[19]^=1;
        }
        if(phase==9){
            r761_real_image=g->image;g->image=r768_resize_error;
            assert(!avp_gl_draw_r702(g,src,160,120,ww,wh,0,0,0));
            g->image=r761_real_image;assert(!g->frame_valid&&!g->w&&!g->h);
        }
        if(phase==10){src[0]^=1;src[n-1]^=1;}
        uint64_t prev=g->frame_upload_bytes;r771_pixelstore_calls=0;
        assert(avp_gl_draw_r702(g,src,fw,fh,ww,wh,0,0,0));
        assert(g->frame_upload_bytes-prev==(phase?bytes[phase]:n*4u));
        assert(r771_pixelstore_calls==strides[phase]);
        assert(g->frame_valid&&!memcmp(g->frame_copy,src,n*4u));
        read_compare(g,src,w,h,w,h,ww,wh,0,0,NULL);avp_gl_native_unbind(g);
    }
    g->pixelstore=r771_real_pixelstore;free(src);
    printf("R773 fallback: 12 exact fixtures, %llu RGB pixels, 3 single-row narrow updates without stride writes, 2 post-write recoveries PASS\n",12ull*ww*wh);
}
static void r771_geometry_rows(AvpGLPresent *g,unsigned ww,unsigned wh){
    AvpGLWorld s={0};assert(avp_gl_native_bind(g,ww,wh));assert(avp_gl_world_dispatch_init(g,&s));
    void (AVP_GL_CALL *gettex)(unsigned,int,unsigned,unsigned,void*)=
        (__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");assert(gettex);
    uint16_t packed[32*24*4],out[32*24*4];
    for(unsigned i=0;i<32*24*4;i++)packed[i]=(uint16_t)(i*37u);
    s.packed_refs=packed;g->gentex(1,&s.geom);g->bindtex(0x0de1,s.geom);
    s.gx1=32;s.gy1=24;assert(avp_gl_world_upload_geometry_r768(g,&s,32,24));
    r771_real_pixelstore=g->pixelstore;g->pixelstore=r771_pixelstore;
    for(unsigned phase=0;phase<4;phase++){
        s.gx0=(phase==1||phase==3)?3:0;s.gx1=(phase==1||phase==3)?19:32;s.gy0=phase==2?0:4;s.gy1=phase==2?24:phase==3?5:9;s.geometry_valid=0;
        for(unsigned y=s.gy0;y<s.gy1;y++)for(unsigned x=s.gx0;x<s.gx1;x++)for(unsigned c=0;c<4;c++)packed[(y*32+x)*4+c]^=(uint16_t)(0x5599u+phase);
        r771_pixelstore_calls=0;assert(avp_gl_world_upload_geometry_r768(g,&s,32,24));
        assert(r771_pixelstore_calls==(phase==1?2:0));
        int stride=-1;s.dispatch.getint(0x0cf2,&stride);assert(stride==0);
        gettex(0x0de1,0,0x8d99,0x1403,out);assert(!g->error()&&!memcmp(out,packed,sizeof(packed)));
    }
    g->pixelstore=r771_real_pixelstore;s.dispatch.deletetex(1,&s.geom);s.packed_refs=NULL;
    avp_gl_world_reset(&s);g->bindtex(0x0de1,g->tex);avp_gl_native_unbind(g);
    puts("R773: geometry full-row/narrow/full-frame/single-row updates, 12288 exact components, 6 redundant pixel-store calls avoided PASS");
}
static void r768_resize_recovery(AvpGLPresent *g,unsigned ww,unsigned wh){
    AvpGLWorld s={0};assert(avp_gl_native_bind(g,ww,wh));assert(avp_gl_world_dispatch_init(g,&s));
    void (AVP_GL_CALL *gettex)(unsigned,int,unsigned,unsigned,void*)=
        (__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");assert(gettex);
    void (AVP_GL_CALL *getlevel)(unsigned,int,unsigned,int*)=
        (__typeof__(getlevel))g->getproc((const unsigned char*)"glGetTexLevelParameteriv");assert(getlevel);
    g->gentex(1,&s.geom);g->gentex(1,&s.foreground);assert(s.geom&&s.foreground);
    r761_real_image=g->image;
    uint16_t packed[32*24*4],out[32*24*4];for(unsigned i=0;i<32*24*4;i++)packed[i]=(uint16_t)(i*37u);
    s.packed_refs=packed;
    g->bindtex(0x0de1,s.geom);
    s.gx1=32;s.gy1=24;assert(avp_gl_world_upload_geometry_r768(g,&s,32,24));
    s.geometry_valid=0;s.gx1=8;s.gy1=9;g->image=r768_resize_error;
    assert(!avp_gl_world_upload_geometry_r768(g,&s,8,9));g->image=r761_real_image;
    int dim=0;getlevel(0x0de1,0,0x1000,&dim);assert(dim==8&&!g->error());
    assert(!s.w&&!s.h&&!s.geometry_valid);
    s.gx1=32;s.gy1=24;assert(avp_gl_world_upload_geometry_r768(g,&s,32,24));
    gettex(0x0de1,0,0x8d99,0x1403,out);assert(!g->error()&&!memcmp(packed,out,sizeof(packed)));
    g->bindtex(0x0de1,s.foreground);assert(avp_gl_world_ensure_foreground_r768(g,&s,32,24));
    s.fg_valid=1;g->image=r768_resize_error;
    assert(!avp_gl_world_ensure_foreground_r768(g,&s,8,9));g->image=r761_real_image;
    getlevel(0x0de1,0,0x1000,&dim);assert(dim==8&&!g->error());
    assert(!s.fg_w&&!s.fg_h&&!s.fg_valid);
    assert(avp_gl_world_ensure_foreground_r768(g,&s,32,24));
    uint32_t fg[32*24],fgout[32*24];for(unsigned i=0;i<32*24;i++)fg[i]=0xff000000u+i*17u;
    g->subimage(0x0de1,0,0,0,32,24,0x8d94,0x1405,fg);assert(!g->error());
    gettex(0x0de1,0,0x8d94,0x1405,fgout);assert(!g->error()&&!memcmp(fg,fgout,sizeof(fg)));
    s.dispatch.deletetex(1,&s.geom);s.dispatch.deletetex(1,&s.foreground);s.packed_refs=NULL;
    avp_gl_world_reset(&s);g->bindtex(0x0de1,g->tex);assert(!g->error());avp_gl_native_unbind(g);
    puts("R768: geometry and foreground post-write resize error + rollback, 3840 exact readback components PASS");
}
/* Test errors after a real GPU write, not only before a write. */
static unsigned r770_failed_name;
static void (AVP_GL_CALL *r770_real_gentex)(int,unsigned*);
static void AVP_GL_CALL r770_capture_gentex(int count,unsigned *names){
    r770_real_gentex(count,names);assert(count==1);r770_failed_name=names[0];
}
static void AVP_GL_CALL r770_fail_subimage(unsigned target,int level,int x,int y,int w,int h,unsigned fmt,unsigned type,const void *p){
    r757_real_subimage(target,level,x,y,w,h,fmt,type,p);
    r757_real_subimage(0,level,x,y,w,h,fmt,type,p);
}
static void r770_art_failure(AvpGLPresent *g,unsigned ww,unsigned wh){
    AvpGLWorld s={0};AvpGLWorldTexture *t=&s.slot[0];
    assert(avp_gl_native_bind(g,ww,wh));assert(avp_gl_world_dispatch_init(g,&s));
    unsigned char (AVP_GL_CALL *istexture)(unsigned)=(__typeof__(istexture))g->getproc((const unsigned char*)"glIsTexture");
    void (AVP_GL_CALL *gettex)(unsigned,int,unsigned,unsigned,void*)=(__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");
    assert(istexture&&gettex);
    uint32_t src[256],out[256];for(unsigned i=0;i<256;i++)src[i]=i*0x13579bu;
    AvpVkWallPixelSource a={src,16,16,2};
    r761_real_image=g->image;r770_real_gentex=g->gentex;r770_failed_name=0;
    g->gentex=r770_capture_gentex;g->image=r768_resize_error;
    assert(!avp_gl_world_bind_art_r770(g,&s,t,&a));
    g->gentex=r770_real_gentex;g->image=r761_real_image;
    assert(r770_failed_name&&!istexture(r770_failed_name)&&!t->tex&&!t->w&&!t->h&&!t->copy);
    assert(avp_gl_world_bind_art_r770(g,&s,t,&a));
    gettex(0x0de1,0,0x8d94,0x1405,out);assert(!g->error()&&!memcmp(src,out,sizeof(src)));
    unsigned previous=t->tex;src[109]^=0xffffffu;r757_real_subimage=g->subimage;g->subimage=r770_fail_subimage;
    assert(!avp_gl_world_bind_art_r770(g,&s,t,&a));g->subimage=r757_real_subimage;
    assert(!istexture(previous)&&!t->tex&&!t->copy&&!t->w&&!t->h);
    assert(avp_gl_world_bind_art_r770(g,&s,t,&a));
    gettex(0x0de1,0,0x8d94,0x1405,out);assert(!g->error()&&!memcmp(src,out,sizeof(src)));
    avp_gl_world_discard_art_r770(t,s.dispatch.deletetex);avp_gl_world_reset(&s);
    g->bindtex(0x0de1,g->tex);assert(!g->error());avp_gl_native_unbind(g);
    puts("R770 art: post-write initial and partial upload failure deletes object, 512 exact retry words PASS");
}
static void r757_art_test(AvpGLPresent *g,unsigned ww,unsigned wh){
    AvpGLWorld s={0};AvpGLWorldTexture t={0};
    assert(avp_gl_native_bind(g,ww,wh));assert(avp_gl_world_dispatch_init(g,&s));
    g->gentex(1,&t.tex);assert(t.tex);avp_gl_world_integer_tex(g,&s,t.tex);
    void (AVP_GL_CALL *gettex)(unsigned,int,unsigned,unsigned,void*)=
        (__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");assert(gettex);
    const unsigned w=512,h=512;size_t n=(size_t)w*h;
    uint32_t *src=malloc(n*4u),*out=malloc(n*4u);assert(src&&out);
    for(size_t i=0;i<n;i++)src[i]=(uint32_t)i*0x1234567u;
    AvpVkWallPixelSource a={src,w,h,2};uint64_t checked=0;
    const uint64_t transfer[]={1048576,0,4,4,64,2048,1048576,1048576,1048576,0,128u*128u*4u,0,128u*128u*4u,128u*128u*4u,0,1048576,4,4,0,2048};
    const unsigned images[]={1,0,0,0,0,0,0,1,1,0,1,0,0,1,0,1,0,0,0,0};
    const unsigned subs[]={0,0,1,1,1,1,1,0,0,0,0,0,1,0,0,0,1,1,0,1};
    r761_real_image=g->image;r757_real_subimage=g->subimage;
    r771_real_pixelstore=g->pixelstore;g->pixelstore=r771_pixelstore;
    for(unsigned phase=0;phase<sizeof(transfer)/sizeof(transfer[0]);phase++){
        if(phase==2||phase==3)src[50*w+60]^=0x01000000u;
        if(phase==4)for(unsigned y=75;y<79;y++)for(unsigned x=25;x<29;x++)src[y*w+x]^=0x00abcdefu;
        if(phase==5)for(unsigned x=0;x<w;x++)src[100*w+x]^=1u;
        if(phase==6){src[0]^=1u;src[n-1]^=1u;}
        if(phase==7)a.encoding=1;
        if(phase==8){src[10]^=1u;r757_real_subimage=g->subimage;g->subimage=r757_bad_subimage;
            const uint64_t prev=s.art_upload_bytes;const unsigned up=s.uploads;
            assert(!avp_gl_world_upload_art(g,&s,&t,&a));assert(!t.copy&&s.art_upload_bytes==prev&&s.uploads==up);
            g->subimage=r757_real_subimage;
        }
        if(phase==10){a.width=128;a.height=128;}
        if(phase==12)for(size_t i=0;i<128u*128u;i++)src[i]^=0x01010101u;
        if(phase==13){
            src[0]^=1u;src[128u*128u-1u]^=1u;
            g->subimage=r757_bad_subimage;
            const uint64_t prev=s.art_upload_bytes;const unsigned up=s.uploads;
            assert(!avp_gl_world_upload_art(g,&s,&t,&a));assert(!t.copy&&s.art_upload_bytes==prev&&s.uploads==up);
            g->subimage=r757_real_subimage;
        }
        if(phase==15){a.width=w;a.height=h;}
        if(phase==16)src[n-1]^=0x01000000u;
        if(phase==17)src[n/2+w/2]^=1u;
        if(phase==19)for(unsigned x=0;x<w;x++)src[(h-1)*w+x]^=1u;
        r761_images=r761_subimages=r771_pixelstore_calls=0;g->image=r761_image;g->subimage=r761_subimage;
        uint64_t bytes=s.art_upload_bytes;unsigned up=s.uploads,reuses=s.reuses;
        assert(avp_gl_world_upload_art(g,&s,&t,&a));
        g->image=r761_real_image;g->subimage=r757_real_subimage;
        assert(r761_images==images[phase]&&r761_subimages==subs[phase]);
        assert(r771_pixelstore_calls==(phase==4?2:0));
        assert(s.art_upload_bytes-bytes==transfer[phase]&&s.uploads-up==(transfer[phase]!=0)&&s.reuses-reuses==(transfer[phase]==0));
        const size_t count=(size_t)a.width*a.height;
        gettex(0x0de1,0,0x8d94,0x1405,out);assert(!g->error());
        assert(t.copy&&!memcmp(t.copy,src,count*4u)&&!memcmp(out,src,count*4u));checked+=count;
        int row_length=-1;s.dispatch.getint(0x0cf2,&row_length);assert(row_length==0&&!g->error());
    }
    g->pixelstore=r771_real_pixelstore;
    puts("R773 art: single-row narrow uploads omit stride writes; multi-row narrow retains them PASS");
    puts("R761 art: full same-format replacements reuse storage; resize, encoding change and partial/full upload failure recovery PASS (20 call-count fixtures; R762 late-row updates)");
    printf("R757 art: %llu exact R32UI readback words; 4x4 update 64 vs %zu full bytes; encoding/size change and injected upload failure recovery PASS\n",(unsigned long long)checked,n*4u);
    s.dispatch.deletetex(1,&t.tex);free(t.copy);free(src);free(out);g->bindtex(0x0de1,g->tex);assert(!g->error());avp_gl_native_unbind(g);
}
/* R763: test both real table formats, row uploads and recovery after a
 * successful write followed by an injected GL error. */
static int r763_fail_after_write;
static unsigned r763_rows,r764_x,r764_y,r764_w;
static void AVP_GL_CALL r763_table_sub(unsigned target,int level,int x,int y,int w,int h,unsigned fmt,unsigned type,const void *p){
    r764_x=(unsigned)x;r764_y=(unsigned)y;r764_w=(unsigned)w;r763_rows+=(unsigned)h;
    r761_subimage(target,level,x,y,w,h,fmt,type,p);
    if(r763_fail_after_write)r757_real_subimage(0,level,x,y,w,h,fmt,type,p);
}
static void r763_table_test(AvpGLPresent *g,unsigned ww,unsigned wh){
    AvpGLWorld s={0};
    assert(avp_gl_native_bind(g,ww,wh));assert(avp_gl_world_dispatch_init(g,&s));
    void (AVP_GL_CALL *gettex)(unsigned,int,unsigned,unsigned,void*)=
        (__typeof__(gettex))g->getproc((const unsigned char*)"glGetTexImage");assert(gettex);
    uint64_t checked=0;
    for(unsigned format=0;format<2;format++){
        unsigned h=format?512:256,elem=format?1:4,type=format?0x1401:0x1405;
        size_t stride=256u*elem,n=stride*h;
        unsigned tex=0;g->gentex(1,&tex);assert(tex);avp_gl_world_integer_tex(g,&s,tex);
        unsigned char *src=malloc(n),*out=malloc(n);void *snapshot=NULL;assert(src&&out);
        for(size_t j=0;j<n;j++)src[j]=(unsigned char)(j^(j>>9));
        r761_real_image=g->image;r757_real_subimage=g->subimage;
        g->image=r761_image;g->subimage=r763_table_sub;
        r771_real_pixelstore=g->pixelstore;g->pixelstore=r771_pixelstore;
        for(unsigned phase=0;phase<12;phase++){
            if(phase==2)src[n-1]^=0x80;
            if(phase==3)src[n/2]^=0x40;
            if(phase==4){src[0]^=1;src[n-1]^=1;}
            if(phase==5){
                src[stride+3u*elem]^=2;r763_fail_after_write=1;
                assert(!avp_gl_world_upload_table_r763(g,&snapshot,src,h,elem));assert(!snapshot);
                r763_fail_after_write=0;
                /* Revert to the pre-failure source: stale cache would skip. */
                src[stride+3u*elem]^=2;
            }
            if(phase==7)for(size_t j=0;j<n;j++)src[j]^=0x55;
            if(phase==8)for(unsigned y=5;y<8;y++)for(unsigned x=3;x<6;x++)src[(size_t)y*stride+x*elem]^=0x80;
            if(phase==9){src[100u*stride+20u*elem]^=1;src[104u*stride+23u*elem+elem-1u]^=2;}
            if(phase==10){src[10u*stride]^=1;src[11u*stride-1u]^=1;}
            if(phase==11)src[33u*stride+17u*elem+elem-1u]^=0x40;
            r761_images=r761_subimages=r763_rows=r764_x=r764_y=r764_w=r771_pixelstore_calls=0;
            assert(avp_gl_world_upload_table_r763(g,&snapshot,src,h,elem));
            assert(r761_images==(phase==0||phase==5));
            assert(r761_subimages==(phase==2||phase==3||phase==4||phase>=7));
            const unsigned ex[]={0,0,255,0,0,0,0,0,3,20,0,17};
            const unsigned ey[]={0,0,h-1,h/2,0,0,0,0,5,100,10,33};
            const unsigned ew[]={0,0,1,1,256,0,0,256,3,4,256,1};
            const unsigned eh[]={0,0,1,1,h,0,0,h,3,5,1,1};
            assert(r771_pixelstore_calls==((phase==8||phase==9)?2:0));
            assert(r764_x==ex[phase]&&r764_y==ey[phase]&&r764_w==ew[phase]&&r763_rows==eh[phase]);
            int row_length=-1;s.dispatch.getint(0x0cf2,&row_length);assert(row_length==0&&!g->error());
            gettex(0x0de1,0,0x8d94,type,out);assert(!g->error());
            assert(snapshot&&!memcmp(snapshot,src,n)&&!memcmp(out,src,n));checked+=n;
        }
        g->image=r761_real_image;g->subimage=r757_real_subimage;g->pixelstore=r771_real_pixelstore;
        s.dispatch.deletetex(1,&tex);free(snapshot);free(src);free(out);
    }
    g->bindtex(0x0de1,g->tex);assert(!g->error());avp_gl_native_unbind(g);
    printf("R764 table: %llu exact bytes; 24 upload/reuse fixtures, two post-write failure/revert recoveries PASS\n",(unsigned long long)checked);
}
#if defined(__linux__)
/* Exact GPU bits versus the original repeated additions; includes negative
 * increments, ties, changes in exponent and projection-sized runs. */
static void replay_shader_r800(AvpGLPresent *g){
    enum{W=128,H=128,N=W*H};
    uint32_t *words=malloc(N*7u*4u),*pixels=malloc(N*4u);assert(words&&pixels);
    uint32_t rng=0xd8a7c6b5u;
    for(unsigned i=0;i<N;i++){
        rng=rng*1664525u+1013904223u;unsigned n=(rng>>8)%8193u;
        int exponent=(int)(i%33)-16;
        double start=ldexp(1.0+(double)(rng&65535u)/65536.0,exponent),delta;
        rng=rng*1664525u+1013904223u;
        switch(i%8u){
        case 0:delta=ldexp(1.0,exponent-53);break;
        case 1:delta=ldexp(3.0,exponent-53);break;
        case 2:delta=ldexp((double)(1+(rng&127u)),exponent-20);break;
        case 3:delta=-start/(double)(n?n:1);break;
        case 4:delta=ldexp(1.0,exponent-12);break;
        case 5:start=ldexp(1.0,exponent);delta=-ldexp(1.0,exponent-53);break;
        case 6:delta=(double)(int32_t)rng*ldexp(1.0,exponent-44);break;
        default:delta=0;break;
        }
        if(i&16u){start=-start;delta=-delta;}
        if(i&32u)delta=-delta;
        if(i%31u==0){start=0;delta=0;}
        volatile double ref=start;for(unsigned j=0;j<n;j++)ref=ref+delta;
        avp_gl_direct_double_r792(words+i*7,start);avp_gl_direct_double_r792(words+i*7+2,delta);
        avp_gl_direct_double_r792(words+i*7+4,ref);words[i*7+6]=n;
    }
    assert(g->make(g->d,g->win,g->ctx));
    const char *vs="#version 400 core\nvoid main(){vec2 p=vec2(gl_VertexID==1?3:-1,gl_VertexID==2?3:-1);gl_Position=vec4(p,0,1);}";
    const char *fs="#version 400 core\nuniform usamplerBuffer records;out vec4 color;uint W(int i){return texelFetch(records,i).r;}double D(int i){return packDouble2x32(uvec2(W(i),W(i+1)));}"
        AVP_GL_REPLAY_GLSL_R800
        "void main(){int i=(int(gl_FragCoord.y)*128+int(gl_FragCoord.x))*7;uvec2 a=unpackDouble2x32(replay(D(i),D(i+2),int(W(i+6))));uvec2 e=uvec2(W(i+4),W(i+5));color=all(equal(a,e))?vec4(0,1,0,1):vec4(1,0,0,1);}";
    unsigned v=avp_gl_shader_r702(g,0x8b31,vs),f=avp_gl_shader_r702(g,0x8b30,fs),program=g->createprogram();assert(v&&f&&program);
    g->attach(program,v);g->attach(program,f);g->link(program);int linked=0;g->programiv(program,0x8b82,&linked);assert(linked);
    void (*genbuf)(int,unsigned*)=(__typeof__(genbuf))g->getproc((const unsigned char*)"glGenBuffers");
    void (*bindbuf)(unsigned,unsigned)=(__typeof__(bindbuf))g->getproc((const unsigned char*)"glBindBuffer");
    void (*data)(unsigned,ptrdiff_t,const void*,unsigned)=(__typeof__(data))g->getproc((const unsigned char*)"glBufferData");
    void (*texbuf)(unsigned,unsigned,unsigned)=(__typeof__(texbuf))g->getproc((const unsigned char*)"glTexBuffer");
    void (*active)(unsigned)=(__typeof__(active))g->getproc((const unsigned char*)"glActiveTexture");
    void (*uniform)(int,int)=(__typeof__(uniform))g->getproc((const unsigned char*)"glUniform1i");
    int (*location)(unsigned,const char*)=(__typeof__(location))g->getproc((const unsigned char*)"glGetUniformLocation");
    void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
    void (*disable)(unsigned)=(__typeof__(disable))g->getproc((const unsigned char*)"glDisable");
    void (*db)(int,const unsigned*)=(__typeof__(db))g->getproc((const unsigned char*)"glDeleteBuffers");
    void (*dt)(int,const unsigned*)=(__typeof__(dt))g->getproc((const unsigned char*)"glDeleteTextures");
    void (*dp)(unsigned)=(__typeof__(dp))g->getproc((const unsigned char*)"glDeleteProgram");
    void (*ds)(unsigned)=(__typeof__(ds))g->getproc((const unsigned char*)"glDeleteShader");
    assert(genbuf&&bindbuf&&data&&texbuf&&active&&uniform&&location&&readpix&&disable&&db&&dt&&dp&&ds);
    unsigned buf=0,tex=0;genbuf(1,&buf);g->gentex(1,&tex);active(0x84c0);bindbuf(0x8c2a,buf);data(0x8c2a,N*7u*4u,words,0x88e4);g->bindtex(0x8c2a,tex);texbuf(0x8c2a,0x8236,buf);
    g->use(program);g->bindvao(g->vao);uniform(location(program,"records"),0);g->viewport(0,0,W,H);disable(0x0b71);disable(0x0c11);disable(0x0be2);
    g->draw(4,0,3);readpix(0,0,W,H,0x80e1,0x8367,pixels);assert(!g->error());
    unsigned bad=0;for(unsigned i=0;i<N;i++)if((pixels[i]&0xffffffu)!=0x00ff00u){if(bad<5)fprintf(stderr,"R800 replay failure case %u steps %u\n",i,words[i*7+6]);bad++;}
    printf("R800 binary64 shader replay: %u exact cases, %u differences\n",N,bad);assert(!bad);
    g->use(0);db(1,&buf);dt(1,&tex);dp(program);ds(v);ds(f);assert(!g->error());avp_gl_native_unbind(g);free(words);free(pixels);
}
#endif

static void terminal_r837_test(AvpGLPresent *g,AvpGLWorld *cache,unsigned ww,unsigned wh){
    uint32_t *packet=calloc(AVP_TERM_WORDS_R837,4),*text=calloc(320u*240u,4),*ref=calloc(320u*228u,4),pal[256];
    uint8_t *bg=malloc(320u*240u),*a=malloc(193u*117u),*b=malloc(112u*100u);assert(packet&&text&&ref&&bg&&a&&b);
    for(unsigned i=0;i<256u;i++)pal[i]=(i*104729u)&0xffffffu;
    for(unsigned i=0;i<320u*240u;i++){bg[i]=(uint8_t)(i*13u+i/320u);if(i%23u==0)text[i]=0xff000000u|((i*1723u)&0xffffffu);}
    for(unsigned i=0;i<193u*117u;i++)a[i]=(uint8_t)(i*7u);
    for(unsigned i=0;i<112u*100u;i++)b[i]=(uint8_t)(i*19u);
    AvpTerminalLayerR837 layers[3]={{bg,320u*240u,320,240,0,0},{a,193u*117u,193,117,-9,13},{b,112u*100u,112,100,125,88}};
    AvpGLWorldEffects e={.cache_modal_rgb_r836=1,.terminal_packet_r837=1};
    uint64_t comparisons=0;
    const unsigned dims[][2]={{320,228},{641,361},{1920,1080},{2560,1440}};
    for(unsigned k=0;k<5;k++){
        const int valid=k!=4; if(k==2)text[320u*95u+25u]=0xff123456u;if(k==3)layers[2].data=NULL;
        avp_terminal_packet_r837(packet,text,pal,valid,0x05120cu,layers);
        for(unsigned y=0;y<228u;y++)for(unsigned x=0;x<320u;x++){
            unsigned sy=y*240u/228u;uint32_t c=valid?pal[bg[sy*320u+x]]:0x05120cu;
            if(valid)for(unsigned i=1;i<3;i++){const AvpTerminalLayerR837 *l=&layers[i];int xx=(int)x-l->x,yy=(int)sy-l->y;
                if(l->data&&xx>=0&&yy>=0&&xx<(int)l->w&&yy<(int)l->h){unsigned p=l->data[(size_t)yy*l->w+(unsigned)xx];if(p)c=pal[p];}}
            uint32_t t=text[sy*320u+x];ref[y*320u+x]=(t>>24u)?t:c;
        }
        for(unsigned j=0;j<4;j++){
            unsigned dw=dims[j][0],dh=dims[j][1];if(dw>ww||dh>wh)continue;
            uint64_t bytes=cache->complete_upload_bytes;
            assert(avp_gl_complete_draw_r783(g,cache,packet,320,421,dw,dh,ww,wh,(ww-dw)/2,(wh-dh)/2,0,&e));
            if(j>0||k==1)assert(cache->complete_upload_bytes==bytes);
            read_compare(g,ref,320,228,dw,dh,ww,wh,(ww-dw)/2,(wh-dh)/2,&e);avp_gl_native_unbind(g);comparisons+=(uint64_t)dw*dh;
        }
    }
    printf("R837 terminal plane composition: %llu visible pixels, zero differences; transparent overlays, clipped artwork, text changes, missing artwork/palette and reuse PASS\n",(unsigned long long)comparisons);
    free(packet);free(text);free(ref);free(bg);free(a);free(b);
}
#if defined(__linux__)
/* R838: capture a real bottom-up GL backbuffer into a resident texture,
 * then replay the original CRY fade against an immutable RGB source.
 * All 65 down and 64 up steps, asymmetric scaling and black letterboxing. */
static void modal_fade_r838_test(AvpGLPresent *g,AvpGLWorld *cache,unsigned ww,unsigned wh){
    enum { W=37,H=29,DW=211,DH=149,X=7,Y=11 };
    uint32_t src[W*H],ref[W*H];uint8_t *q=malloc(131072u);assert(q);
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    for(unsigned i=0;i<W*H;i++)src[i]=(i*104729u+37u*(i/W))&0xffffffu;
    for(unsigned i=0;i<131072u;i++)q[i]=(uint8_t)((i*73u)^(i>>8u)^(i>>16u));
    assert(ww>=DW+X&&wh>=DH+Y);
    assert(avp_gl_complete_draw_r783(g,cache,src,W,H,W,H,ww,wh,0,0,0,NULL));
    void (*copytex)(unsigned,int,int,int,int,int,int,int)=(__typeof__(copytex))g->getproc((const unsigned char*)"glCopyTexSubImage2D");
    void (*readbuf)(unsigned)=(__typeof__(readbuf))g->getproc((const unsigned char*)"glReadBuffer");
    void (*bindfb)(unsigned,unsigned)=(__typeof__(bindfb))g->getproc((const unsigned char*)"glBindFramebuffer");
    void (*del)(int,const unsigned*)=(__typeof__(del))g->getproc((const unsigned char*)"glDeleteTextures");
    assert(copytex&&readbuf&&bindfb&&del);
    unsigned tex=0;g->gentex(1,&tex);assert(tex);cache->dispatch.active(0x84c5);g->bindtex(0x0de1,tex);
    g->param(0x0de1,0x2800,0x2600);g->param(0x0de1,0x2801,0x2600);
    g->image(0x0de1,0,0x8058,W,H,0,0x1908,0x1401,NULL);
    bindfb(0x8ca8,0);readbuf(0x0405);copytex(0x0de1,0,0,0,0,(int)wh-H,W,H);assert(!g->error());
    avp_gl_native_unbind(g);
    uint64_t bytes=cache->complete_upload_bytes,reuses=cache->modal_rgb_reuses_r836;
    for(unsigned step=0;step<129u;step++){
        unsigned level=step<=64u?step*2u:(128u-step)*2u;
        u16 mod=avp_jaguar_game_clut(0x8880u,0x8880u,(s16)level);
        AvpGLWorldEffects e={0};
        for(unsigned i=0;i<W*H;i++)ref[i]=level>=128u?0u:(!mod?src[i]:avp_jaguar_rmw_xrgb8888(src[i],mod,q,131072u));
        if(level>=128u){
            const uint32_t zero=0;e.cache_modal_rgb_r836=1;
            assert(avp_gl_complete_draw_r783(g,cache,&zero,1,1,DW,DH,ww,wh,X,Y,0,&e));
            assert(cache->complete_upload_bytes==bytes+4u);bytes+=4u;
            read_compare(g,ref,W,H,DW,DH,ww,wh,X,Y,NULL);avp_gl_native_unbind(g);
            assert(avp_gl_complete_draw_r783(g,cache,&zero,1,1,DW,DH,ww,wh,X,Y,0,&e));
            assert(cache->complete_upload_bytes==bytes&&cache->modal_rgb_reuses_r836==reuses+1u);
        }else{
            e.clut=(AvpDamagePresentationBlend){mod,mod,256u};e.qconv=q;e.qconv_size=131072u;
            assert(avp_gl_gpu_frame_draw_r793(g,cache,tex,W,H,lut,DW,DH,ww,wh,X,Y,0,&e));
            assert(cache->complete_upload_bytes==bytes);
        }
        read_compare(g,ref,W,H,DW,DH,ww,wh,X,Y,NULL);avp_gl_native_unbind(g);
    }
    assert(avp_gl_native_bind(g,ww,wh));del(1,&tex);assert(!g->error());avp_gl_native_unbind(g);free(q);
    printf("R838 frozen fade: 129 down/up steps + black reuse, %llu viewport comparisons, zero differences; four-byte black endpoint upload\n",(unsigned long long)130u*ww*wh);
}
#endif
/* R850: actual GPU-resident RGBA HUD compositing, against an independent
 * 1920x1080 windowed CPU oracle. This does not rely on synthetic masks alone. */
static void wide_hud_gpu_r850(AvpGLPresent *g,unsigned W,unsigned H){
    const uint32_t base=0x304050u;
    AvpGLWorld cache={0};
    assert(avp_gl_complete_draw_r783(g,&cache,&base,1,1,W,H,W,H,0,0,0,NULL));
    void (*copytex)(unsigned,int,int,int,int,int,int,int)=(__typeof__(copytex))g->getproc((const unsigned char*)"glCopyTexSubImage2D");
    void (*readbuf)(unsigned)=(__typeof__(readbuf))g->getproc((const unsigned char*)"glReadBuffer");
    void (*del)(int,const unsigned*)=(__typeof__(del))g->getproc((const unsigned char*)"glDeleteTextures");
    assert(copytex&&readbuf&&del);
    unsigned tex=0;g->gentex(1,&tex);assert(tex);cache.dispatch.active(0x84c5);g->bindtex(0x0de1,tex);
    g->param(0x0de1,0x2800,0x2600);g->param(0x0de1,0x2801,0x2600);
    g->image(0x0de1,0,0x8058,W,H,0,0x1908,0x1401,NULL);
    readbuf(0x0405);copytex(0x0de1,0,0,0,0,0,W,H);assert(!g->error());
    avp_gl_native_unbind(g);
    const size_t n=(size_t)427u*200u;
    uint32_t *art=malloc(n*4u),*ops=calloc(320u*228u*4u,4u),*expected=malloc((size_t)W*H*4u);
    uint8_t *qconv=calloc(131072u,1u);
    assert(art&&ops&&expected&&qconv);
    for(unsigned i=0;i<131072u;i++)qconv[i]=(uint8_t)(i*67u+29u);
    for(unsigned y=0;y<200u;y++)for(unsigned x=0;x<427u;x++){
        const unsigned a=(x<4u||y==0u||y==199u)?255u:((x+y)%17u==0u?0u:(x+y)%5u==0u?91u:183u);
        art[(size_t)y*427u+x]=(a<<24)|(1u+(x*7u+y*11u)%32u);
    }
    for(unsigned y=14;y<214u;y++)for(unsigned x=0;x<320u;x++){
        size_t i=((size_t)y*320u+x)*4u;
        /* Static exclusions mimic score digits, left tracker and right icons. */
        if((y<55u&&x>=108u&&x<225u)||(y>=144u&&x<75u)||(y>=74u&&x>=263u))ops[i]|=0x08000000u;
        if((x>=110u&&x<215u&&y>=24u&&y<33u)||
           (x<70u&&y>=155u&&y<174u)||(x>=269u&&y>=89u&&y<103u))
            ops[i]|=0x80000000u|(((x*53u)&255u)<<16)|(((y*41u)&255u)<<8)|((x*13u+y*37u)&255u);
        if((x*17u+y*11u)%89u==0u){ops[i]|=0x01000000u;ops[i+1u]=0x888au;}
    }
    const uint32_t *lut=avp_world_gpu_shared_cry_lut_r776();assert(lut);
    /* R858 interaction regression: the SAME OpenGL HUD command stream must
     * retain both high-resolution Predator AWA coverage and a popup's opaque
     * message text when the enhanced widescreen automap is toggled. This
     * focused fixture uses the same R834 map packet, not a second compositor. */
    if(getenv("AVP_TEST_R858_FAST")||getenv("AVP_TEST_R865_FAST")){
        const unsigned map_base=10240u,native_words=320u*228u;
        const unsigned awa_at=map_base+native_words,awa_w=40u,awa_h=64u;
        const size_t packet_words=(awa_at+(size_t)awa_w*awa_h+5u+511u)/512u*512u;
        uint32_t *packet=calloc(packet_words,sizeof(*packet));
        uint32_t *empty_art=calloc(427u*200u,sizeof(*empty_art));
        uint32_t *got=malloc((size_t)W*H*4u);
        assert(packet&&empty_art&&got);
        packet[8]=0x846u; /* no map ink: expose only the interacting layers */
        packet[15]=map_base; /* one native message tail after AWA/map */
        /* R865: actual long warning geometries, with native 13px glyph
         * cells. Each row is deliberately fully inked so a missing seam
         * becomes observable, independent of individual font glyph bits.
         * PRED_FLASH COMBI STICK / ATTAINED and DOOR JAMMED all use the
         * unchanged 192px native message area centred on the 4:3 scene. */
        for(unsigned row=0;row<3u;row++){
            const unsigned ny=row==0?64u:row==1?87u:110u;
            const unsigned x0=row==1?114u:94u,letters=row==1?8u:11u;
            for(unsigned yy=ny;yy<ny+19u;yy++)for(unsigned xx=x0;xx<x0+letters*13u;xx++)
                packet[map_base+(size_t)yy*320u+xx]=0x80ff00ffu;
        }
        const double one=1.0;uint64_t bits=0;memcpy(&bits,&one,sizeof(bits));
        packet[awa_at+50u*awa_w]=(uint32_t)bits;
        packet[awa_at+50u*awa_w+1u]=(uint32_t)(bits>>32u);
        packet[packet_words-5u]=0x8580aafau;
        packet[packet_words-4u]=awa_at;
        packet[packet_words-3u]=(getenv("AVP_TEST_R865_FAST")?85u:254u)|((getenv("AVP_TEST_R865_FAST")?145u:650u)<<16u);
        packet[packet_words-2u]=awa_w|(awa_h<<16u);
        packet[packet_words-1u]=0x00ffu;
        AvpGLWorldEffects fx={0};
        fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;
        fx.hud_width=W;fx.wide_art_r850=empty_art;fx.wide_species_r850=2u;
        fx.qconv=qconv;fx.qconv_size=131072u;
        fx.tracker_ops=packet;fx.tracker_x=getenv("AVP_TEST_R865_FAST")?130u:400u;fx.tracker_y=getenv("AVP_TEST_R865_FAST")?180u:500u;
        fx.tracker_w=64u;fx.tracker_h=64u;fx.tracker_ink=0x00ffu;fx.map_words_r834=packet_words;
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=
            (__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        assert(readpix);
        const uint32_t expected_scope=avp_jaguar_rmw_xrgb8888(base,0x00ffu,qconv,131072u)&0xffffffu;
        for(unsigned phase=0;phase<2u;phase++)for(unsigned filtered=0;filtered<2u;filtered++){
            fx.wide_automap_r852=phase;fx.hud_filter=filtered;
            assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
            readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
            const unsigned scope_x=getenv("AVP_TEST_R865_FAST")?64u:190u,scope_y=getenv("AVP_TEST_R865_FAST")?195u:700u;
            const uint32_t scope=got[(size_t)(H-1u-scope_y)*W+scope_x]&0xffffffu;
            if(scope!=expected_scope)fprintf(stderr,"R865 scope: x=%u y=%u got=%06x expected=%06x\n",scope_x,scope_y,scope,expected_scope);
            assert(scope==expected_scope);
            const unsigned center=(H*4u+1u)/3u,left=(W-center)/2u;
            for(unsigned row=0;row<3u;row++){
                const unsigned ny=row==0?64u:row==1?87u:110u;
                const unsigned x0=row==1?114u:94u,count=row==1?8u:11u;
                const unsigned py=(ny+9u)*H/228u;
                for(unsigned nx=x0+2u;nx<x0+count*13u-2u;nx++){
                    const unsigned px=left+(nx*center+center/2u)/320u;
                    const uint32_t message=got[(size_t)(H-1u-py)*W+px]&0xffffffu;
                    if(message!=0xff00ffu)fprintf(stderr,
                        "R865 popup seam missing row=%u native=%u pixel=%u map=%u filter=%u got=%06x\n",
                        row,nx,px,phase,filtered,message);
                    assert(message==0xff00ffu);
                }
                /* Old Widescreen-art coordinate placement must NOT paint
                 * the warning outside the original centered message area. */
                const unsigned old_x=getenv("AVP_TEST_R865_FAST")?120u:400u;
                assert((got[(size_t)(H-1u-py)*W+old_x]&0xffffffu)==base);
            }
            avp_gl_native_unbind(g);
        }
        puts("R865 OpenGL: COMBI STICK / ATTAINED / DOOR JAMMED remain continuous and centered under automap and HUD filtering; AWA stays active");fflush(stdout);
        free(packet);free(empty_art);free(got);
        assert(avp_gl_native_bind(g,W,H));del(1,&tex);avp_gl_native_unbind(g);
        free(art);free(ops);free(expected);free(qconv);avp_gl_world_reset(&cache);
        return;
    }
    for(unsigned species=0;species<3u;species++)for(unsigned phase=0;phase<2u;phase++){
        AvpGLWorldEffects fx={0};fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;fx.hud_width=W;
        fx.wide_art_r850=art;fx.wide_species_r850=species;fx.wide_bright_r854=64;fx.qconv=qconv;fx.qconv_size=131072u;
        for(unsigned j=0;j<32u;j++)fx.wide_pal_r855[j]=(int)(0x8800u|((species*3u+j*5u+1u)&127u));
        if(phase)for(unsigned x=125u;x<150u;x++)ops[((size_t)27u*320u+x)*4u]^=0x00ffffffu;
        unsigned errors=0;
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
            unsigned ny=(unsigned)((uint64_t)y*228u/H);
            uint32_t rgb=base;
            if(ny>=14u&&ny<214u){
                unsigned ax=(unsigned)((uint64_t)x*427u/W);
                /* Independent C oracle uses the same authoritative
                 * geometry as Software; the OpenGL GLSL must agree. */
                int oldnx=avp_wide_hud_native_x_r850(species,ax,ny);
                int nx=avp_wide_hud_screen_native_x_r857(species,x,W,H,ny);
                uint32_t v=art[(size_t)(ny-14u)*427u+ax];
                if(avp_wide_hud_score_cell_r857(species,oldnx,ny))v=0u;
                const uint32_t *op=nx>=0?ops+((size_t)ny*320u+(unsigned)nx)*4u:NULL;
                if(op&&(op[0]&0x08000000u))v=0u;
                unsigned alpha=v>>24u;
                if(alpha){
                    const unsigned index=v&255u;assert(index>0u&&index<=32u);
                    const uint32_t full=avp_jaguar_rmw_xrgb8888(rgb,
                        (uint16_t)fx.wide_pal_r855[index-1u],qconv,131072u);
                    const unsigned r=((((rgb>>16)&255u)*(255u-alpha)+((full>>16)&255u)*alpha+127u)/255u);
                    const unsigned g1=((((rgb>>8)&255u)*(255u-alpha)+((full>>8)&255u)*alpha+127u)/255u);
                    const unsigned b1=(((rgb&255u)*(255u-alpha)+(full&255u)*alpha+127u)/255u);
                    rgb=(r<<16)|(g1<<8)|b1;
                }
                if(op&&(op[0]&0x80000000u))rgb=op[0]&0xffffffu;
                if(op&&((op[0]>>24u)&7u))rgb=avp_jaguar_rmw_xrgb8888(rgb,(uint16_t)op[1],qconv,131072u);
            }
            expected[(size_t)y*W+x]=rgb;
        }
        assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        uint32_t *got=malloc((size_t)W*H*4u);assert(got);
        readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
            unsigned idx=(unsigned)((size_t)y*W+x);uint32_t a=got[(size_t)(H-1u-y)*W+x]&0xffffffu,b=expected[idx]&0xffffffu;
            if(a!=b){if(errors<6u)fprintf(stderr,"R850 GL wide species=%u phase=%u at %u,%u got=%06x exp=%06x\n",species,phase,x,y,a,b);errors++;}
        }
        free(got);avp_gl_native_unbind(g);assert(errors==0u);
        printf("R850 OpenGL %ux%u species=%u phase=%u: %zu exact pixels\n",W,H,species,phase,(size_t)W*H);
        fflush(stdout);
    }
    /* R852: the widescreen HUD must consume the *same* high-resolution
     * ink texture as Standard HUD. A zero-alpha 427x200 image isolates the
     * tracker/AWA contribution. Without the shared-path shader change, the
     * selected pixel remains the untouched backdrop and this test fails. */
    memset(ops,0,320u*228u*4u*sizeof(*ops));
    memset(art,0,n*sizeof(*art));
    uint32_t *ink=calloc(128u*64u,sizeof(*ink));
    assert(ink);
    for(unsigned kind=0;kind<2u;kind++){
        const unsigned iw=kind?128u:64u;
        if(kind){
            const double coverage=1.0;
            for(unsigned iy=0;iy<64u;iy++)for(unsigned ix=0;ix<64u;ix++)
                memcpy(ink+((size_t)iy*128u+ix*2u),&coverage,sizeof(coverage));
        }else for(unsigned i=0;i<64u*64u;i++)ink[i]=4u;
        AvpGLWorldEffects fx={0};fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;
        fx.hud_width=W;fx.wide_art_r850=art;fx.wide_species_r850=2u;
        fx.qconv=qconv;fx.qconv_size=131072u;
        fx.tracker_ops=ink;fx.tracker_x=120u;fx.tracker_y=500u;
        fx.tracker_w=iw;fx.tracker_h=64u;fx.tracker_ink=0x00ffu|(kind?0x10000u:0u);
        assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        uint32_t *got=malloc((size_t)W*H*4u);assert(got);
        readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
        const uint32_t active=got[(size_t)(H-1u-530u)*W+100u]&0xffffffu;
        const uint32_t inactive=got[(size_t)(H-1u-530u)*W+850u]&0xffffffu;
        const uint32_t expected=avp_jaguar_rmw_xrgb8888(base,0x00ffu,qconv,131072u)&0xffffffu;
        if(active!=expected||inactive!=base)fprintf(stderr,
            "R852 wide ink kind=%u active=%06x expected=%06x inactive=%06x\n",
            kind,active,expected,inactive);
        assert(active==expected&&inactive==base);
        free(got);avp_gl_native_unbind(g);
        printf("R852 OpenGL widescreen shared %s ink: exact GPU color and excluded-area parity\n",
            kind?"Predator AWA":"tracker");fflush(stdout);
    }
    /* R856: two adjacent widescreen output pixels must not collapse onto
     * the same source ink pixel just because the 427x200 static art does.
     * R855 quantized both to art x=17, source x=105, losing HD detail. */
    memset(ink,0,128u*64u*sizeof(*ink));
    ink[30u*128u+7u]=4u;
    {
        AvpGLWorldEffects fx={0};fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;
        fx.hud_width=W;fx.wide_art_r850=art;fx.wide_species_r850=0u;
        fx.qconv=qconv;fx.qconv_size=131072u;
        fx.tracker_ops=ink;fx.tracker_x=100u;fx.tracker_y=500u;
        fx.tracker_w=128u;fx.tracker_h=64u;fx.tracker_ink=0x00ffu;
        assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=
            (__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        uint32_t *got=malloc((size_t)W*H*4u);assert(got);
        readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
        const uint32_t inked=got[(size_t)(H-1u-530u)*W+80u]&0xffffffu;
        const uint32_t neighbor=got[(size_t)(H-1u-530u)*W+81u]&0xffffffu;
        const uint32_t expected=avp_jaguar_rmw_xrgb8888(base,0x00ffu,qconv,131072u)&0xffffffu;
        if(inked!=expected||neighbor!=base)fprintf(stderr,
            "R856 lost HD detail: x80=%06x expected=%06x x81=%06x base=%06x\n",
            inked,expected,neighbor,base);
        assert(inked==expected&&neighbor==base);
        free(got);avp_gl_native_unbind(g);
        puts("R856 widescreen subpixel HD HUD ink: adjacent pixels remain independent");fflush(stdout);
    }
    free(ink);
    /* The compact enhanced automap uses the exact same R834 ink tape on
     * both layouts. The only widescreen-specific operation is coordinate
     * remapping before the existing sampler. */
    {
        const unsigned packet_h=64u, mw=80u, mh=80u;
        const size_t words=((9232u+4u*packet_h+(size_t)mw*mh+511u)/512u)*512u;
        uint32_t *packet=calloc(words,sizeof(*packet));assert(packet);
        packet[0]=20u;packet[1]=100u;packet[2]=mw;packet[3]=mh;
        packet[9232u+4u*packet_h+11u*mw+2u]=1u;
        AvpGLWorldEffects fx={0};fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;
        fx.hud_width=W;fx.wide_art_r850=art;fx.wide_species_r850=0u;
        fx.qconv=qconv;fx.qconv_size=131072u;
        fx.tracker_ops=packet;fx.tracker_x=120u;fx.tracker_y=500u;
        fx.tracker_w=64u;fx.tracker_h=64u;fx.tracker_ink=0x00ffu;fx.map_words_r834=words;
        assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=(__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        uint32_t *got=malloc((size_t)W*H*4u);assert(got);
        readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
        const uint32_t active=got[(size_t)(H-1u-530u)*W+100u]&0xffffffu;
        const uint32_t inactive=got[(size_t)(H-1u-530u)*W+850u]&0xffffffu;
        const uint32_t expected=avp_jaguar_rmw_xrgb8888(base,0x00ffu,qconv,131072u)&0xffffffu;
        if(active!=expected||inactive!=base)fprintf(stderr,
            "R852 wide map active=%06x expected=%06x inactive=%06x\n",active,expected,inactive);
        assert(active==expected&&inactive==base);
        avp_gl_native_unbind(g);
        /* The wide HUD inserts two horizontal gaps in its native artwork.
         * An enhanced full-screen automap must fill those gaps, unlike the
         * tracker/AWA (whose ink belongs to the physical side panels). */
        packet[9232u+4u*packet_h+11u*mw+2u]=0u;
        packet[9232u+4u*packet_h+11u*mw+57u]=1u;
        fx.wide_automap_r852=1u;fx.tracker_x=400u;fx.tracker_w=250u;
        assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
        readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
        /* The same 4:3 automap occupies the centered 1440-pixel view.
         * R855 drew this source mark at 462 (1920-wide). R856 draws it
         * at x=240+462*1440/1920 = 586.5, preserving the normal map size. */
        const uint32_t center_map=got[(size_t)(H-1u-530u)*W+587u]&0xffffffu;
        const uint32_t formerly_stretched=got[(size_t)(H-1u-530u)*W+462u]&0xffffffu;
        const uint32_t outside_pixel=got[(size_t)(H-1u-530u)*W+100u]&0xffffffu;
        if(center_map!=expected||formerly_stretched!=base||outside_pixel!=base)fprintf(stderr,
            "R856 centered automap got=%06x expected=%06x old_x=%06x outside=%06x\n",
            center_map,expected,formerly_stretched,outside_pixel);
        assert(center_map==expected&&formerly_stretched==base&&outside_pixel==base);
        free(packet);free(got);avp_gl_native_unbind(g);
        puts("R856 OpenGL widescreen enhanced automap: original 4:3 size, centered, shared R834 tape");fflush(stdout);
    }
    /* R853 regression: activating the widescreen enhanced automap must NOT
     * switch the scanner, contacts or HUD message tail to the full-map X
     * coordinate system. These are native panel ink, not map geometry. */
    {
        const unsigned map_offset=10240u, native_words=320u*228u;
        const size_t packet_words=((map_offset+(size_t)native_words+511u)/512u)*512u;
        uint32_t *packet=calloc(packet_words,sizeof(*packet));
        uint32_t *transparent_art=calloc(427u*200u,sizeof(*transparent_art));
        assert(packet&&transparent_art);
        packet[8]=0x846u; /* no underlying map marks in this isolated test */
        packet[10]=map_offset;
        packet[map_offset+140u*320u+40u]=0x00ffu;
        AvpGLWorldEffects fx={0};
        fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;
        fx.hud_width=W;fx.wide_art_r850=transparent_art;
        fx.wide_species_r850=0u;fx.qconv=qconv;fx.qconv_size=131072u;
        fx.tracker_ops=packet;fx.tracker_x=400u;fx.tracker_y=500u;
        fx.tracker_w=64u;fx.tracker_h=64u;fx.tracker_ink=0x00ffu;
        fx.map_words_r834=packet_words;
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=
            (__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        uint32_t *got=malloc((size_t)W*H*4u);assert(got);
        const unsigned y=664u,x_panel=183u,x_wrong=243u;
        const uint32_t full=avp_jaguar_rmw_xrgb8888(base,0x00ffu,qconv,131072u)&0xffffffu;
        for(unsigned scanner=0u;scanner<=1u;scanner++){
            /* Test both native 320x228 scanner ink and the R848 full-HD
             * tracker fallback ink used when Full-Resolution Tracker is ON. */
            packet[10]=map_offset|(scanner?0x80000000u:0u);
            packet[map_offset+140u*320u+40u]=scanner?0u:0x00ffu;
            packet[map_offset+2u]=0x00ffu;
            packet[map_offset+4u+15u*112u+24u]=scanner?0x00ffu:0u;
            for(unsigned map_on=0u;map_on<=1u;map_on++){
                fx.wide_automap_r852=map_on;
                assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
                readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
                uint32_t panel=got[(size_t)(H-1u-y)*W+x_panel]&0xffffffu;
                uint32_t ghost=got[(size_t)(H-1u-y)*W+x_wrong]&0xffffffu;
                if(panel!=full||ghost!=base)fprintf(stderr,
                    "R853 wide automap+tracker scanner=%u map_on=%u panel=%06x expected=%06x ghost=%06x background=%06x\n",
                    scanner,map_on,panel,full,ghost,base);
                assert(panel==full&&ghost==base);
                avp_gl_native_unbind(g);
            }
        }
        free(got);free(packet);free(transparent_art);
        puts("R853 widescreen automap toggle preserves Marine tracker scanner placement (no shifted ghost ink)");fflush(stdout);
    }
    /* R857: the Alien right rail is +109 artwork pixels, not +107. The
     * enhanced post-map ink must use that same offset or an Alien-only
     * two-source-pixel ghost remains even though its artwork is aligned.
     * Pixel (1592,664) maps to native (245,140) at 1920x1080. */
    {
        const unsigned map_offset=10240u, native_words=320u*228u;
        const size_t packet_words=((map_offset+(size_t)native_words+511u)/512u)*512u;
        uint32_t *packet=calloc(packet_words,sizeof(*packet));
        uint32_t *transparent_art=calloc(427u*200u,sizeof(*transparent_art));
        uint32_t *got=malloc((size_t)W*H*sizeof(*got));
        assert(packet&&transparent_art&&got);
        packet[8]=0x846u; /* no map marks: isolate the native post-map ink */
        packet[10]=map_offset;
        packet[map_offset+140u*320u+245u]=0x00ffu;
        AvpGLWorldEffects fx={0};
        fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;
        fx.hud_width=W;fx.wide_art_r850=transparent_art;fx.wide_species_r850=1u;
        fx.qconv=qconv;fx.qconv_size=131072u;fx.tracker_ops=packet;
        fx.tracker_x=400u;fx.tracker_y=500u;fx.tracker_w=64u;
        fx.tracker_h=64u;fx.tracker_ink=0x00ffu;fx.map_words_r834=packet_words;
        assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=
            (__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        readpix(0,0,(int)W,(int)H,0x80e1,0x8367,got);assert(!g->error());
        const uint32_t aligned=got[(size_t)(H-1u-664u)*W+1592u]&0xffffffu;
        const uint32_t wrong=got[(size_t)(H-1u-664u)*W+1588u]&0xffffffu;
        const uint32_t expected=avp_jaguar_rmw_xrgb8888(base,0x00ffu,qconv,131072u)&0xffffffu;
        if(aligned!=expected||wrong!=base)fprintf(stderr,
            "R857 Alien shared right-rail ink aligned=%06x expected=%06x ghost=%06x\n",
            aligned,expected,wrong);
        assert(aligned==expected&&wrong==base);
        free(packet);free(transparent_art);free(got);avp_gl_native_unbind(g);
        puts("R857 Alien +109 right rail: live enhanced ink matches authored artwork; no +107 ghost");
        fflush(stdout);
    }
    /* R857: do not trust a geometry-only comparison for the score toggle.
     * Render the *same native score writes* through real OpenGL Standard and
     * Widescreen modes and demand an identical 1920x1080 image. This catches
     * the 2-3 screen-pixel score jump visible in the user's R856 screenshots. */
    {
        uint32_t *standard=malloc((size_t)W*H*4u),*wide=malloc((size_t)W*H*4u);
        uint32_t *transparent_art=calloc(427u*200u,sizeof(*transparent_art));
        assert(standard&&wide&&transparent_art);
        const unsigned center=(H*4u+1u)/3u;
        assert(center<W);
        void (*readpix)(int,int,int,int,unsigned,unsigned,void*)=
            (__typeof__(readpix))g->getproc((const unsigned char*)"glReadPixels");
        for(unsigned species=0u;species<3u;species++){
            memset(ops,0,320u*228u*4u*sizeof(*ops));
            unsigned live_count=0u;
            for(unsigned y=22u;y<36u;y++)for(unsigned x=0u;x<320u;x++){
                if(!avp_wide_hud_score_cell_r857(species,(int)x,y))continue;
                if((x*13u+y*17u)%7u==0u)continue;
                const unsigned c=((x*37u&255u)<<16u)|((y*67u&255u)<<8u)|((x+y*9u)&255u);
                ops[((size_t)y*320u+x)*4u]=0x80000000u|c;
                live_count++;
            }
            assert(live_count>500u);
            AvpGLWorldEffects fx={0};
            fx.hud_ops=ops;fx.hud_word_count=320u*228u*4u;
            fx.hud_width=center;fx.hud_left=(W-center)/2u;
            fx.qconv=qconv;fx.qconv_size=131072u;
            assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
            readpix(0,0,(int)W,(int)H,0x80e1,0x8367,standard);
            assert(!g->error());avp_gl_native_unbind(g);
            fx.hud_width=W;fx.hud_left=0u;
            fx.wide_art_r850=transparent_art;fx.wide_species_r850=species;
            assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,&fx));
            readpix(0,0,(int)W,(int)H,0x80e1,0x8367,wide);
            assert(!g->error());avp_gl_native_unbind(g);
            unsigned mismatches=0u;
            for(size_t i=0u;i<(size_t)W*H;i++){
                if((standard[i]&0xffffffu)!=(wide[i]&0xffffffu)){
                    if(mismatches<4u)fprintf(stderr,
                        "R857 score toggle species=%u pixel %zu standard=%06x wide=%06x\n",
                        species,i,standard[i]&0xffffffu,wide[i]&0xffffffu);
                    mismatches++;
                }
            }
            assert(mismatches==0u);
            printf("R857 score toggle species=%u: %zu identical window pixels, no horizontal displacement\n",
                   species,(size_t)W*H);fflush(stdout);
        }
        memset(ops,0,320u*228u*4u*sizeof(*ops));
        free(standard);free(wide);free(transparent_art);
    }
    /* A previously uploaded wide layer must not leak into Standard HUD / menu. */
    assert(avp_gl_gpu_frame_draw_r793(g,&cache,tex,W,H,lut,W,H,W,H,0,0,0,NULL));
    read_compare(g,&base,1,1,W,H,W,H,0,0,NULL);
    avp_gl_native_unbind(g);
    puts("R850 OpenGL wide->standard switch: exact unmodified backdrop");
    assert(avp_gl_native_bind(g,W,H));del(1,&tex);avp_gl_native_unbind(g);
    free(art);free(ops);free(expected);free(qconv);
    avp_gl_world_reset(&cache);
}
static int native_world_test(Display *d,Window win,int screen){
    AvpGLPresent g={0};AvpGLWorld cache={0};
    if(!avp_gl_open_r702(&g,d,win,screen)){
#if defined(_WIN32) || defined(__APPLE__)
        puts("SKIP: required native OpenGL core context unavailable");return 77;
#else
        assert(!"GLX context unavailable");return 1;
#endif
    }
    unsigned ww=400,wh=300;
#ifdef _WIN32
    RECT actual;assert(GetClientRect(win,&actual));ww=(unsigned)actual.right;wh=(unsigned)actual.bottom;
#elif defined(__APPLE__)
    assert(avp_gl_cocoa_drawable_size(&g,&ww,&wh));
#endif
#if defined(__linux__)
    if(getenv("AVP_TEST_WIDE_R850")||getenv("AVP_TEST_R858_FAST")||getenv("AVP_TEST_R865_FAST")){XWindowAttributes wa;assert(XGetWindowAttributes(d,win,&wa));ww=(unsigned)wa.width;wh=(unsigned)wa.height;}
#endif
    printf("GL renderer: %s; drawable %ux%u\n",g.device,ww,wh);
    if(getenv("AVP_TEST_WIDE_R850")||getenv("AVP_TEST_R858_FAST")||getenv("AVP_TEST_R865_FAST")){
#if defined(__linux__)
        XWindowAttributes wa;assert(XGetWindowAttributes(d,win,&wa));ww=(unsigned)wa.width;wh=(unsigned)wa.height;
#endif
        wide_hud_gpu_r850(&g,ww,wh);avp_gl_close_r702(&g);return 0;
    }
#if defined(__linux__)
    if(getenv("AVP_TEST_FOG_NOTICE_R842")){fog_notice_r842(&g,ww,wh);return 0;}
    if(getenv("AVP_TEST_MODAL_R838")){modal_fade_r838_test(&g,&cache,ww,wh);return 0;}
    if(getenv("AVP_TEST_TERMINAL_R837")){XWindowAttributes wa;assert(XGetWindowAttributes(d,win,&wa));terminal_r837_test(&g,&cache,(unsigned)wa.width,(unsigned)wa.height);return 0;}
    if(getenv("AVP_TEST_MAP_R834")){XWindowAttributes wa;assert(XGetWindowAttributes(d,win,&wa));automap_packet_r834(&g,(unsigned)wa.width,(unsigned)wa.height);return 0;}
    if(getenv("AVP_TEST_VISION_R832")){vision_sidecar_r832(&g,ww,wh);vision_hud_coverage_r833(&g,ww,wh);return 0;}
    if(getenv("AVP_TEST_VISION_R831_FULL")){XWindowAttributes wa;assert(XGetWindowAttributes(d,win,&wa));ww=(unsigned)wa.width;wh=(unsigned)wa.height;}
    if(getenv("AVP_TEST_VISION_R831")){vision_enhanced_compare_r831(&g,ww,wh);puts("R831 focused enhanced vision PASS");fflush(stdout);exit(0);}
    if(getenv("AVP_TEST_VISION_R829")){vision_compare_r829(&g,ww,wh);puts("R829 focused vision PASS");fflush(stdout);exit(0);}
    if(getenv("AVP_TEST_RENDERER_SWITCH_R867")||getenv("AVP_TEST_RESIDENT_R828")||getenv("AVP_TEST_RESIDENT_R830"))resident_large_r828(&g,ww,wh);
    if(getenv("AVP_TEST_SCOPE_R827")||getenv("AVP_TEST_WEAPON_R842"))wall_bilinear_compare_r786(&g,&cache,ww,wh);
    modal_fade_r838_test(&g,&cache,ww,wh);
    terminal_r837_test(&g,&cache,ww,wh);
    replay_shader_r800(&g);
#endif
    /* Filtered gameplay may be the very first OpenGL frame, without any
     * geometry or art texture initialized by the layered path. */
    {
        AvpGLWorld first={0};uint32_t raw[]={0x00123456u,0xffabcdefu,0x0000ff00u,0x800000ffu};
        AvpGLWorldEffects e={0};e.vignette=100;e.scan=(AvpPcScanlines){1,1,2,3,88,0};
        assert(avp_gl_complete_draw_r783(&g,&first,raw,2,2,203,157,ww,wh,17,21,0,&e));
        read_compare(&g,raw,2,2,203,157,ww,wh,17,21,&e);avp_gl_native_unbind(&g);
        assert(first.ready&&first.complete_upload_bytes==16u&&!first.geometry_valid&&!first.fg_valid);
        avp_gl_world_reset(&first);puts("R783: first GL draw without a geometry tape PASS");
    }

    uint32_t invalid=0;
    assert(!avp_gl_draw_r702(NULL,&invalid,1,1,ww,wh,0,0,0));
    assert(!avp_gl_draw_r702(&g,&invalid,1,1,UINT_MAX,wh,0,0,0));
    assert(!avp_gl_draw_r702(&g,&invalid,1,1,ww,UINT_MAX,0,0,0));
    r731_dispatch_test(&g,ww,wh);
    r773_fallback(&g,ww,wh);
    r768_resize_recovery(&g,ww,wh);
    r771_geometry_rows(&g,ww,wh);
    r770_art_failure(&g,ww,wh);
    r757_art_test(&g,ww,wh);
    r763_table_test(&g,ww,wh);
    run(&g,&cache,32,64,ww,wh);run(&g,&cache,127,95,ww,wh);
    avp_gl_world_reset(&cache);avp_gl_close_r702(&g);
#ifdef __APPLE__
    [[win window] setContentSize:NSMakeSize(421,317)];
#elif defined(_WIN32)
    RECT resize={0,0,421,317};assert(avp_win32_adjust_client_r724(win,&resize,WS_OVERLAPPEDWINDOW));
    assert(SetWindowPos(win,NULL,0,0,resize.right-resize.left,resize.bottom-resize.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE));
    assert(GetClientRect(win,&resize));ww=(unsigned)resize.right;wh=(unsigned)resize.bottom;
#else
    XResizeWindow(d,win,421,317);XSync(d,False);ww=421;wh=317;
#endif
    assert(avp_gl_open_r702(&g,d,win,screen));
#ifdef __APPLE__
    assert(avp_gl_cocoa_drawable_size(&g,&ww,&wh));
#endif
    assert(ww>=400&&wh>=300);
    r731_dispatch_test(&g,ww,wh);
    r773_fallback(&g,ww,wh);
    r768_resize_recovery(&g,ww,wh);
    r771_geometry_rows(&g,ww,wh);
    r770_art_failure(&g,ww,wh);
    r757_art_test(&g,ww,wh);
    r763_table_test(&g,ww,wh);
    run(&g,&cache,32,64,ww,wh);
    uint32_t px=0x112233;assert(avp_gl_draw_r702(&g,&px,1,1,ww,wh,0,0,0));
    read_compare(&g,&px,1,1,1,1,ww,wh,0,0,NULL);
    assert(avp_gl_native_swap(&g));avp_gl_native_unbind(&g);
    assert(avp_gl_present_r702(&g,&px,1,1,ww,wh,0,0,0));
    avp_gl_native_hide(&g);
#ifdef _WIN32
    assert(!IsWindowVisible(g.child));
#elif defined(__APPLE__)
    assert([g.child isHidden]);
#endif
    avp_gl_world_reset(&cache);avp_gl_close_r702(&g);
    puts("PASS context recreation, source mutation, cache reuse, fallback presenter, malformed packet and foreground rejection");return 0;
}
/* R813: compare every precomputed rank with the R812 strict-less oracle. */
static void r813_rank_test(void){
    uint32_t rng=0x719d2d13u;unsigned long checked=0;
    for(unsigned trial=0;trial<200000u;trial++){
        AvpWorldRayHit hits[AVP_WORLD_SCENE_MAX_HITS]={0};
        uint32_t ranks[AVP_WORLD_SCENE_MAX_HITS]={0};
        const unsigned count=trial%(AVP_WORLD_SCENE_MAX_HITS+1u);
        double d=0.0;
        for(unsigned i=0;i<count;i++){
            rng=rng*1664525u+1013904223u;
            if(trial&1u)d+=(double)(rng%7u)*((trial&2u)?0.003:0.00000001);
            else d=(double)(rng%1300u)*0.0001;
            hits[i].distance=d;
        }
        if(count>2&&trial%7u==0){hits[0].distance=1.0;hits[1].distance=1.0+1e-9;hits[2].distance=0.5;}
        if(count>1&&trial%13u==0){hits[count-1].distance=1e100;}
        avp_gl_column_depth_ranks_r813(hits,count,ranks);
        for(unsigned i=0;i<count;i++){
            const float depth=(float)(hits[i].distance<0.001?0.001:hits[i].distance);unsigned old=1;
            for(unsigned j=0;j<count;j++)old+=(float)(hits[j].distance<0.001?0.001:hits[j].distance)<depth;
            assert(ranks[i]==old);checked++;
        }
    }
    printf("R813 rank parity: 200000 columns, %lu hit ranks, zero differences\n",checked);
}
int main(void){
    if(!getenv("AVP_TEST_WIDE_R850")&&!getenv("AVP_TEST_R858_FAST")&&!getenv("AVP_TEST_R865_FAST")&&!getenv("AVP_TEST_FOG_NOTICE_R842")&&!getenv("AVP_TEST_WEAPON_R842")&&!getenv("AVP_TEST_MODAL_R838")&&!getenv("AVP_TEST_TERMINAL_R837")&&!getenv("AVP_TEST_MAP_R834")&&!getenv("AVP_TEST_SCOPE_R827")&&!getenv("AVP_TEST_RESIDENT_R828")&&!getenv("AVP_TEST_VISION_R829")&&!getenv("AVP_TEST_VISION_R831")){
    r813_rank_test();
    r771_blend_arithmetic();
    r768_scan_arithmetic();
    r769_ratio_arithmetic();
    pack_tests711();
    cache_budget725();}
#ifdef _WIN32
    avp_win32_dpi_init_r724();
    RECT r={0,0,400,300};assert(avp_win32_adjust_client_r724(NULL,&r,WS_OVERLAPPEDWINDOW));
    HWND win=CreateWindowExW(0,L"STATIC",L"AVP WGL source-world test",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,GetModuleHandleW(NULL),NULL);
    if(!win)return 1;
    assert(GetClientRect(win,&r)&&r.right>=127&&r.bottom>=95);
    int rc=native_world_test(NULL,win,0);DestroyWindow(win);return rc;
#elif defined(__APPLE__)
    @autoreleasepool {
        [NSApplication sharedApplication];
        NSWindow *win=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,400,300)
            styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
        if(!win)return 1;
        [win setReleasedWhenClosed:NO];[win makeKeyAndOrderFront:nil];
        int rc=native_world_test(NULL,[win contentView],0);[win close];[win release];return rc;
    }
#else
    Display *d=XOpenDisplay(NULL);assert(d);int screen=DefaultScreen(d);
    const int large=getenv("AVP_TEST_R858_FAST")!=NULL||getenv("AVP_TEST_R865_FAST")!=NULL||getenv("AVP_TEST_WIDE_R850")!=NULL||getenv("AVP_TEST_VISION_R831_FULL")!=NULL||getenv("AVP_TEST_MAP_R834")!=NULL||getenv("AVP_TEST_TERMINAL_R837")!=NULL;
    Window win=XCreateSimpleWindow(d,RootWindow(d,screen),0,0,large?(getenv("AVP_TEST_R865_FAST")?640:(getenv("AVP_TEST_WIDE_R850")||getenv("AVP_TEST_R858_FAST")?1920:2560)):400,large?(getenv("AVP_TEST_R865_FAST")?360:(getenv("AVP_TEST_WIDE_R850")||getenv("AVP_TEST_R858_FAST")?1080:1440)):300,0,0,0);XMapWindow(d,win);XSync(d,False);
    int rc=native_world_test(d,win,screen);XDestroyWindow(d,win);XCloseDisplay(d);return rc;
#endif
}
