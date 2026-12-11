/* R704 independently authored OpenGL 3.3 source-world + foreground adapter.
 * Uses existing validated AVFL source coordinates and original source texels.
 * No external renderer implementation; system GL only. */
#ifndef AVP_GL_WORLD_R704_H
#define AVP_GL_WORLD_R704_H
#ifndef AVP_GL_STAGE_R866
#define AVP_GL_STAGE_R866(label) ((void)0)
#endif
#include "pc_gl_present_r702.h"
#include "pc_gl_bilinear_r785.h"
#include "pc_gl_fg_dirty_r738.h"
#include "pc/pc_vulkan_layered_frame.h"
#include "pc/pc_hybrid_overlay.h"
#include "../include/pc/pc_vr_preview.h"
#include "../include/pc/pc_scanlines.h"
#include "../../pc_video/damage_presentation.h"
#include "../../pc_video/terminal_packet_r837.h"
#include "../../jaguar/avp_gpu/rgb_clut_r578.h"
#include "avp_types.h"
#include "../../jaguar/avp_gpu/vision_palettes_r612.h"
#include "../../jaguar/avp_gpu/wide_hud_geometry_r850.h"
#define AVP_WIDE_GL_STR1_R857(x) #x
#define AVP_WIDE_GL_STR_R857(x) AVP_WIDE_GL_STR1_R857(x)

#if defined(__SSE2__) && (defined(__i386__) || defined(__x86_64__)) && !defined(AVP_GL_PACK_SCALAR)
#include <emmintrin.h>
#define AVP_GL_PACK_SSE2 1
#endif

#if !defined(_WIN32)
#include <pthread.h>
#endif

#define AVP_GL_WORLD_CACHE_CAP (128u*1024u*1024u)
typedef struct {
    unsigned tex,w,h,encoding,hidden_frames;
    uint32_t *copy;
    uint64_t tape_serial; /* R774: host-certified immutable source */
    uint32_t art_id; /* R775: non-recycling, byte-verified shared entry */
} AvpGLWorldTexture;
#include "pc_gl_kill_notice_r842.h"
#define AVP_GL_WORLD_UNIFORMS(X) \
    X(geometry) X(art) X(cry) X(fg) X(qconv) X(gpu_frame) X(hud_ops) X(hud_width) X(hud_left) X(hud_fixed) X(hud_filter) X(hud_compat) X(tracker_x) X(tracker_y) X(tracker_w) X(tracker_h) X(tracker_ink) X(map_packet_r834) X(combined_map_r841) \
    X(clut_on) X(clut_reciprocal) X(clut_prev) X(clut_cur) X(clut_weight) X(ox) \
    X(oy) X(dw) X(dh) X(src_w) X(src_h) X(scale_rx) X(scale_ry) X(edge_rx) X(edge_ry) X(scan_on) X(scan_style) \
    X(scan_period) X(scan_recip) X(scan_bias) X(scan_weights) X(vignette) X(vignette_opacity) \
    X(cross_x) X(cross_y) X(cross_unit) X(mode) X(slot) \
    X(encoding) X(scan_x) X(scan_y) X(life_fade) X(vent_fade) X(vision_mode_r829) X(vision_full_r829) \
    X(vision_sidecar_r831) X(vision_palette_r831) X(vision_bg_r831) X(vision_heat_r831) X(vision_distance_r831) X(kill_ink_r842) X(kill_x0_r842) X(kill_x1_r842) X(kill_rows_r842) X(wide_art_r850) X(wide_hud_r850) X(wide_automap_r852) X(wide_bright_r854) X(wide_pal_r855)
#define AVP_GL_WORLD_ENUM(n) AVP_GL_UNI_##n,
typedef enum { AVP_GL_WORLD_UNIFORMS(AVP_GL_WORLD_ENUM) AVP_GL_UNI_COUNT } AvpGLWorldUniform;
#undef AVP_GL_WORLD_ENUM
#define AVP_GL_WORLD_NAME(n) #n,
static const char *const avp_gl_world_uniform_names[]={AVP_GL_WORLD_UNIFORMS(AVP_GL_WORLD_NAME)};
#undef AVP_GL_WORLD_NAME
#undef AVP_GL_WORLD_UNIFORMS

/* R731: dispatch and limits belong to the current native context. */
typedef struct {
    AvpGLContext context;
    void (AVP_GL_CALL *active)(unsigned);
    void (AVP_GL_CALL *uniform)(int,int);
    void (AVP_GL_CALL *uniform_array)(int,int,const int*);
    void (AVP_GL_CALL *getint)(unsigned,int*);
    void (AVP_GL_CALL *deletetex)(int,const unsigned*);
    void (AVP_GL_CALL *deleteprogram)(unsigned);
    void (AVP_GL_CALL *enable)(unsigned);
    void (AVP_GL_CALL *disable)(unsigned);
    void (AVP_GL_CALL *scissor)(int,int,int,int);
    void (AVP_GL_CALL *pixelstore)(unsigned,int);
    int (AVP_GL_CALL *location)(unsigned,const char*);
    int maxtex,glmajor;
} AvpGLWorldDispatch;

typedef struct {
    AvpGLWorldDispatch dispatch;
    uint64_t dispatch_lookups,limit_queries;
    unsigned program,geom,foreground,lut,qconv,w,h,fg_w,fg_h;
    unsigned hud_tex;uint32_t *hud_copy;int hud_valid;
    unsigned wide_tex_r850;uint32_t *wide_copy_r850;int wide_valid_r850;
    unsigned vision_palette_tex_r831; /* immutable per context */
    unsigned modal_tex_r835,modal_w_r835,modal_h_r835,modal_valid_r835; /* frozen outgoing scene, context-owned */
    uint64_t hud_upload_bytes,hud_uploads,hud_reuses;
    /* R826: independent resident coverage storage, not the shared RGB crop. */
    unsigned tracker_tex_r826,tracker_w_r826,tracker_h_r826;
    uint32_t *tracker_copy_r826;size_t tracker_capacity_r826;
    int tracker_valid_r826;
    uint64_t tracker_bytes_r826,tracker_uploads_r826,tracker_reuses_r826;
    /* R709: locations and values belong exclusively to this linked program.
     * Reset with its context; discard value validity on any draw error. */
    int uniform_location[AVP_GL_UNI_COUNT],uniform_value[AVP_GL_UNI_COUNT];
    unsigned char uniform_valid[AVP_GL_UNI_COUNT];
    uint64_t uniform_lookups,uniform_writes,uniform_reuses;
    AvpPcScanlines scan_cycle_settings;
    uint64_t scan_cycle_uploads,clut_reciprocal_uploads;
    unsigned vignette_cached_strength;
    uint64_t vignette_curve_uploads;
    uint64_t texture_parameter_writes,crosshair_scissor_pixels;
    AvpGLWorldTexture slot[AVP_WORLD_SCENE_IMAGE_SLOTS];
    uint32_t *lut_copy;
    uint8_t *qconv_copy;
    uint16_t *packed_refs;
    size_t packed_capacity;
    unsigned gx0,gy0,gx1,gy1;
    uint32_t *fg_copy;
    size_t fg_capacity;
    unsigned fx0,fy0,fx1,fy1;
    int geometry_valid,fg_valid;
    int filtered_geometry; /* 1=RGBA32UI, 2=compact RG32UI, 0=nearest */
    uint64_t compact_geometry_bytes_avoided,compact_geometry_uploads;
    unsigned filtered_frames;
    uint64_t geometry_tape_serial,lut_tape_serial;
    int lut_canonical;
    uint64_t cross_tape_lut_skips;
    uint64_t tape_pack_skips,tape_art_skips,tape_lut_skips,tape_bytes_avoided;
    uint64_t cross_tape_art_skips,cross_tape_art_bytes;
    uint64_t geometry_bytes,foreground_bytes,foreground_snapshot_bytes;
    unsigned geometry_uploads,geometry_reuses,foreground_uploads,foreground_reuses,geometry_partial_uploads,foreground_partial_uploads;
    unsigned uploads,reuses,frames;
    uint64_t art_upload_bytes,art_return_reuses,art_evictions;
    size_t art_retained_bytes; /* logical R32UI texture storage, excludes driver overhead */
    int ready;
    uint64_t gpu_frame_draws; /* GPU-resident source, no CPU readback/upload */
    uint64_t complete_frames,complete_upload_bytes; /* R783, full RGB source frames */
    int complete_disabled;
    int modal_rgb_valid_r836;
    uint64_t modal_rgb_uploads_r836,modal_rgb_reuses_r836,modal_rgb_partial_r836,modal_rgb_bytes_r836;
    uint64_t stereo_frames,stereo_cpu_skips;
    int stereo_disabled;
} AvpGLWorld;
/* Host effects are applied AFTER native scaling, in the same order as the
 * CPU host. Crosshair overwrites the world/foreground before the two filters. */
typedef struct {
    AvpPcScanlines scan;
    unsigned vignette;
    int crosshair_x,crosshair_y,crosshair_unit;
    AvpDamagePresentationBlend clut;
    const uint8_t *qconv;
    size_t qconv_size;
    /* R794 native HUD command surface; borrowed for this draw only. */
    const uint32_t *hud_ops;size_t hud_word_count;
    unsigned hud_left,hud_width,hud_fixed,hud_filter;
    const uint32_t *tracker_ops;unsigned tracker_x,tracker_y,tracker_w,tracker_h,tracker_ink;size_t map_words_r834;
    const uint32_t *hud_compat_rgb; /* R821 already CLUT/HUD-composited crop */
    const uint32_t *wide_art_r850; /* 427x200 0xAARRGGBB; independent of hi_res_hud */
    unsigned wide_species_r850;
    unsigned wide_automap_r852; /* enhanced map covers expansion columns */
    int wide_bright_r854; /* existing brightness control; R855 ink uses active original palette */
    int wide_pal_r855[32]; /* shared original Jaguar HUD ink palette, not RGB converted */
    unsigned life_fade,vent_fade;
    const AvpGLKillNoticeR842 *kill_notice_r842;
    unsigned cache_modal_rgb_r836;
    unsigned terminal_packet_r837;
    unsigned vision_mode_r829,vision_full_r829;
    /* R831: borrowed GPU-owned RG32UI texture, scene size, GL bottom-up.
     * R bit0: any foreground write; bit1: nonzero heat record;
     * R bits8..15: record high byte. G: raw float wall distance bits,
     * FLT_MAX (or nonpositive) for projected floor/ceiling fallback.
     * Must describe actual final coverage after actors, weapons and HUD.
     * Not enabled in production until all those producers exist. */
    unsigned vision_sidecar_r831,vision_bg_r831,vision_heat_r831,vision_distance_r831;
} AvpGLWorldEffects;

/* GL objects are owned by the associated context; this is also safe after
 * context destruction. Never retain a CPU snapshot across context changes. */
static inline void avp_gl_world_reset(AvpGLWorld *s){
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)free(s->slot[i].copy);
    free(s->tracker_copy_r826);free(s->hud_copy);free(s->wide_copy_r850);free(s->lut_copy);free(s->qconv_copy);free(s->packed_refs);free(s->fg_copy);memset(s,0,sizeof(*s));
}

/* Same endpoints and rounding as the original PC Jaguar CLUT pass.
 * Apply only to the world reference AFTER source parity has been checked.
 * The GPU independently transforms its sampled source pixels, not this image. */
static inline int avp_gl_world_clut_active(AvpDamagePresentationBlend b){
    return b.current || (b.previous && b.weight<256u);
}
/* R730: the frame-local color maps and lookup tables are immutable while
 * each worker transforms a disjoint span of the reference image. */
#if !defined(_WIN32)
typedef struct {
    uint32_t *pixels;
    size_t count;
    const AvpR578Clut *map;
    const uint8_t *qconv;
    const uint32_t *cry;
} AvpGLClutSpan;
static inline void *avp_gl_clut_span_worker(void *arg){
    const AvpGLClutSpan *j=(const AvpGLClutSpan *)arg;
    avp_r578_rgb_span(j->pixels,j->count,j->map,j->qconv,j->cry);
    return NULL;
}
static inline int avp_gl_clut_disjoint(const void *a,size_t an,const void *b,size_t bn){
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x<=y ? y-x>=an : x-y>=bn;
}
#endif
static inline void avp_gl_world_clut_reference(uint32_t *world,size_t count,
        AvpDamagePresentationBlend b,const uint8_t *q,size_t n,const uint32_t *cry_lut){
    if(!avp_gl_world_clut_active(b)||!q||n<131072u)return;
    /* R726: use the same immutable canonical CRY table already prepared for
     * the source world. QCONV is still read live and the original scalar
     * reference remains available. No change to shader or blend rounding. */
    if(cry_lut&&count>=4096u){
        AvpR578Clut map;avp_r578_init(&map,b);
#if !defined(_WIN32)
        unsigned workers=count>=1048576u?4u:1u;
        const char *override=getenv("AVP_HYBRID_SOURCE_THREADS");
        if(override&&strcmp(override,"1")==0)workers=1u;
        else if(override&&strcmp(override,"4")==0)workers=4u;
        /* Preserve the serial path for unusual overlapping caller buffers. */
        if(workers>1u&&count<=SIZE_MAX/sizeof(*world)&&
           avp_gl_clut_disjoint(world,count*sizeof(*world),q,131072u)&&
           avp_gl_clut_disjoint(world,count*sizeof(*world),cry_lut,65536u*sizeof(*cry_lut))){
            /* No-op endpoints should not start threads. */
            if((!b.weight&&b.previous!=b.current&&!b.previous)||
               ((b.weight==256u||b.previous==b.current)&&!b.current))return;
            pthread_t threads[4];int started[4]={0};AvpGLClutSpan jobs[4];
            size_t offset=0;
            for(unsigned k=0;k<workers;k++){
                size_t len=count/workers+(k<count%workers);
                jobs[k]=(AvpGLClutSpan){world+offset,len,&map,q,cry_lut};offset+=len;
            }
            for(unsigned k=1;k<workers;k++){
                if(pthread_create(&threads[k],NULL,avp_gl_clut_span_worker,&jobs[k])==0)started[k]=1;
                else avp_gl_clut_span_worker(&jobs[k]);
            }
            avp_gl_clut_span_worker(&jobs[0]);
            for(unsigned k=1;k<workers;k++)if(started[k])(void)pthread_join(threads[k],NULL);
            return;
        }
#endif
        avp_r578_rgb_span(world,count,&map,q,cry_lut);
    }else{
        for(size_t i=0;i<count;i++)world[i]=avp_damage_blend_pixel(world[i],b,q,n);
    }
}

/* Preserve the shared AVFL v1 wire. Only the GL upload is compact: four
 * unsigned 16-bit components, 0xffff = void, shade biased by 255. Compare
 * each exact record against the previous successfully uploaded packet. */
static inline uint32_t avp_gl_world_le32(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8u)|((uint32_t)p[2]<<16u)|((uint32_t)p[3]<<24u);
}
/* R728: independent row bands write disjoint compact records. Each band
 * accumulates private dirty bounds; only the caller touches GL state. */
