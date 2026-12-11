#ifndef AVP_GL_DIRECT_WORLD_R792_H
#define AVP_GL_DIRECT_WORLD_R792_H
#ifndef AVP_GL_STAGE_R866
#define AVP_GL_STAGE_R866(label) ((void)0)
#endif
/* Linux GLX compact world diagnostic. Independent of the CPU color renderer.
 * Uses shared scene/ray and MAZE2 span contracts. FP64 shader projection
 * replays the original repeated addition near cell/quantization boundaries.
 * Direct gameplay; nearest or bilinear world, native actors and weapons.
 * Binary point coverage supported; no fractional world alpha; enhanced GPU mip/AF. */
#include "pc_gl_present_r702.h"
#include "pc_gl_span_commands_r792.h"
#include "pc_gl_replay_r800.h"
#include "pc_gl_bilinear_r785.h"
#include "pc/pc_vulkan_wall_pixel_oracle.h"
#include "pc/pc_vulkan_layered_frame.h"
#include "jaguar/avp_gpu/host_distance.h"
#include "jaguar/avp_gpu/fp_wide_blit.h"
#include "jaguar/avp_gpu/texture_filter.h"
#include <math.h>
#include <stddef.h>
#include <stdatomic.h>
/* Layout: 8 header words, 10 words/row (FP64 exact or FP32 enhanced),
 * 1 word/cell, 4 words/material ID,
 * 4 words/source slot, 15 words/span, actor and FP commands. Separate
 * R32UI banks for LUT + world art, actor art and FP art. count is the
 * logical scene + world word count; words holds only scene_words words. */
typedef struct AvpGLDirectWireR792 {uint32_t *words;size_t count,scene_words,span_count,sprite_start,sprite_count,fp_start,fp_count;
    uint32_t *world_art,*actor_art,*fp_art;size_t actor_words,fp_words;int bilinear,world_borrowed,native_filter;uint64_t bank_id,parent_bank_id_r825;
    int resident_r825;
    uint8_t visible_r823[AVP_WORLD_SCENE_IMAGE_SLOTS];
    int gpu_rows,gpu_wall_x;double row_basis[8]; /* camera XY, left ray XY, step XY */
} AvpGLDirectWireR792;
static void avp_gl_direct_wire_free_r792(AvpGLDirectWireR792 *w){if(w){free(w->words);if(!w->world_borrowed)free(w->world_art);free(w->actor_art);free(w->fp_art);memset(w,0,sizeof(*w));}}
static void avp_gl_direct_double_r792(uint32_t *p,double d){uint64_t u;memcpy(&u,&d,8);p[0]=(uint32_t)u;p[1]=(uint32_t)(u>>32);}
/* One render-thread bank; a borrowed wire must be disposed before the
 * next build or cache destruction. IDs come only from immutable packed entries
 * whose raw source bytes were checked by the shared artwork cache. */
typedef struct AvpGLDirectBankR798 {
    uint32_t *data,ids[AVP_WORLD_SCENE_IMAGE_SLOTS];size_t words,capacity_r828;int bilinear;
    uint64_t hits,bytes_avoided,builds,id;
    int retain_r823,resident_r823;size_t max_words_r823;uint32_t layout_r823[AVP_WORLD_SCENE_IMAGE_SLOTS*4];
    uint64_t retained_views_r823,extended_r823,prefix_copy_avoided_r828;
} AvpGLDirectBankR798;
/* Never recycle IDs, even when a bank is freed or its allocation reused.
 * A zero ID disables the shortcut; exact bytes remain the fallback. */
static atomic_uint_least64_t avp_gl_bank_serial_r799;
static uint64_t avp_gl_bank_id_r799(void){
    uint_least64_t old=atomic_load_explicit(&avp_gl_bank_serial_r799,memory_order_relaxed);
    while(old<UINT64_MAX)if(atomic_compare_exchange_weak_explicit(&avp_gl_bank_serial_r799,&old,old+1u,memory_order_relaxed,memory_order_relaxed))return (uint64_t)(old+1u);
    return 0;
}
static void avp_gl_direct_bank_free_r798(AvpGLDirectBankR798 *c){if(c){free(c->data);memset(c,0,sizeof(*c));}}
static int avp_gl_direct_wire_impl_r798(const AvpWorldScenePacket *s,const AvpVkWallPixelSource src[AVP_WORLD_SCENE_IMAGE_SLOTS],const uint32_t *lut,AvpGLDirectWireR792 *out,const AvpVkLayeredFrame *frame,AvpGLDirectBankR798 *cache,int cpu_rows){
    if(!s||!src||!lut||!out||out->words||out->count||out->scene_words||out->span_count||out->sprite_start||out->sprite_count||out->fp_start||out->fp_count||out->world_art||out->actor_art||out->fp_art||out->actor_words||out->fp_words||out->world_borrowed||out->bank_id||
       avp_gl_direct_filter_r795(s)<0||
       !s->width||!s->height||s->width>8192||s->height>8192||!s->map_width||!s->map_height||
       s->map_width>256||s->map_height>256||s->maze_capacity<(size_t)s->map_width*s->map_height*8||
       !isfinite(s->focal)||s->focal<=0||!isfinite(s->camera_x)||!isfinite(s->camera_y)||
       !isfinite(s->forward_x)||!isfinite(s->forward_y)||!isfinite(s->right_x)||!isfinite(s->right_y)||
       !isfinite(s->editor_pitch)||fabs(s->editor_pitch)>2||!isfinite(s->stereo_shift)||
       !avp_world_scene_complete(s))return 0;
    const int bilinear=avp_gl_direct_filter_r795(s),native_filter=avp_gl_native_filter_r803(s);
    const int gpu_wall_x=bilinear&&!native_filter&&!cpu_rows;
    AvpGLSpanCommandsR792 spans={0};if(!avp_gl_span_commands_uv_r819(s,&spans,gpu_wall_x)){
        if(cache&&cache->retain_r823){static unsigned logged;if(logged++<16u)fprintf(stderr,"[OpenGL world wire detail] wall span emission rejected.\n");}return 0;
    }
    uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS];memcpy(used,spans.used,sizeof(used));
    for(size_t i=0;i<(size_t)s->map_width*s->map_height;i++)for(unsigned j=4;j<=5;j++){
        unsigned slot=s->flat_image[s->maze[i*8+j]];
        if(slot<AVP_WORLD_SCENE_PANELS&&s->image[slot].encoding)used[slot]=1;
    }
    size_t map=8+(size_t)s->height*10,materials=map+(size_t)s->map_width*s->map_height,
        sources=materials+256*4,wall=sources+AVP_WORLD_SCENE_IMAGE_SLOTS*4,
        lutoff=wall+spans.count*15,total=lutoff+65536;
    uint32_t ids[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};int cacheable=!!(cache&&frame);
    if(cacheable)for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(used[i]){
        ids[i]=avp_gl_direct_art_id_r798(frame,i);if(!ids[i])cacheable=0;
    }
    const int resident=cacheable&&cache->retain_r823&&native_filter;
    int extend=resident&&cache->resident_r823&&cache->data&&cache->bilinear==bilinear&&
        !memcmp(lut,cache->data,65536u*4u);
    size_t added=0;
    const char *failure="source metadata";unsigned failed_slot=UINT_MAX;
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(used[i]){
        failed_slot=i;
        unsigned w=s->image[i].width,h=s->image[i].height,e=s->image[i].encoding;
        failure="source metadata";
        if(!w||!h||w>8192||h>8192||(e!=1&&e!=2)||!src[i].words||src[i].width!=w||src[i].height!=h||src[i].encoding!=e)goto fail;
        size_t n=(size_t)w*h;
        failure="combined bank budget";
        if(n>32u*1024u*1024u||total>32u*1024u*1024u-n)goto fail;
        if(extend){
            if(cache->ids[i]&&cache->ids[i]!=ids[i])extend=0;
            else if(!cache->ids[i])added+=n;
        }
        total+=n;
    }
    if(extend&&(cache->words>32u*1024u*1024u-lutoff||added>32u*1024u*1024u-lutoff-cache->words||
        (cache->max_words_r823&&cache->words+added>cache->max_words_r823)))extend=0;
    const int reuse=extend?added==0:cacheable&&cache->data&&!cache->resident_r823&&cache->bilinear==bilinear&&
        !memcmp(ids,cache->ids,sizeof(ids))&&!memcmp(lut,cache->data,65536u*4u);
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(used[i]&&!reuse&&!(extend&&cache->ids[i])){
        failed_slot=i;failure="nonuniform or fractional alpha";
        unsigned e=src[i].encoding,shift=e==1?16:24,a=(src[i].words[0]>>shift)&255;
        size_t n=(size_t)src[i].width*src[i].height;
        if(a!=0&&a!=255)goto fail;
        for(size_t k=1;k<n;k++){unsigned ak=(src[i].words[k]>>shift)&255;
            if(bilinear ? ak!=a : (ak!=0&&ak!=255))goto fail;
        }
    }
    if(extend)total=lutoff+cache->words+added;
    failure="bank size mismatch";
    if(reuse&&cache->words!=total-lutoff)goto fail;
    failure="bank allocation or projection";
    uint32_t *p=calloc(lutoff,4),*art=NULL;
    if(!p)goto fail;
    p[0]=s->width;p[1]=s->height;p[2]=s->map_width;p[3]=s->map_height;p[4]=(uint32_t)map;p[5]=(uint32_t)materials;p[6]=(uint32_t)sources;p[7]=(uint32_t)wall;
    const double left=(0.5-(double)s->width*0.5)/s->focal+s->stereo_shift,step=1.0/s->focal;
    const double basis[8]={s->camera_x,s->camera_y,s->forward_x+s->right_x*left,s->forward_y+s->right_y*left,s->right_x*step,s->right_y*step,0,0};
    /* Conservative finite-domain gate: each visible depth is <=128. Keep
     * the CPU reference for extraordinary inputs and native-filter rows. */
    int gpu_rows=!native_filter&&!cpu_rows;
    for(unsigned k=0;k<6;k++)if(!isfinite(basis[k])||fabs(basis[k])>1e100)gpu_rows=0;
    for(unsigned y=0;y<s->height;y++){
        uint32_t *r=p+8+(size_t)y*10;
        double row=((double)y+0.5)*228.0/s->height-(s->editor_world_only?s->editor_pitch*228.0*0.52:0.0),depth;
        if(!avp_host_flat_row_depth(row,(int)s->draw_distance_mode,&depth))continue;
        int shade=avp_host_fog_shade_delta(avp_gpu_retail_flat_intensity_delta(avp_host_fog_distance(depth,(int)s->fog_distance_mode)),(int)s->disable_fog);
        if(shade< -255||shade>255){free(p);goto fail;}
        if(gpu_rows){avp_gl_direct_double_r792(r,depth);}
        else{
        double wx=s->camera_x+(s->forward_x+s->right_x*left)*depth,wy=s->camera_y+(s->forward_y+s->right_y*left)*depth;
        double dx=s->right_x*step*depth,dy=s->right_y*step*depth;
        if(!isfinite(wx)||!isfinite(wy)||!isfinite(dx)||!isfinite(dy)){free(p);goto fail;}
        if(native_filter){
            /* Enhanced mode intentionally uses single-precision projection and
             * native texture derivatives; the exact Jaguar path retains FP64. */
            const float row32[4]={(float)wx,(float)wy,(float)dx,(float)dy};
            for(unsigned k=0;k<4;k++)memcpy(r+k*2,&row32[k],sizeof(float));
        }else{
            avp_gl_direct_double_r792(r,wx);avp_gl_direct_double_r792(r+2,wy);avp_gl_direct_double_r792(r+4,dx);avp_gl_direct_double_r792(r+6,dy);
        }
        }
        r[8]=(uint32_t)shade;r[9]=row<114?1u:2u;
    }
    for(size_t i=0;i<(size_t)s->map_width*s->map_height;i++)p[map+i]=s->maze[i*8+4]|((uint32_t)s->maze[i*8+5]<<8);
    for(unsigned i=0;i<256;i++){
        unsigned slot=s->flat_image[i];uint32_t *m=p+materials+i*4;m[0]=UINT32_MAX;
        if(slot<AVP_WORLD_SCENE_PANELS&&used[slot]){m[0]=slot;if(s->image[slot].width==s->image[slot].height&&s->flat_rotation[i]<=3)m[1]=s->flat_rotation[i];}
    }
    /* R828: reserve bounded CPU storage for the immutable resident prefix.
     * Allocate only after all projection checks, so failed preparation never
     * invalidates the previously published bank. */
    const size_t need=total-lutoff;
    size_t capacity=need;
    const int inplace=extend&&!reuse&&cache->capacity_r828>=need;
    if(reuse||inplace){art=cache->data;capacity=cache->capacity_r828;}
    else{
        if(resident){
            size_t limit=32u*1024u*1024u;
            if(cache->max_words_r823&&limit>cache->max_words_r823)limit=cache->max_words_r823;
            if(limit>need)capacity=limit;
        }
        art=malloc(capacity*4u);
        if(!art&&capacity>need){capacity=need;art=malloc(need*4u);}
        if(!art){free(p);goto fail;}
    }
    size_t pos=65536;
    if(extend){
        memcpy(p+sources,cache->layout_r823,sizeof(cache->layout_r823));
        pos=cache->words;
        if(!reuse&&!inplace)memcpy(art,cache->data,pos*4u);
    }else if(!reuse)memcpy(art,lut,65536*4);
    for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(used[i]&&!(extend&&cache->ids[i])){
        uint32_t *m=p+sources+i*4;m[0]=(uint32_t)pos;m[1]=src[i].width;m[2]=src[i].height;m[3]=src[i].encoding;
        size_t n=(size_t)m[1]*m[2];if(!reuse)memcpy(art+pos,src[i].words,n*4);pos+=n;
    }
    _Static_assert(sizeof(AvpGLSpanR792)==60,"span wire padding");
    if(spans.count){
        if(native_filter){
            /* Stable dimension-group packing. The native renderer already draws
             * these groups separately; retain original ordering within each. */
            unsigned group[AVP_WORLD_SCENE_IMAGE_SLOTS],first[AVP_WORLD_SCENE_IMAGE_SLOTS],ng=0;
            size_t counts[AVP_WORLD_SCENE_IMAGE_SLOTS]={0},offsets[AVP_WORLD_SCENE_IMAGE_SLOTS];
            for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){
                group[k]=UINT_MAX;if(!used[k])continue;
                unsigned j=0;for(;j<ng;j++)if(src[first[j]].width==src[k].width&&src[first[j]].height==src[k].height)break;
                if(j==ng)first[ng++]=k;
                group[k]=j;
            }
            for(size_t j=0;j<spans.count;j++)counts[group[spans.spans[j].slot]]++;
            size_t start=0;for(unsigned j=0;j<ng;j++){offsets[j]=start;start+=counts[j];}
            for(size_t j=0;j<spans.count;j++){unsigned gidx=group[spans.spans[j].slot];memcpy(p+wall+15*offsets[gidx]++,&spans.spans[j],60);}
        }else memcpy(p+wall,spans.spans,spans.count*60);
    }
    const uint64_t parent_id=extend&&!reuse?cache->id:0;
    if(reuse){cache->hits++;cache->bytes_avoided+=(total-lutoff)*4u;if(extend&&memcmp(ids,cache->ids,sizeof(ids)))cache->retained_views_r823++;}
    else if(cacheable){if(!inplace)free(cache->data);else cache->prefix_copy_avoided_r828+=cache->words*4u;
        cache->data=art;cache->words=need;cache->capacity_r828=capacity;cache->bilinear=bilinear;
        if(extend){for(unsigned i=0;i<AVP_WORLD_SCENE_IMAGE_SLOTS;i++)if(ids[i])cache->ids[i]=ids[i];cache->extended_r823++;}
        else memcpy(cache->ids,ids,sizeof(ids));
        cache->resident_r823=resident;memcpy(cache->layout_r823,p+sources,sizeof(cache->layout_r823));
        cache->builds++;cache->id=avp_gl_bank_id_r799();}
    *out=(AvpGLDirectWireR792){.words=p,.count=total,.scene_words=lutoff,.span_count=spans.count,.world_art=art,.bilinear=bilinear,.native_filter=native_filter,.world_borrowed=cacheable,.bank_id=cacheable?cache->id:0};out->parent_bank_id_r825=parent_id;out->resident_r825=resident;out->gpu_rows=gpu_rows;out->gpu_wall_x=gpu_wall_x;memcpy(out->row_basis,basis,sizeof(basis));memcpy(out->visible_r823,used,sizeof(used));avp_gl_span_commands_dispose_r792(&spans);return 1;