typedef struct {
    const uint8_t *wire;
    uint16_t *packed;
    unsigned w,y0,y1,gx0,gy0,gx1,gy1;
    int comparable,ok;
} AvpGLPackBand;
static inline void avp_gl_world_pack_band(AvpGLPackBand *job){
    const unsigned w=job->w;
    const int comparable=job->comparable;
    job->ok=0;
    const uint8_t *p=job->wire+(size_t)job->y0*w*16u;
    for(unsigned j=job->y0;j<job->y1;j++){
        unsigned i=0,row_min=w,row_max=0;
#ifdef AVP_GL_PACK_SSE2
        /* R711: two little-endian wire records at once. Signed bounds
         * allow only -1 for void; saturation cannot change valid values. */
        const __m128i low=_mm_setr_epi32(-1,0,0,-255);
        const __m128i high=_mm_setr_epi32(AVP_WORLD_SCENE_IMAGE_SLOTS-1,8191,8191,255);
        const __m128i bias=_mm_setr_epi32(0,0,0,255);
        for(;i+1u<w;i+=2u,p+=32u){
            const __m128i a=_mm_loadu_si128((const __m128i *)(const void *)p);
            const __m128i b=_mm_loadu_si128((const __m128i *)(const void *)(p+16u));
            const __m128i bad=_mm_or_si128(_mm_or_si128(_mm_cmpgt_epi32(low,a),_mm_cmpgt_epi32(a,high)),
                _mm_or_si128(_mm_cmpgt_epi32(low,b),_mm_cmpgt_epi32(b,high)));
            if(_mm_movemask_epi8(bad))return;
            const __m128i r=_mm_packs_epi32(_mm_add_epi32(a,bias),_mm_add_epi32(b,bias));
            uint16_t *d=job->packed+((size_t)j*w+i)*4u;
            if(comparable){
                const unsigned equal=(unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(r,_mm_loadu_si128((const __m128i *)(const void *)d)));
                if(equal==65535u)continue;
                const unsigned lo=i+((equal&255u)==255u),hi=i+1u+((equal&65280u)!=65280u);
                if(!row_max)row_min=lo;
                row_max=hi;
            }
            _mm_storeu_si128((__m128i *)(void *)d,r);
        }
#endif
        for(;i<w;i++,p+=16u){
            const uint32_t slot=avp_gl_world_le32(p),x=avp_gl_world_le32(p+4),
                y=avp_gl_world_le32(p+8),shade=avp_gl_world_le32(p+12);
            if((slot!=AVP_VK_FLAT_NO_IMAGE&&slot>=AVP_WORLD_SCENE_IMAGE_SLOTS)||
               x>=8192u||y>=8192u||(shade>255u&&shade<UINT32_MAX-254u))return;
            uint16_t r[4]={(uint16_t)slot,(uint16_t)x,(uint16_t)y,(uint16_t)(shade+255u)};
            uint16_t *d=job->packed+((size_t)j*w+i)*4u;
            if(comparable&&!memcmp(d,r,sizeof(r)))continue;
            memcpy(d,r,sizeof(r));
            if(comparable){
                if(!row_max)row_min=i;
                row_max=i+1u;
            }
        }
        /* R740: records are visited in increasing x and rows in increasing y.
         * Reduce exact dirty bounds once per row, rather than per changed pair.
         * An invalid band is discarded by the caller regardless of bounds. */
        if(row_max){
            if(row_min<job->gx0)job->gx0=row_min;
            if(row_max>job->gx1)job->gx1=row_max;
            if(j<job->gy0)job->gy0=j;
            if(j+1u>job->gy1)job->gy1=j+1u;
        }
    }
    job->ok=1;
}
#if !defined(_WIN32)
static inline void *avp_gl_world_pack_worker(void *opaque){
    avp_gl_world_pack_band((AvpGLPackBand *)opaque);
    return NULL;
}
#endif
static inline int avp_gl_world_pack_refs(AvpGLWorld *s,const AvpVkLayeredFrame *f){
    s->geometry_tape_serial=0; /* direct or new-packet packing invalidates identity */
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
    unsigned workers=1u;
#if !defined(_WIN32)
    pthread_t threads[4];int started[4]={0};
    if(n>=1048576u&&h>=4u)workers=4u;
    const char *override=getenv("AVP_HYBRID_SOURCE_THREADS");
    if(override&&strcmp(override,"1")==0)workers=1u;
    else if(override&&strcmp(override,"4")==0&&h>=4u)workers=4u;
#endif
    AvpGLPackBand jobs[4]={{0}};
    for(unsigned k=0;k<workers;k++){
        AvpGLPackBand *j=&jobs[k];
        j->wire=f->geometry.data+AVP_VK_FLAT_HEADER_BYTES;j->packed=s->packed_refs;
        j->w=w;j->y0=(unsigned)((uint64_t)k*h/workers);
        j->y1=(unsigned)((uint64_t)(k+1u)*h/workers);
        j->gx0=w;j->gy0=h;j->comparable=comparable;
    }
#if !defined(_WIN32)
    for(unsigned k=1;k<workers;k++){
        if(pthread_create(&threads[k],NULL,avp_gl_world_pack_worker,&jobs[k])==0)started[k]=1;
        else avp_gl_world_pack_band(&jobs[k]);
    }
#endif
    avp_gl_world_pack_band(&jobs[0]);
#if !defined(_WIN32)
    for(unsigned k=1;k<workers;k++)if(started[k])(void)pthread_join(threads[k],NULL);
#endif
    for(unsigned k=0;k<workers;k++){
        const AvpGLPackBand *j=&jobs[k];
        if(!j->ok)return 0;
        if(comparable&&j->gx1){
            if(j->gx0<s->gx0)s->gx0=j->gx0;
            if(j->gy0<s->gy0)s->gy0=j->gy0;
            if(j->gx1>s->gx1)s->gx1=j->gx1;
            if(j->gy1>s->gy1)s->gy1=j->gy1;
        }
    }
    if(comparable&&s->gx1==0)s->geometry_valid=1;
    return 1;
}
/* R774: only the owner of a builder-certified immutable tape may supply
 * a nonzero serial. Never infer identity from malloc addresses or hashes.
 * A different serial or an invalidated GPU upload uses the old exact scan. */
static inline int avp_gl_world_pack_tape_r774(AvpGLWorld *s,const AvpVkLayeredFrame *f,uint64_t serial){
    if(serial&&f->validated_build&&s->geometry_tape_serial==serial&&s->geometry_valid&&
       s->w==f->layers.width&&s->h==f->layers.height){
        s->gx0=s->w;s->gy0=s->h;s->gx1=s->gy1=0;
        s->tape_pack_skips++;s->tape_bytes_avoided+=(uint64_t)s->w*s->h*16u;
        return 1;
    }
    return avp_gl_world_pack_refs(s,f);
}
/* R769: for 0 <= p < dst <= 8192, src <= 8192, the Q16
 * reciprocal ratio underestimates floor(p*src/dst) by at most one.
 * The product is below 8192*65536, so uint32 arithmetic is exact.
 * The vignette uses the same identity with src=1024. */
static inline unsigned avp_gl_world_ratio_r769(unsigned src,unsigned dst){
    return (src<<16u)/dst;
}
/* Inverse nearest-neighbor mapping, identical to the per-slot scissors. */
static inline unsigned avp_gl_world_bound(unsigned p,unsigned dst,unsigned src){
    return (unsigned)(((uint64_t)p*dst+src-1u)/src);
}
static inline void avp_gl_world_integer_tex(AvpGLPresent *g,AvpGLWorld *s,unsigned name){
    g->bindtex(0x0de1,name);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
    g->param(0x0de1,0x2802,0x812f);g->param(0x0de1,0x2803,0x812f);
    s->texture_parameter_writes+=4;
}
/* R757: same-size, same-encoding art can be updated in place. Only a
 * successful upload establishes a valid snapshot. */
static inline int avp_gl_world_upload_art(AvpGLPresent *g,AvpGLWorld *s,
        AvpGLWorldTexture *t,const AvpVkWallPixelSource *a){
    t->tape_serial=0;t->art_id=0;
    const unsigned w=a->width,h=a->height;
    const size_t n=(size_t)w*h*4u;
    const int comparable=t->copy&&t->w==w&&t->h==h&&t->encoding==a->encoding;
    unsigned x0=0,y0=0,x1=w,y1=h;
    if(comparable)avp_gl_art_dirty_r762(t->copy,a->words,w,h,&x0,&y0,&x1,&y1);
    if(comparable&&!x1){
        s->reuses++;
        if(t->hidden_frames)s->art_return_reuses++;
        return 1;
    }
    const int partial=comparable&&(x0||y0||x1!=w||y1!=h);
    /* R761: a full dirty rectangle still has matching R32UI storage.
     * Reuse it instead of redefining the texture with glTexImage2D.
     * A missing snapshot (including after an upload error), dimension
     * or encoding change retains the original full allocation path. */
    if(comparable){
        if((x0==0&&x1==w)||y1-y0==1){
            g->subimage(0x0de1,0,x0,y0,x1-x0,y1-y0,0x8d94,0x1405,a->words+(size_t)y0*w+x0);
        }else{
            g->pixelstore(0x0cf2,(int)w);
            g->subimage(0x0de1,0,x0,y0,x1-x0,y1-y0,0x8d94,0x1405,a->words+(size_t)y0*w+x0);
            g->pixelstore(0x0cf2,0);
        }
    }else g->image(0x0de1,0,0x8236,w,h,0,0x8d94,0x1405,a->words);
    if(g->error()){free(t->copy);t->copy=NULL;return 0;}
    if(t->w!=w||t->h!=h){free(t->copy);t->copy=NULL;}
    if(!t->copy)t->copy=malloc(n);
    if(t->copy){
        if(!partial)memcpy(t->copy,a->words,n);
        else if(x0==0&&x1==w)memcpy(t->copy+(size_t)y0*w,a->words+(size_t)y0*w,(size_t)(y1-y0)*w*4u);
        else for(unsigned j=y0;j<y1;j++)memcpy(t->copy+(size_t)j*w+x0,a->words+(size_t)j*w+x0,(size_t)(x1-x0)*4u);
    }
    t->w=w;t->h=h;t->encoding=a->encoding;s->uploads++;
    s->art_upload_bytes+=(uint64_t)(x1-x0)*(y1-y0)*4u;
    return 1;
}
/* R764: exact texel rectangles for both lookup formats. Preserve the
 * 256-texel source stride for narrow and odd-width R8UI uploads. */
static inline int avp_gl_world_upload_table_r763(AvpGLPresent *g,void **snapshot,
        const void *data,unsigned h,unsigned element_bytes){
    const size_t stride=256u*element_bytes,n=stride*h;
    const unsigned internal=element_bytes==4?0x8236:0x8232;
    const unsigned type=element_bytes==4?0x1405:0x1401;
    const unsigned char *src=data;
    unsigned char *old=*snapshot;
    unsigned x0=0,x1=256,y0=0,y1=h;
    if(old){
        if(!memcmp(old,src,n))return 1;
        while(y0<h&&!memcmp(old+(size_t)y0*stride,src+(size_t)y0*stride,stride))y0++;
        if(y0==h)return 1;
        while(y1>y0+1&&!memcmp(old+(size_t)(y1-1)*stride,src+(size_t)(y1-1)*stride,stride))y1--;
        x0=256;x1=0;
        for(unsigned y=y0;y<y1&&(x0||x1<256);y++){
            const unsigned char *a=old+(size_t)y*stride,*b=src+(size_t)y*stride;
            if(x0&&memcmp(a,b,(size_t)x0*element_bytes)){
                unsigned x=0;
                while(x0-x>=16u&&!memcmp(a+(size_t)x*element_bytes,b+(size_t)x*element_bytes,16u*element_bytes))x+=16u;
                while(x<x0&&!memcmp(a+(size_t)x*element_bytes,b+(size_t)x*element_bytes,element_bytes))x++;
                x0=x;
            }
            if(x1<256&&memcmp(a+(size_t)x1*element_bytes,b+(size_t)x1*element_bytes,(size_t)(256-x1)*element_bytes)){
                unsigned x=256;
                while(x-x1>=16u&&!memcmp(a+(size_t)(x-16u)*element_bytes,b+(size_t)(x-16u)*element_bytes,16u*element_bytes))x-=16u;
                while(x>x1&&!memcmp(a+(size_t)(x-1u)*element_bytes,b+(size_t)(x-1u)*element_bytes,element_bytes))x--;
                x1=x;
            }
        }
        if((x0||x1!=256)&&y1-y0>1)g->pixelstore(0x0cf2,256);
        g->subimage(0x0de1,0,x0,y0,x1-x0,y1-y0,0x8d94,type,src+(size_t)y0*stride+(size_t)x0*element_bytes);
        if((x0||x1!=256)&&y1-y0>1)g->pixelstore(0x0cf2,0);
    }else g->image(0x0de1,0,internal,256,h,0,0x8d94,type,src);
    if(g->error()){free(old);*snapshot=NULL;return 0;}
    if(!old){old=malloc(n);*snapshot=old;}
    if(old){
        if(x0==0&&x1==256)memcpy(old+(size_t)y0*stride,src+(size_t)y0*stride,(size_t)(y1-y0)*stride);
        else for(unsigned y=y0;y<y1;y++){
            size_t off=(size_t)y*stride+(size_t)x0*element_bytes;
            memcpy(old+off,src+off,(size_t)(x1-x0)*element_bytes);
        }
    }
    return 1;
}
/* R725: retain offscreen art under the existing logical texture budget.
 * Visible slots have priority, and stale dimensions are released before
 * allocating replacements. CPU snapshots have the same separate byte cap.
 * Age saturates rather than wrapping; no texture identity is trusted without
 * the exact content check performed at submission. Context owns GL objects. */
static inline void avp_gl_world_discard_art_r770(AvpGLWorldTexture *t,
        void (AVP_GL_CALL *deletetex)(int,const unsigned*)){
    if(t->tex)deletetex(1,&t->tex);
    free(t->copy);memset(t,0,sizeof(*t));
}
static inline void avp_gl_world_release_art(AvpGLWorld *s,unsigned k,
        void (AVP_GL_CALL *deletetex)(int,const unsigned*)){
    avp_gl_world_discard_art_r770(&s->slot[k],deletetex);
    s->art_evictions++;
}
/* An error can be reported after allocating or modifying actual GPU storage.
 * Drop the object as well as its snapshot: otherwise a first failed allocation
 * has zero recorded dimensions and can escape the hidden-art byte budget. */
static inline int avp_gl_world_bind_art_r770(AvpGLPresent *g,AvpGLWorld *s,
        AvpGLWorldTexture *t,const AvpVkWallPixelSource *a){
    if(!t->tex){
        g->gentex(1,&t->tex);
        if(!t->tex)return 0;
        avp_gl_world_integer_tex(g,s,t->tex);
        if(g->error())goto fail;
    }else g->bindtex(0x0de1,t->tex);
    if(!avp_gl_world_upload_art(g,s,t,a))goto fail;
    t->hidden_frames=0;return 1;
fail:
    avp_gl_world_discard_art_r770(t,s->dispatch.deletetex);return 0;
}
/* Certified tape identity proves the already-uploaded packed source bytes
 * have not changed. Keep the exact comparison on every other path. */
static inline int avp_gl_world_bind_art_tape_r774(AvpGLPresent *g,AvpGLWorld *s,
        AvpGLWorldTexture *t,const AvpVkWallPixelSource *a,uint64_t serial,uint32_t art_id){
    if(serial&&((t->tape_serial==serial)||(art_id&&t->art_id==art_id))&&
       t->tex&&t->copy&&t->w==a->width&&t->h==a->height&&t->encoding==a->encoding){
        g->bindtex(0x0de1,t->tex);s->reuses++;
        const uint64_t bytes=(uint64_t)t->w*t->h*4u;
        if(t->tape_serial==serial){s->tape_art_skips++;s->tape_bytes_avoided+=bytes;}
        else{s->cross_tape_art_skips++;s->cross_tape_art_bytes+=bytes;}
        t->tape_serial=serial;t->art_id=art_id;
        if(t->hidden_frames)s->art_return_reuses++;
        t->hidden_frames=0;return 1;
    }
    if(!avp_gl_world_bind_art_r770(g,s,t,a))return 0;
    t->tape_serial=serial;t->art_id=serial?art_id:0;return 1;
}
/* Exact QCONV normalization for the brightest 8-bit channel. Zero is
 * handled before indexing in the shader. Each value fits signed int. */