fail:if(cache&&cache->retain_r823){static unsigned logged;if(logged<32u){fprintf(stderr,"[OpenGL world wire detail] %s, slot=%u, words=%zu.\n",failure,failed_slot,total);logged++;}}avp_gl_span_commands_dispose_r792(&spans);return 0;
}
static inline int avp_gl_direct_wire_r792(const AvpWorldScenePacket *s,const AvpVkWallPixelSource src[AVP_WORLD_SCENE_IMAGE_SLOTS],const uint32_t *lut,AvpGLDirectWireR792 *out){
    return avp_gl_direct_wire_impl_r798(s,src,lut,out,NULL,NULL,0);
}
static inline int avp_gl_direct_wire_cached_r798(const AvpWorldScenePacket *s,const AvpVkLayeredFrame *f,AvpGLDirectWireR792 *out,AvpGLDirectBankR798 *cache){
    return f&&avp_gl_direct_wire_impl_r798(s,f->pixels,f->cry_lut,out,f,cache,0);
}
/* R793: original AAF source columns, clipped X runs and GPU Y sampling.
 * Actor depths share the exact per-ray wall ranks. Odd half-ranks sit
 * between walls, even half-ranks tie and fail GL_LESS. Actors never write
 * wall depth: the original shared far-to-near painter order owns layering. */
typedef struct AvpGLActorCommandsR793 {
    const AvpWorldScenePacket *scene;
    uint32_t *cmd,*art;size_t count,capacity,words,art_capacity;
    double heat_temperature_r833,heat_transmission_r833;int heat_cinematic_r833;
} AvpGLActorCommandsR793;
static inline void avp_gl_actor_commands_free_r793(AvpGLActorCommandsR793 *a){if(a){free(a->cmd);free(a->art);memset(a,0,sizeof(*a));}}
static inline int avp_gl_actor_reserve_r793(uint32_t **p,size_t *cap,size_t need){
    if(need>16u*1024u*1024u)return 0;
    if(need<=*cap)return 1;
    size_t n=*cap?*cap:256;while(n<need)n*=2;
    void *q=realloc(*p,n*4);if(!q)return 0;*p=q;*cap=n;return 1;
}
static inline unsigned avp_gl_actor_rank_r793(const AvpWorldScenePacket *s,unsigned x,double forward){
    const AvpWorldRayColumn *col=&s->columns[x];
    if(forward>=col->wall_depth)return 0;
    const AvpWorldRayHit *hits=s->hits+(size_t)x*s->hit_capacity_per_column;
    const float f=(float)forward;unsigned less=0,equal=0;
    for(unsigned i=0;i<col->count;i++){
        float d=(float)(hits[i].distance<0.001?0.001:hits[i].distance);
        less+=d<f;equal|=d==f;
    }
    return 2*(less+1)-(equal?0:1);
}
#define AVP_GL_ACTOR_WORDS_R797 25u
#define AVP_GL_ACTOR_IMAGE_R797 0x80000000u
/* 25 words: last five hold optional R833 FP64 heat coefficients; first 12 preserve the native column layout;
 * source images use the high bit of word 5 and append horizontal projection,
 * source top, authored rectangle dimensions and actual image dimensions.
 * x0,x1,y0,y1, source top, rows, art offset, half-rank,
 * double origin and scale. Native zero CRY is transparent. */
static inline void avp_gl_actor_heat_r833(void *opaque,double temperature,double transmission,int cinematic){
    AvpGLActorCommandsR793 *a=opaque;
    a->heat_temperature_r833=temperature;a->heat_transmission_r833=transmission;a->heat_cinematic_r833=cinematic;
}
static inline void avp_gl_actor_pack_heat_r833(uint32_t *p,const AvpGLActorCommandsR793 *a){
    avp_gl_direct_double_r792(p+20,a->heat_temperature_r833);
    avp_gl_direct_double_r792(p+22,a->heat_transmission_r833);p[24]=(unsigned)a->heat_cinematic_r833;
}
static inline int avp_gl_actor_emit_r793(void *opaque,int x0,int x1,int y0,int y1,int top,unsigned rows,
        const uint8_t *cry,double origin,double scale,double forward){
    AvpGLActorCommandsR793 *a=opaque;const AvpWorldScenePacket *s=a?a->scene:NULL;
    if(!s||!cry||x0<0||x1<=x0||y0<0||y1<=y0||(unsigned)x1>s->width||(unsigned)y1>s->height||
       top< -128||top>127||!rows||rows>255||!isfinite(origin)||!isfinite(scale)||scale<=0||!isfinite(forward)||forward<=0)return 0;
    size_t off=a->words;int copied=0;
    for(int x=x0;x<x1;){
        unsigned rank=avp_gl_actor_rank_r793(s,(unsigned)x,forward);int end=x+1;
        while(end<x1&&avp_gl_actor_rank_r793(s,(unsigned)end,forward)==rank)end++;
        if(rank){
            if(!copied){if(!avp_gl_actor_reserve_r793(&a->art,&a->art_capacity,off+rows))return 0;
                for(unsigned i=0;i<rows;i++){a->art[off+i]=((uint32_t)cry[i*2]<<8)|cry[i*2+1];}
                a->words+=rows;copied=1;}
            if(!avp_gl_actor_reserve_r793(&a->cmd,&a->capacity,(a->count+1)*AVP_GL_ACTOR_WORDS_R797))return 0;
            uint32_t *p=a->cmd+a->count++*AVP_GL_ACTOR_WORDS_R797;
            memset(p,0,AVP_GL_ACTOR_WORDS_R797*4);
            p[0]=x;p[1]=end;p[2]=y0;p[3]=y1;p[4]=(uint32_t)top;p[5]=rows;p[6]=(uint32_t)off;p[7]=rank;
            avp_gl_direct_double_r792(p+8,origin);avp_gl_direct_double_r792(p+10,scale);avp_gl_actor_pack_heat_r833(p,a);
        }
        x=end;
    }
    return 1;
}
/* Pack each visible image once, independent of camera projection. Source
 * CRY16 and straight RGBA share the same persistent actor texture bank. */
static inline int avp_gl_actor_image_r797(void *opaque,int x0,int x1,int y0,int y1,
    const AvpGpuRgbImage *im,int left,int right,int top,int bottom,
    double cx,double oy,double sx,double sy,double forward,int mirror,int bilinear){
    AvpGLActorCommandsR793 *a=opaque;const AvpWorldScenePacket *s=a?a->scene:NULL;
    if(!s||!im||!im->rgb||im->width<=0||im->height<=0||im->width>4096||im->height>4096||
       x0<0||x1<=x0||y0<0||y1<=y0||(unsigned)x1>s->width||(unsigned)y1>s->height||
       left< -128||right>127||right<=left||top< -128||bottom>127||bottom<=top||
       !isfinite(cx)||!isfinite(oy)||!isfinite(sx)||!isfinite(sy)||sx<=0||sy<=0||!isfinite(forward)||forward<=0)return 0;
    const size_t n=(size_t)im->width*im->height,off=a->words;int copied=0;
    const unsigned flags=AVP_GL_ACTOR_IMAGE_R797|(bilinear?1u:0u)|(im->alpha?2u:0u)|(im->cry16?4u:0u)|(mirror?8u:0u);
    for(int x=x0;x<x1;){
        unsigned rank=avp_gl_actor_rank_r793(s,(unsigned)x,forward);int end=x+1;
        while(end<x1&&avp_gl_actor_rank_r793(s,(unsigned)end,forward)==rank)end++;
        if(rank){
            if(!copied){
                if(n>16u*1024u*1024u-off||!avp_gl_actor_reserve_r793(&a->art,&a->art_capacity,off+n))return 0;
                for(size_t i=0;i<n;i++)a->art[off+i]=((uint32_t)(im->alpha?im->alpha[i]:255u)<<24)|
                    (im->cry16?(uint32_t)im->cry16[i]:((uint32_t)im->rgb[i*3]<<16)|((uint32_t)im->rgb[i*3+1]<<8)|im->rgb[i*3+2]);
                a->words+=n;copied=1;
            }
            if(!avp_gl_actor_reserve_r793(&a->cmd,&a->capacity,(a->count+1)*AVP_GL_ACTOR_WORDS_R797))return 0;
            uint32_t *p=a->cmd+a->count++*AVP_GL_ACTOR_WORDS_R797;
            p[0]=x;p[1]=end;p[2]=y0;p[3]=y1;p[4]=(uint32_t)left;p[5]=flags;p[6]=(uint32_t)off;p[7]=rank;
            avp_gl_direct_double_r792(p+8,oy);avp_gl_direct_double_r792(p+10,sy);
            avp_gl_direct_double_r792(p+12,cx);avp_gl_direct_double_r792(p+14,sx);
            p[16]=(uint32_t)top;p[17]=(unsigned)(right-left)|((unsigned)(bottom-top)<<16);p[18]=(unsigned)im->width;p[19]=(unsigned)im->height;avp_gl_actor_pack_heat_r833(p,a);
        }
        x=end;
    }
    return 1;
}
static inline int avp_gl_direct_attach_actors_r793(AvpGLDirectWireR792 *w,AvpGLActorCommandsR793 *a){
    if(!w||!w->words||!a||w->sprite_start||w->sprite_count||w->fp_start||w->fp_count||w->actor_art||w->actor_words||w->scene_words>w->count)return 0;
    if(!a->count)return 1;
    if(a->count>INT_MAX/6||a->count>SIZE_MAX/AVP_GL_ACTOR_WORDS_R797||a->words>INT_MAX||!a->art||!a->cmd)return 0;
    size_t cmd=a->count*AVP_GL_ACTOR_WORDS_R797;
    if(!a->words||a->words>16u*1024u*1024u||cmd>32u*1024u*1024u||w->count>32u*1024u*1024u-cmd)return 0;
    /* Transfer the source bank only after the scene allocation succeeds.
     * Capture remains owned by the caller on failure; no second art copy. */
    uint32_t *p=realloc(w->words,(w->scene_words+cmd)*4);if(!p)return 0;w->words=p;
    size_t base=w->scene_words;
    memcpy(p+base,a->cmd,cmd*4);
    w->actor_art=a->art;w->actor_words=a->words;
    w->sprite_start=base;w->sprite_count=a->count;w->scene_words+=cmd;w->count+=cmd;
    a->art=NULL;a->art_capacity=a->words=a->count=0;return 1;
}
/* Native OP object list, up to USE1/USE2/OVER. Packed source indices and
 * palette, no output pixels. Exact inverse point mapping from the authored
 * 320x228 coordinates; widescreen can extend past the authored left/right. */
#define AVP_GL_FP_COMMAND_WORDS_R794 12u
typedef struct AvpGLFpCommandsR794 {
    unsigned width,height,cw,left;int bilinear;uint32_t cmd[3u*AVP_GL_FP_COMMAND_WORDS_R794];
    uint32_t *art;size_t words,capacity,count;
} AvpGLFpCommandsR794;
static inline void avp_gl_fp_free_r794(AvpGLFpCommandsR794 *a){if(a){free(a->art);memset(a,0,sizeof(*a));}}
static inline int avp_gl_fp_emit_r794(void *opaque,const uint8_t *pix,size_t n,int sw,int sh,
    const uint8_t pal[208][3],unsigned colors,int nx,int ny,int four){
    AvpGLFpCommandsR794 *a=opaque;
    if(!a||!pix||!pal||a->bilinear<0||a->bilinear>2||!a->width||!a->height||a->width>8192||a->height>8192||!a->cw||a->cw>a->width||a->left>a->width-a->cw||
       sw<=0||sh<=0||sw>320||sh>240||nx< -8192||nx>8192||ny< -8192||ny>8192||
       (four!=0&&four!=1)||colors!=(four?16u:208u)||a->count>=3)return 0;
    size_t stride=four?((size_t)sw+1u)/2u:(size_t)sw,bytes=stride*(size_t)sh;
    if(n<bytes)return 0;
    unsigned x0=avp_fp_wide_clip_edge((int64_t)a->left+avp_fp_wide_ceil_div((int64_t)nx*a->cw,320),a->width);
    unsigned x1=avp_fp_wide_clip_edge((int64_t)a->left+avp_fp_wide_ceil_div((int64_t)(nx+sw)*a->cw,320),a->width);
    unsigned y0=avp_fp_wide_clip_edge(avp_fp_wide_ceil_div((int64_t)ny*a->height,228),a->height);
    unsigned y1=avp_fp_wide_clip_edge(avp_fp_wide_ceil_div((int64_t)(ny+sh)*a->height,228),a->height);
    if(a->bilinear==2){
        /* Native OPs are clipped before interpolation. Include a conservative
         * one-native-texel halo around their visible union. */
        if(a->cw!=a->width||a->left)return 0;
        int l=nx<0?0:nx,t=ny<0?0:ny,r=nx+sw>320?320:nx+sw,b=ny+sh>228?228:ny+sh;
        if(l>=r||t>=b)return 1;
        x0=avp_fp_wide_clip_edge((int64_t)floor((double)(l-1)*a->width/320.0),a->width);
        x1=avp_fp_wide_clip_edge((int64_t)ceil((double)(r+1)*a->width/320.0),a->width);
        y0=avp_fp_wide_clip_edge((int64_t)floor((double)(t-1)*a->height/228.0),a->height);
        y1=avp_fp_wide_clip_edge((int64_t)ceil((double)(b+1)*a->height/228.0),a->height);
    }else if(a->bilinear==1){
        if(a->cw!=avp_host_wide_center_width(a->height)||a->left!=(a->width-a->cw)/2u)return 0;
        double left=((double)a->width-(double)a->cw)*0.5;
        x0=avp_fp_wide_clip_edge((int64_t)floor(left+(double)nx*a->cw/320.0),a->width);
        x1=avp_fp_wide_clip_edge((int64_t)ceil(left+(double)(nx+sw)*a->cw/320.0),a->width);
        y0=avp_fp_wide_clip_edge((int64_t)floor((double)ny*a->height/228.0),a->height);
        y1=avp_fp_wide_clip_edge((int64_t)ceil((double)(ny+sh)*a->height/228.0),a->height);
    }
    if(x1<=x0||y1<=y0)return 1;
    size_t off=a->words,packed=(bytes+3u)/4u;
    if(!avp_gl_actor_reserve_r793(&a->art,&a->capacity,off+packed+colors))return 0;
    memset(a->art+off,0,packed*4u);
    for(size_t i=0;i<bytes;i++)a->art[off+i/4u]|=(uint32_t)pix[i]<<((i&3u)*8u);
    for(unsigned i=0;i<colors;i++)a->art[off+packed+i]=((uint32_t)pal[i][0]<<16)|((uint32_t)pal[i][1]<<8)|pal[i][2];
    uint32_t *p=a->cmd+a->count++*AVP_GL_FP_COMMAND_WORDS_R794;
    p[0]=x0;p[1]=x1;p[2]=y0;p[3]=y1;p[4]=(uint32_t)nx;p[5]=(uint32_t)ny;p[6]=sw;p[7]=sh;
    p[8]=(uint32_t)off;p[9]=(uint32_t)(off+packed);p[10]=(a->cw<<16)|a->left;p[11]=(uint32_t)four|(a->bilinear==2?4u:a->bilinear==1?2u:0u);
    a->words+=packed+colors;return 1;
}
/* R822: source RGBA, not rasterized destination pixels. p[9] packs source
 * dimensions; flags 8=RGBA and 2=bilinear. Preserve authored OP bounds. */
static inline int avp_gl_fp_image_r822(void *opaque,const AvpGpuRgbImage *im,int sw,int sh,int nx,int ny){
    AvpGLFpCommandsR794 *a=opaque;
    if(!a||!im||!im->rgb||!im->alpha||im->cry16||im->width<=0||im->height<=0||im->width>4096||im->height>4096||
       !a->width||!a->height||a->width>8192||a->height>8192||a->cw!=avp_host_wide_center_width(a->height)||a->cw>a->width||
       a->left!=(a->width-a->cw)/2u||a->bilinear<0||a->bilinear>1||sw<=0||sw>320||sh<=0||sh>240||
       nx< -8192||nx>8192||ny< -8192||ny>8192||a->count>=3)return 0;
    double left=((double)a->width-a->cw)*0.5,sx=(double)a->cw/320.0,sy=(double)a->height/228.0;
    unsigned x0=avp_fp_wide_clip_edge((int64_t)floor(left+nx*sx),a->width),x1=avp_fp_wide_clip_edge((int64_t)ceil(left+(nx+sw)*sx),a->width);
    unsigned y0=avp_fp_wide_clip_edge((int64_t)floor(ny*sy),a->height),y1=avp_fp_wide_clip_edge((int64_t)ceil((ny+sh)*sy),a->height);
    if(x1<=x0||y1<=y0)return 1;
    size_t off=a->words,n=(size_t)im->width*im->height;
    if(off>16u*1024u*1024u||n>16u*1024u*1024u-off||!avp_gl_actor_reserve_r793(&a->art,&a->capacity,off+n))return 0;
    for(size_t i=0;i<n;i++)a->art[off+i]=((uint32_t)im->alpha[i]<<24)|((uint32_t)im->rgb[i*3]<<16)|((uint32_t)im->rgb[i*3+1]<<8)|im->rgb[i*3+2];
    uint32_t *p=a->cmd+a->count++*12u;
    p[0]=x0;p[1]=x1;p[2]=y0;p[3]=y1;p[4]=(uint32_t)nx;p[5]=(uint32_t)ny;p[6]=sw;p[7]=sh;
    p[8]=(uint32_t)off;p[9]=(unsigned)im->width|((unsigned)im->height<<16);p[10]=(a->cw<<16)|a->left;p[11]=8u|(a->bilinear?2u:0u);
    a->words+=n;return 1;
}
static inline int avp_gl_direct_attach_fp_r794(AvpGLDirectWireR792 *w,AvpGLFpCommandsR794 *a){
    if(!w||!w->words||!a||w->fp_start||w->fp_count||w->fp_art||w->fp_words||w->scene_words>w->count)return 0;
    if(!a->count)return 1;
    if(a->count>3||!a->art||!a->words)return 0;
    size_t cmd=a->count*AVP_GL_FP_COMMAND_WORDS_R794;
    if(a->words>16u*1024u*1024u||cmd>32u*1024u*1024u||w->count>32u*1024u*1024u-cmd)return 0;
    uint32_t *p=realloc(w->words,(w->scene_words+cmd)*4u);if(!p)return 0;w->words=p;
    size_t base=w->scene_words;
    memcpy(p+base,a->cmd,cmd*4u);
    w->fp_art=a->art;w->fp_words=a->words;
    w->fp_start=base;w->fp_count=a->count;w->scene_words+=cmd;w->count+=cmd;
    a->art=NULL;a->capacity=a->words=a->count=0;return 1;
}
/* Same source texture shading/rounding as R785; no normalized interpolation
 * of CRY values. Vertex shader emits rectangles from each span, fragment
 * shader projects/samples only the covered pixels. */
/* Opaque CRY layers retain intensity in their unused alpha channel. The
 * native filter still interpolates before shading; exact paths retain LUT. */
#define AVP_GL_NATIVE_FOG_R842 \
 "vec3 native_fog_r842(vec4 q,int layer,int shade){if((layer&65536)!=0){float y=q.a*255.0;return y>0.0?clamp(q.rgb*(clamp(y+float(shade),0.0,255.0)/y),0.0,1.0):q.rgb;}return q.rgb*float(255+min(shade,0))/255.0;}"
#define AVP_GL_NATIVE_SAMPLE_R808 \
 AVP_GL_NATIVE_FOG_R842 \
 "void native_sample(int layer,vec2 uv,vec2 gx,vec2 gy,int shade){vec4 q=textureGrad(native_tex,vec3(uv,float(layer&65535)),gx,gy);if((layer&65536)==0&&q.a<0.5)discard;color=vec4(native_fog_r842(q,layer,shade),1);}"
#define AVP_GL_NATIVE_FLAT_BODY_R808 \
 "vec2 gx=vec2(uintBitsToFloat(W(r+4)),uintBitsToFloat(W(r+6))),pos=vec2(uintBitsToFloat(W(r)),uintBitsToFloat(W(r+2)))+float(x)*gx;" \
 "if(any(lessThan(pos,vec2(0)))||any(greaterThanEqual(pos,vec2(W(2),W(3)))))discard;ivec2 cell=ivec2(pos);uint id=(W(int(W(4))+cell.y*int(W(2))+cell.x)>>((type-1u)*8u))&255u;int mat=int(W(5))+int(id)*4;uint slot=W(mat);if(slot==0xffffffffu)discard;int layer=native_layers[int(slot)];if(layer<0)discard;" \
 "vec2 uv=pos-vec2(cell),gy=vec2(0);int rr=(y+1<int(W(1))&&W(r+19)==type)?r+10:((y>0&&W(r-1)==type)?r-10:r);if(rr!=r){gy=vec2(uintBitsToFloat(W(rr)),uintBitsToFloat(W(rr+2)))+float(x)*vec2(uintBitsToFloat(W(rr+4)),uintBitsToFloat(W(rr+6)))-pos;if(rr<r)gy=-gy;}uint rot=W(mat+1);" \
 "if(rot==1u){uv=vec2(uv.y,1-uv.x);gx=vec2(gx.y,-gx.x);gy=vec2(gy.y,-gy.x);}else if(rot==2u){uv=1-uv;gx=-gx;gy=-gy;}else if(rot==3u){uv=vec2(1-uv.y,uv.x);gx=vec2(-gx.y,gx.x);gy=vec2(-gy.y,gy.x);}native_sample(layer,uv,gx,gy,int(W(r+8)));return;"
/* R816: exact wall spans carry invariant sampling and shape words as
 * flat vertex outputs. exact_draw==0 retains the fragment-fetch reference. */
/* R817: exact flat rows are instanced strips with double-precision
 * row projection and map metadata hoisted to flat vertex outputs.
 * Keep exact_draw==0 as the full-screen reference. */
#define AVP_GL_ROW_PROJECT_R818 \
 "uniform int gpu_rows;uniform dvec4 row_basis[2];" \
 "dvec4 project_row(int r){if(gpu_rows==0)return dvec4(D(r),D(r+2),D(r+4),D(r+6));double depth=D(r);precise dvec2 off=row_basis[0].zw*depth;precise dvec2 start=row_basis[0].xy+off;precise dvec2 step=row_basis[1].xy*depth;return dvec4(start,step);}"
/* R819: exact bilinear wall X sampling, once per vertex instead of CPU.
 * The previous packed pair/weight is still accepted by the reference draw. */
#define AVP_GL_WALL_X_R819 \
 "uniform int gpu_wall_x;uvec2 wall_x(int b,int m){if(gpu_wall_x==0)return uvec2(W(b+8),W(b+9));int n=int(W(m+1));double u=D(b+8);precise double scaled=u*double(n);precise double f=scaled-0.5lf;double base=floor(f);int i=int(base);uint a=uint(clamp(i,0,n-1)),z=uint(clamp(i+1,0,n-1));precise double frac=f-base;precise double wt=frac*1024.0lf;precise double rounded=wt+0.5lf;return uvec2(a|(z<<16u),min(1024u,uint(rounded)));}"
static const char *avp_gl_direct_vs_r792=
 "#version 400 core\n"
 "uniform usamplerBuffer tape; uniform int pass,actor_base,fp_base,native_mode,exact_draw;uniform int native_layers[92]; flat out int b; flat out uvec4 wall_sample; flat out ivec4 wall_shape; flat out dvec4 exact_row; flat out ivec2 exact_info; flat out ivec4 exact_map; uint W(int i){return texelFetch(tape,i).r;} double D(int i){return packDouble2x32(uvec2(W(i),W(i+1)));}"
 AVP_GL_ROW_PROJECT_R818
 AVP_GL_WALL_X_R819
 "void main(){if(pass==0&&exact_draw!=0&&native_mode==0){int h=int(W(1)),bottom=gl_InstanceID,r=8+(h-1-bottom)*10;exact_info=ivec2(int(W(r+9)),int(W(r+8)));if(exact_info.x==0){gl_Position=vec4(2,2,2,1);return;}exact_row=project_row(r);exact_map=ivec4(int(W(2)),int(W(3)),int(W(4)),int(W(5)));gl_Position=vec4((gl_VertexID&1)==0?-1.0:1.0,2.0*float(bottom+(gl_VertexID>>1))/float(h)-1.0,exact_draw==2?1:0,1);b=0;return;}"
 "if(pass==0||pass==4||pass==5){vec2 p=vec2((gl_VertexID==1)?3:-1,(gl_VertexID==2)?3:-1);gl_Position=vec4(p,(pass==0&&exact_draw==2)?1:0,1);b=0;return;}"
 "if(pass==2){b=actor_base+gl_VertexID/6*25;int k=gl_VertexID%6;int dx=(k==1||k==2||k==4)?1:0,dy=(k==2||k==4||k==5)?1:0;gl_Position=vec4(2.0*float(W(b+dx))/float(W(0))-1.0,1.0-2.0*float(W(b+2+dy))/float(W(1)),2.0*float(W(b+7))/128.0-1.0,1);return;}"
 "if(pass==3){b=fp_base+gl_VertexID/6*12;int k=gl_VertexID%6;int dx=(k==1||k==2||k==4)?1:0,dy=(k==2||k==4||k==5)?1:0;gl_Position=vec4(2.0*float(W(b+dx))/float(W(0))-1.0,1.0-2.0*float(W(b+2+dy))/float(W(1)),0,1);return;}"
 "b=int(W(7))+(exact_draw!=0?gl_InstanceID:gl_VertexID/6)*15;int k=gl_VertexID%6;int dx=exact_draw!=0?(k&1):((k==1||k==2||k==4)?1:0),dy=exact_draw!=0?(k>>1):((k==2||k==4||k==5)?1:0);"
 "if(exact_draw!=0&&native_mode==0){uint mat=W(6)+W(b+1)*4u;wall_sample=uvec4(mat,W(b+7),wall_x(b,int(mat)));wall_shape=ivec4(int(W(b+2)),int(W(b+4)),int(W(b+5)),int(W(b+6)));}"
 "if(native_mode!=0&&native_layers[int(W(b+1))]<0){gl_Position=vec4(2,2,2,1);return;}float rank=float(W(b+10));if(native_mode!=0)rank-=0.25-float(W(b+13))/256.0;"
 "gl_Position=vec4(2.0*float(W(b)+uint(dx))/float(W(0))-1.0,1.0-2.0*float(W(b+2+dy))/float(W(1)),2.0*rank/64.0-1.0,1);}";