static inline void avp_gl_world_clut_reciprocal_r770(int table[256]){
    table[0]=0;
    for(unsigned y=1;y<256;y++)table[y]=(int)(65280u/y);
}
static inline void avp_gl_world_trim_art(AvpGLWorld *s,const AvpVkLayeredFrame *f,
        const unsigned *used,size_t visible_bytes,size_t cap,
        void (AVP_GL_CALL *deletetex)(int,const unsigned*)){
    size_t hidden=0;
    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){
        AvpGLWorldTexture *t=&s->slot[k];
        if(!t->tex)continue;
        if(used[k]){
            if(t->w!=f->pixels[k].width||t->h!=f->pixels[k].height)
                avp_gl_world_release_art(s,k,deletetex);
        }else{
            if(t->hidden_frames<UINT_MAX)t->hidden_frames++;
            hidden+=(size_t)t->w*t->h*4u;
        }
    }
    const size_t allowance=visible_bytes<=cap?cap-visible_bytes:0;
    while(hidden>allowance){
        unsigned victim=AVP_WORLD_SCENE_IMAGE_SLOTS,age=0;
        for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){
            const AvpGLWorldTexture *t=&s->slot[k];
            if(!used[k]&&t->tex&&t->hidden_frames>=age){victim=k;age=t->hidden_frames;}
        }
        if(victim==AVP_WORLD_SCENE_IMAGE_SLOTS)break;
        const AvpGLWorldTexture *t=&s->slot[victim];
        hidden-=(size_t)t->w*t->h*4u;
        avp_gl_world_release_art(s,victim,deletetex);
    }
    s->art_retained_bytes=visible_bytes+hidden;
}
/* Only accepted CPU parity-checked immutable frames reach this function.
 * Draw to the back buffer without swapping; caller can discard on failure.
 * Output uses exact integer nearest scaling rather than interpolated UVs. */
/* Called with context current. Never publish partially loaded state. */
static inline int avp_gl_world_dispatch_init(AvpGLPresent *g,AvpGLWorld *s){
    if(!g->ctx||!g->getproc||!g->error)return 0;
    if(s->dispatch.context)return s->dispatch.context==g->ctx;
    AvpGLWorldDispatch d={0};
#define GLR(f,n) do{ s->dispatch_lookups++; d.f=(__typeof__(d.f))g->getproc((const unsigned char*)n); if(!d.f)return 0; }while(0)
    GLR(active,"glActiveTexture");GLR(uniform,"glUniform1i");GLR(uniform_array,"glUniform1iv");GLR(getint,"glGetIntegerv");GLR(deletetex,"glDeleteTextures");GLR(deleteprogram,"glDeleteProgram");GLR(location,"glGetUniformLocation");
    GLR(enable,"glEnable");GLR(disable,"glDisable");GLR(scissor,"glScissor");GLR(pixelstore,"glPixelStorei");
#undef GLR
    s->limit_queries++;
    d.getint(0x0d33,&d.maxtex);d.getint(0x821b,&d.glmajor);
    if(g->error()||d.maxtex<256)return 0;
    d.context=g->ctx;s->dispatch=d;return 1;
}
/* R768: allocation dimensions are trustworthy only after a successful GL
 * call. A failed resize may already have replaced the previous storage. */