static const char *avp_gl_direct_fs_r792=
 "#version 400 core\n"
 "uniform usamplerBuffer tape,artbank,actorart,fpart;uniform sampler2D fpback;uniform int pass,bilinear,fp_base,fp_count,native_mode,source_slot,exact_draw;uniform int native_layers[92];uniform sampler2DArray native_tex;flat in int b;flat in uvec4 wall_sample;flat in ivec4 wall_shape;flat in dvec4 exact_row;flat in ivec2 exact_info;flat in ivec4 exact_map;layout(location=0) out vec4 color;layout(location=1) out uvec2 vision_meta_r832;uint W(int i){return texelFetch(tape,i).r;}uint A(int i){return texelFetch(artbank,i).r;}uint B(int i){return texelFetch(actorart,i).r;}uint F(int i){return texelFetch(fpart,i).r;}"
 "double D(int i){return packDouble2x32(uvec2(W(i),W(i+1)));}"
 AVP_GL_ROW_PROJECT_R818
 AVP_GL_WALL_X_R819
 "int coord(int x,int n,bool wrap){return wrap?(x<0?x+n:(x>=n?x-n:x)):clamp(x,0,n-1);}"
 "uvec3 shade_raw(uint raw,int enc,int s){uint c=raw;if(enc==1)c=A(int(raw&65280u)+clamp(int(raw&255u)+s,0,255));"
 "uvec3 q=uvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);if(enc==2&&s<0&&bilinear!=0)q=q*uint(255+s)/255u;return q;}"
 "uvec3 sample_at(int m,int x,int y,int s){uint raw=A(int(W(m))+y*int(W(m+1))+x);int enc=int(W(m+3));if(((raw>>(enc==1?16u:24u))&255u)==0u)discard;return shade_raw(raw,enc,s);}"
 "void axis(double u,int n,bool wrap,out ivec2 pair,out uint weight){double f=u*double(n)-0.5lf,base=floor(f);int i=int(base);pair=ivec2(coord(i,n,wrap),coord(i+1,n,wrap));weight=min(1024u,uint((f-base)*1024.0lf+0.5lf));}"
 /* A direct multiply may differ from the CPU's repeated rounded sums.
  * At a possible cell or weight boundary, replay the affected row axis.
  * A deliberately conservative error bound covers both paths at these
  * dimensions (<=8192). No CPU per-pixel correction map is uploaded. */
 "double err(double start,double step,int x){return (abs(start)+abs(step)*double(x)+1.0lf)*double(x+8)*1.0e-15lf;}"
 "bool boundary(double v,double e){return abs(v-round(v))<=e;}"
 AVP_GL_REPLAY_GLSL_R800
 "bool weight_tie(double uv,int n,double e){return boundary((uv*double(n)-0.5lf)*1024.0lf+0.5lf,(e+1.0e-14lf)*double(n)*1024.0lf);}"
 "uint fp_index_at(int base,int x,int y,int sw,int sh,bool four){if(x<0||y<0||x>=sw||y>=sh)return 0u;int stride=four?(sw+1)/2:sw;int off=y*stride+(four?x/2:x);uint pi=(F(int(W(base+8))+off/4)>>((uint(off)&3u)*8u))&255u;if(four)pi=(pi>>((x&1)==0?4u:0u))&15u;return pi<(four?16u:208u)?pi:0u;}"
 "uvec3 fp_color_at(int base,uint pi){uint c=F(int(W(base+9)+pi));return uvec3((c>>16u)&255u,(c>>8u)&255u,c&255u);}"
 "uint fp_index(int x,int y,int sw,int sh,bool four){return fp_index_at(b,x,y,sw,sh,four);}"
 "uvec3 fp_color(uint pi){return fp_color_at(b,pi);}"
 "uvec4 fp_native(int x,int y){if(x<0||y<0||x>=320||y>=228)return uvec4(0);for(int i=fp_count-1;i>=0;i--){int p=fp_base+i*12;uint pi=fp_index_at(p,x-int(W(p+4)),y-int(W(p+5)),int(W(p+6)),int(W(p+7)),(W(p+11)&1u)!=0u);if(pi!=0u)return uvec4(fp_color_at(p,pi),255u);}return uvec4(0);}"
 "uvec4 fp_rgba_fetch(int x,int y,int tw,int th){uint q=F(int(W(b+8))+clamp(y,0,th-1)*tw+clamp(x,0,tw-1));return uvec4((q>>16u)&255u,(q>>8u)&255u,q&255u,q>>24u);}"
 "void fp_rgba(int x,int y,int cw,int sw,int sh){int tw=int(W(b+9)&65535u),th=int(W(b+9)>>16u);double lf=(double(W(0))-double(cw))*0.5lf;precise double u=((double(x)+0.5lf-lf)/(double(cw)/320.0lf)-double(int(W(b+4))))/double(sw),v=((double(y)+0.5lf)/(double(W(1))/228.0lf)-double(int(W(b+5))))/double(sh);uvec3 src;uint a;"
 "if((W(b+11)&2u)==0u){uvec4 q=fp_rgba_fetch(int(floor(u*double(tw))),int(floor(v*double(th))),tw,th);src=q.rgb;a=q.a;}else{precise double fx=u*double(tw)-0.5lf,fy=v*double(th)-0.5lf;int ix=int(floor(fx)),iy=int(floor(fy));double ax=fx-double(ix),ay=fy-double(iy);precise double aa=0.0lf;precise dvec3 cc=dvec3(0.0lf);for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){uvec4 q=fp_rgba_fetch(ix+dx,iy+dy,tw,th);precise double wa=(dx!=0?ax:1.0lf-ax)*(dy!=0?ay:1.0lf-ay)*double(q.a);aa+=wa;cc+=wa*dvec3(q.rgb);}if(aa<0.0001lf)discard;a=uint(aa+0.5lf);src=uvec3(cc/aa+0.5lf);}"
 "if(a==0u)discard;if(a==255u){color=vec4(vec3(src)/255.0,1);return;}uvec3 bg=uvec3(texelFetch(fpback,ivec2(x,int(gl_FragCoord.y)),0).rgb*255.0+0.5);color=vec4(vec3((src*a+bg*(255u-a)+127u)/255u)/255.0,1);}"
 "void actor_heat_r833(uvec3 c,uint alpha){if(alpha<128u)return;double t=D(b+20);if(t<=0.0lf)return;precise double l=(0.299lf*double(c.r)+0.587lf*double(c.g)+0.114lf*double(c.b))/255.0lf;double base=W(b+24)!=0u?5.0lf:18.0lf;precise double tex=W(b+24)!=0u?0.34lf+0.66lf*sqrt(l):0.80lf+0.20lf*l;precise double signal=base+(t*tex-base)*D(b+22);uint heat=uint(clamp(signal,1.0lf,254.0lf)+0.5lf)+1u;vision_meta_r832.x=3u|(heat<<8u);}"
 "uvec4 actor_fetch(int x,int y,int tw,int th,uint flags){uint p=B(int(W(b+6))+clamp(y,0,th-1)*tw+clamp(x,0,tw-1));uint c=(flags&4u)!=0u?A(int(p&65535u)):p;return uvec4((c>>16u)&255u,(c>>8u)&255u,c&255u,p>>24u);}"
 "void actor_image(int x,int y){uint flags=W(b+5);int tw=int(W(b+18)),th=int(W(b+19));precise double u=((double(x)+0.5lf-D(b+12))/D(b+14)-double(int(W(b+4))))/double(W(b+17)&65535u);precise double v=((double(y)+0.5lf-D(b+8))/D(b+10)-double(int(W(b+16))))/double(W(b+17)>>16u);if((flags&8u)!=0u)u=1.0lf-u;uvec3 src;uint alpha;"
 "if((flags&1u)==0u){uvec4 q=actor_fetch(int(floor(u*double(tw))),int(floor(v*double(th))),tw,th,flags);src=q.rgb;alpha=q.a;}else{precise double fx=u*double(tw)-0.5lf,fy=v*double(th)-0.5lf;int ix=int(floor(fx)),iy=int(floor(fy));double ax=fx-double(ix),ay=fy-double(iy);"
 "if((flags&2u)==0u){uint wx=min(1024u,uint(ax*1024.0lf+0.5lf)),wy=min(1024u,uint(ay*1024.0lf+0.5lf));uvec3 t=actor_fetch(ix,iy,tw,th,flags).rgb*(1024u-wx)+actor_fetch(ix+1,iy,tw,th,flags).rgb*wx;uvec3 z=actor_fetch(ix,iy+1,tw,th,flags).rgb*(1024u-wx)+actor_fetch(ix+1,iy+1,tw,th,flags).rgb*wx;src=(t*(1024u-wy)+z*wy+uvec3(524288u))>>20u;alpha=255u;}else{precise double aa=0.0lf;precise dvec3 cc=dvec3(0.0lf);for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){uvec4 q=actor_fetch(ix+dx,iy+dy,tw,th,flags);precise double wa=(dx!=0?ax:1.0lf-ax)*(dy!=0?ay:1.0lf-ay)*double(q.a);aa+=wa;cc+=wa*dvec3(q.rgb);}if(aa<0.0001lf)discard;alpha=uint(aa+0.5lf);src=uvec3(cc/aa+0.5lf);}}"
 "if(alpha==0u)discard;actor_heat_r833(src,alpha);if(alpha==255u){color=vec4(vec3(src)/255.0,1);return;}uvec3 bg=uvec3(texelFetch(fpback,ivec2(x,int(gl_FragCoord.y)),0).rgb*255.0+0.5);color=vec4(vec3((src*alpha+bg*(255u-alpha)+127u)/255u)/255.0,1);}"
 AVP_GL_NATIVE_SAMPLE_R808
 "void main(){int x=int(gl_FragCoord.x),y=int(W(1))-1-int(gl_FragCoord.y);int m,s;ivec2 X,Y;uint wx,wy;vision_meta_r832=uvec2((pass==2||pass==3||pass==4)?1u:0u,pass==1?W(b+14):0x7f7fffffu);"
 "if(pass==5){m=int(W(6))+source_slot*4;int enc=int(W(m+3));uint raw=A(int(W(m))+int(gl_FragCoord.y)*int(W(m+1))+x);uint c=enc==1?A(int(raw&65535u)):raw;uint a=(raw>>(enc==1?16u:24u))&255u;color=vec4(vec3(uvec3((c>>16u)&255u,(c>>8u)&255u,c&255u))/255.0,float(enc==1&&a==255u?(raw&255u):a)/255.0);return;}"
 "if(pass==2){if((W(b+5)&0x80000000u)!=0u){actor_image(x,y);return;}int row=int(floor((double(y)+0.5lf-D(b+8))/D(b+10)))-int(W(b+4));if(row<0||row>=int(W(b+5)))discard;uint raw=B(int(W(b+6))+row);if(raw==0u)discard;uvec3 c=shade_raw(raw,1,0);actor_heat_r833(c,255u);color=vec4(vec3(c)/255.0,1);return;}"
 "if(pass==4){precise double tx=(double(x)+0.5lf)*320.0lf/double(W(0))-0.5lf,ty=(double(y)+0.5lf)*228.0lf/double(W(1))-0.5lf;int sx=int(floor(tx)),sy=int(floor(ty));double fx=tx-double(sx),fy=ty-double(sy);precise double ac=0.0lf;precise dvec3 cc=dvec3(0.0lf);"
 "for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){uvec4 q=fp_native(sx+dx,sy+dy);if(q.a==0u)continue;precise double wt=(dx!=0?fx:1.0lf-fx)*(dy!=0?fy:1.0lf-fy);ac+=wt;cc+=wt*dvec3(q.rgb);}if(ac<=0.0lf)discard;uint alpha=uint(ac*255.0lf+0.5lf);if(alpha==0u)discard;uvec3 src=uvec3(cc/ac+0.5lf);if(alpha==255u){color=vec4(vec3(src)/255.0,1);return;}uvec3 bg=uvec3(texelFetch(fpback,ivec2(x,int(gl_FragCoord.y)),0).rgb*255.0+0.5);color=vec4(vec3((src*alpha+bg*(255u-alpha)+127u)/255u)/255.0,1);return;}"
 "if(pass==3){int cw=int(W(b+10)>>16u),left=int(W(b+10)&65535u);int sw=int(W(b+6)),sh=int(W(b+7));bool four=(W(b+11)&1u)!=0u;if((W(b+11)&8u)!=0u){fp_rgba(x,y,cw,sw,sh);return;}"
 "if((W(b+11)&2u)!=0u){double lf=(double(W(0))-double(cw))*0.5lf;precise double tx=(double(x)+0.5lf-lf)*320.0lf/double(cw)-double(int(W(b+4)))-0.5lf;precise double ty=(double(y)+0.5lf)*228.0lf/double(W(1))-double(int(W(b+5)))-0.5lf;int sx=int(floor(tx)),sy=int(floor(ty));double fx=tx-double(sx),fy=ty-double(sy);precise double ac=0.0lf;precise dvec3 cc=dvec3(0.0lf);"
 "for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){uint pi=fp_index(sx+dx,sy+dy,sw,sh,four);if(pi==0u)continue;precise double wt=(dx!=0?fx:1.0lf-fx)*(dy!=0?fy:1.0lf-fy);ac+=wt;cc+=wt*dvec3(fp_color(pi));}if(ac<=0.0lf)discard;uint alpha=uint(ac*255.0lf+0.5lf);uvec3 src=uvec3(cc/ac+0.5lf);if(alpha==0u)discard;if(alpha==255u){color=vec4(vec3(src)/255.0,1);return;}uvec3 bg=uvec3(texelFetch(fpback,ivec2(x,int(gl_FragCoord.y)),0).rgb*255.0+0.5);uvec3 c=(src*alpha+bg*(255u-alpha)+127u)/255u;color=vec4(vec3(c)/255.0,1);return;}"
 "int xn=(x-left)*320;int sx=(xn>=0?xn/cw:(xn-cw+1)/cw)-int(W(b+4)),sy=y*228/int(W(1))-int(W(b+5));uint pi=fp_index(sx,sy,sw,sh,four);if(pi==0u)discard;color=vec4(vec3(fp_color(pi))/255.0,1);return;}"
 "if(pass==0){int r=8+y*10;bool rowstrip=exact_draw!=0&&native_mode==0;uint type=rowstrip?uint(exact_info.x):W(r+9);if(type==0u)discard;"
 "if(native_mode!=0){" AVP_GL_NATIVE_FLAT_BODY_R808 "}"
 "dvec4 pr=rowstrip?exact_row:project_row(r);ivec4 mi=rowstrip?exact_map:ivec4(int(W(2)),int(W(3)),int(W(4)),int(W(5)));double sx=pr.x,sy=pr.y,dx=pr.z,dy=pr.w,ex=err(sx,dx,x),ey=err(sy,dy,x);"
 "precise double px=sx+double(x)*dx,py=sy+double(x)*dy;bool rx=dx!=0.0lf&&boundary(px,ex),ry=dy!=0.0lf&&boundary(py,ey);"
 "if(rx)px=replay(sx,dx,x);if(ry)py=replay(sy,dy,x);"
 "if(!(px>=0.0lf&&py>=0.0lf&&px<double(mi.x)&&py<double(mi.y)))discard;"
 "ivec2 cell=ivec2(int(px),int(py));uint id=(W(mi.z+cell.y*mi.x+cell.x)>>((type-1u)*8u))&255u;"
 "int mat=mi.w+int(id)*4;uint slot=W(mat);if(slot==0xffffffffu)discard;m=int(W(6))+int(slot)*4;s=rowstrip?exact_info.y:int(W(r+8));"
 "double u=px-double(cell.x),v=py-double(cell.y),a=u;uint rot=W(mat+1);int tw=int(W(m+1)),th=int(W(m+2));"
 "if(bilinear==0){if(!rx&&dx!=0.0lf&&boundary(u*double(tw),ex*double(tw)))u=replay(sx,dx,x)-double(cell.x);"
 "if(!ry&&dy!=0.0lf&&boundary(v*double(th),ey*double(th)))v=replay(sy,dy,x)-double(cell.y);"
 "ivec2 t=ivec2(int(u*double(tw)),int(v*double(th)));if(rot==1u)t=ivec2(t.y,th-1-t.x);else if(rot==2u)t=ivec2(tw-1-t.x,th-1-t.y);else if(rot==3u)t=ivec2(tw-1-t.y,t.x);"
 "if(any(lessThan(t,ivec2(0)))||any(greaterThanEqual(t,ivec2(tw,th))))discard; color=vec4(vec3(sample_at(m,t.x,t.y,s))/255.0,1);return;}"
 "bool flipx=rot==1u||rot==2u,flipy=rot==2u||rot==3u;bool swapxy=(rot&1u)!=0u;"
 "double ux=flipx?1.0lf-u:u,vy=flipy?1.0lf-v:v;"
 "if(!rx&&dx!=0.0lf&&weight_tie(ux,swapxy?th:tw,ex))u=replay(sx,dx,x)-double(cell.x);"
 "if(!ry&&dy!=0.0lf&&weight_tie(vy,swapxy?tw:th,ey))v=replay(sy,dy,x)-double(cell.y);"
 "a=u;if(rot==1u){u=v;v=1.0lf-a;}else if(rot==2u){u=1.0lf-u;v=1.0lf-v;}else if(rot==3u){u=1.0lf-v;v=a;}"
 "axis(u,int(W(m+1)),true,X,wx);axis(v,int(W(m+2)),true,Y,wy);"
 "}else{bool hoisted=exact_draw!=0&&native_mode==0;m=hoisted?int(wall_sample.x):int(W(6))+int(W(b+1))*4;s=hoisted?int(wall_sample.y):int(W(b+7));"
 "if(native_mode!=0){int layer=native_layers[int(W(b+1))];if(layer<0)discard;float v=(float(y-int(W(b+4)))+0.5)/float(W(b+5))+float(int(W(b+6)))/128.0;native_sample(layer,vec2(uintBitsToFloat(W(b+11)),clamp(v,0,1)),vec2(uintBitsToFloat(W(b+12)),0),vec2(0,1.0/float(W(b+5))),s);return;}"
 "uvec2 footprint=hoisted?wall_sample.zw:wall_x(b,m);uint pair=footprint.x;X=ivec2(int(pair&65535u),int(pair>>16u));wx=footprint.y;ivec4 shape=hoisted?wall_shape:ivec4(int(W(b+2)),int(W(b+4)),int(W(b+5)),int(W(b+6)));if(bilinear==0){int base=shape.y,h=shape.z,shift=shape.w,th=int(W(m+2)),ty;"
 "if(th<=128)ty=clamp(((2*(y-base)+1)*128)/(2*h)+shift,0,127)*th/128;else{"
 "double step=double(th)/double(h);int lo=shape.x,n=y-lo;precise double start=(double(lo-base)+0.5lf)*step+double(shift)*double(th)/128.0lf;"
 "precise double q=start+double(n)*step;if(boundary(q,err(start,step,n)))q=replay(start,step,n);ty=int(clamp(q,0.0lf,double(th-1)));}"
 "color=vec4(vec3(sample_at(m,X.x,ty,s))/255.0,1);return;}"
 "double v=clamp((double(y-shape.y)+0.5lf)/double(shape.z)+double(shape.w)/128.0lf,0.0lf,1.0lf);axis(v,int(W(m+2)),false,Y,wy);}"
 "uvec3 a=sample_at(m,X.x,Y.x,s),c=a;if(X.x!=X.y||Y.x!=Y.y){uvec3 t=a*(1024u-wx)+sample_at(m,X.y,Y.x,s)*wx;uvec3 z=sample_at(m,X.x,Y.y,s)*(1024u-wx)+sample_at(m,X.y,Y.y,s)*wx;c=(t*(1024u-wy)+z*wy+uvec3(524288u))>>20u;}color=vec4(vec3(c)/255.0,1);}";
/* R808: native flats use their own small shader. With a read-only depth
 * buffer, explicit early fragment tests can safely reject covered pixels
 * before any texture sampling (including discard paths). */
/* R810: a two-row strip aligned to framebuffer fragment quads. Fetch
 * invariant projection parameters in vertices, retaining both rows so the
 * texture unit sees the same per-quad gradients as a full-screen triangle. */
static const char *avp_gl_native_flat_vs_r808=
 "#version 420 core\n"
 "uniform usamplerBuffer tape;flat out vec4 rowproj[2];flat out vec4 adjproj[2];flat out ivec3 rowinfo[2];flat out ivec4 mapinfo;uint W(int i){return texelFetch(tape,i).r;}"
 "vec4 proj(int r){return vec4(uintBitsToFloat(W(r)),uintBitsToFloat(W(r+2)),uintBitsToFloat(W(r+4)),uintBitsToFloat(W(r+6)));}"
 "void main(){int h=int(W(1)),bottom=gl_InstanceID*2;mapinfo=ivec4(int(W(2)),int(W(3)),int(W(4)),int(W(5)));"
 "for(int i=0;i<2;i++){int y=h-1-bottom-i;rowinfo[i]=ivec3(0);rowproj[i]=vec4(0);adjproj[i]=vec4(0);if(y<0)continue;int r=8+y*10;uint type=W(r+9);if(type==0u)continue;"
 "int rr=(y+1<h&&W(r+19)==type)?r+10:((y>0&&W(r-1)==type)?r-10:r);"
 "rowproj[i]=proj(r);adjproj[i]=rr==r?rowproj[i]:proj(rr);rowinfo[i]=ivec3(int(type),int(W(r+8)),rr==r?0:rr<r?-1:1);}"
 "if(rowinfo[0].x==0&&rowinfo[1].x==0){gl_Position=vec4(2,2,2,1);return;}"
 "gl_Position=vec4((gl_VertexID&1)==0?-1.0:1.0,2.0*float(min(h,bottom+(gl_VertexID>>1)*2))/float(h)-1.0,1,1);}";
static const char *avp_gl_native_flat_fs_r808=
 "#version 420 core\nlayout(early_fragment_tests) in;\n"
 "uniform usamplerBuffer tape;uniform int native_layers[92];uniform sampler2DArray native_tex;layout(location=0) out vec4 color;layout(location=1) out uvec2 vision_meta_r832;uint W(int i){return texelFetch(tape,i).r;}"
 "flat in vec4 rowproj[2];flat in vec4 adjproj[2];flat in ivec3 rowinfo[2];flat in ivec4 mapinfo;"
 AVP_GL_NATIVE_SAMPLE_R808
 "void main(){vision_meta_r832=uvec2(0u,0x7f7fffffu);int i=int(gl_FragCoord.y)&1;ivec3 info=rowinfo[i];if(info.x==0)discard;vec4 rp=rowproj[i],ap=adjproj[i];float x=float(int(gl_FragCoord.x));vec2 gx=rp.zw,pos=rp.xy+x*gx;"
 "if(any(lessThan(pos,vec2(0)))||any(greaterThanEqual(pos,vec2(mapinfo.xy))))discard;ivec2 cell=ivec2(pos);uint id=(W(mapinfo.z+cell.y*mapinfo.x+cell.x)>>((uint(info.x)-1u)*8u))&255u;int mat=mapinfo.w+int(id)*4;uint slot=W(mat);if(slot==0xffffffffu)discard;int layer=native_layers[int(slot)];if(layer<0)discard;"
 "vec2 uv=pos-vec2(cell),gy=vec2(0);if(info.z!=0){gy=ap.xy+x*ap.zw-pos;if(info.z<0)gy=-gy;}uint rot=W(mat+1);"
 "if(rot==1u){uv=vec2(uv.y,1-uv.x);gx=vec2(gx.y,-gx.x);gy=vec2(gy.y,-gy.x);}else if(rot==2u){uv=1-uv;gx=-gx;gy=-gy;}else if(rot==3u){uv=vec2(1-uv.y,uv.x);gx=vec2(-gx.y,gx.x);gy=vec2(-gy.y,gy.x);}native_sample(layer,uv,gx,gy,info.y);}";