static inline int avp_gl_world_upload_geometry_r768(AvpGLPresent *g,AvpGLWorld *s,unsigned w,unsigned h){
    if(s->geometry_valid)s->geometry_reuses++;
    else{
        const unsigned gw=s->gx1-s->gx0,gh=s->gy1-s->gy0;
        if(s->w!=w||s->h!=h)g->image(0x0de1,0,0x8d76,w,h,0,0x8d99,0x1403,s->packed_refs);
        else{
            /* R771: full-width rows already have the natural GL stride. */
            if(gw!=w&&gh>1)g->pixelstore(0x0cf2,(int)w);
            g->subimage(0x0de1,0,s->gx0,s->gy0,gw,gh,0x8d99,0x1403,
                s->packed_refs+((size_t)s->gy0*w+s->gx0)*4u);
            if(gw!=w&&gh>1)g->pixelstore(0x0cf2,0);
        }
        /* A driver may report an error after a successful resize. Do not
         * reuse the old dimensions on the next upload (including rollback). */
        if(g->error()){s->w=s->h=0;s->geometry_valid=0;return 0;}
        s->w=w;s->h=h;s->geometry_valid=1;
        s->geometry_bytes+=(uint64_t)gw*gh*8u;s->geometry_uploads++;
        if(gw!=w||gh!=h)s->geometry_partial_uploads++;
    }
    return 1;
}
static inline int avp_gl_world_ensure_foreground_r768(AvpGLPresent *g,AvpGLWorld *s,unsigned w,unsigned h){
    if(s->fg_w==w&&s->fg_h==h)return 1;
    s->fg_valid=0;s->modal_rgb_valid_r836=0;
    g->image(0x0de1,0,0x8236,w,h,0,0x8d94,0x1405,NULL);
    if(g->error()){s->fg_w=s->fg_h=0;return 0;}
    s->fg_w=w;s->fg_h=h;return 1;
}
static inline int avp_gl_world_draw_r783(AvpGLPresent *g,AvpGLWorld *s,
    const AvpVkLayeredFrame *f,const AvpHybridOverlay *overlay,
    const uint32_t *complete,unsigned complete_w,unsigned complete_h,
    unsigned dw,unsigned dh,unsigned ww,unsigned wh,int x,int y,int vsync,const AvpGLWorldEffects *effects,uint64_t serial,
    unsigned scan_x,unsigned scan_y,int preserve_backbuffer,
    unsigned gpu_frame,const uint32_t *gpu_cry_lut){
    AvpGLWorldEffects no_effects={0};if(!effects)effects=&no_effects;
    if(effects->vignette>100u||effects->crosshair_unit<0||effects->crosshair_unit>3||effects->clut.weight>256u||effects->life_fade>128u||effects->vent_fade>128u)return 0;
    int clut_on=avp_gl_world_clut_active(effects->clut);
    const unsigned vision=effects->vision_mode_r829;
    const unsigned enhanced=effects->vision_bg_r831||effects->vision_heat_r831;
    if(effects->vision_bg_r831>3u||effects->vision_bg_r831==1u||effects->vision_heat_r831>3u||
       effects->vision_distance_r831>4u|| (enhanced&&(vision!=6u||!effects->vision_sidecar_r831)))return 0;
    if((vision!=0u&&vision!=2u&&vision!=6u)||effects->vision_full_r829>1u||
       (vision&&(!gpu_frame||!gpu_cry_lut)))return 0;
    const int hud_on=effects->hud_ops!=NULL, hud_compat=effects->hud_compat_rgb!=NULL;
    if(hud_compat&&(!gpu_frame||hud_on||enhanced))return 0;
    const int tracker=effects->tracker_ops!=NULL;
    if(tracker&&(!hud_on||!effects->tracker_w||!effects->tracker_h||effects->tracker_ink>131071u))return 0;
    if(hud_on&&(!gpu_frame||!gpu_cry_lut||effects->hud_word_count!=320u*228u*4u||effects->hud_fixed>1u||effects->hud_filter>1u))return 0;
    if(effects->wide_art_r850&&(!hud_on||hud_compat||effects->wide_species_r850>2u))return 0;
    if((clut_on||hud_on||vision)&&(!effects->qconv||effects->qconv_size<131072u))return 0;
    if(!g||!g->ready||!s||!dw||!dh||dw>8192||dh>8192||
       ww>INT_MAX||wh>INT_MAX||dw>ww||dh>wh||x<0||y<0||(unsigned)x>ww-dw||(unsigned)y>wh-dh||
       (vsync&&!g->has_swap))return 0;
    if(scan_x>8192u-dw||scan_y>8192u-dh||(!complete&&!gpu_frame&&(scan_x||scan_y||preserve_backbuffer)))return 0;
    const int rgb_source=complete!=NULL||gpu_frame!=0;
    if(rgb_source){if(f||overlay||(complete&&gpu_frame)||(clut_on&&(!gpu_frame||!gpu_cry_lut)))return 0;}
    else if(!f||!overlay||!overlay->valid||!overlay->foreground||
        !(f->filtered_records?avp_gl_filtered_frame_ready_r787(f):avp_vk_layered_frame_ready_for_present(f)))return 0;
    const int filtered=!rgb_source&&f->filtered_records!=NULL;
    unsigned w=rgb_source?complete_w:f->layers.width,h=rgb_source?complete_h:f->layers.height;
    if(!w||!h||w>8192||h>8192)return 0;
    if(effects->terminal_packet_r837&&(!complete||w!=AVP_TERM_W_R837||h!=AVP_TERM_H_R837))return 0;
    if((hud_on||hud_compat)&&(!effects->hud_width||effects->hud_width>w||effects->hud_left>w-effects->hud_width))return 0;
    const int scope=tracker&&(effects->tracker_ink&65536u);
    const int map_packet=tracker&&effects->map_words_r834!=0u;
    if(map_packet&&(scope||effects->map_words_r834%512u||effects->map_words_r834<9232u+4u*(size_t)effects->tracker_h||effects->map_words_r834>512u*8192u))return 0;
    const uint32_t *tail=map_packet?effects->tracker_ops:NULL;
    if(map_packet&&tail[effects->map_words_r834-5u]==0x8580aafau){
        const size_t total=effects->map_words_r834,at=tail[total-4u];
        const unsigned pos=tail[total-3u],dim=tail[total-2u],awa_w=dim&65535u,awa_h=dim>>16u;
        const unsigned x0=pos&65535u,y0=pos>>16u;
        if(!awa_w||(awa_w&1u)||!awa_h||x0>effects->hud_width||awa_w/2u>effects->hud_width-x0||
           y0>h||awa_h>h-y0||at<9232u||at>=total-5u||
           (size_t)awa_w*awa_h>total-5u-at||tail[total-1u]>65535u)return 0;
    }
    const int combined_map=tail&&(tail[10]||tail[11]||tail[15]);
    if(combined_map){
        const size_t cap=effects->map_words_r834,native=320u*228u;
        if(enhanced||cap<native)return 0;
        if((tail[10]&&((tail[10]&0x7fffffffu)<9232u||(tail[10]&0x7fffffffu)>cap-native))||
           (tail[15]&&(tail[15]<9232u||tail[15]>cap-native)))return 0;
        if(tail[11]){const unsigned x=tail[12]&65535u,y=tail[12]>>16,w0=tail[13]&65535u,h0=tail[13]>>16;
            const size_t n=(size_t)w0*h0;
            if(!w0||!h0||x>effects->hud_width||w0>effects->hud_width-x||y>h||h0>h-y||n>cap||tail[11]<9232u||tail[11]>cap-n||tail[14]>65535u)return 0;}
    }
    if(scope&&(effects->tracker_w&1u))return 0;
    if(tracker&&(effects->tracker_x>effects->hud_width||(scope?effects->tracker_w/2u:effects->tracker_w)>effects->hud_width-effects->tracker_x||effects->tracker_y>h||effects->tracker_h>h-effects->tracker_y))return 0;
    unsigned used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};size_t total=0;
    if(!rgb_source){
        if(overlay->width!=w||overlay->height!=h||!f->cry_lut||!f->slots.used_count||f->slots.used_count>AVP_WORLD_SCENE_IMAGE_SLOTS)return 0;
        if(overlay->changed&&(overlay->min_x>=overlay->max_x||overlay->max_x>w||
           overlay->min_y>=overlay->max_y||overlay->max_y>h))return 0;
        if(!f->validated_build&&!(filtered&&f->verified_world))serial=0;
        if(!filtered){
            if(s->filtered_geometry){s->geometry_valid=0;s->w=s->h=0;s->geometry_tape_serial=0;s->filtered_geometry=0;}
            if(!avp_gl_world_pack_tape_r774(s,f,serial))return 0;
        }
        for(unsigned i=0;i<f->slots.used_count;i++){
            unsigned k=f->slots.order[i];if(k>=AVP_WORLD_SCENE_IMAGE_SLOTS||used[k])return 0;
            const AvpVkWallPixelSource *a=&f->pixels[k];
            if(!a->words||!a->width||!a->height||a->width>8192||a->height>8192||(a->encoding!=1&&a->encoding!=2))return 0;
            size_t n=(size_t)a->width*a->height*4u;if(n>AVP_GL_WORLD_CACHE_CAP-total)return 0;
            total+=n;used[k]=1;
        }
    }
    if(!avp_gl_native_bind(g,ww,wh))return 0;
    int ok=0;
    if(!avp_gl_world_dispatch_init(g,s))goto unbind;
    const AvpGLWorldDispatch *d=&s->dispatch;
    __typeof__(d->active) active=d->active;
    __typeof__(d->uniform) uniform=d->uniform;
    __typeof__(d->deletetex) deletetex=d->deletetex;
    __typeof__(d->enable) enable=d->enable;
    __typeof__(d->disable) disable=d->disable;
    __typeof__(d->scissor) scissor=d->scissor;
    __typeof__(d->pixelstore) pixelstore=d->pixelstore;
    __typeof__(d->location) location=d->location;
    const unsigned maxtex=(unsigned)d->maxtex;
    if(w>maxtex||h>maxtex)goto done;
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(used[i]&&(f->pixels[i].width>maxtex||f->pixels[i].height>maxtex))goto done;
    if(!avp_gl_set_interval(g,vsync))goto done;
    const int glmajor=d->glmajor;
    if((enhanced||(hud_on&&(effects->hud_filter||scope)))&&glmajor<4)goto done;
    if(!s->ready){
        const char *vs=glmajor>=4?"#version 400 core\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.0-1.0,0,1);}":
          "#version 330 core\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.0-1.0,0,1);}";
        const char *fs_body=
          "uniform usampler2D geometry,art,cry,fg,qconv,hud_ops,vision_sidecar_r831,vision_palette_r831,wide_art_r850; uniform sampler2D gpu_frame; uniform int hud_width,hud_left,hud_fixed,hud_filter,hud_compat,wide_hud_r850,wide_automap_r852,wide_bright_r854,tracker_x,tracker_y,tracker_w,tracker_h,tracker_ink,map_packet_r834; uniform bool combined_map_r841; uniform int slot,encoding,mode,ox,oy,dw,dh,src_w,src_h,scale_rx,scale_ry,edge_rx,edge_ry;out vec4 color;\n"
          "uniform int scan_on,scan_style,scan_period,scan_recip,scan_bias,scan_weights[32],vignette,vignette_opacity[64],cross_x,cross_y,cross_unit,scan_x,scan_y;\n"
          "uniform int clut_on,clut_prev,clut_cur,clut_weight,clut_reciprocal[256],life_fade,vent_fade,vision_mode_r829,vision_full_r829,vision_bg_r831,vision_heat_r831,vision_distance_r831;\n"
          "uniform int kill_ink_r842,kill_x0_r842,kill_x1_r842,kill_rows_r842[152]; uniform int wide_pal_r855[32];"
          "bool kill_pixel_r842(ivec2 q){int y=q.y*228/src_h,x=q.x*320/src_w,line=y>=87?1:0;int yy=y-(line==0?64:87),xx=x-(line==0?kill_x0_r842:kill_x1_r842);if(yy<0||yy>=19||xx<0||xx>=128)return false;return ((uint(kill_rows_r842[(line*19+yy)*4+xx/32])>>uint(xx&31))&1u)!=0u;}"
          /* QCONV indexes the same cartridge table as avp_jaguar_rgb_to_cry_qconv.
           * Modifiers are signed nibbles/byte with saturation, not RGB tints. */
          "uint basecry(uint rgb){uint r=(rgb>>16u)&255u,g=(rgb>>8u)&255u,b=rgb&255u,y=max(r,max(g,b));if(y==0u)return 0u;"
          "uint s=uint(clut_reciprocal[y]),c;if(r==y)c=texelFetch(qconv,ivec2((b*s)>>8u,(g*s)>>8u),0).r;"
          "else if(g==y)c=texelFetch(qconv,ivec2((r*s)>>8u,256u+((b*s)>>8u)),0).r;"
          "else c=texelFetch(qconv,ivec2((r*s)>>8u,(g*s)>>8u),0).r^240u;return (c<<8u)|y;}"
          "uint endpoint(uint rgb,uint b,uint ink){if(ink==0u)return rgb;"
          "int y=clamp(int(b&255u)+int((ink&255u)^128u)-128,0,255);"
          "int c1=clamp(int((b>>8u)&15u)+int(((ink>>8u)&15u)^8u)-8,0,15);"
          "int c2=clamp(int(b>>12u)+int((ink>>12u)^8u)-8,0,15);return texelFetch(cry,ivec2(y,(c2<<4)|c1),0).r;}"
          "uint clut(uint rgb){if(clut_on==0)return rgb;uint b=basecry(rgb),w=uint(clut_weight);"
          "if(w==256u||clut_prev==clut_cur)return endpoint(rgb,b,uint(clut_cur));"
          "uint a=endpoint(rgb,b,uint(clut_prev));if(w==0u)return a;uint z=endpoint(rgb,b,uint(clut_cur)),iw=256u-w;"
          /* R771: red and blue lanes each fit 16 bits including rounding. */
          "uint rb=((a&0xff00ffu)*iw+(z&0xff00ffu)*w+0x800080u)>>8u;"
          "uint green=((a&0x00ff00u)*iw+(z&0x00ff00u)*w+0x8000u)>>8u;"
          "return (rb&0xff00ffu)|(green&0x00ff00u);}\n"
          /* Native HUD ink is relative to the GPU-rendered destination,
           * AFTER scene damage CLUT and BEFORE host scaling/effects. */
          "uint hud_inks(uint rgb,uvec4 ops){uint n=min((ops.x>>24u)&7u,6u);"
          "for(uint i=0u;i<n;i++){uint ink=(ops[1u+i/2u]>>((i&1u)*16u))&65535u;if(ink==0u)continue;uint base=basecry(rgb);"
          "if(hud_fixed!=0)base=(basecry(0x808080u)&0xff00u)|(base&255u);rgb=endpoint(rgb,base,ink);}return rgb;}"
          "uint hud_point(uint rgb,uvec4 ops){if((ops.x&0x80000000u)!=0u)rgb=ops.x&0xffffffu;return hud_inks(rgb,ops);}\n"
          /* R799: original native ink-space filtering. Each covered tap
           * replays relative ink against the actual destination; opaque
           * glyphs use the native sampled background only for classification.
           * Preserve four weights, order and half-up rounding, with no CPU
           * scene pixels or download. GL 3.3 keeps the point-only path. */
          "#if __VERSION__ >= 400\n"
          "uint hud_native_bg(ivec2 h){ivec2 q=ivec2(hud_left+(2*h.x+1)*hud_width/640,(2*h.y+1)*src_h/456);"
          "uvec3 c=uvec3(round(texelFetch(gpu_frame,ivec2(q.x,src_h-1-q.y),0).rgb*255.0));return clut((c.r<<16u)|(c.g<<8u)|c.b);}"
          "uint hud_tap(uint bg,ivec2 h,uvec4 ops,out bool touched){touched=false;uint n=(ops.x>>24u)&7u;"
          "if((ops.x&0x80000000u)==0u){touched=n!=0u;return touched?hud_inks(bg,ops):bg;}"
          "uint native_bg=hud_native_bg(h),after=hud_point(native_bg,ops);"
          "if(n!=0u&&hud_inks(native_bg,ops)==after){touched=true;return hud_inks(bg,ops);}"
          "touched=after!=native_bg;return touched?after:bg;}"
          "uint hud_bilinear(uint bg,ivec2 q){precise double tx=(double(q.x-hud_left)+0.5lf)*320.0lf/double(hud_width)-0.5lf,ty=(double(q.y)+0.5lf)*228.0lf/double(src_h)-0.5lf;"
          "ivec2 h=ivec2(int(floor(tx)),int(floor(ty)));double fx=tx-double(h.x),fy=ty-double(h.y);"
          "precise dvec3 sum=dvec3(0.0lf);bool changed=false;"
          "for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){ivec2 k=h+ivec2(dx,dy);precise double wt=(dx!=0?fx:1.0lf-fx)*(dy!=0?fy:1.0lf-fy);uint c=bg;"
          "if(wt>0.0lf&&all(greaterThanEqual(k,ivec2(0)))&&all(lessThan(k,ivec2(320,228)))){bool touched;c=hud_tap(bg,k,texelFetch(hud_ops,k,0),touched);changed=changed||touched;}"
          "sum+=wt*dvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);}if(!changed)return bg;uvec3 v=uvec3(sum+0.5lf);return (v.r<<16u)|(v.g<<8u)|v.b;}\n"
          "#endif\n"
          "uint hud(uint rgb,ivec2 q){if(hud_width<=0||q.x<hud_left||q.x>=hud_left+hud_width)return rgb;"
          "if(hud_filter!=0&&!(hud_width==320&&src_h==228)){\n"
          "#if __VERSION__ >= 400\n"
          "return hud_bilinear(rgb,q);\n"
          "#else\n"
          "return rgb;\n"
          "#endif\n"
          "}ivec2 h=ivec2((q.x-hud_left)*320/hud_width,q.y*228/src_h);return hud_point(rgb,texelFetch(hud_ops,h,0));}"
          /* The authored RGBA HUD, 427x200, is projected with one integer
           * ownership map. Both the static art and original live command
           * stream sample that same x/y. No separate GL viewport rounding. */
          /* Same signed CRY/RMW model as the standard HUD: alpha expresses
           * artwork coverage, not the strength of the Jaguar HUD ink.
           * A fully opaque PNG texel still modulates the world beneath it. */
          "uint post_ink_r841(uint rgb,uint ink);"
          "uint wide_blend_r850(uint bg,uint index_alpha){uint a=index_alpha>>24u,index=index_alpha&255u;if(a==0u||index==0u||index>32u||wide_bright_r854<=-96)return bg;uint full=post_ink_r841(bg,uint(wide_pal_r855[index-1u]));if(a==255u)return full;uvec3 b=uvec3((bg>>16u)&255u,(bg>>8u)&255u,bg&255u),f=uvec3((full>>16u)&255u,(full>>8u)&255u,full&255u);uvec3 c=(b*(255u-a)+f*a+127u)/255u;return (c.r<<16u)|(c.g<<8u)|c.b;}"
          /* Shared seam ownership: the same layout inverse serves the
           * static art, live native commands, and high-resolution overlays. */
          "int wide_native_x_r852(int ax,int ny){int a=wide_hud_r850==1?(ny>=125?128:88):wide_hud_r850==2?102:106,b=wide_hud_r850==1?234:wide_hud_r850==2?228:ny>=160?180:222;"
          "int m=wide_hud_r850==2?" AVP_WIDE_GL_STR_R857(AVP_WIDE_MID_ALIEN_R857) ":" AVP_WIDE_GL_STR_R857(AVP_WIDE_MID_OTHER_R857) ",r=wide_hud_r850==2?" AVP_WIDE_GL_STR_R857(AVP_WIDE_RIGHT_ALIEN_R857) ":" AVP_WIDE_GL_STR_R857(AVP_WIDE_RIGHT_OTHER_R857) ";"
          "return ax<a?ax:ax>=a+m&&ax<b+m?ax-m:ax>=b+r?ax-r:-1;}"
          "bool wide_score_cell_r857(int nx,int ny){if(wide_hud_r850==1)return ny>=22&&ny<31&&nx>=151&&nx<231;"
          "if(wide_hud_r850==2)return ny>=24&&ny<34&&nx>=148&&nx<228;"
          "return ny>=24&&ny<36&&nx>=111&&nx<221;}"
          "int wide_screen_x_r857(ivec2 q,int ax,int ny){int old=wide_native_x_r852(ax,ny);"
          "if(ny<22||ny>=36)return old;"
          "int cw=(src_h*4+1)/3,left=(src_w-cw)/2;if(cw<=src_w&&q.x>=left&&q.x<left+cw){"
          "int nx=(q.x-left)*320/cw;if(wide_score_cell_r857(nx,ny))return nx;}"
          "return wide_score_cell_r857(old,ny)?-1:old;}"
          /* Do not quantize live HD ink to 427 authored columns. The art
           * and native commands remain integer-aligned; only enhanced ink
           * retains its fractional physical pixel position. */
          "ivec2 wide_effect_q_r852(ivec2 q){if(q.x<hud_left||q.x>=hud_left+hud_width)return ivec2(-1,q.y);int ny=q.y*228/src_h;if(ny<14||ny>=214)return ivec2(-1,q.y);int rx=q.x-hud_left,ax=rx*427/hud_width,nx=wide_native_x_r852(ax,ny);if(nx<0)return ivec2(-1,q.y);int a=wide_hud_r850==1?(ny>=125?128:88):wide_hud_r850==2?102:106,b=wide_hud_r850==1?234:wide_hud_r850==2?228:ny>=160?180:222;int m=wide_hud_r850==2?" AVP_WIDE_GL_STR_R857(AVP_WIDE_MID_ALIEN_R857) ":" AVP_WIDE_GL_STR_R857(AVP_WIDE_MID_OTHER_R857) ",r=wide_hud_r850==2?" AVP_WIDE_GL_STR_R857(AVP_WIDE_RIGHT_ALIEN_R857) ":" AVP_WIDE_GL_STR_R857(AVP_WIDE_RIGHT_OTHER_R857) ";int insertion=ax<a?0:ax<b+m?m:r;int x=clamp((rx*427-insertion*hud_width+160)/320,0,hud_width-1);return ivec2(hud_left+x,q.y);}"
          /* The automap is not a HUD panel: reproduce its normal 4:3 size
           * centered on the scene, with no additional world-map scaling.
           * Sample the existing full-width R834 tape; do not regenerate it. */
          "ivec2 wide_map_q_r856(ivec2 q){int cw=(src_h*4+1)/3;if(cw>src_w)cw=src_w;int left=(src_w-cw)/2;if(q.x<left||q.x>=left+cw)return ivec2(-1,q.y);return ivec2((q.x-left)*src_w/cw,q.y);}"
          /* R855: R834 already captures the automap at full output width.
           * Sample it in physical screen coordinates (427/320 wide scale).
           * Only scanner/AWA/contacts require the separate panel mapping. */
          "uint wide_r850(uint bg,ivec2 q){if(q.x<hud_left||q.x>=hud_left+hud_width)return bg;int ny=q.y*228/src_h;if(ny<14||ny>=214)return bg;int ax=(q.x-hud_left)*427/hud_width;"
          "int old=wide_native_x_r852(ax,ny),nx=wide_screen_x_r857(q,ax,ny);"
          "uint art=texelFetch(wide_art_r850,ivec2(ax,ny-14),0).r;uvec4 op=uvec4(0u);"
          "if(wide_score_cell_r857(old,ny))art=0u;"
          "if(nx>=0){op=texelFetch(hud_ops,ivec2(nx,ny),0);if((op.x&0x08000000u)!=0u)art=0u;}bg=wide_blend_r850(bg,art);return nx>=0?hud_point(bg,op):bg;}"
          /* Exact Q32.32 row stepping in 32-bit GLSL. Split the low
           * product into 16-bit halves, preserving carry. */
          "uint mapword_r834(uint i){return texelFetch(fg,ivec2(int(i&511u),int(i>>9u)),0).r;}"
          "int mapcoord_r834(uint i,uint step,uint n){uint lo=mapword_r834(i),hi=mapword_r834(i+1u),d=mapword_r834(step);uint a=(d&65535u)*n,b=(d>>16u)*n;uint low=a+(b<<16u);uint carry=(b>>16u)+uint(low<a);return int(hi+mapword_r834(step+1u)*n+carry+uint(lo+low<lo));}"
          "uint mapbyte_r834(uint offset,uint i){return (mapword_r834(offset+i/4u)>>((i&3u)*8u))&255u;}"
          "uint mapglyph_r839(uint c,uint gx,uint gy){uint dx=uint(int(gx)-int(c&1023u)+8),dy=uint(int(gy)-int((c>>10u)&1023u)+8),t=c>>20u;if(t==6u)return uint(dx<2u&&dy<2u);if(t>=6u||dx>=5u||dy>=7u)return 0u;const uint a[6]=uint[6](589284910u,626574894u,554648095u,554648095u,588961649u,554649150u);const uint b[6]=uint[6](17u,13u,16u,31u,17u,16u);uint mask=dy==6u?b[t]:a[t]>>(5u*dy);return (mask>>(4u-dx))&1u;}"
          "uint mapglyphcount_r839(uint base,uint gx,uint gy){uint d=base+2u*((gy/8u)*mapword_r834(9u)+gx/8u),at=mapword_r834(d),count=mapword_r834(d+1u),hits=0u;for(uint i=0u;i<count;i++)hits+=mapglyph_r839(mapword_r834(at+i),gx,gy);return hits;}"
          "uint mapcount_r834(ivec2 p,ivec2 q){if(mapword_r834(8u)==0x846u)return 0u;uint row=9232u+4u*uint(p.y);int x=mapcoord_r834(row,4u,uint(p.x)),y=mapcoord_r834(row+2u,6u,uint(p.x));uint n=0u;"
          "if(x>=0&&x<512&&y>=0&&y<512){uint ix=uint(x),iy=uint(y);uint bits=mapbyte_r834(16u,iy*64u+ix/8u);if(mapbyte_r834(8208u,(iy/8u)*64u+ix/8u)!=0u)bits|=17u<<(iy&3u);n=uint((bits&(128u>>(ix&7u)))!=0u);}"
          "uint gx=uint((q.x-hud_left)*320/hud_width)-mapword_r834(0u),gy=uint(q.y*228/src_h)-mapword_r834(1u);if(gx<mapword_r834(2u)&&gy<mapword_r834(3u)){uint base=9232u+4u*uint(tracker_h);n+=mapword_r834(8u)==0x839u?mapglyphcount_r839(base,gx,gy):mapword_r834(base+gy*mapword_r834(2u)+gx);}return n;}"
          "uint tracker_blend(uint rgb,ivec2 q){ivec2 p=q-ivec2(hud_left+tracker_x,tracker_y);if(tracker_w<=0||p.x<0||p.y<0||p.x>=((tracker_ink&65536)!=0?tracker_w/2:tracker_w)||p.y>=tracker_h)return rgb;\n"
          "#if __VERSION__ >= 400\n"
          "if((tracker_ink&65536)!=0){ivec2 k=ivec2(p.x*2,p.y);double a=packDouble2x32(uvec2(texelFetch(fg,k,0).r,texelFetch(fg,k+ivec2(1,0),0).r));if(a<=0.0lf)return rgb;uint base=basecry(rgb);if(hud_fixed!=0)base=(basecry(0x808080u)&0xff00u)|(base&255u);uint c=endpoint(rgb,base,uint(tracker_ink)&65535u);if(a>=1.0lf)return c;"
          "precise dvec3 old=dvec3((rgb>>16u)&255u,(rgb>>8u)&255u,rgb&255u),full=dvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);precise dvec3 mixed=old*(1.0lf-a)+full*a;uvec3 outc=uvec3(roundEven(mixed));return (outc.r<<16u)|(outc.g<<8u)|outc.b;}\n"
          "#endif\n"
          "if(map_packet_r834!=0){uint n=mapcount_r834(p,q);for(uint i=0u;i<n;i++){uint base=basecry(rgb);if(hud_fixed!=0)base=(basecry(0x808080u)&0xff00u)|(base&255u);rgb=endpoint(rgb,base,uint(tracker_ink));}return rgb;}"
          "uint ops=texelFetch(fg,p,0).r;"
          "for(int i=0;i<10&&ops!=0u;i++,ops>>=3u){uint a=ops&7u;if(a==0u||a>4u)break;uint base=basecry(rgb);if(hud_fixed!=0)base=(basecry(0x808080u)&0xff00u)|(base&255u);uint c=endpoint(rgb,base,uint(tracker_ink));"
          "uvec3 old=uvec3((rgb>>16u)&255u,(rgb>>8u)&255u,rgb&255u),full=uvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);uvec3 outc=(old*(4u-a)+full*a+2u)/4u;rgb=(outc.r<<16u)|(outc.g<<8u)|outc.b;}return rgb;}\n"
          /* R841: ordered compact map tail. Each native scanner/warning cell
           * contains exactly one CRY ink, so filtered taps need no opaque
           * native-background classification or readback. */
          "uint post_ink_r841(uint rgb,uint ink){if(ink==0u)return rgb;if((ink&0x80000000u)!=0u)return ink&0xffffffu;uint base=basecry(rgb);if(hud_fixed!=0)base=(basecry(0x808080u)&0xff00u)|(base&255u);return endpoint(rgb,base,ink); }"
          "uint post_native_r841(uint rgb,ivec2 q,uint at,int region_left,int region_width){if(at==0u||q.x<region_left||q.x>=region_left+region_width)return rgb;"
          "if(hud_filter!=0&&!(region_width==320&&src_h==228)){\n"
          "#if __VERSION__ >= 400\n"
          "precise double tx=(double(q.x-region_left)+0.5lf)*320.0lf/double(region_width)-0.5lf,ty=(double(q.y)+0.5lf)*228.0lf/double(src_h)-0.5lf;ivec2 h=ivec2(int(floor(tx)),int(floor(ty)));double fx=tx-double(h.x),fy=ty-double(h.y);precise dvec3 sum=dvec3(0.0lf);bool changed=false;"
          "for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){ivec2 k=h+ivec2(dx,dy);precise double wt=(dx!=0?fx:1.0lf-fx)*(dy!=0?fy:1.0lf-fy);uint c=rgb;if(wt>0.0lf&&all(greaterThanEqual(k,ivec2(0)))&&all(lessThan(k,ivec2(320,228)))){uint ink=mapword_r834(at+uint(k.y*320+k.x));if(ink!=0u){changed=true;c=post_ink_r841(rgb,ink);}}sum+=wt*dvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);}if(!changed)return rgb;uvec3 v=uvec3(sum+0.5lf);return (v.r<<16u)|(v.g<<8u)|v.b;\n"
          "#else\n"
          "return rgb;\n"
          "#endif\n"
          "}ivec2 k=ivec2((q.x-region_left)*320/region_width,q.y*228/src_h);return post_ink_r841(rgb,mapword_r834(at+uint(k.y*320+k.x)));}"
          "uint tracker_native_ink_r849(uint at,ivec2 k){k-=ivec2(16,125);if(k.x<0||k.x>=112||k.y<0||k.y>=89)return 0u;return mapword_r834(at+4u+uint(k.y*112+k.x));}"
          "uint tracker_full_r848(uint rgb,ivec2 q,uint at){if(q.x<hud_left||q.x>=hud_left+hud_width)return rgb;uint pos=mapword_r834(at),dim=mapword_r834(at+1u);ivec2 p=q-ivec2(hud_left+int(pos&65535u),int(pos>>16u));if(p.x>=0&&p.y>=0&&p.x<int(dim&65535u)&&p.y<int(dim>>16u)){uint i=uint(p.y)*(dim&65535u)+uint(p.x);uint l=(mapword_r834(at+9972u+i/16u)>>((i&15u)*2u))&3u;if(l==1u)return post_ink_r841(rgb,mapword_r834(at+2u));}"
          "ivec2 k=ivec2((q.x-hud_left)*320/hud_width,q.y*228/src_h);if(k.x<15||k.x>=129||k.y<124||k.y>=215)return rgb;if(hud_filter!=0){\n"
          "#if __VERSION__ >= 400\n"
          "precise double tx=(double(q.x-hud_left)+0.5lf)*320.0lf/double(hud_width)-0.5lf,ty=(double(q.y)+0.5lf)*228.0lf/double(src_h)-0.5lf;ivec2 h=ivec2(int(floor(tx)),int(floor(ty)));double fx=tx-double(h.x),fy=ty-double(h.y);precise dvec3 sum=dvec3(0.0lf);bool changed=false;"
          "for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){precise double wt=(dx!=0?fx:1.0lf-fx)*(dy!=0?fy:1.0lf-fy);uint c=rgb;uint ink=tracker_native_ink_r849(at,h+ivec2(dx,dy));if(wt>0.0lf&&ink!=0u){changed=true;c=post_ink_r841(rgb,ink);}sum+=wt*dvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);}if(!changed)return rgb;uvec3 v=uvec3(sum+0.5lf);return (v.r<<16u)|(v.g<<8u)|v.b;\n"
          "#endif\n"
          "}return post_ink_r841(rgb,tracker_native_ink_r849(at,k));}"
          "uint post_contacts_r841(uint rgb,ivec2 q){uint at=mapword_r834(11u);if(at==0u)return rgb;uint pos=mapword_r834(12u),dim=mapword_r834(13u);ivec2 p=q-ivec2(hud_left+int(pos&65535u),int(pos>>16u));if(p.x<0||p.y<0||p.x>=int(dim&65535u)||p.y>=int(dim>>16u))return rgb;uint ops=mapword_r834(at+uint(p.y)*(dim&65535u)+uint(p.x));for(int i=0;i<10&&ops!=0u;i++,ops>>=3u){uint a=ops&7u;if(a==0u||a>4u)break;uint c=post_ink_r841(rgb,mapword_r834(14u));uvec3 old=uvec3((rgb>>16u)&255u,(rgb>>8u)&255u,rgb&255u),full=uvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);uvec3 v=(old*(4u-a)+full*a+2u)/4u;rgb=(v.r<<16u)|(v.g<<8u)|v.b;}return rgb;}"
          /* The existing AWA raster can be appended to the map packet; the
           * active map does not suppress or downsample the waveform. Do AWA
           * before map ink, matching native HUD layer order. */
          "uint map_awa_r858(uint rgb,ivec2 q){if(map_packet_r834<5)return rgb;uint z=uint(map_packet_r834)-5u;if(mapword_r834(z)!=0x8580aafau)return rgb;"
          "uint at=mapword_r834(z+1u),pos=mapword_r834(z+2u),dim=mapword_r834(z+3u);ivec2 p=q-ivec2(hud_left+int(pos&65535u),int(pos>>16u));"
          "int w=int(dim&65535u),h=int(dim>>16u);if(p.x<0||p.y<0||p.x>=w/2||p.y>=h)return rgb;uint i=at+uint(p.y)*uint(w)+uint(2*p.x);"
          "\n#if __VERSION__ >= 400\n"
          "double a=packDouble2x32(uvec2(mapword_r834(i),mapword_r834(i+1u)));if(a<=0.0lf)return rgb;uint c=post_ink_r841(rgb,mapword_r834(z+4u));if(a>=1.0lf)return c;"
          "precise dvec3 old=dvec3((rgb>>16u)&255u,(rgb>>8u)&255u,rgb&255u),full=dvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);uvec3 v=uvec3(roundEven(old*(1.0lf-a)+full*a));return (v.r<<16u)|(v.g<<8u)|v.b;"
          "\n#else\nreturn rgb;\n#endif\n}"
          /* The popup plane is stationary 4:3, even when the Widescreen HUD
           * inserts species-specific artwork columns. Keep scanner/AWA on
           * their existing seam-mapped coordinates; only message ink gets
           * the independent centered position. */
          "uint post_map_r841(uint rgb,ivec2 effect_q,ivec2 popup_q){if(map_packet_r834==0||!combined_map_r841)return rgb;if(effect_q.x>=0){uint at=mapword_r834(10u);rgb=(at&0x80000000u)!=0u?tracker_full_r848(rgb,effect_q,at&0x7fffffffu):post_native_r841(rgb,effect_q,at,hud_left,hud_width);rgb=post_contacts_r841(rgb,effect_q);}int msg_w=hud_width,msg_left=hud_left;if(wide_hud_r850!=0){msg_w=min(src_w,(src_h*4+1)/3);msg_left=(src_w-msg_w)/2;}return post_native_r841(rgb,popup_q,mapword_r834(15u),msg_left,msg_w);}"
          /* R829: final TOM conversion happens AFTER CLUT, native HUD and
           * enhanced ink, BEFORE host crosshair, fades and display filters.
           * Sample the complete pre-VMODE image, including a centered CPU HUD
           * crop when necessary. RGB24 uses co-sited words at full resolution. */
          /* Widescreen's expanded automap belongs to the physical screen, while
           * R841's scanner/contact/message tail belongs to the HUD panels.
           * Never pass the screen-wide map coordinate to those panel passes. */
          "uint scene_rgb_r829(ivec2 q){if(hud_compat!=0&&q.x>=hud_left&&q.x<hud_left+hud_width)return texelFetch(fg,ivec2(q.x-hud_left,q.y),0).r;uvec3 c=uvec3(round(texelFetch(gpu_frame,ivec2(q.x,src_h-1-q.y),0).rgb*255.0));uint rgb=clut((c.r<<16u)|(c.g<<8u)|c.b);if(hud_compat!=0)return rgb;if(wide_hud_r850!=0){rgb=wide_r850(rgb,q);ivec2 eq=wide_effect_q_r852(q);ivec2 mq=wide_automap_r852!=0?wide_map_q_r856(q):eq;if(eq.x>=0)rgb=map_awa_r858(rgb,eq);if(mq.x>=0)rgb=tracker_blend(rgb,mq);return post_map_r841(rgb,eq,q);}return post_map_r841(tracker_blend(map_awa_r858(hud(rgb,q),q),q),q,q);}"
          "uint vision_rgb_r829(ivec2 q){if(vision_mode_r829==0)return scene_rgb_r829(q);ivec2 a=q,b=q;"
          "if(vision_full_r829==0){if(vision_mode_r829==6){int i=q.x*320/src_w;a.x=min(src_w-1,(2*i+1)*src_w/640);b=a;}else{int i=q.x*160/src_w;a.x=min(src_w-1,(4*i+1)*src_w/640);b.x=min(src_w-1,(4*i+3)*src_w/640);}}"
          "uint v=basecry(scene_rgb_r829(a));if(vision_mode_r829==6)return ((v&0xf800u)<<8u)|((v&63u)<<10u)|((v&0x7c0u)>>3u);"
          "uint z=a.x==b.x?v:basecry(scene_rgb_r829(b));return ((v&255u)<<16u)|(v&0xff00u)|(z&255u);}"
          /* R831: final enhanced RGB16 compositing. The native sample is
           * shared by mask, heat and wall depth; flat projection is exact
           * double precision. The palette texture contains the reference
           * immutable tables, not a new color grading approximation. */
          /* R833: protect actual HUD writes, even if the ink is saturated
           * or the replacement RGB equals the background. Weighted taps
           * count only where their coverage contributes to this pixel. */
          "bool hud_cell_written_r833(ivec2 h){uint v=texelFetch(hud_ops,h,0).x;return (v&0x87000000u)!=0u;}"
          "bool hud_written_r833(ivec2 q){if(hud_width<=0||q.x<hud_left||q.x>=hud_left+hud_width)return false;"
          /* The vision extension must respect the same RGBA artwork and
           * mapped ink coverage as the widescreen compositor. Otherwise
           * thermal/night vision recolors a translucent HUD panel. */
          "if(wide_hud_r850!=0){int ny=q.y*228/src_h;if(ny<14||ny>=214)return false;int ax=(q.x-hud_left)*427/hud_width;"
          "int old=wide_native_x_r852(ax,ny),nx=wide_screen_x_r857(q,ax,ny);"
          "uint art=texelFetch(wide_art_r850,ivec2(ax,ny-14),0).r;"
          "if(wide_score_cell_r857(old,ny))art=0u;"
          "if(nx>=0){uint op=texelFetch(hud_ops,ivec2(nx,ny),0).x;if((op&0x08000000u)!=0u)art=0u;if((op&0x87000000u)!=0u)return true;}"
          "return (art>>24u)!=0u;}"

          "ivec2 p=q-ivec2(hud_left+tracker_x,tracker_y);if(tracker_w>0&&p.x>=0&&p.y>=0&&p.x<((tracker_ink&65536)!=0?tracker_w/2:tracker_w)&&p.y<tracker_h){\n"
          "#if __VERSION__ >= 400\n"
          "if((tracker_ink&65536)!=0){ivec2 k=ivec2(p.x*2,p.y);if(packDouble2x32(uvec2(texelFetch(fg,k,0).r,texelFetch(fg,k+ivec2(1,0),0).r))>0.0lf)return true;}else\n"
          "#endif\n"
          "{if(map_packet_r834!=0){if(mapcount_r834(p,q)!=0u)return true;}else{uint a=texelFetch(fg,p,0).r&7u;if(a>0u&&a<=4u)return true;}}}"
          "if(hud_filter!=0&&!(hud_width==320&&src_h==228)){\n"
          "#if __VERSION__ >= 400\n"
          "precise double tx=(double(q.x-hud_left)+0.5lf)*320.0lf/double(hud_width)-0.5lf,ty=(double(q.y)+0.5lf)*228.0lf/double(src_h)-0.5lf;ivec2 h=ivec2(int(floor(tx)),int(floor(ty)));double fx=tx-double(h.x),fy=ty-double(h.y);"
          "for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){ivec2 k=h+ivec2(dx,dy);precise double wt=(dx!=0?fx:1.0lf-fx)*(dy!=0?fy:1.0lf-fy);if(wt>0.0lf&&all(greaterThanEqual(k,ivec2(0)))&&all(lessThan(k,ivec2(320,228)))&&hud_cell_written_r833(k))return true;}return false;\n"
          "#else\n"
          "return false;\n"
          "#endif\n"
          "}return hud_cell_written_r833(ivec2((q.x-hud_left)*320/hud_width,q.y*228/src_h));}"
          "uint vision_enhance_r831(uint rgb,ivec2 q){if(vision_bg_r831==0&&vision_heat_r831==0)return rgb;"
          "ivec2 a=q;if(vision_full_r829==0){int i=q.x*320/src_w;a.x=min(src_w-1,(2*i+1)*src_w/640);}"
          "if(hud_written_r833(a))return rgb;uvec2 m=texelFetch(vision_sidecar_r831,ivec2(a.x,src_h-1-a.y),0).rg;"
          "if(vision_bg_r831!=0&&(m.x&1u)==0u){uint l=(54u*((rgb>>16u)&255u)+183u*((rgb>>8u)&255u)+19u*(rgb&255u)+128u)/256u;"
          "if(vision_bg_r831==2)rgb=texelFetch(vision_palette_r831,ivec2(int(l),0),0).r;else{\n"
          "#if __VERSION__ >= 400\n"
          "float wall=uintBitsToFloat(m.y);double d;if(wall>0.0&&wall<1.701411733e38)d=double(wall);else{"
          "precise double row=(double(q.y)+0.5lf)*228.0lf/double(src_h);precise double off=abs(row-114.0lf);"
          "double limit=vision_distance_r831==1?16.0lf:vision_distance_r831==2?24.0lf:vision_distance_r831==3?32.0lf:vision_distance_r831==4?128.0lf:8.0lf;"
          "d=limit;if(vision_distance_r831==0){if(row<106.0lf||row>=122.0lf)d=min(8.0lf,64.0lf/max(off,0.5lf));}else if(off>=0.5lf){double z=64.0lf/off;if(z<=limit)d=z;}d+=4.0lf;}"
          "precise double t=clamp((d-1.0lf)/4.0lf,0.0lf,1.0lf);precise double sm=t*t*(3.0lf-2.0lf*t);uint weight=uint(sm*256.0lf+0.5lf);\n"
          "#else\n"
          /* GL 3.3 never accepts enhanced effects. Keep uniforms live in
           * that shared shader without requiring FP64 compiler support. */
          "uint weight=uint(clamp(uintBitsToFloat(m.y)+float(vision_distance_r831),0.0,256.0));\n"
          "#endif\n"
          "uint nc=texelFetch(vision_palette_r831,ivec2(int(l),1),0).r,fc=texelFetch(vision_palette_r831,ivec2(int(l),2),0).r;"
          "uvec3 n=uvec3(nc>>16u,(nc>>8u)&255u,nc&255u),f=uvec3(fc>>16u,(fc>>8u)&255u,fc&255u);uvec3 c=(n*(256u-weight)+f*weight+128u)/256u;rgb=(c.r<<16u)|(c.g<<8u)|c.b;}}"
          "if(vision_heat_r831!=0&&(m.x&2u)!=0u){uint intensity=(m.x>>8u)&255u;rgb=texelFetch(vision_palette_r831,ivec2(int(intensity),2+vision_heat_r831),0).r;}return rgb;}\n"
          /* Integer host formulas mirror pc_scanlines.h and pc_vignette.c. */
          "uint darken(uint rgb,uint w){return (((rgb&0xff00ffu)*w>>8u)&0xff00ffu)|(((rgb&0x00ff00u)*w>>8u)&0x00ff00u);}" 
          /* R768: all scan coordinates are below 16416. floor(65536/p)
           * underestimates the quotient by at most one; one correction
           * therefore yields the exact remainder without runtime division.
           * The bias is the smallest multiple of p >= 8192. */
          "uint scan_index(uint n,uint p){uint r=n-((n*uint(scan_recip))>>16u)*p;return r>=p?r-p:r;}"
          "uint scan(uint rgb,uint x,uint y){if(scan_on==0)return rgb;uint w,p=uint(scan_period);int st=scan_style;"
          "if(st==4||st==11)w=uint(scan_weights[scan_index(x,p)]*scan_weights[scan_index(y,p)])>>8u;"
          "else if(st==9||st==10)w=uint(scan_weights[scan_index(x+uint(scan_bias)-y,p)]*scan_weights[scan_index(x+y,p)])>>8u;"
          "else if(st>=5)w=uint(scan_weights[scan_index(st<=6?x+uint(scan_bias)-y:x+y,p)]);"
          "else w=uint(scan_weights[scan_index(st>=2?x:y,p)]);return darken(rgb,w);}"
          /* R769: bounded Q16 ratios eliminate runtime division in scaling
           * and vignette normalization without changing the quotient. */
          "uint ratio(uint p,uint src,uint dst,uint recip){uint q=(p*recip)>>16u;return q+uint(p*src-q*dst>=dst);}" 
          "uint shade_edges(uint rgb,ivec2 p){if(vignette==0)return rgb;uint dx=ratio(uint(abs(2*p.x+1-dw)),1024u,uint(dw),uint(edge_rx)),dy=ratio(uint(abs(2*p.y+1-dh)),1024u,uint(dh),uint(edge_ry));"
          /* R767: pack four exact 0..100 opacities per uniform int. The
           * unchanged center need not sample the table or darken the color. */
          "uint r=dx*dx+dy*dy;if(r<=400000u)return rgb;uint t=r>=2100000u?255u:(r-400000u)*255u/1700000u;"
          "uint opacity=(uint(vignette_opacity[t>>2u])>>((t&3u)*8u))&255u;return darken(rgb,256u-opacity);}" 
          /* R785: exact opaque bilinear sampling from original integer art.
           * Explicit RGBA32UI record; mode 5 is the distinct filtered tape. */
          "uvec3 sample_shaded(uint a,int shade){uint c=a;if(encoding==1){int l=clamp(int(a&255u)+shade,0,255);c=texelFetch(cry,ivec2(l,int((a>>8u)&255u)),0).r;}"
          "uvec3 z=uvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);if(encoding==2&&shade<0)z=z*uint(255+shade)/255u;return z;}"
          /* R791 compact transport expands exactly once, using actual material
           * dimensions for wrapped neighbors. Never use for the full wire. */
          "uint compact_material(uvec2 q){return (q.x>>26u)|((q.y>>22u)<<6u);}"
          "uvec4 compact_expand(uvec2 q){uint m=compact_material(q);if(m==65535u)return uvec4(0u,0u,0u,0xffffffffu);"
          "uvec2 d=uvec2(textureSize(art,0));uint x=q.x&4095u,y=(q.x>>12u)&4095u;"
          "uint X=(q.x&0x01000000u)!=0u?x:(x+1u==d.x?0u:x+1u);uint Y=(q.x&0x02000000u)!=0u?y:(y+1u==d.y?0u:y+1u);"
          "return uvec4(x|(X<<16u),y|(Y<<16u),q.y&0x003fffffu,m);}"
          "bool bilinear_r785(uvec4 r,out uint rgb){if(r.w==0xffffffffu||(r.w>>9u)!=uint(slot)|| (encoding!=1&&encoding!=2))return false;"
          "uvec2 x=uvec2(r.x&65535u,r.x>>16u),y=uvec2(r.y&65535u,r.y>>16u);uvec2 dim=uvec2(textureSize(art,0));"
          "uint wx=r.z&2047u,wy=(r.z>>11u)&2047u;if((r.z>>22u)!=0u||wx>1024u||wy>1024u||(r.w&511u)>510u||any(greaterThanEqual(x,uvec2(dim.x)))||any(greaterThanEqual(y,uvec2(dim.y))))return false;"
          /* R790: collapsed clamped footprint has exactly one unique texel.
           * Keep opaque admission, lighting and rounding identical. Otherwise
           * use separable integer sums with NO intermediate rounding. */
          "uint shift=encoding==1?16u:24u;int shade=int(r.w&511u)-255;"
          "if(x.x==x.y&&y.x==y.y){uint a=texelFetch(art,ivec2(x.x,y.x),0).r;if(((a>>shift)&255u)!=255u)return false;uvec3 c=sample_shaded(a,shade);rgb=(c.r<<16u)|(c.g<<8u)|c.b;return true;}"
          /* R791: one collapsed axis needs only two distinct texels.
           * All unique alphas still checked, even at a zero weight. */
          "if(x.x==x.y||y.x==y.y){uint a=texelFetch(art,ivec2(x.x,y.x),0).r,b=texelFetch(art,ivec2(x.y,y.y),0).r;"
          "if(((a>>shift)&255u)!=255u||((b>>shift)&255u)!=255u)return false;uint w=x.x==x.y?wy:wx;"
          "uvec3 c=(sample_shaded(a,shade)*(1024u-w)+sample_shaded(b,shade)*w+uvec3(512u))>>10u;rgb=(c.r<<16u)|(c.g<<8u)|c.b;return true;}"
          "uvec4 a=uvec4(texelFetch(art,ivec2(x.x,y.x),0).r,texelFetch(art,ivec2(x.y,y.x),0).r,texelFetch(art,ivec2(x.x,y.y),0).r,texelFetch(art,ivec2(x.y,y.y),0).r);"
          "if(any(notEqual((a>>shift)&uvec4(255u),uvec4(255u))))return false;"
          "uvec3 top=sample_shaded(a.x,shade)*(1024u-wx)+sample_shaded(a.y,shade)*wx;uvec3 bottom=sample_shaded(a.z,shade)*(1024u-wx)+sample_shaded(a.w,shade)*wx;uvec3 c=top*(1024u-wy)+bottom*wy;"
          "c=(c+uvec3(524288u))>>20u;rgb=(c.r<<16u)|(c.g<<8u)|c.b;return true;}"
          "uint term_meta_r837(int i){return texelFetch(fg,ivec2(i,420),0).r;}"
          "uint term_pixel_r837(ivec2 p){uint rgb=term_meta_r837(256);"
          "for(int i=0;i<3;i++){int m=257+4*i;int w=int(term_meta_r837(m)),h=int(term_meta_r837(m+1));"
          "ivec2 z=p-ivec2(int(term_meta_r837(m+2)),int(term_meta_r837(m+3)));"
          "if(z.x<0||z.y<0||z.x>=w||z.y>=h)continue;uint n=uint(z.y*w+z.x);uint t=texelFetch(fg,ivec2(int((n/4u)%320u),240+60*i+int(n/1280u)),0).r;"
          "uint ix=(t>>((n%4u)*8u))&255u;if(i==0||ix!=0u)rgb=term_meta_r837(int(ix));}"
          "uint t=texelFetch(fg,p,0).r;return (t>>24u)!=0u?t:rgb;}"
          "void main(){ivec2 p=ivec2(gl_FragCoord.xy)-ivec2(ox,oy);p.y=dh-1-p.y;uint rgb;ivec2 q=p;"
          /* R769: the reticle has no source texture coordinates. */
          "if(mode==2){int ax=abs(p.x-cross_x),ay=abs(p.y-cross_y),u=cross_unit;"
          "bool stem=(ax<=u&&ay>=2*u&&ay<=5*u)||(ay<=u&&ax>=2*u&&ax<=5*u);bool dot=ax<=u/2&&ay<=u/2;if(!stem&&!dot)discard;rgb=(ax==u||ay==u)?0x101010u:0xf0f0f0u;}"
          "else{if(src_w!=dw)q.x=int(ratio(uint(p.x),uint(src_w),uint(dw),uint(scale_rx)));if(src_h!=dh)q.y=int(ratio(uint(p.y),uint(src_h),uint(dh),uint(scale_ry)));"
          "if(mode==4){rgb=texelFetch(fg,q,0).r;}"
          "else if(mode==10){q.y=(p.y*228/dh)*240/228;rgb=term_pixel_r837(q);}"
          "else if(mode==9){rgb=vision_enhance_r831(vision_rgb_r829(q),q);}"
          "else if(mode==5||mode==7){uvec4 r=texelFetch(geometry,q,0);if(mode==7)r=compact_expand(r.xy);if(!bilinear_r785(r,rgb))discard;rgb=clut(rgb);}"
          "else if(mode==1){rgb=texelFetch(fg,q,0).r;if((rgb>>24u)==0u)discard;}"
          "else if(mode==3||mode==6||mode==8){uvec4 r=texelFetch(geometry,q,0);if(mode==3?r.x!=65535u:mode==6?r.w!=0xffffffffu:compact_material(r.xy)!=65535u)discard;rgb=clut(0u);}"
          "else{uvec4 r=texelFetch(geometry,q,0);if(r.x!=uint(slot))discard;"
          "uint a=texelFetch(art,ivec2(r.yz),0).r;rgb=a;"
          "if(encoding==1){int l=clamp(int(a&255u)+int(r.w)-255,0,255);rgb=texelFetch(cry,ivec2(l,int((a>>8u)&255u)),0).r;}rgb=clut(rgb);}}"
          "if(mode==9){if(life_fade!=0)rgb=darken(rgb,uint(128-life_fade)*2u);if(vent_fade!=0)rgb=darken(rgb,uint(128-vent_fade)*2u);if(kill_ink_r842!=0&&kill_pixel_r842(q))rgb=uint(kill_ink_r842);}rgb=scan(shade_edges(rgb,p),uint(p.x+scan_x),uint(p.y+scan_y));"
          "color=vec4(float((rgb>>16u)&255u),float((rgb>>8u)&255u),float(rgb&255u),255.0)/255.0;}";
        const char *version=glmajor>=4?"#version 400 core\n":"#version 330 core\n";
        size_t fs_len=strlen(version)+strlen(fs_body)+1u;
        char *fs=malloc(fs_len);if(!fs)goto done;
        snprintf(fs,fs_len,"%s%s",version,fs_body);
        AVP_GL_STAGE_R866("final compositor shader compile and link");
        unsigned v=avp_gl_shader_r702(g,0x8b31,vs),p=avp_gl_shader_r702(g,0x8b30,fs);free(fs);
        if(!v||!p){if(v)g->deleteshader(v);if(p)g->deleteshader(p);goto done;}
        s->program=g->createprogram();g->attach(s->program,v);g->attach(s->program,p);g->link(s->program);
        g->deleteshader(v);g->deleteshader(p);int linked=0;g->programiv(s->program,0x8b82,&linked);if(!linked)goto done;
        g->gentex(1,&s->geom);g->gentex(1,&s->foreground);g->gentex(1,&s->lut);g->gentex(1,&s->qconv);
        if(!s->geom||!s->foreground||!s->lut||!s->qconv||g->error())goto done;
        /* R712: sampler state belongs to the texture object, not the unit. */
        active(0x84c0);
        avp_gl_world_integer_tex(g,s,s->geom);
        avp_gl_world_integer_tex(g,s,s->foreground);
        avp_gl_world_integer_tex(g,s,s->lut);
        avp_gl_world_integer_tex(g,s,s->qconv);
        if(g->error())goto done;
        for(unsigned i=0;i<AVP_GL_UNI_COUNT;i++){
            s->uniform_location[i]=location(s->program,avp_gl_world_uniform_names[i]);
            s->uniform_lookups++;
            if(s->uniform_location[i]<0)goto done;
        }
        memset(s->uniform_valid,0,sizeof(s->uniform_valid));
        s->ready=1;
    }
    AVP_GL_STAGE_R866("final compositor uniforms");
    g->use(s->program);g->bindvao(g->vao);
#define UNI(n,v) do{const unsigned ui=AVP_GL_UNI_##n;const int uv=(int)(v); \
    if(!s->uniform_valid[ui]||s->uniform_value[ui]!=uv){ \
        uniform(s->uniform_location[ui],uv);s->uniform_value[ui]=uv; \
        s->uniform_valid[ui]=1;s->uniform_writes++; \
    }else s->uniform_reuses++;}while(0)
    UNI(geometry,0);UNI(art,1);UNI(cry,2);UNI(fg,3);UNI(qconv,4);UNI(gpu_frame,5);UNI(hud_ops,6);
    UNI(wide_art_r850,9);UNI(wide_hud_r850,effects->wide_art_r850?1u+effects->wide_species_r850:0u);UNI(wide_automap_r852,effects->wide_art_r850?effects->wide_automap_r852:0u);UNI(wide_bright_r854,effects->wide_bright_r854);
    if(effects->wide_art_r850){d->uniform_array(s->uniform_location[AVP_GL_UNI_wide_pal_r855],32,effects->wide_pal_r855);}
    UNI(tracker_x,tracker?effects->tracker_x:0);UNI(tracker_y,tracker?effects->tracker_y:0);UNI(tracker_w,tracker?effects->tracker_w:0);UNI(tracker_h,tracker?effects->tracker_h:0);UNI(tracker_ink,tracker?effects->tracker_ink:0);UNI(map_packet_r834,map_packet?(int)effects->map_words_r834:0);UNI(combined_map_r841,combined_map);
    UNI(hud_compat,hud_compat);UNI(hud_width,(hud_on||hud_compat)?effects->hud_width:0);UNI(hud_left,(hud_on||hud_compat)?effects->hud_left:0);UNI(hud_fixed,hud_on?effects->hud_fixed:0);UNI(hud_filter,hud_on?effects->hud_filter:0);
    const AvpGLKillNoticeR842 *notice=effects->kill_notice_r842;
    UNI(kill_ink_r842,notice?notice->ink:0);UNI(kill_x0_r842,notice?notice->x[0]:0);UNI(kill_x1_r842,notice?notice->x[1]:0);
    if(notice){int bits[152];memcpy(bits,notice->row,sizeof bits);d->uniform_array(s->uniform_location[AVP_GL_UNI_kill_rows_r842],152,bits);}
    UNI(life_fade,effects->life_fade);UNI(vent_fade,effects->vent_fade);UNI(clut_on,clut_on);UNI(clut_prev,effects->clut.previous);UNI(clut_cur,effects->clut.current);UNI(clut_weight,effects->clut.weight);
    UNI(vision_mode_r829,vision);UNI(vision_full_r829,effects->vision_full_r829);
    UNI(vision_sidecar_r831,7);UNI(vision_palette_r831,8);
    UNI(vision_bg_r831,effects->vision_bg_r831);UNI(vision_heat_r831,effects->vision_heat_r831);UNI(vision_distance_r831,effects->vision_distance_r831);
    if(clut_on||hud_on||vision){
        const unsigned ui=AVP_GL_UNI_clut_reciprocal;
        if(!s->uniform_valid[ui]){
            int table[256];avp_gl_world_clut_reciprocal_r770(table);
            d->uniform_array(s->uniform_location[ui],256,table);
            s->uniform_valid[ui]=1;s->clut_reciprocal_uploads++;s->uniform_writes++;
        }else s->uniform_reuses++;
    }
    UNI(ox,x);UNI(oy,(int)wh-y-(int)dh);UNI(dw,dw);UNI(dh,dh);
    UNI(src_w,w);UNI(src_h,h);
    UNI(scale_rx,avp_gl_world_ratio_r769(w,dw));UNI(scale_ry,avp_gl_world_ratio_r769(h,dh));
    const AvpPcScanlines *scan=&effects->scan;
    const int scan_on=avp_scanline_active(scan);
    UNI(scan_on,scan_on);UNI(scan_style,scan->style);UNI(scan_x,scan_x);UNI(scan_y,scan_y);
    if(scan_on){
        const unsigned period=scan->thickness+scan->spacing;
        UNI(scan_period,period);UNI(scan_recip,65536u/period);
        UNI(scan_bias,((8192u+period-1u)/period)*period);
        const AvpPcScanlines *old=&s->scan_cycle_settings;
        const int soft=scan->style==AVP_SCAN_HORIZONTAL_SOFT||scan->style==AVP_SCAN_VERTICAL_SOFT||
            scan->style==AVP_SCAN_GRID_SOFT||scan->style==AVP_SCAN_DIAGONAL_DOWN_SOFT||
            scan->style==AVP_SCAN_DIAGONAL_UP_SOFT||scan->style==AVP_SCAN_DIAGONAL_GRID_SOFT;
        if(!s->uniform_valid[AVP_GL_UNI_scan_weights]||old->style!=scan->style||
           old->thickness!=scan->thickness||old->spacing!=scan->spacing||
           old->strength!=scan->strength||old->phase!=scan->phase){
            int weights[32]={0};
            for(unsigned i=0;i<period;i++)weights[i]=(int)avp_scanline_axis(scan,i,soft);
            d->uniform_array(s->uniform_location[AVP_GL_UNI_scan_weights],32,weights);
            s->scan_cycle_settings=*scan;s->uniform_valid[AVP_GL_UNI_scan_weights]=1;
            s->scan_cycle_uploads++;s->uniform_writes++;
        }else s->uniform_reuses++;
    }
    UNI(vignette,effects->vignette);
    if(effects->vignette){
        UNI(edge_rx,avp_gl_world_ratio_r769(1024u,dw));UNI(edge_ry,avp_gl_world_ratio_r769(1024u,dh));
        const unsigned ui=AVP_GL_UNI_vignette_opacity;
        if(!s->uniform_valid[ui]||s->vignette_cached_strength!=effects->vignette){
            int packed[64]={0};
            for(unsigned t=0;t<256u;t++){
                const unsigned weight=(t*t*(765u-2u*t)+32512u)/65025u;
                const unsigned opacity=(weight*effects->vignette+50u)/100u;
                /* Opacity <= 100, so even the high byte fits signed int. */
                packed[t>>2u]|=(int)(opacity<<((t&3u)*8u));
            }
            d->uniform_array(s->uniform_location[ui],64,packed);
            s->vignette_cached_strength=effects->vignette;s->uniform_valid[ui]=1;
            s->vignette_curve_uploads++;s->uniform_writes++;
        }else s->uniform_reuses++;
    }
    UNI(cross_x,effects->crosshair_x);
    UNI(cross_y,effects->crosshair_y);UNI(cross_unit,effects->crosshair_unit);
    if(gpu_frame){
        AVP_GL_STAGE_R866("final compositor HUD and lookup uploads");
        /* R793: consume the completed GPU FBO texture in-place. No CPU
         * color copy, upload or readback; same final effects as all paths. */
        if(clut_on||hud_on||vision){
            active(0x84c2);g->bindtex(0x0de1,s->lut);void *snap=s->lut_copy;
            s->lut_tape_serial=0;s->lut_canonical=0;
            int uploaded=avp_gl_world_upload_table_r763(g,&snap,gpu_cry_lut,256,4);s->lut_copy=snap;if(!uploaded)goto done;
            active(0x84c4);g->bindtex(0x0de1,s->qconv);snap=s->qconv_copy;
            uploaded=avp_gl_world_upload_table_r763(g,&snap,effects->qconv,512,1);s->qconv_copy=snap;if(!uploaded)goto done;
        }
        if(hud_on){
            /* Native command texture stays resident. Only the changed row
             * range is streamed; no output-resolution HUD or readback. */
            const size_t row=320u*4u,words=row*228u;
            const uint32_t *ops=effects->hud_ops;
            active(0x84c6);
            if(!s->hud_tex){g->gentex(1,&s->hud_tex);if(!s->hud_tex)goto done;avp_gl_world_integer_tex(g,s,s->hud_tex);}
            g->bindtex(0x0de1,s->hud_tex);
            if(!s->hud_copy){s->hud_copy=malloc(words*4u);if(!s->hud_copy)goto done;}
            if(!s->hud_valid){
                g->image(0x0de1,0,0x8d70,320,228,0,0x8d99,0x1405,ops);
                if(g->error())goto done;
                memcpy(s->hud_copy,ops,words*4u);s->hud_valid=1;s->hud_uploads++;s->hud_upload_bytes+=words*4u;
            }else{
                unsigned lo=0,hi=228;
                while(lo<hi&&!memcmp(s->hud_copy+lo*row,ops+lo*row,row*4u))lo++;
                while(hi>lo&&!memcmp(s->hud_copy+(hi-1u)*row,ops+(hi-1u)*row,row*4u))hi--;
                if(lo<hi){g->subimage(0x0de1,0,0,lo,320,hi-lo,0x8d99,0x1405,ops+lo*row);
                    if(g->error()){s->hud_valid=0;goto done;}
                    memcpy(s->hud_copy+lo*row,ops+lo*row,(hi-lo)*row*4u);s->hud_uploads++;s->hud_upload_bytes+=(hi-lo)*row*4u;
                }else s->hud_reuses++;
            }
        }
        if(effects->wide_art_r850){
            const size_t n=427u*200u*sizeof(uint32_t);
            active(0x84c9);
            if(!s->wide_tex_r850){g->gentex(1,&s->wide_tex_r850);if(!s->wide_tex_r850)goto done;
                avp_gl_world_integer_tex(g,s,s->wide_tex_r850);}
            g->bindtex(0x0de1,s->wide_tex_r850);
            if(!s->wide_copy_r850){s->wide_copy_r850=malloc(n);if(!s->wide_copy_r850)goto done;}
            if(!s->wide_valid_r850){
                g->image(0x0de1,0,0x8236,427,200,0,0x8d94,0x1405,effects->wide_art_r850);
                if(g->error())goto done;
                memcpy(s->wide_copy_r850,effects->wide_art_r850,n);s->wide_valid_r850=1;
            }else if(memcmp(s->wide_copy_r850,effects->wide_art_r850,n)){
                g->subimage(0x0de1,0,0,0,427,200,0x8d94,0x1405,effects->wide_art_r850);
                if(g->error()){s->wide_valid_r850=0;goto done;}
                memcpy(s->wide_copy_r850,effects->wide_art_r850,n);
            }
        }
        if(tracker){
            const unsigned tw=map_packet?512u:effects->tracker_w,th=map_packet?(unsigned)(effects->map_words_r834/512u):effects->tracker_h;
            if(tw>maxtex||th>maxtex)goto done;
            const size_t words=(size_t)tw*th,row_bytes=(size_t)tw*4u;
            active(0x84c3);
            if(!s->tracker_tex_r826){g->gentex(1,&s->tracker_tex_r826);if(!s->tracker_tex_r826)goto done;
                avp_gl_world_integer_tex(g,s,s->tracker_tex_r826);}
            g->bindtex(0x0de1,s->tracker_tex_r826);
            if(words>s->tracker_capacity_r826){uint32_t *copy=realloc(s->tracker_copy_r826,words*4u);if(!copy)goto done;
                s->tracker_copy_r826=copy;s->tracker_capacity_r826=words;}
            if(!s->tracker_valid_r826||s->tracker_w_r826!=tw||s->tracker_h_r826!=th){
                g->image(0x0de1,0,0x8236,tw,th,0,0x8d94,0x1405,effects->tracker_ops);
                if(g->error()){s->tracker_valid_r826=0;goto done;}
                memcpy(s->tracker_copy_r826,effects->tracker_ops,words*4u);
                s->tracker_w_r826=tw;s->tracker_h_r826=th;s->tracker_valid_r826=1;
                s->tracker_uploads_r826++;s->tracker_bytes_r826+=words*4u;
            }else{
                unsigned lo=0,hi=th;
                while(lo<hi&&!memcmp(s->tracker_copy_r826+(size_t)lo*tw,effects->tracker_ops+(size_t)lo*tw,row_bytes))lo++;
                while(hi>lo&&!memcmp(s->tracker_copy_r826+(size_t)(hi-1u)*tw,effects->tracker_ops+(size_t)(hi-1u)*tw,row_bytes))hi--;
                if(lo==hi)s->tracker_reuses_r826++;
                else{g->subimage(0x0de1,0,0,lo,tw,hi-lo,0x8d94,0x1405,effects->tracker_ops+(size_t)lo*tw);
                    if(g->error()){s->tracker_valid_r826=0;goto done;}
                    memcpy(s->tracker_copy_r826+(size_t)lo*tw,effects->tracker_ops+(size_t)lo*tw,(hi-lo)*row_bytes);
                    s->tracker_uploads_r826++;s->tracker_bytes_r826+=(hi-lo)*row_bytes;}
            }
        }
        if(hud_compat){
            active(0x84c3);g->bindtex(0x0de1,s->foreground);s->fg_valid=0;s->modal_rgb_valid_r836=0;
            if(!avp_gl_world_ensure_foreground_r768(g,s,effects->hud_width,h))goto done;
            g->subimage(0x0de1,0,0,0,effects->hud_width,h,0x8d94,0x1405,effects->hud_compat_rgb);
            if(g->error())goto done;
        }
        if(enhanced){
            active(0x84c7);g->bindtex(0x0de1,effects->vision_sidecar_r831);
            active(0x84c8);
            if(!s->vision_palette_tex_r831){
                uint32_t palette[6][256];
                memcpy(palette[0],avp_bg_em_r612,sizeof palette[0]);
                memcpy(palette[1],avp_ir_near_r612,sizeof palette[0]);
                memcpy(palette[2],avp_ir_far_r612,sizeof palette[0]);
                memcpy(palette[3],avp_actor_thermal_r612,sizeof palette[0]);
                memcpy(palette[4],avp_actor_em_r612,sizeof palette[0]);
                memcpy(palette[5],avp_actor_ir_r612,sizeof palette[0]);
                g->gentex(1,&s->vision_palette_tex_r831);if(!s->vision_palette_tex_r831)goto done;
                avp_gl_world_integer_tex(g,s,s->vision_palette_tex_r831);
                g->image(0x0de1,0,0x8236,256,6,0,0x8d94,0x1405,palette);
                if(g->error()){d->deletetex(1,&s->vision_palette_tex_r831);s->vision_palette_tex_r831=0;goto done;}
            }else g->bindtex(0x0de1,s->vision_palette_tex_r831);
        }
        active(0x84c5);g->bindtex(0x0de1,gpu_frame);
        disable(0x0c11);
        if(!preserve_backbuffer&&(dw!=ww||dh!=wh)){g->clearcolor(0,0,0,1);g->clear(0x4000);}
        AVP_GL_STAGE_R866("final compositor draw");
        g->viewport(x,(int)wh-y-(int)dh,dw,dh);UNI(mode,9);g->draw(4,0,3);
        g->bindtex(0x0de1,0);enable(0x0c11);
    }else if(complete){
        /* Reuse the foreground integer image and shared shader, but never
         * let its opaque RGB content qualify as a cached sparse overlay. */
        active(0x84c3);g->bindtex(0x0de1,s->foreground);
        s->fg_valid=0;
        if(!avp_gl_world_ensure_foreground_r768(g,s,w,h))goto done;
        /* Opaque modal RGB shares storage but not sparse-overlay validity. */
        const size_t row_bytes=(size_t)w*sizeof(uint32_t),count=(size_t)w*h;
        unsigned lo=0,hi=h;
        if(effects->cache_modal_rgb_r836&&s->modal_rgb_valid_r836){
            while(lo<hi&&!memcmp(s->fg_copy+(size_t)lo*w,complete+(size_t)lo*w,row_bytes))lo++;
            while(hi>lo&&!memcmp(s->fg_copy+(size_t)(hi-1u)*w,complete+(size_t)(hi-1u)*w,row_bytes))hi--;
        }
        s->modal_rgb_valid_r836=0;
        if(lo<hi){
            g->subimage(0x0de1,0,0,lo,w,hi-lo,0x8d94,0x1405,complete+(size_t)lo*w);
            if(g->error())goto done;
            s->complete_upload_bytes+=(uint64_t)(hi-lo)*row_bytes;
            if(effects->cache_modal_rgb_r836){
                s->modal_rgb_uploads_r836++;s->modal_rgb_bytes_r836+=(uint64_t)(hi-lo)*row_bytes;
                if(hi-lo<h)s->modal_rgb_partial_r836++;
            }
        }else s->modal_rgb_reuses_r836++;
        if(effects->cache_modal_rgb_r836){
            if(s->fg_capacity<count){uint32_t *copy=realloc(s->fg_copy,count*sizeof(*copy));
                if(copy){s->fg_copy=copy;s->fg_capacity=count;}}
            if(s->fg_capacity>=count){
                if(lo<hi)memcpy(s->fg_copy+(size_t)lo*w,complete+(size_t)lo*w,(size_t)(hi-lo)*row_bytes);
                s->modal_rgb_valid_r836=1;
            }
        }
        disable(0x0c11);
        if(!preserve_backbuffer&&(dw!=ww||dh!=wh)){g->clearcolor(0,0,0,1);g->clear(0x4000);}
        g->viewport(x,(int)wh-y-(int)dh,dw,dh);
        UNI(mode,effects->terminal_packet_r837?10:4);g->draw(4,0,3);
        enable(0x0c11);
    }else{
    active(0x84c0);g->bindtex(0x0de1,s->geom);
    if(filtered){
        /* Distinct RGBA32UI storage. Only the owner of an immutable,
         * CPU-certified tape can supply a persistent nonzero serial. */
        s->geometry_valid=0;
        /* Only an immutable certified tape may use the parallel compact
         * representation. Mutable/standalone fixtures retain full records. */
        const int layout=serial&&f->filtered_compact?2:1;
        const unsigned bytes=layout==2?8u:16u;
        const unsigned fmt=layout==2?0x8228u:0x8d99u; /* RG/RGBA_INTEGER */
        const void *data=layout==2?(const void*)f->filtered_compact:(const void*)f->filtered_records;
        if(serial&&s->filtered_geometry==layout&&s->geometry_tape_serial==serial&&s->w==w&&s->h==h){
            s->geometry_reuses++;s->tape_bytes_avoided+=(uint64_t)w*h*bytes;
        }else{
            s->geometry_tape_serial=0;
            if(s->filtered_geometry!=layout||s->w!=w||s->h!=h)
                g->image(0x0de1,0,layout==2?0x823c:0x8d70,w,h,0,fmt,0x1405,data);
            else g->subimage(0x0de1,0,0,0,w,h,fmt,0x1405,data);
            if(g->error()){s->w=s->h=0;s->filtered_geometry=0;goto done;}
            s->filtered_geometry=layout;s->w=w;s->h=h;s->geometry_tape_serial=serial;
            s->geometry_bytes+=(uint64_t)w*h*bytes;s->geometry_uploads++;
            if(layout==2){s->compact_geometry_uploads++;s->compact_geometry_bytes_avoided+=(uint64_t)w*h*8u;}
        }
    }else{
        if(!avp_gl_world_upload_geometry_r768(g,s,w,h))goto done;
        s->geometry_tape_serial=serial;
    }
    /* Cache the exact foreground rectangle, including transparent holes.
     * Texture size changes invalidate the snapshot; moved boxes reuse only
     * the exactly matching part of the previous successful upload. */
    if(overlay->changed){
        s->modal_rgb_valid_r836=0;
        const unsigned fw=overlay->max_x-overlay->min_x,fh=overlay->max_y-overlay->min_y;
        const size_t count=(size_t)fw*fh;
        const uint32_t *src=overlay->foreground+(size_t)overlay->min_y*w+overlay->min_x;
        active(0x84c3);g->bindtex(0x0de1,s->foreground);
        if(!avp_gl_world_ensure_foreground_r768(g,s,w,h))goto done;
        const AvpGLDirtyBoxR758 previous_box={s->fx0,s->fy0,s->fx1,s->fy1};
        const AvpGLDirtyBoxR758 current_box={overlay->min_x,overlay->min_y,overlay->max_x,overlay->max_y};
        const int same_layout=avp_gl_fg_snapshot_layout_r759(s->fg_valid,previous_box,current_box);
        const int comparable=same_layout&&s->fy1==overlay->max_y;
        /* R758: compare the intersection of moving boxes against the last
         * successful snapshot. Newly exposed pixels are always uploaded. */
        unsigned dx0=comparable?fw:0,dy0=comparable?fh:0;
        unsigned dx1=comparable?0:fw,dy1=comparable?0:fh;
        if(comparable)avp_gl_fg_dirty_r738(s->fg_copy,src,fw,fh,w,
            &dx0,&dy0,&dx1,&dy1);
        else if(s->fg_valid){
            AvpGLDirtyBoxR758 d=avp_gl_fg_moved_r758(s->fg_copy,previous_box,src,w,current_box);
            dx0=d.x0;dy0=d.y0;dx1=d.x1;dy1=d.y1;
        }
        if(!dx1)s->foreground_reuses++;
        else{
            const unsigned dirty_w=dx1-dx0,dirty_h=dy1-dy0;
            s->fg_valid=0;
            if(dirty_w!=w&&dirty_h>1)pixelstore(0x0cf2,(int)w); /* GL_UNPACK_ROW_LENGTH */
            g->subimage(0x0de1,0,overlay->min_x+dx0,overlay->min_y+dy0,
                dirty_w,dirty_h,0x8d94,0x1405,src+(size_t)dy0*w+dx0);
            if(dirty_w!=w&&dirty_h>1)pixelstore(0x0cf2,0);
            if(g->error())goto done;
            s->foreground_bytes+=(uint64_t)dirty_w*dirty_h*4u;s->foreground_uploads++;
            if(dirty_w!=fw||dirty_h!=fh)s->foreground_partial_uploads++;
        }
        /* R759: only repack a moved box when its packed coordinate mapping
         * changes. A bottom-edge resize preserves the previous row layout.
         * Never compare against the snapshot after allocation failure. */
        if(dx1||!comparable){
            s->fg_valid=0;
            if(s->fg_capacity<count){
                uint32_t *p=realloc(s->fg_copy,count*4u);
                if(p){s->fg_copy=p;s->fg_capacity=count;}
            }
            if(s->fg_capacity>=count){
                s->foreground_snapshot_bytes+=avp_gl_fg_snapshot_copy_r759(s->fg_copy,src,fw,fh,w,
                    same_layout,(AvpGLDirtyBoxR758){dx0,dy0,dx1,dy1});
                s->fx0=overlay->min_x;s->fy0=overlay->min_y;s->fx1=overlay->max_x;s->fy1=overlay->max_y;
                s->fg_valid=1;
            }
        }
    }
    active(0x84c2);g->bindtex(0x0de1,s->lut);
    void *table_snapshot=s->lut_copy;
    int table_ok;
    const int canonical=serial&&f->cry_lut==avp_world_gpu_shared_cry_lut_r776();
    if(serial&&s->lut_tape_serial==serial&&s->lut_copy){
        s->tape_lut_skips++;s->tape_bytes_avoided+=65536u*4u;
    }else if(canonical&&s->lut_canonical&&s->lut_copy){
        s->cross_tape_lut_skips++;s->lut_tape_serial=serial;
    }else{
        s->lut_tape_serial=0;s->lut_canonical=0;
        table_ok=avp_gl_world_upload_table_r763(g,&table_snapshot,f->cry_lut,256,4);
        s->lut_copy=table_snapshot;
        if(!table_ok)goto done;
        s->lut_tape_serial=serial;s->lut_canonical=canonical;
    }
    if(clut_on){
        active(0x84c4);g->bindtex(0x0de1,s->qconv);
        table_snapshot=s->qconv_copy;
        table_ok=avp_gl_world_upload_table_r763(g,&table_snapshot,effects->qconv,512,1);
        s->qconv_copy=table_snapshot;
        if(!table_ok)goto done;
    }
    if(g->error())goto done;
    active(0x84c1);
    avp_gl_world_trim_art(s,f,used,total,AVP_GL_WORLD_CACHE_CAP,deletetex);
    if(g->error())goto done;
    /* R772: only an immutable builder-certified fully covered world that
     * fills the drawable can replace every pixel without a clear. Keep
     * the clear for borders, uncovered geometry and standalone packets. */
    disable(0x0c11);
    if(dw!=ww||dh!=wh||!f->validated_build||f->geometry.source_pixels!=f->geometry.pixels){
        g->clearcolor(0,0,0,1);g->clear(0x4000);
    }
    g->viewport(x,(int)wh-y-(int)dh,dw,dh);
    /* Uncovered geometry is black before the CLUT. Positive intensity
     * modifiers may make that black visible, so explicitly shade voids. */
    if(clut_on&&f->geometry.source_pixels<f->geometry.pixels&&
       (avp_damage_blend_pixel(0,effects->clut,effects->qconv,effects->qconv_size)&0xffffffu)){
        UNI(mode,filtered?(s->filtered_geometry==2?8:6):3);g->draw(4,0,3);
    }
    /* R772: all remaining draws are scissored. Keep the test enabled
     * across passes, changing only the rectangle; restore state at done. */
    UNI(mode,filtered?(s->filtered_geometry==2?7:AVP_GL_BILINEAR_MODE_R785):0);enable(0x0c11);
    for(unsigned i=0;i<f->slots.used_count;i++){
        unsigned k=f->slots.order[i];AvpGLWorldTexture *t=&s->slot[k];const AvpVkWallPixelSource *a=&f->pixels[k];
        const uint32_t art_id=serial?avp_vk_layered_frame_art_id_r775(f,k):0;
        if(!avp_gl_world_bind_art_tape_r774(g,s,t,a,serial,art_id))goto done;
        uint32_t sx,sy,sw,sh;
        if(!avp_vk_layered_frame_slot_scissor(f,k,(unsigned)x,(unsigned)y,dw,dh,&sx,&sy,&sw,&sh))goto done;
        if(sw&&sh){scissor((int)sx,(int)(wh-sy-sh),(int)sw,(int)sh);UNI(slot,k);UNI(encoding,a->encoding);g->draw(4,0,3);}
    }
    if(overlay->changed){
        const unsigned x0=avp_gl_world_bound(overlay->min_x,dw,w),x1=avp_gl_world_bound(overlay->max_x,dw,w);
        const unsigned y0=avp_gl_world_bound(overlay->min_y,dh,h),y1=avp_gl_world_bound(overlay->max_y,dh,h);
        if(x0<x1&&y0<y1){
            scissor(x+(int)x0,(int)(wh-y-y1),(int)(x1-x0),(int)(y1-y0));
            UNI(mode,1);g->draw(4,0,3);
        }
    }
    } /* R783: complete source or layered source, same reticle/effects */
    if(effects->crosshair_unit){
        /* R712: reticle is bounded by +/- five units, inclusive. */
        const int64_t r=5*effects->crosshair_unit;
        int64_t left=(int64_t)effects->crosshair_x-r,right=(int64_t)effects->crosshair_x+r+1;
        int64_t top=(int64_t)effects->crosshair_y-r,bottom=(int64_t)effects->crosshair_y+r+1;
        if(left<0)left=0;
        if(top<0)top=0;
        if(right>dw)right=dw;
        if(bottom>dh)bottom=dh;
        if(left<right&&top<bottom){
            scissor(x+(int)left,(int)wh-y-(int)bottom,(int)(right-left),(int)(bottom-top));
            UNI(mode,2);g->draw(4,0,3);
            s->crosshair_scissor_pixels+=(uint64_t)(right-left)*(uint64_t)(bottom-top);
        }
    }