/* R809: carry invariant wall-span parameters as flat vertex outputs.
 * Opaque groups may write depth before sampling; cutouts keep late tests.
 * Ray capture already supplies near-first hits per column. */
static const char *avp_gl_native_wall_vs_r808=
 "#version 400 core\n"
 "uniform usamplerBuffer tape;uniform int wall_base;uniform int native_layers[92];flat out ivec4 shape;flat out ivec2 light;flat out vec2 footprint;flat out uint wall_distance_r832;uint W(int i){return texelFetch(tape,i).r;}"
 "void main(){int b=int(W(7))+(wall_base+gl_InstanceID)*15;int k=gl_VertexID;int dx=k&1,dy=k>>1;int layer=native_layers[int(W(b+1))];"
 "if(layer<0){gl_Position=vec4(2,2,2,1);return;}float rank=float(W(b+10));rank-=0.25-float(W(b+13))/256.0;"
 "wall_distance_r832=W(b+14);shape=ivec4(layer,int(W(b+4)),int(W(b+5)),int(W(b+6)));light=ivec2(int(W(1)),int(W(b+7)));footprint=vec2(uintBitsToFloat(W(b+11)),uintBitsToFloat(W(b+12)));"
 "gl_Position=vec4(2.0*float(W(b)+uint(dx))/float(W(0))-1.0,1.0-2.0*float(W(b+2+dy))/float(W(1)),2.0*rank/64.0-1.0,1);}";
#define AVP_GL_WALL_INPUT_R809 \
 "uniform sampler2DArray native_tex;flat in ivec4 shape;flat in ivec2 light;flat in vec2 footprint;flat in uint wall_distance_r832;layout(location=0) out vec4 color;layout(location=1) out uvec2 vision_meta_r832;"
#define AVP_GL_WALL_BODY_R809 \
 "void main(){vision_meta_r832=uvec2(0u,wall_distance_r832);int y=light.x-1-int(gl_FragCoord.y);float v=(float(y-shape.y)+0.5)/float(shape.z)+float(shape.w)/128.0;" \
 "native_sample(shape.x,vec2(footprint.x,clamp(v,0,1)),vec2(footprint.y,0),vec2(0,1.0/float(shape.z)),light.y);}"
static const char *avp_gl_native_wall_fs_r808=
 "#version 400 core\n" AVP_GL_WALL_INPUT_R809 AVP_GL_NATIVE_SAMPLE_R808 AVP_GL_WALL_BODY_R809;
static const char *avp_gl_native_wall_opaque_fs_r809=
 "#version 420 core\nlayout(early_fragment_tests) in;\n" AVP_GL_WALL_INPUT_R809
 AVP_GL_NATIVE_FOG_R842
 "void native_sample(int layer,vec2 uv,vec2 gx,vec2 gy,int shade){vec4 q=textureGrad(native_tex,vec3(uv,float(layer&65535)),gx,gy);color=vec4(native_fog_r842(q,layer,shade),1);}"
 AVP_GL_WALL_BODY_R809;
#undef AVP_GL_WALL_INPUT_R809
#undef AVP_GL_WALL_BODY_R809
#undef AVP_GL_NATIVE_SAMPLE_R808
#undef AVP_GL_NATIVE_FLAT_BODY_R808
/* Separate streaming scene commands from immutable source art. Retain GL
 * program, textures and framebuffer until context destruction. CPU art
 * snapshot is byte-compared unless a non-recycling immutable bank ID proves equality. */
typedef struct AvpGLNativeGroupR803 {unsigned tex,w,h,count,capacity,levels_r828;int opaque;int layers[AVP_WORLD_SCENE_IMAGE_SLOTS];} AvpGLNativeGroupR803;
/* R812: bounded dirty ranges in an equal-length scene tape. Large or
 * fragmented changes retain buffer orphaning. */
enum { AVP_GL_DIRTY_MAX_R812=4, AVP_GL_DIRTY_BLOCK_R812=64 };
typedef struct AvpGLDirtyR812 {size_t first,end;} AvpGLDirtyR812;
static inline int avp_gl_dirty_r812(const uint32_t *old,const uint32_t *now,size_t n,
    AvpGLDirtyR812 out[AVP_GL_DIRTY_MAX_R812],size_t *words){
    unsigned count=0;size_t sum=0;*words=0;
    for(size_t i=0;i<n;){
        size_t end=i+AVP_GL_DIRTY_BLOCK_R812;if(end>n)end=n;
        if(!memcmp(old+i,now+i,(end-i)*sizeof(*now))){i=end;continue;}
        size_t first=i;while(old[first]==now[first])first++;
        while(end<n){size_t next=end+AVP_GL_DIRTY_BLOCK_R812;if(next>n)next=n;
            if(!memcmp(old+end,now+end,(next-end)*sizeof(*now)))break;
            end=next;
        }
        i=end;while(old[end-1]==now[end-1])end--;
        if(count==AVP_GL_DIRTY_MAX_R812)return -1;
        sum+=end-first;if(sum>n/4)return -1;
        out[count++]=(AvpGLDirtyR812){first,end};
    }
    *words=sum;return (int)count;
}
/* Exact alternate weapon banks. Bound retention per viewport; large banks
 * remain in the original single active slot. The GL context owns the names. */
#define AVP_GL_WEAPON_CACHE_R842 7u
#define AVP_GL_WEAPON_WORD_LIMIT_R842 (4u*1024u*1024u)
typedef struct AvpGLWeaponBankR842 {uint32_t *copy;size_t words;unsigned buf,tex;} AvpGLWeaponBankR842;
typedef struct AvpGLDirectCacheR792 {
    AvpGLContext context;unsigned prog,buf[4],tex[6],fb,rb,w,h,back_w,back_h;
    /* R832: optional incomplete sidecar capture; not a live vision enable gate. */
    unsigned vision_capture_r832,vision_tex_r832,vision_w_r832,vision_h_r832,vision_valid_r832;
    int pass,tape,artbank,actor_base,fp_base,fp_count,bilinear,actorart,fpart,fpback;uint32_t *art_copy;size_t art_words;
    uint32_t *foreground_copy[2];size_t foreground_words[2];
    uint64_t foreground_bytes[2],foreground_uploads[2],foreground_reuses[2];
    AvpGLWeaponBankR842 weapons_r842[AVP_GL_WEAPON_CACHE_R842];
    unsigned weapon_next_r842;
    uint64_t weapon_bank_hits_r842;
    unsigned queries[4];uint8_t query_pending[4];
    uint32_t *scene_copy;size_t cached_scene_words;
    uint64_t scene_uploads,scene_reuses,scene_bytes_avoided,native_span_visits,native_span_visits_full;
    uint64_t scene_partial_uploads,scene_partial_ranges,scene_partial_bytes_avoided;
    uint64_t frames,scene_bytes,art_bytes,art_uploads,art_reuses,program_builds,bank_id,bank_compare_avoided;
    size_t max_art_words_r823,art_capacity_r825,art_copy_capacity_r828;
    uint64_t art_append_uploads_r825,art_append_bytes_r825,art_append_avoided_r825;
    uint64_t gpu_ns,gpu_samples,gpu_query_skips,fp_gpu_copy_bytes,actor_gpu_copy_bytes;
    int native_mode,native_layers,native_tex,source_slot,exact_draw,exact_reference_order,gpu_rows,row_basis,gpu_wall_x;
    uint64_t exact_wall_vertices,exact_wall_vertices_full,exact_depth_first_frames;
    unsigned native_fb,native_count,native_flat_prog;int native_flat_tape,native_flat_layers,native_flat_tex,native_flat_attempted,native_reference_order;
    uint64_t native_wall_vertices,native_wall_vertices_full,native_early_flat_draws,native_instanced_draws;
    unsigned native_wall_opaque_prog;int native_wall_opaque_tape,native_wall_opaque_tex,native_wall_opaque_layers,native_wall_opaque_base;uint64_t native_opaque_draws,native_cutout_draws;
    unsigned native_wall_prog;int native_wall_tape,native_wall_tex,native_wall_layers,native_wall_base;uint32_t native_layout[AVP_WORLD_SCENE_IMAGE_SLOTS*4];
    int native_views_support_r828;uint64_t native_mip_layer_updates_r828,native_mip_layers_avoided_r828;
    int native_copy_support_r830;uint64_t native_copied_layers_r830,native_copied_levels_r830,native_copy_bytes_r830;
    uint64_t native_art_serial,native_builds,native_draws,native_array_allocs,native_array_reuses,native_layer_updates,native_mipmap_builds;float native_max_af,native_effective_af;
    AvpGLNativeGroupR803 native_groups[AVP_WORLD_SCENE_IMAGE_SLOTS];
} AvpGLDirectCacheR792;
/* The caller must use this only when destroying/after losing the context,
 * or after the draw path has explicitly deleted its GL resources. */