#undef UNI
    ok=!g->error();
done:
    if(enhanced){active(0x84c7);g->bindtex(0x0de1,0);active(0x84c8);g->bindtex(0x0de1,0);}
    if(hud_on){active(0x84c6);g->bindtex(0x0de1,0);}
    disable(0x0c11);active(0x84c0);g->bindtex(0x0de1,g->tex);g->use(g->program);
    /* R769: a failed first-time link, texture creation, or uniform lookup
     * must not retain orphan objects across retries in the same context. */
    if(!s->ready){
        const unsigned textures[]={s->geom,s->foreground,s->lut,s->qconv};
        if(s->program)d->deleteprogram(s->program);
        d->deletetex(4,textures);
        s->program=s->geom=s->foreground=s->lut=s->qconv=0;
        s->w=s->h=s->fg_w=s->fg_h=0;s->geometry_valid=s->fg_valid=0;
    }
    if(g->error())ok=0;
    if(ok){if(gpu_frame)s->gpu_frame_draws++;return 1;}
unbind:
    if(hud_on)s->hud_valid=0;
    s->modal_rgb_valid_r836=0;
    if(tracker)s->tracker_valid_r826=0;
    if(filtered){s->filtered_geometry=0;s->geometry_valid=0;s->w=s->h=0;}
    s->geometry_tape_serial=s->lut_tape_serial=0;s->lut_canonical=0;
    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){s->slot[k].tape_serial=0;s->slot[k].art_id=0;}
    memset(s->uniform_valid,0,sizeof(s->uniform_valid));
    avp_gl_native_unbind(g);return 0;
}
/* Existing tape callers and the new complete frame share one shader and
 * one post-processing implementation. Full RGB has already received CLUT. */
static inline int avp_gl_world_draw_tape_r774(AvpGLPresent *g,AvpGLWorld *s,
    const AvpVkLayeredFrame *f,const AvpHybridOverlay *overlay,
    unsigned dw,unsigned dh,unsigned ww,unsigned wh,int x,int y,int vsync,const AvpGLWorldEffects *effects,uint64_t serial){
    return avp_gl_world_draw_r783(g,s,f,overlay,NULL,0,0,dw,dh,ww,wh,x,y,vsync,effects,serial,0,0,0,0,NULL);
}
static inline int avp_gl_complete_draw_r783(AvpGLPresent *g,AvpGLWorld *s,
    const uint32_t *pixels,unsigned w,unsigned h,unsigned dw,unsigned dh,
    unsigned ww,unsigned wh,int x,int y,int vsync,const AvpGLWorldEffects *effects){
    if(!pixels)return 0;
    return avp_gl_world_draw_r783(g,s,NULL,NULL,pixels,w,h,dw,dh,ww,wh,x,y,vsync,effects,0,0,0,0,0,NULL);
}
/* Input is an RGBA8 color attachment owned by the current GL context,
 * bottom-up GL coordinates. Caller must unbind its draw FBO beforehand.
 * The texture is borrowed, never uploaded, deleted, or retained here. */