static void avp_gl_direct_cache_forget_r792(AvpGLDirectCacheR792 *c){if(c){free(c->scene_copy);free(c->art_copy);free(c->foreground_copy[0]);free(c->foreground_copy[1]);for(unsigned i=0;i<AVP_GL_WEAPON_CACHE_R842;i++)free(c->weapons_r842[i].copy);memset(c,0,sizeof(*c));}}
static int avp_gl_direct_draw_impl_r793(AvpGLPresent *g,AvpGLDirectCacheR792 *c,const AvpWorldScenePacket *s,const AvpGLDirectWireR792 *wire,int ox,int oy,unsigned dw,unsigned dh,int offscreen_only){
    if(c)c->vision_valid_r832=0;
    if(!g||!g->ready||!c||!s||!wire||!wire->words||!wire->world_art||wire->count<8||wire->count>INT_MAX||wire->span_count>INT_MAX/6||
       wire->words[0]!=s->width||wire->words[1]!=s->height||wire->scene_words<8||wire->scene_words>wire->count||wire->count-wire->scene_words<65536u||
       wire->words[7]>wire->scene_words||wire->sprite_count>INT_MAX/6||wire->bilinear!=avp_gl_direct_filter_r795(s)||wire->native_filter!=avp_gl_native_filter_r803(s)||
       (wire->bilinear!=0&&wire->bilinear!=1))return 0;
    const size_t wall_end=wire->words[7]+wire->span_count*15u;
    const size_t actor_end=wire->fp_count?wire->fp_start:wire->scene_words;
    if(actor_end>wire->scene_words||wall_end>actor_end)return 0;
    if(wire->sprite_count){if(wire->sprite_start!=wall_end||wire->sprite_count*AVP_GL_ACTOR_WORDS_R797!=actor_end-wall_end||!wire->actor_art||!wire->actor_words)return 0;
        for(size_t i=0;i<wire->sprite_count;i++){
            const uint32_t *p=wire->words+wire->sprite_start+i*AVP_GL_ACTOR_WORDS_R797;
            if(p[0]>=p[1]||p[1]>s->width||p[2]>=p[3]||p[3]>s->height||!p[7]||p[7]>128||p[6]>wire->actor_words)return 0;
            if(p[5]&AVP_GL_ACTOR_IMAGE_R797){
                if((p[5]&~(AVP_GL_ACTOR_IMAGE_R797|15u))||!p[18]||!p[19]||p[18]>4096||p[19]>4096||
                   !(p[17]&65535u)||!(p[17]>>16)|| (size_t)p[18]*p[19]>wire->actor_words-p[6])return 0;
            }else if(!p[5]||p[5]>255||p[5]>wire->actor_words-p[6])return 0;
        }}
    else if(wire->sprite_start||wall_end!=actor_end||wire->actor_art||wire->actor_words)return 0;
    if(wire->fp_count){if(wire->fp_count>3||wire->fp_count*12!=wire->scene_words-actor_end||!wire->fp_art||!wire->fp_words)return 0;
        for(size_t i=0;i<wire->fp_count;i++){const uint32_t *p=wire->words+wire->fp_start+i*12;
            if(!p[6]||p[6]>320||!p[7]||p[7]>240||(p[11]>5&&p[11]!=8&&p[11]!=10)||p[0]>=p[1]||p[1]>s->width||p[2]>=p[3]||p[3]>s->height)return 0;
            if((p[11]&4u)!= (wire->words[wire->fp_start+11]&4u))return 0;
            if((p[11]&4u)&&((p[10]>>16u)!=s->width||(p[10]&65535u)))return 0;
            if((p[11]&2u)&&((p[10]>>16u)!=avp_host_wide_center_width(s->height)||(p[10]>>16u)>s->width||(p[10]&65535u)!=(s->width-(p[10]>>16u))/2u))return 0;
            if(p[11]&8u){unsigned tw=p[9]&65535u,th=p[9]>>16u;
                if(!tw||!th||tw>4096||th>4096||p[8]>wire->fp_words||(size_t)tw*th>wire->fp_words-p[8]||
                   (p[10]>>16u)!=avp_host_wide_center_width(s->height)||(p[10]>>16u)>s->width||(p[10]&65535u)!=(s->width-(p[10]>>16u))/2u)return 0;
                continue;}
            size_t bytes=((p[11]&1u)?(p[6]+1)/2:p[6])*p[7],n=(bytes+3)/4,colors=(p[11]&1u)?16:208;
            if(p[8]>wire->fp_words||n>wire->fp_words-p[8]||p[9]>wire->fp_words||colors>wire->fp_words-p[9])return 0;}}
    else if(wire->fp_start||wire->fp_art||wire->fp_words)return 0;
    unsigned drawable_w=0,drawable_h=0;
    if(!avp_gl_native_drawable_size(g,&drawable_w,&drawable_h)||
       ox<0||oy<0||!dw||!dh||(uint64_t)ox+dw>drawable_w||(uint64_t)oy+dh>drawable_h)return 0;
    if(c->context&&c->context!=g->ctx)avp_gl_direct_cache_forget_r792(c);
    if(!avp_gl_native_bind(g,drawable_w,drawable_h))return 0;
    void (*genbuf)(int,unsigned*),(*bindbuf)(unsigned,unsigned),(*data)(unsigned,ptrdiff_t,const void*,unsigned),(*texbuf)(unsigned,unsigned,unsigned),(*delbuf)(int,const unsigned*);
    void (*deltex)(int,const unsigned*),(*delprog)(unsigned),(*active)(unsigned),(*uniform)(int,int),(*getint)(unsigned,int*);
    void (*genfb)(int,unsigned*),(*bindfb)(unsigned,unsigned),(*delfb)(int,const unsigned*),(*attachtex)(unsigned,unsigned,unsigned,unsigned,int);
    void (*genrb)(int,unsigned*),(*bindrb)(unsigned,unsigned),(*rbstore)(unsigned,unsigned,int,int),(*attachrb)(unsigned,unsigned,unsigned,unsigned),(*delrb)(int,const unsigned*);
    void (*enable)(unsigned),(*disable)(unsigned),(*depthfunc)(unsigned),(*depthmask)(unsigned char),(*cleardepth)(double),(*blit)(int,int,int,int,int,int,int,int,unsigned,unsigned);
    void (*copytex)(unsigned,int,int,int,int,int,int,int);void (*drawinstanced)(unsigned,int,int,int);void (*scissor)(int,int,int,int);
    void (*uniformdv)(int,int,const double*);
    void (*drawbuffers)(int,const unsigned*);void (*clearuint)(unsigned,int,const unsigned*);
    void (*uniformv)(int,int,const int*),(*image3)(unsigned,int,int,int,int,int,int,unsigned,unsigned,const void*),(*mipmap)(unsigned),(*attachlayer)(unsigned,unsigned,unsigned,int,int),(*paramf)(unsigned,unsigned,float),(*getfloat)(unsigned,float*);
    const unsigned char *(*getstringi)(unsigned,unsigned);
    unsigned (*checkfb)(unsigned);int (*location)(unsigned,const char*);
    void (*genquery)(int,unsigned*),(*delquery)(int,const unsigned*),(*beginquery)(unsigned,unsigned),(*endquery)(unsigned),(*queryavailable)(unsigned,unsigned,unsigned*),(*queryresult)(unsigned,unsigned,uint64_t*);
#define GD(f,n) do{f=(__typeof__(f))g->getproc((const unsigned char*)n);if(!f)goto unbind;}while(0)
    GD(genbuf,"glGenBuffers");GD(bindbuf,"glBindBuffer");GD(data,"glBufferData");GD(texbuf,"glTexBuffer");GD(delbuf,"glDeleteBuffers");GD(deltex,"glDeleteTextures");GD(delprog,"glDeleteProgram");GD(active,"glActiveTexture");GD(uniform,"glUniform1i");GD(getint,"glGetIntegerv");GD(location,"glGetUniformLocation");
    GD(genfb,"glGenFramebuffers");GD(bindfb,"glBindFramebuffer");GD(delfb,"glDeleteFramebuffers");GD(attachtex,"glFramebufferTexture2D");GD(checkfb,"glCheckFramebufferStatus");GD(genrb,"glGenRenderbuffers");GD(bindrb,"glBindRenderbuffer");GD(rbstore,"glRenderbufferStorage");GD(attachrb,"glFramebufferRenderbuffer");GD(delrb,"glDeleteRenderbuffers");GD(enable,"glEnable");GD(disable,"glDisable");GD(depthfunc,"glDepthFunc");GD(depthmask,"glDepthMask");GD(cleardepth,"glClearDepth");GD(blit,"glBlitFramebuffer");
    GD(uniformdv,"glUniform4dv");GD(uniformv,"glUniform1iv");GD(image3,"glTexImage3D");GD(mipmap,"glGenerateMipmap");GD(attachlayer,"glFramebufferTextureLayer");GD(paramf,"glTexParameterf");GD(getfloat,"glGetFloatv");GD(getstringi,"glGetStringi");
    GD(drawbuffers,"glDrawBuffers");GD(clearuint,"glClearBufferuiv");
    GD(copytex,"glCopyTexSubImage2D");GD(drawinstanced,"glDrawArraysInstanced");GD(scissor,"glScissor");GD(genquery,"glGenQueries");GD(delquery,"glDeleteQueries");GD(beginquery,"glBeginQuery");GD(endquery,"glEndQuery");GD(queryavailable,"glGetQueryObjectuiv");GD(queryresult,"glGetQueryObjectui64v");
#undef GD
    const size_t art_words=wire->count-wire->scene_words;const uint32_t *art=wire->world_art;
    int maxwords=0,ok=0,qactive=-1,vision_attached=0;unsigned vs=0,fs=0;
    AvpGLNativeGroupR803 *retired_r830=NULL;unsigned retired_count_r830=0;
    getint(0x8c2b,&maxwords);if(maxwords>0)c->max_art_words_r823=(size_t)maxwords;
    if(maxwords<=0||wire->scene_words>(size_t)maxwords||art_words>(size_t)maxwords||wire->actor_words>(size_t)maxwords||wire->fp_words>(size_t)maxwords){
        fprintf(stderr,"[OpenGL direct buffer reject] device limit=%d words; scene=%zu world=%zu actor=%zu weapon=%zu.\n",maxwords,wire->scene_words,art_words,wire->actor_words,wire->fp_words);goto done;
    }
    if(!c->prog){
        AVP_GL_STAGE_R866("direct shader compile and link");
        c->context=g->ctx;
        vs=avp_gl_shader_r702(g,0x8b31,avp_gl_direct_vs_r792);fs=avp_gl_shader_r702(g,0x8b30,avp_gl_direct_fs_r792);if(!vs||!fs)goto done;
        c->prog=g->createprogram();if(!c->prog)goto done;g->attach(c->prog,vs);g->attach(c->prog,fs);g->link(c->prog);int linked=0;g->programiv(c->prog,0x8b82,&linked);if(!linked){
            void (*log)(unsigned,int,int*,char*)=(__typeof__(log))g->getproc((const unsigned char*)"glGetProgramInfoLog");char msg[4096]={0};if(log)log(c->prog,(int)sizeof(msg)-1,NULL,msg);
            fprintf(stderr,"[OpenGL direct program link] %s\n",msg[0]?msg:"no driver log");goto done;
        }
        c->pass=location(c->prog,"pass");c->tape=location(c->prog,"tape");c->artbank=location(c->prog,"artbank");c->actor_base=location(c->prog,"actor_base");c->fp_base=location(c->prog,"fp_base");c->fp_count=location(c->prog,"fp_count");c->bilinear=location(c->prog,"bilinear");c->actorart=location(c->prog,"actorart");c->fpart=location(c->prog,"fpart");c->fpback=location(c->prog,"fpback");c->native_mode=location(c->prog,"native_mode");c->native_layers=location(c->prog,"native_layers[0]");c->native_tex=location(c->prog,"native_tex");c->source_slot=location(c->prog,"source_slot");c->exact_draw=location(c->prog,"exact_draw");c->gpu_wall_x=location(c->prog,"gpu_wall_x");c->gpu_rows=location(c->prog,"gpu_rows");c->row_basis=location(c->prog,"row_basis[0]");if(c->exact_draw<0||c->gpu_rows<0||c->row_basis<0||c->gpu_wall_x<0)goto done;if(c->native_mode<0||c->native_layers<0||c->native_tex<0||c->source_slot<0)goto done;if(c->pass<0||c->tape<0||c->artbank<0||c->actor_base<0||c->fp_base<0||c->fp_count<0||c->bilinear<0||c->actorart<0||c->fpart<0||c->fpback<0)goto done;
        genbuf(4,c->buf);g->gentex(6,c->tex);genfb(1,&c->fb);genrb(1,&c->rb);genquery(4,c->queries);c->program_builds++;
    }
    AVP_GL_STAGE_R866("direct uniforms and scene buffer");
    g->use(c->prog);g->bindvao(g->vao);uniform(c->tape,0);uniform(c->artbank,1);uniform(c->actorart,2);uniform(c->fpart,3);uniform(c->fpback,4);uniform(c->bilinear,wire->bilinear);uniform(c->native_tex,5);uniform(c->native_mode,0);uniform(c->exact_draw,0);uniform(c->gpu_rows,wire->gpu_rows);uniform(c->gpu_wall_x,wire->gpu_wall_x);if(wire->gpu_rows)uniformdv(c->row_basis,2,wire->row_basis);
    /* R811: the command texture is immutable between byte-identical draws.
     * Compare all scene words (including foreground commands), never merely
     * the camera or pointers. On allocation failure keep streaming normally. */
    active(0x84c0);bindbuf(0x8c2a,c->buf[0]);g->bindtex(0x8c2a,c->tex[0]);
    const size_t scene_bytes=wire->scene_words*sizeof(uint32_t);
    if(c->scene_copy&&c->cached_scene_words==wire->scene_words&&!memcmp(c->scene_copy,wire->words,scene_bytes)){
        c->scene_reuses++;c->scene_bytes_avoided+=scene_bytes;
    }else{
        void (*subdata)(unsigned,ptrdiff_t,ptrdiff_t,const void*)=(__typeof__(subdata))g->getproc((const unsigned char*)"glBufferSubData");
        AvpGLDirtyR812 ranges[AVP_GL_DIRTY_MAX_R812];size_t changed_words=0;
        const int nr=subdata&&c->scene_copy&&c->cached_scene_words==wire->scene_words?
            avp_gl_dirty_r812(c->scene_copy,wire->words,wire->scene_words,ranges,&changed_words):-1;
        if(nr>0){
            for(int k=0;k<nr;k++){
                const size_t first=ranges[k].first,n=ranges[k].end-first;
                subdata(0x8c2a,(ptrdiff_t)(first*sizeof(uint32_t)),(ptrdiff_t)(n*sizeof(uint32_t)),wire->words+first);
            }
            if(g->error())goto done;
            for(int k=0;k<nr;k++)memcpy(c->scene_copy+ranges[k].first,wire->words+ranges[k].first,(ranges[k].end-ranges[k].first)*sizeof(uint32_t));
            const size_t bytes=changed_words*sizeof(uint32_t);
            c->scene_partial_uploads++;c->scene_partial_ranges+=(unsigned)nr;c->scene_bytes+=bytes;
            c->scene_bytes_avoided+=scene_bytes-bytes;c->scene_partial_bytes_avoided+=scene_bytes-bytes;
        }else{
            data(0x8c2a,(ptrdiff_t)scene_bytes,wire->words,0x88e0);texbuf(0x8c2a,0x8236,c->buf[0]);if(g->error())goto done;
            uint32_t *snapshot=realloc(c->scene_copy,scene_bytes);
            if(snapshot){c->scene_copy=snapshot;memcpy(snapshot,wire->words,scene_bytes);c->cached_scene_words=wire->scene_words;}
            else{free(c->scene_copy);c->scene_copy=NULL;c->cached_scene_words=0;}
            c->scene_bytes+=scene_bytes;
        }
        c->scene_uploads++;
    }
    AVP_GL_STAGE_R866("world bank compare and allocation");
    active(0x84c1);bindbuf(0x8c2a,c->buf[1]);g->bindtex(0x8c2a,c->tex[1]);
    const uint64_t bank_id=wire->world_borrowed?wire->bank_id:0;
    const int bank_proven=bank_id&&c->bank_id==bank_id&&c->art_words==art_words&&c->art_copy;
    const int native=avp_gl_native_filter_r803(s);
    /* Parent IDs are assigned only after an exact append of a validated
     * immutable resident bank; all old offsets and the LUT are unchanged. */
    const int append_proven=wire->resident_r825&&wire->parent_bank_id_r825&&
        wire->parent_bank_id_r825==c->bank_id&&c->art_copy&&c->art_words<art_words;
    uint8_t native_same[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    const uint32_t *layout=wire->words+wire->words[6];
    /* Before replacing the old CPU bank snapshot, identify exactly unchanged
     * source layers. This is needed only when the native texture set changes;
     * camera-only frames retain the existing fast immutable bank path. */
    if(native&&c->native_count&&c->art_copy&&c->native_art_serial==c->art_uploads&&
       (!bank_proven||memcmp(c->native_layout,layout,sizeof(c->native_layout)))){
        const int lut_same=!memcmp(c->art_copy,art,65536u*4u);
        for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){
            const uint32_t *m=layout+k*4,*old=c->native_layout+k*4;
            if(!m[3]||m[1]!=old[1]||m[2]!=old[2]||m[3]!=old[3]||(m[3]==1u&&!lut_same))continue;
            const size_t n=(size_t)m[1]*m[2];
            if(m[0]>art_words||n>art_words-m[0]||old[0]>c->art_words||n>c->art_words-old[0])continue;
            native_same[k]=(append_proven&&m[0]==old[0])||!memcmp(art+m[0],c->art_copy+old[0],n*4u);
        }
    }
    if(bank_proven){c->art_reuses++;c->bank_compare_avoided+=art_words*4u;}
    else if(c->art_words!=art_words||!c->art_copy||memcmp(c->art_copy,art,art_words*4)){
        void (*subdata)(unsigned,ptrdiff_t,ptrdiff_t,const void*)=(__typeof__(subdata))g->getproc((const unsigned char*)"glBufferSubData");
        /* The logical resident bank never exceeds 128 MiB. Reserve that
         * much buffer address space (or the device limit) once for a resident
         * view, so future additions don't orphan and resend the prefix. */
        size_t capacity=art_words;
        if(wire->resident_r825&&subdata){size_t limit=32u*1024u*1024u;if(limit>(size_t)maxwords)limit=(size_t)maxwords;if(capacity<limit)capacity=limit;}
        if(append_proven&&subdata&&c->art_capacity_r825>=art_words){
            const size_t first=c->art_words,n=art_words-first;
            if(c->art_copy_capacity_r828<art_words){uint32_t *copy=realloc(c->art_copy,art_words*4u);if(!copy)goto done;c->art_copy=copy;c->art_copy_capacity_r828=art_words;}
            uint32_t *copy=c->art_copy;
            subdata(0x8c2a,(ptrdiff_t)(first*4),(ptrdiff_t)(n*4),art+first);if(g->error())goto done;
            memcpy(copy+first,art+first,n*4);c->art_append_uploads_r825++;c->art_append_bytes_r825+=n*4;c->art_append_avoided_r825+=first*4;c->art_bytes+=n*4;
        }else{
            if(c->art_copy_capacity_r828<capacity){size_t reserve=capacity;uint32_t *copy=realloc(c->art_copy,reserve*4u);
                if(!copy&&reserve>art_words){reserve=art_words;copy=realloc(c->art_copy,reserve*4u);}
                if(!copy)goto done;
                c->art_copy=copy;c->art_copy_capacity_r828=reserve;}
            uint32_t *copy=c->art_copy;
            if(capacity>art_words){
                AVP_GL_STAGE_R866("resident GL buffer reserve");
                data(0x8c2a,(ptrdiff_t)(capacity*4),NULL,0x88e4);
                AVP_GL_STAGE_R866("resident GL buffer upload");
                if(g->error()){capacity=art_words;data(0x8c2a,(ptrdiff_t)(art_words*4),art,0x88e4);}
                else subdata(0x8c2a,0,(ptrdiff_t)(art_words*4),art);
            }else {AVP_GL_STAGE_R866("world GL buffer upload");data(0x8c2a,(ptrdiff_t)(art_words*4),art,0x88e4);}
            texbuf(0x8c2a,0x8236,c->buf[1]);if(g->error())goto done;
            memcpy(copy,art,art_words*4);c->art_capacity_r825=capacity;c->art_bytes+=art_words*4;
        }
        c->art_words=art_words;c->art_uploads++;
    }else c->art_reuses++;
    c->bank_id=bank_id;
    AVP_GL_STAGE_R866("actor and weapon buffer upload");
    /* Actor and weapon sources are independent of pose/geometry and each
     * other. Retain exact snapshots; absent draws do not evict them. */
    for(unsigned i=0;i<2;i++){
        const uint32_t *src=i?wire->fp_art:wire->actor_art;
        const size_t words=i?wire->fp_words:wire->actor_words;
        if(!words)continue;
        const int same=c->foreground_words[i]==words&&c->foreground_copy[i]&&!memcmp(c->foreground_copy[i],src,words*4);
        if(i==1&&!same){
            /* Swap the complete immutable resource, never just the CPU tag.
             * Bank offsets remain local to the unchanged wire commands. */
            int found=-1;
            for(unsigned j=0;j<AVP_GL_WEAPON_CACHE_R842;j++){
                AvpGLWeaponBankR842 *b=&c->weapons_r842[j];
                if(b->copy&&b->words==words&&!memcmp(b->copy,src,words*4)){found=(int)j;break;}
            }
            if(found>=0 || (c->foreground_copy[1]&&c->foreground_words[1]<=AVP_GL_WEAPON_WORD_LIMIT_R842)){
                unsigned j=found>=0?(unsigned)found:c->weapon_next_r842++%AVP_GL_WEAPON_CACHE_R842;
                AvpGLWeaponBankR842 *b=&c->weapons_r842[j];
                if(!b->buf)genbuf(1,&b->buf);
                if(!b->tex)g->gentex(1,&b->tex);
                if(!b->buf||!b->tex||g->error())goto done;
                AvpGLWeaponBankR842 current={c->foreground_copy[1],c->foreground_words[1],c->buf[3],c->tex[4]};
                c->foreground_copy[1]=b->copy;c->foreground_words[1]=b->words;c->buf[3]=b->buf;c->tex[4]=b->tex;*b=current;
                if(b->words>AVP_GL_WEAPON_WORD_LIMIT_R842){free(b->copy);b->copy=NULL;b->words=0;delbuf(1,&b->buf);deltex(1,&b->tex);b->buf=b->tex=0;}
                if(found>=0)c->weapon_bank_hits_r842++;
            }
        }
        active(0x84c2+i);bindbuf(0x8c2a,c->buf[2+i]);g->bindtex(0x8c2a,c->tex[3+i]);
        if(c->foreground_words[i]!=words||!c->foreground_copy[i]||memcmp(c->foreground_copy[i],src,words*4)){
            uint32_t *copy=realloc(c->foreground_copy[i],words*4);if(!copy)goto done;c->foreground_copy[i]=copy;
            data(0x8c2a,(ptrdiff_t)(words*4),src,0x88e4);texbuf(0x8c2a,0x8236,c->buf[2+i]);if(g->error())goto done;
            memcpy(copy,src,words*4);c->foreground_words[i]=words;c->foreground_bytes[i]+=words*4;c->foreground_uploads[i]++;
        }else c->foreground_reuses[i]++;
    }
    if(native&&!c->native_flat_attempted){
        AVP_GL_STAGE_R866("native filter shaders compile and link");
        c->native_flat_attempted=1;int major=0,minor=0;getint(0x821b,&major);getint(0x821c,&minor);
        if(major>4||(major==4&&minor>=2)){
            unsigned a=avp_gl_shader_r702(g,0x8b31,avp_gl_native_flat_vs_r808),b=avp_gl_shader_r702(g,0x8b30,avp_gl_native_flat_fs_r808);
            if(a&&b){unsigned pr=g->createprogram();if(pr){g->attach(pr,a);g->attach(pr,b);g->link(pr);int linked=0;g->programiv(pr,0x8b82,&linked);
                if(linked){c->native_flat_tape=location(pr,"tape");c->native_flat_layers=location(pr,"native_layers[0]");c->native_flat_tex=location(pr,"native_tex");if(c->native_flat_tape>=0&&c->native_flat_layers>=0&&c->native_flat_tex>=0)c->native_flat_prog=pr;}
                if(!c->native_flat_prog)delprog(pr);}}
            if(a)g->deleteshader(a);
            if(b)g->deleteshader(b);
        }
        unsigned a=avp_gl_shader_r702(g,0x8b31,avp_gl_native_wall_vs_r808),b=avp_gl_shader_r702(g,0x8b30,avp_gl_native_wall_fs_r808);
        if(a&&b){unsigned pr=g->createprogram();if(pr){g->attach(pr,a);g->attach(pr,b);g->link(pr);int linked=0;g->programiv(pr,0x8b82,&linked);
            if(linked){c->native_wall_tape=location(pr,"tape");c->native_wall_layers=location(pr,"native_layers[0]");c->native_wall_tex=location(pr,"native_tex");c->native_wall_base=location(pr,"wall_base");if(c->native_wall_tape>=0&&c->native_wall_layers>=0&&c->native_wall_tex>=0&&c->native_wall_base>=0)c->native_wall_prog=pr;}
            if(!c->native_wall_prog)delprog(pr);}}
        if(a&&c->native_flat_prog){
            unsigned ob=avp_gl_shader_r702(g,0x8b30,avp_gl_native_wall_opaque_fs_r809);
            if(ob){unsigned pr=g->createprogram();if(pr){g->attach(pr,a);g->attach(pr,ob);g->link(pr);int linked=0;g->programiv(pr,0x8b82,&linked);
                if(linked){c->native_wall_opaque_tape=location(pr,"tape");c->native_wall_opaque_layers=location(pr,"native_layers[0]");c->native_wall_opaque_tex=location(pr,"native_tex");c->native_wall_opaque_base=location(pr,"wall_base");if(c->native_wall_opaque_tape>=0&&c->native_wall_opaque_layers>=0&&c->native_wall_opaque_tex>=0&&c->native_wall_opaque_base>=0)c->native_wall_opaque_prog=pr;}
                if(!c->native_wall_opaque_prog)delprog(pr);}g->deleteshader(ob);}
        }
        if(a)g->deleteshader(a);
        if(b)g->deleteshader(b);
    }
    if(native){
        AVP_GL_STAGE_R866("native texture array setup");
        /* Convert source artwork in GPU framebuffer layers and generate mipmaps. */
        if(!c->native_max_af){int n=0;getint(0x821d,&n);c->native_max_af=1.0f;for(int i=0;i<n;i++){const char *ext=(const char*)getstringi(0x1f03,i);if(ext&&(!strcmp(ext,"GL_EXT_texture_filter_anisotropic")||!strcmp(ext,"GL_ARB_texture_filter_anisotropic"))){getfloat(0x84ff,&c->native_max_af);break;}}}
        if(s->anisotropic_taps>1u&&c->native_max_af<=1.0f)goto done;
        c->native_effective_af=(float)(s->anisotropic_taps>1u?s->anisotropic_taps:1u);if(c->native_effective_af>c->native_max_af)c->native_effective_af=c->native_max_af;
        if(!c->native_count||c->native_art_serial!=c->art_uploads||memcmp(c->native_layout,layout,sizeof(c->native_layout))){
            /* GL 4.3 / ARB_texture_view can regenerate just the changed
             * array layers using the driver's own mipmap filter. GL 4.2
             * without the extension retains the existing whole-array path. */
            if(!c->native_views_support_r828){
                int major=0,minor=0,n=0;getint(0x821b,&major);getint(0x821c,&minor);getint(0x821d,&n);
                int supported=major>4||(major==4&&minor>=3);
                for(int j=0;!supported&&j<n;j++){const char *ext=(const char*)getstringi(0x1f03,j);if(ext&&!strcmp(ext,"GL_ARB_texture_view"))supported=1;}
                c->native_views_support_r828=supported?1:-1;
            }
            void (*storage3)(unsigned,int,unsigned,int,int,int)=(__typeof__(storage3))g->getproc((const unsigned char*)"glTexStorage3D");
            void (*textureview)(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned)=(__typeof__(textureview))g->getproc((const unsigned char*)"glTextureView");
            const int layer_mips=wire->resident_r825&&c->native_views_support_r828>0&&storage3&&textureview;
            /* Keep the old immutable array alive across a capacity increase.
             * Only byte-proven identical layers may reuse their mip chains. */
            if(!c->native_copy_support_r830){
                int major=0,minor=0,n=0;getint(0x821b,&major);getint(0x821c,&minor);getint(0x821d,&n);
                int supported=major>4||(major==4&&minor>=3);
                for(int j=0;!supported&&j<n;j++){const char *ext=(const char*)getstringi(0x1f03,j);if(ext&&!strcmp(ext,"GL_ARB_copy_image"))supported=1;}
                c->native_copy_support_r830=supported?1:-1;
            }
            void (*copyimage)(unsigned,unsigned,int,int,int,int,unsigned,unsigned,int,int,int,int,int,int,int)=
                (__typeof__(copyimage))g->getproc((const unsigned char*)"glCopyImageSubData");
            /* Plan the next texture arrays before mutating any live GL object.
             * Unchanged array membership keeps the allocation; only changed
             * layers are converted and only dirty arrays get new mipmaps. */
            AvpGLNativeGroupR803 next[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};unsigned next_count=0;
            int maxlayers=0,maxsize=0;getint(0x88ff,&maxlayers);getint(0x0d33,&maxsize);if(maxlayers<1||maxsize<1)goto done;
            for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){
                const uint32_t *m=layout+k*4;if(!m[3])continue;if(!m[1]||!m[2]||m[1]>(unsigned)maxsize||m[2]>(unsigned)maxsize)goto done;
                unsigned i=0;for(;i<next_count;i++){AvpGLNativeGroupR803 *a=&next[i];if(a->w==m[1]&&a->h==m[2]&&a->count<(unsigned)maxlayers)break;}
                AvpGLNativeGroupR803 *a=&next[i];if(i==next_count){for(unsigned j=0;j<AVP_WORLD_SCENE_IMAGE_SLOTS;j++)a->layers[j]=-1;a->w=m[1];a->h=m[2];a->opaque=1;next_count++;}a->layers[k]=(int)a->count++;
                if(m[0]>=art_words||((art[m[0]]>>(m[3]==1u?16u:24u))&255u)!=255u)a->opaque=0;
            }
            /* R828: high-resolution resident groups need spare layers too.
             * Reserve at most 32 MiB of extra base pixels across fresh groups
             * per rebuild (plus their mip chains). Existing spare capacity is
             * charged against the same budget before allocating new arrays. */
            /* R842: large populated arrays are particularly costly to grow
             * during door animation. Reserve up to 96 MiB of base pixels
             * when a resident high-res group already contains eight layers.
             * Small groups retain the conservative original budget. */
            size_t spare_budget=32u*1024u*1024u;
            if(wire->resident_r825)for(unsigned j=0;j<next_count;j++)
                if(next[j].count>=8u&&(size_t)next[j].w*next[j].h*4u>2u*1024u*1024u){spare_budget=96u*1024u*1024u;break;}
            if(wire->resident_r825)for(unsigned j=0;j<c->native_count;j++){
                const AvpGLNativeGroupR803 *old=&c->native_groups[j];
                size_t extra=(size_t)(old->capacity-old->count)*old->w*old->h*4u;
                spare_budget=extra>=spare_budget?0:spare_budget-extra;
            }
            uint8_t upload[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
            for(unsigned i=0;i<next_count;i++){
                AvpGLNativeGroupR803 *a=&next[i];int best=-1;unsigned overlap=0;
                for(unsigned j=0;j<c->native_count;j++){
                    AvpGLNativeGroupR803 *old=&c->native_groups[j];
                    if(!old->tex||old->w!=a->w||old->h!=a->h||old->capacity<a->count)continue;
                    unsigned common=0;for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)common+=a->layers[k]>=0&&old->layers[k]>=0;
                    if(best<0||common>overlap){best=(int)j;overlap=common;}
                }
                if(best>=0){
                    AvpGLNativeGroupR803 *old=&c->native_groups[best];uint8_t occupied[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
                    a->tex=old->tex;old->tex=0;a->capacity=old->capacity;a->levels_r828=old->levels_r828;c->native_array_reuses++;
                    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(a->layers[k]>=0){
                        if(old->layers[k]>=0){a->layers[k]=old->layers[k];occupied[a->layers[k]]=1;upload[k]=!native_same[k];}
                        else{a->layers[k]=-2;upload[k]=1;}
                    }
                    unsigned free_layer=0;
                    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(a->layers[k]==-2){
                        while(free_layer<a->capacity&&occupied[free_layer])free_layer++;
                        /* count<=capacity and previous active layer indices are
                         * distinct, so a free layer always exists. */
                        a->layers[k]=(int)free_layer;occupied[free_layer]=1;
                    }
                }else{
                    const size_t bytes=(size_t)a->w*a->h*4u;
                    unsigned cap=a->count,limit=(unsigned)maxlayers;
                    if(limit>AVP_WORLD_SCENE_IMAGE_SLOTS)limit=AVP_WORLD_SCENE_IMAGE_SLOTS;
                    const size_t budget=wire->resident_r825?spare_budget:2u*1024u*1024u;
                    if(bytes&&bytes<=budget){
                        unsigned rounded=1;while(rounded<cap&&rounded<limit)rounded*=2;
                        if(rounded==cap&&rounded<limit)rounded*=2;
                        if(wire->resident_r825&&bytes>2u*1024u*1024u&&rounded<4u)rounded=4u;
                        if(wire->resident_r825&&bytes>2u*1024u*1024u&&cap>=8u&&rounded<cap+8u)rounded=cap+8u;
                        if(rounded>limit)rounded=limit;
                        size_t spare=budget/bytes;
                        if(rounded>cap+spare)rounded=cap+(unsigned)spare;
                        if(rounded>cap)cap=rounded;
                    }
                    a->capacity=cap;
                    if(wire->resident_r825)spare_budget-=(size_t)(cap-a->count)*bytes;
                    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(a->layers[k]>=0)upload[k]=1;
                }
            }
            if(layer_mips&&copyimage&&c->native_copy_support_r830>0&&c->native_count){
                retired_r830=malloc((size_t)c->native_count*sizeof(*retired_r830));
                if(retired_r830){retired_count_r830=c->native_count;memcpy(retired_r830,c->native_groups,(size_t)retired_count_r830*sizeof(*retired_r830));}
            }
            if(!retired_r830)for(unsigned i=0;i<c->native_count;i++)if(c->native_groups[i].tex)deltex(1,&c->native_groups[i].tex);
            memcpy(c->native_groups,next,sizeof(next));c->native_count=next_count;
            if(!c->native_fb)genfb(1,&c->native_fb);
            bindfb(0x8d40,c->native_fb);disable(0x0b71);disable(0x0c11);uniform(c->pass,5);
            for(unsigned i=0;i<c->native_count;i++){
                AvpGLNativeGroupR803 *a=&c->native_groups[i];const int fresh=!a->tex;int dirty=0;
                active(0x84c5);
                if(fresh){
                    AVP_GL_STAGE_R866("native texture array allocation");
                    g->gentex(1,&a->tex);g->bindtex(0x8c1a,a->tex);
                    if(layer_mips){
                        unsigned levels=1;for(unsigned dim=a->w>a->h?a->w:a->h;dim>1;dim>>=1)levels++;
                        storage3(0x8c1a,levels,0x8058,a->w,a->h,a->capacity);
                        if(!g->error())a->levels_r828=levels;
                        else{deltex(1,&a->tex);g->gentex(1,&a->tex);g->bindtex(0x8c1a,a->tex);}
                    }
                    if(!a->levels_r828){
                        image3(0x8c1a,0,0x8058,a->w,a->h,a->capacity,0,0x1908,0x1401,NULL);
                        if(g->error()){
                            /* A speculative reserve is not a correctness gate. */
                            if(a->capacity==a->count)goto done;
                            a->capacity=a->count;image3(0x8c1a,0,0x8058,a->w,a->h,a->capacity,0,0x1908,0x1401,NULL);
                            if(g->error())goto done;
                        }
                    }
                    g->param(0x8c1a,0x2801,0x2600);g->param(0x8c1a,0x2800,0x2600);c->native_array_allocs++;
                }
                AVP_GL_STAGE_R866("native texture conversion and copies");
                g->bindtex(0x8c1a,0);g->viewport(0,0,a->w,a->h);
                if(fresh&&a->levels_r828&&retired_r830){
                    for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(a->layers[k]>=0&&native_same[k]){
                        for(unsigned j=0;j<retired_count_r830;j++){
                            const AvpGLNativeGroupR803 *old=&retired_r830[j];
                            if(!old->tex||old->w!=a->w||old->h!=a->h||old->levels_r828!=a->levels_r828||old->layers[k]<0)continue;
                            unsigned mw=a->w,mh=a->h;uint64_t bytes=0;unsigned lev;
                            for(lev=0;lev<a->levels_r828;lev++){
                                copyimage(old->tex,0x8c1a,(int)lev,0,0,old->layers[k],a->tex,0x8c1a,(int)lev,0,0,a->layers[k],(int)mw,(int)mh,1);
                                if(g->error())break;
                                bytes+=(uint64_t)mw*mh*4u;if(mw>1)mw>>=1;if(mh>1)mh>>=1;
                            }
                            /* A partial or failed copy is never considered valid;
                             * the original conversion and mipmap path overwrites it. */
                            if(lev==a->levels_r828){upload[k]=0;c->native_copied_layers_r830++;c->native_copied_levels_r830+=lev;c->native_copy_bytes_r830+=bytes;}
                            break;
                        }
                    }
                }
                for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(a->layers[k]>=0&&upload[k]){attachlayer(0x8d40,0x8ce0,a->tex,0,a->layers[k]);if(checkfb(0x8d40)!=0x8cd5)goto done;uniform(c->source_slot,k);g->draw(4,0,3);dirty++;c->native_layer_updates++;}
                if(g->error())goto done;
                if(dirty){
                    AVP_GL_STAGE_R866("native texture mipmap generation");
                    attachlayer(0x8d40,0x8ce0,0,0,0);
                    int selective=layer_mips&&a->levels_r828&&(unsigned)dirty<a->capacity;
                    if(selective)for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(a->layers[k]>=0&&upload[k]){
                        unsigned view=0;g->gentex(1,&view);
                        textureview(view,0x8c1a,a->tex,0x8058,0,a->levels_r828,(unsigned)a->layers[k],1);
                        if(g->error()){deltex(1,&view);selective=0;break;}
                        g->bindtex(0x8c1a,view);mipmap(0x8c1a);g->bindtex(0x8c1a,0);deltex(1,&view);
                        if(g->error()){selective=0;break;}
                    }
                    if(selective){c->native_mip_layer_updates_r828+=dirty;c->native_mip_layers_avoided_r828+=a->capacity-(unsigned)dirty;}
                    else{g->bindtex(0x8c1a,a->tex);mipmap(0x8c1a);g->bindtex(0x8c1a,0);}
                    c->native_mipmap_builds++;
                }if(g->error())goto done;
            }
            if(retired_r830){for(unsigned j=0;j<retired_count_r830;j++)if(retired_r830[j].tex)deltex(1,&retired_r830[j].tex);free(retired_r830);retired_r830=NULL;retired_count_r830=0;}
            memcpy(c->native_layout,layout,sizeof(c->native_layout));c->native_art_serial=c->art_uploads;c->native_builds++;
        }uniform(c->native_mode,1);
    }
    AVP_GL_STAGE_R866("world framebuffer and query setup");
    bindfb(0x8d40,c->fb);
    if(c->w!=s->width||c->h!=s->height){
        active(0x84c0);g->bindtex(0x0de1,c->tex[2]);g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);g->image(0x0de1,0,0x8058,s->width,s->height,0,0x1908,0x1401,NULL);
        attachtex(0x8d40,0x8ce0,0x0de1,c->tex[2],0);bindrb(0x8d41,c->rb);rbstore(0x8d41,0x81a6,s->width,s->height);attachrb(0x8d40,0x8d00,0x8d41,c->rb);
        if(checkfb(0x8d40)!=0x8cd5||g->error())goto done;
        c->w=s->width;c->h=s->height;
    }
    /* Poll previous queries only when available. No waiting for GPU results. */
    for(unsigned i=0;i<4;i++)if(c->query_pending[i]){
        unsigned ready=0;queryavailable(c->queries[i],0x8867,&ready);
        if(ready){uint64_t ns=0;queryresult(c->queries[i],0x8866,&ns);c->gpu_ns+=ns;c->gpu_samples++;c->query_pending[i]=0;}
    }
    for(unsigned i=0;i<4;i++)if(!c->query_pending[i]){qactive=(int)i;beginquery(0x88bf,c->queries[i]);break;}
    if(qactive<0)c->gpu_query_skips++;
    g->viewport(0,0,s->width,s->height);disable(0x0c11);disable(0x0b71);depthmask(1);cleardepth(1.0);g->clearcolor(0,0,0,1);g->clear(0x4000|0x0100);
    if(c->vision_capture_r832){
        if(!c->vision_tex_r832)g->gentex(1,&c->vision_tex_r832);
        if(!c->vision_tex_r832)goto done;
        if(c->vision_w_r832!=s->width||c->vision_h_r832!=s->height){
            /* Use a spare texture unit and restore the previous buffer binding. */
            active(0x84c6);g->bindtex(0x0de1,c->vision_tex_r832);
            g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
            g->image(0x0de1,0,0x823c,s->width,s->height,0,0x8228,0x1405,NULL);
            g->bindtex(0x0de1,0);active(0x84c0);
            if(g->error())goto done;
            c->vision_w_r832=s->width;c->vision_h_r832=s->height;
        }
        attachtex(0x8d40,0x8ce1,0x0de1,c->vision_tex_r832,0);vision_attached=1;
        const unsigned targets[2]={0x8ce0,0x8ce1},clear[4]={0,0x7f7fffffu,0,0};
        drawbuffers(2,targets);if(checkfb(0x8d40)!=0x8cd5)goto done;
        clearuint(0x1800,1,clear);if(g->error())goto done;
    }
    AVP_GL_STAGE_R866("world scenery draws");
    if(native){
        const int linear=s->filter_mode==AVP_TEXFILTER_BILINEAR;
        const int early=c->native_flat_prog&&!c->native_reference_order,instanced=c->native_wall_prog&&!c->native_reference_order;
        /* Each slot belongs to exactly one live texture array. Build draw
         * bounds once, including split/noncontiguous groups. Keep the same
         * group order and full-draw fallback as R810. */
        int slot_group[AVP_WORLD_SCENE_IMAGE_SLOTS];
        size_t first_span[AVP_WORLD_SCENE_IMAGE_SLOTS]={0},last_span[AVP_WORLD_SCENE_IMAGE_SLOTS]={0},span_n[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
        uint8_t flat_used[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
        for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)slot_group[k]=-1;
        for(unsigned i=0;i<c->native_count;i++)for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(c->native_groups[i].layers[k]>=0)slot_group[k]=(int)i;
        for(unsigned k=0;k<256;k++){
            uint32_t slot=wire->words[wire->words[5]+k*4];
            if(slot<AVP_WORLD_SCENE_IMAGE_SLOTS&&slot_group[slot]>=0)flat_used[slot_group[slot]]=1;
        }
        for(size_t j=0;j<wire->span_count;j++){
            uint32_t slot=wire->words[wire->words[7]+j*15+1];
            if(slot>=AVP_WORLD_SCENE_IMAGE_SLOTS||slot_group[slot]<0)continue;
            unsigned i=(unsigned)slot_group[slot];if(!span_n[i])first_span[i]=j;last_span[i]=j+1;span_n[i]++;
        }
        c->native_span_visits+=wire->span_count;c->native_span_visits_full+=(uint64_t)wire->span_count*c->native_count;
        unsigned order[AVP_WORLD_SCENE_IMAGE_SLOTS],order_n=0;
        uint8_t seen[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
        for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++)if(wire->visible_r823[k]&&slot_group[k]>=0){
            unsigned i=(unsigned)slot_group[k];if(!seen[i]){seen[i]=1;order[order_n++]=i;}
        }
        for(unsigned i=0;i<c->native_count;i++)if(!seen[i])order[order_n++]=i;
        for(int phase=0;phase<2;phase++){
            int pass=early?1-phase:phase;
            if(pass){enable(0x0b71);depthfunc(0x0201);depthmask(1);g->use(instanced?c->native_wall_prog:c->prog);if(instanced){uniform(c->native_wall_tape,0);uniform(c->native_wall_tex,5);}}
            else if(early){enable(0x0b71);depthfunc(0x0202);depthmask(0);g->use(c->native_flat_prog);uniform(c->native_flat_tape,0);uniform(c->native_flat_tex,5);}
            if((!pass&&!early)||(pass&&!instanced))uniform(c->pass,pass);
            for(unsigned oi=0;oi<order_n;oi++){
                unsigned i=order[oi];AvpGLNativeGroupR803 *a=&c->native_groups[i];size_t first=first_span[i],last=last_span[i],n=span_n[i];
                if(pass?!n:!flat_used[i])continue;
                const int opaque=pass&&instanced&&a->opaque&&c->native_wall_opaque_prog;
                if(pass&&instanced){
                    g->use(opaque?c->native_wall_opaque_prog:c->native_wall_prog);
                    uniform(opaque?c->native_wall_opaque_tape:c->native_wall_tape,0);
                    uniform(opaque?c->native_wall_opaque_tex:c->native_wall_tex,5);
                }
                int shader_layers[AVP_WORLD_SCENE_IMAGE_SLOTS];
                for(unsigned k=0;k<AVP_WORLD_SCENE_IMAGE_SLOTS;k++){
                    shader_layers[k]=a->layers[k];const uint32_t *m=layout+k*4;
                    if(shader_layers[k]>=0&&m[3]==1u&&((art[m[0]]>>16)&255u)==255u)shader_layers[k]|=65536;
                }
                active(0x84c5);g->bindtex(0x8c1a,a->tex);uniformv(pass&&instanced?(opaque?c->native_wall_opaque_layers:c->native_wall_layers):early&&!pass?c->native_flat_layers:c->native_layers,AVP_WORLD_SCENE_IMAGE_SLOTS,shader_layers);
                g->param(0x8c1a,0x2801,linear?0x2703:0x2700);g->param(0x8c1a,0x2800,linear?0x2601:0x2600);g->param(0x8c1a,0x2802,pass?0x812f:0x2901);g->param(0x8c1a,0x2803,pass?0x812f:0x2901);if(c->native_max_af>1.0f)paramf(0x8c1a,0x84fe,c->native_effective_af);
                if(pass){
                    /* If a device splits a dimension group into several arrays,
                     * noncontiguous subsets still use the original full draw. */
                    int compact=!c->native_reference_order&&last-first==n;
                    size_t start=compact?first:0,count=compact?n:wire->span_count;
                    if(instanced){uniform(opaque?c->native_wall_opaque_base:c->native_wall_base,(int)start);drawinstanced(5,0,4,(int)count);c->native_wall_vertices+=count*4;c->native_instanced_draws++;if(opaque)c->native_opaque_draws++;else c->native_cutout_draws++;}
                    else{g->draw(4,(int)(start*6),(int)(count*6));c->native_wall_vertices+=count*6;}
                    c->native_wall_vertices_full+=wire->span_count*6;
                }else{if(early){drawinstanced(5,0,4,(int)((s->height+1u)/2u));c->native_early_flat_draws++;}else g->draw(4,0,3);}c->native_draws++;
            }
        }
        g->use(c->prog);depthmask(1);enable(0x0b71);depthfunc(0x0201);uniform(c->native_mode,0);
    }else{
        /* Exact sampling uses the same four-vertex strips as the native
         * filter path, without changing fragment sampling or depth ranks.
         * When occlusion is on, write wall coverage first, then restrict
         * flats to untouched depth. Transparent texels leave depth clear.
         * Painter-order mode must retain flats-first composition. */
        const int strip=!c->exact_reference_order;
        const int early=strip&&s->occlusion_enabled;
        uniform(c->exact_draw,early?2:strip?1:0);
        if(!early){uniform(c->pass,0);if(strip)drawinstanced(5,0,4,(int)s->height);else g->draw(4,0,3);}
        if(s->occlusion_enabled){enable(0x0b71);depthfunc(0x0201);}
        uniform(c->pass,1);
        if(wire->span_count){
            if(strip)drawinstanced(5,0,4,(int)wire->span_count);
            else g->draw(4,0,(int)(wire->span_count*6));
            c->exact_wall_vertices+=wire->span_count*(strip?4u:6u);
            c->exact_wall_vertices_full+=wire->span_count*6u;
        }
        if(early){
            depthmask(0);depthfunc(0x0202);uniform(c->pass,0);drawinstanced(5,0,4,(int)s->height);
            depthfunc(0x0201);depthmask(1);c->exact_depth_first_frames++;
        }
        uniform(c->exact_draw,0);
    }
    AVP_GL_STAGE_R866("actor draws");
    if(wire->sprite_count){
        depthmask(0);uniform(c->pass,2);
        for(size_t i=0;i<wire->sprite_count;){
            const uint32_t *p=wire->words+wire->sprite_start+i*AVP_GL_ACTOR_WORDS_R797;
            size_t end=i+1;
            const int blend=(p[5]&(AVP_GL_ACTOR_IMAGE_R797|2u))==(AVP_GL_ACTOR_IMAGE_R797|2u);
            if(blend){
                /* One GPU-only backdrop copy per actor, not per rank span.
                 * The spans belonging to this actor never overlap. */
                unsigned x1=p[1];
                while(end<wire->sprite_count){
                    const uint32_t *q=wire->words+wire->sprite_start+end*AVP_GL_ACTOR_WORDS_R797;
                    if(q[5]!=p[5]||q[6]!=p[6]||q[0]<x1||q[2]!=p[2]||q[3]!=p[3])break;
                    x1=q[1];end++;
                }
                active(0x84c4);g->bindtex(0x0de1,c->tex[5]);
                if(c->back_w!=s->width||c->back_h!=s->height){
                    g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
                    g->image(0x0de1,0,0x8058,s->width,s->height,0,0x1908,0x1401,NULL);
                    if(g->error())goto done;
                    c->back_w=s->width;c->back_h=s->height;
                }
                int xx=(int)p[0],yy=(int)(s->height-p[3]),ww=(int)(x1-p[0]),hh=(int)(p[3]-p[2]);
                copytex(0x0de1,0,xx,yy,xx,yy,ww,hh);
                if(g->error())goto done;
                c->actor_gpu_copy_bytes+=(uint64_t)ww*hh*4u;
            }else while(end<wire->sprite_count){
                const uint32_t *q=wire->words+wire->sprite_start+end*AVP_GL_ACTOR_WORDS_R797;
                if((q[5]&(AVP_GL_ACTOR_IMAGE_R797|2u))==(AVP_GL_ACTOR_IMAGE_R797|2u))break;
                end++;
            }
            uniform(c->actor_base,(int)(wire->sprite_start+i*AVP_GL_ACTOR_WORDS_R797));g->draw(4,0,(int)((end-i)*6));i=end;
        }
        depthmask(1);
    }
    AVP_GL_STAGE_R866("weapon draws and copies");
    disable(0x0b71);
    if(wire->fp_count){
        uniform(c->pass,3);
        int any_filtered=0;for(size_t i=0;i<wire->fp_count;i++)any_filtered|=(wire->words[wire->fp_start+i*12+11]&10u)!=0u;
        if(wire->words[wire->fp_start+11]&4u){
            /* Combined native OP coverage: one backdrop copy, one shader
             * pass, and the original topmost indexed texel at each tap. */
            unsigned x0=s->width,y0=s->height,x1=0,y1=0;
            for(size_t i=0;i<wire->fp_count;i++){
                const uint32_t *p=wire->words+wire->fp_start+i*12;
                if(p[0]<x0)x0=p[0];
                if(p[1]>x1)x1=p[1];
                if(p[2]<y0)y0=p[2];
                if(p[3]>y1)y1=p[3];
            }
            active(0x84c4);g->bindtex(0x0de1,c->tex[5]);
            if(c->back_w!=s->width||c->back_h!=s->height){
                g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
                g->image(0x0de1,0,0x8058,s->width,s->height,0,0x1908,0x1401,NULL);
                if(g->error())goto done;
                c->back_w=s->width;c->back_h=s->height;
            }
            int xx=(int)x0,yy=(int)(s->height-y1),ww=(int)(x1-x0),hh=(int)(y1-y0);
            copytex(0x0de1,0,xx,yy,xx,yy,ww,hh);if(g->error())goto done;
            c->fp_gpu_copy_bytes+=(uint64_t)ww*hh*4u;
            scissor(xx,yy,ww,hh);enable(0x0c11);
            uniform(c->pass,4);uniform(c->fp_base,(int)wire->fp_start);uniform(c->fp_count,(int)wire->fp_count);g->draw(4,0,3);
            disable(0x0c11);
        }else if(!any_filtered){uniform(c->fp_base,(int)wire->fp_start);g->draw(4,0,(int)(wire->fp_count*6));}
        else for(size_t i=0;i<wire->fp_count;i++){
            const uint32_t *p=wire->words+wire->fp_start+i*12;
            if(p[11]&10u){
                /* Copy only the affected rectangle on the GPU. Sampling an
                 * attached texture would be undefined feedback; the separate
                 * texture also preserves exact integer source-over rounding. */
                active(0x84c4);g->bindtex(0x0de1,c->tex[5]);
                if(c->back_w!=s->width||c->back_h!=s->height){
                    g->param(0x0de1,0x2801,0x2600);g->param(0x0de1,0x2800,0x2600);
                    g->image(0x0de1,0,0x8058,s->width,s->height,0,0x1908,0x1401,NULL);
                    if(g->error())goto done;
                    c->back_w=s->width;c->back_h=s->height;
                }
                int xx=(int)p[0],yy=(int)(s->height-p[3]),ww=(int)(p[1]-p[0]),hh=(int)(p[3]-p[2]);
                copytex(0x0de1,0,xx,yy,xx,yy,ww,hh);
                if(g->error())goto done;
                c->fp_gpu_copy_bytes+=(uint64_t)ww*hh*4u;
            }
            uniform(c->fp_base,(int)(wire->fp_start+i*12));g->draw(4,0,6);
        }
    }
    if(g->error())goto done;
    if(offscreen_only){ok=1;goto done;}
    bindfb(0x8ca8,c->fb);bindfb(0x8ca9,0);g->clearcolor(0,0,0,1);g->clear(0x4000);blit(0,0,s->width,s->height,ox,oy,ox+(int)dw,oy+(int)dh,0x4000,0x2600);ok=!g->error();
done:
    AVP_GL_STAGE_R866("world GL cleanup");
    if(vision_attached){
        const unsigned target=0x8ce0;
        bindfb(0x8d40,c->fb);drawbuffers(1,&target);
        attachtex(0x8d40,0x8ce1,0x0de1,0,0);
    }
    if(retired_r830){for(unsigned j=0;j<retired_count_r830;j++)if(retired_r830[j].tex)deltex(1,&retired_r830[j].tex);free(retired_r830);}
    if(qactive>=0){endquery(0x88bf);c->query_pending[qactive]=1;}
    disable(0x0b71);bindfb(0x8d40,0);bindrb(0x8d41,0);g->use(g->program);if(vs)g->deleteshader(vs);if(fs)g->deleteshader(fs);
    active(0x84c5);g->bindtex(0x8c1a,0);active(0x84c4);g->bindtex(0x0de1,0);active(0x84c3);g->bindtex(0x8c2a,0);active(0x84c2);g->bindtex(0x8c2a,0);active(0x84c1);g->bindtex(0x8c2a,0);active(0x84c0);g->bindtex(0x8c2a,0);bindbuf(0x8c2a,0);g->bindtex(0x0de1,g->tex);
    if(g->error())ok=0;
    if(ok){c->vision_valid_r832=vision_attached;c->frames++;return 1;}
    if(c->prog)delprog(c->prog);
    if(c->native_flat_prog)delprog(c->native_flat_prog);
    if(c->native_wall_prog)delprog(c->native_wall_prog);
    if(c->native_wall_opaque_prog)delprog(c->native_wall_opaque_prog);
    if(c->fb)delfb(1,&c->fb);
    if(c->rb)delrb(1,&c->rb);
    for(unsigned i=0;i<c->native_count;i++)deltex(1,&c->native_groups[i].tex);
    if(c->native_fb)delfb(1,&c->native_fb);
    if(c->vision_tex_r832)deltex(1,&c->vision_tex_r832);
    for(unsigned i=0;i<AVP_GL_WEAPON_CACHE_R842;i++){deltex(1,&c->weapons_r842[i].tex);delbuf(1,&c->weapons_r842[i].buf);}
    deltex(6,c->tex);delbuf(4,c->buf);delquery(4,c->queries);avp_gl_direct_cache_forget_r792(c);
unbind:avp_gl_native_unbind(g);return 0;
}
static inline int avp_gl_direct_draw_r792(AvpGLPresent *g,AvpGLDirectCacheR792 *c,const AvpWorldScenePacket *s,const AvpGLDirectWireR792 *wire,int ox,int oy,unsigned dw,unsigned dh){
    return avp_gl_direct_draw_impl_r793(g,c,s,wire,ox,oy,dw,dh,0);
}
#endif