static inline int avp_gl_gpu_frame_draw_r793(AvpGLPresent *g,AvpGLWorld *s,
    unsigned texture,unsigned w,unsigned h,const uint32_t *cry_lut,
    unsigned dw,unsigned dh,unsigned ww,unsigned wh,int x,int y,int vsync,const AvpGLWorldEffects *effects){
    if(!texture)return 0;
    return avp_gl_world_draw_r783(g,s,NULL,NULL,NULL,w,h,dw,dh,ww,wh,x,y,vsync,effects,0,0,0,0,texture,cry_lut);
}
/* R784: both eyes use the existing RGB shader, one backbuffer and one
 * swap. The first pass clears all bars; the second retains the first eye.
 * Vignette coordinates are per-eye, scanline phase is output-global. */
static inline int avp_gl_stereo_draw_r784(AvpGLPresent *g,AvpGLWorld *s,
    const uint32_t *left,const uint32_t *right,unsigned w,unsigned h,
    unsigned dw,unsigned dh,unsigned ww,unsigned wh,int x,int y,int vsync,
    const AvpPcVrRect eyes[2],const AvpGLWorldEffects *effects){
    if(!left||!right||!eyes||!dw||!dh||dw>8192u||dh>8192u||dw>ww||dh>wh||
       ww>INT_MAX||wh>INT_MAX||x<0||y<0||(unsigned)x>ww-dw||(unsigned)y>wh-dh)return 0;
    if(effects&&(effects->crosshair_unit||avp_gl_world_clut_active(effects->clut)))return 0;
    for(unsigned i=0;i<2u;i++){
        AvpPcVrRect r=eyes[i];
        if(!r.w||!r.h||r.w>dw||r.h>dh||r.x>dw-r.w||r.y>dh-r.h)return 0;
    }
    if(eyes[0].x+eyes[0].w>eyes[1].x)return 0;
    for(unsigned i=0;i<2u;i++){
        AvpPcVrRect r=eyes[i];
        if(!avp_gl_world_draw_r783(g,s,NULL,NULL,i?right:left,w,h,r.w,r.h,ww,wh,
           x+(int)r.x,y+(int)r.y,vsync,effects,0,r.x,r.y,i!=0,0,NULL))return 0;
    }
    return 1;
}
/* Standalone/mutable callers retain the original full exact comparisons. */
static inline int avp_gl_world_draw(AvpGLPresent *g,AvpGLWorld *s,
    const AvpVkLayeredFrame *f,const AvpHybridOverlay *overlay,
    unsigned dw,unsigned dh,unsigned ww,unsigned wh,int x,int y,int vsync,const AvpGLWorldEffects *effects){
    return avp_gl_world_draw_tape_r774(g,s,f,overlay,dw,dh,ww,wh,x,y,vsync,effects,0);
}
#endif
