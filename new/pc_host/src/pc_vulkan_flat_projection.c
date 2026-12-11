/* RE47 R355: exact source coordinate lookup for Jaguar floors/ceilings.
 * The original host Software row raster remains authoritative; this module
 * never uploads/reads a CPU-rendered color or changes production rendering. */
#include "pc/pc_vulkan_flat_projection.h"
#include "pc_gl_bilinear_r785.h"
#include "jaguar/avp_gpu/bridge.h"
#include "jaguar/avp_gpu/host_distance.h"
#include "jaguar/avp_gpu/floor_cell_sampling.h"
#include "jaguar/avp_gpu/texture_filter.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <pthread.h>
#endif

static void flat_write(uint8_t *p,uint32_t v)
{
    for(unsigned i=0;i<4u;i++)p[i]=(uint8_t)(v>>(i*8u));
}
static uint32_t flat_read(const uint8_t *p)
{
    return (uint32_t)p[0]|((uint32_t)p[1]<<8u)|
           ((uint32_t)p[2]<<16u)|((uint32_t)p[3]<<24u);
}
void avp_vk_flat_projection_dispose(AvpVkFlatProjection *flat)
{
    if(flat){free(flat->data);memset(flat,0,sizeof(*flat));}
}
static int flat_header(const uint8_t *wire,size_t bytes,
                       uint32_t *w,uint32_t *h)
{
    uint32_t width,height;
    if(!wire||bytes<AVP_VK_FLAT_HEADER_BYTES ||
       flat_read(wire)!=AVP_VK_FLAT_MAGIC ||
       flat_read(wire+4u)!=AVP_VK_FLAT_VERSION ||
       flat_read(wire+16u)!=AVP_VK_FLAT_PIXEL_BYTES ||
       flat_read(wire+20u)!=AVP_VK_FLAT_HEADER_BYTES ||
       flat_read(wire+28u)!=0u)return 0;
    width=flat_read(wire+8u);height=flat_read(wire+12u);
    if(!width||!height||width>AVP_WORLD_SCENE_MAX_WIDTH||
       height>AVP_WORLD_SCENE_MAX_HEIGHT ||
       (uint64_t)width*height*AVP_VK_FLAT_PIXEL_BYTES+
         AVP_VK_FLAT_HEADER_BYTES!=(uint64_t)bytes ||
       bytes>AVP_VK_FLAT_MAX_BYTES)return 0;
    if(w)*w=width;
    if(h)*h=height;
    return 1;
}
int avp_vk_flat_projection_get(const uint8_t *wire,size_t bytes,
                                uint32_t x,uint32_t y,AvpVkFlatTexel *out)
{
    uint32_t w,h;const uint8_t *p;
    if(!out||!flat_header(wire,bytes,&w,&h)||x>=w||y>=h)return 0;
    p=wire+AVP_VK_FLAT_HEADER_BYTES+((size_t)y*w+x)*16u;
    out->slot=flat_read(p);out->source_x=flat_read(p+4u);
    out->source_y=flat_read(p+8u);out->cry_shade=(int32_t)flat_read(p+12u);
    return 1;
}
int avp_vk_flat_projection_validate(const uint8_t *wire,size_t bytes,
                                     const AvpWorldScenePacket *scene)
{
    uint32_t w,h,active=0u;
    if(!scene||!flat_header(wire,bytes,&w,&h)||
       w!=scene->width||h!=scene->height ||
       !avp_world_scene_complete(scene))return 0;
    for(size_t i=0u,count=(size_t)w*h;i<count;i++){
        const uint8_t *p=wire+AVP_VK_FLAT_HEADER_BYTES+i*16u;
        uint32_t slot=flat_read(p);
        if(slot==AVP_VK_FLAT_NO_IMAGE){
            if(flat_read(p+4u)||flat_read(p+8u)||flat_read(p+12u))return 0;
            continue;
        }
        if(slot>=AVP_WORLD_SCENE_PANELS ||
           scene->image[slot].encoding==AVP_WORLD_IMAGE_ABSENT ||
           (scene->image[slot].encoding!=AVP_WORLD_IMAGE_CRY16_ALPHA8 &&
            scene->image[slot].encoding!=AVP_WORLD_IMAGE_RGB8_ALPHA8) ||
           flat_read(p+4u)>=scene->image[slot].width ||
           flat_read(p+8u)>=scene->image[slot].height ||
           (int32_t)flat_read(p+12u)<-255 ||
           (int32_t)flat_read(p+12u)>255)return 0;
        active++;
    }
    return active==flat_read(wire+24u);
}
/* R713: source projection rows are independent. Each worker retains the
 * original repeated-double-addition ray arithmetic and owns disjoint rows.
 * Every record is written completely, including the absent-reference payload.
 * No shared counters or source state are written by the workers. */
/* R778: derive the immutable per-material metadata once per projection.
 * Invalid metadata is deferred until sampled, matching the original loop. */
#define AVP_FLAT_BAD_IMAGE_R778 (UINT32_MAX-1u)
typedef struct AvpFlatMaterialR778 {
    uint32_t slot,width,height,rotation;
} AvpFlatMaterialR778;
static void flat_materials_r778(const AvpWorldScenePacket *s,
                                AvpFlatMaterialR778 materials[256])
{
    for(unsigned i=0;i<256u;i++){
        AvpFlatMaterialR778 m={AVP_VK_FLAT_NO_IMAGE,0u,0u,0u};
        uint32_t slot=s->flat_image[i];
        if(slot<AVP_WORLD_SCENE_PANELS &&
           s->image[slot].encoding!=AVP_WORLD_IMAGE_ABSENT){
            uint32_t w=s->image[slot].width,h=s->image[slot].height;
            if(!w||!h||w>8192u||h>8192u||
               (s->image[slot].encoding!=AVP_WORLD_IMAGE_CRY16_ALPHA8 &&
                s->image[slot].encoding!=AVP_WORLD_IMAGE_RGB8_ALPHA8))
                m.slot=AVP_FLAT_BAD_IMAGE_R778;
            else {
                m.slot=slot;m.width=w;m.height=h;
                if(w==h && s->flat_rotation[i]<=3u)m.rotation=s->flat_rotation[i];
            }
        }
        materials[i]=m;
    }
}
typedef struct AvpFlatProjectionBand {
    const AvpWorldScenePacket *scene;
    const AvpFlatMaterialR778 *materials;
    uint8_t *data;
    uint32_t y0,y1,active;
    uint8_t seen[AVP_WORLD_SCENE_IMAGE_SLOTS];
    int ok,bilinear;
} AvpFlatProjectionBand;
static void flat_write_absent_r777(uint8_t *p,int bilinear)
{
    if(bilinear){const AvpGLBilinearR785 r={0,0,0,AVP_GL_BILINEAR_VOID_R785};memcpy(p,&r,sizeof(r));}
    else {flat_write(p,AVP_VK_FLAT_NO_IMAGE);memset(p+4u,0,12u);}
}
static void avp_flat_projection_band(AvpFlatProjectionBand *job)
{
    const AvpWorldScenePacket *s=job->scene;
    uint8_t *data=job->data;
    const size_t header=job->bilinear?0u:AVP_VK_FLAT_HEADER_BYTES;
    for(uint32_t y=job->y0;y<job->y1;y++){
        double row=((double)y+0.5)*228.0/(double)s->height-
            (s->editor_world_only?s->editor_pitch*228.0*0.52:0.0);
        int ceiling=row<114.0;
        double perp;
        if(!avp_host_flat_row_depth(row,(int)s->draw_distance_mode,&perp)){
            for(uint32_t x=0u;x<s->width;x++){
                uint8_t *p=data+header+((size_t)y*s->width+x)*16u;
                flat_write_absent_r777(p,job->bilinear);
            }
            continue;
        }
        int shade=avp_host_fog_shade_delta(
            avp_gpu_retail_flat_intensity_delta(
                avp_host_fog_distance(perp,(int)s->fog_distance_mode)),
            (int)s->disable_fog);
        if(shade<-255||shade>255)return;
        /* Mirrors avp_floor_rows' repeated double additions, not an x*step
         * shortcut that can differ at exact cell/texel boundaries. */
        double lefttan=(0.5-(double)s->width*0.5)/s->focal+s->stereo_shift;
        double step=1.0/s->focal;
        double wx=s->camera_x+(s->forward_x+s->right_x*lefttan)*perp;
        double wy=s->camera_y+(s->forward_y+s->right_y*lefttan)*perp;
        double wxstep=s->right_x*step*perp;
        double wystep=s->right_y*step*perp;
        for(uint32_t x=0u;x<s->width;x++,wx+=wxstep,wy+=wystep){
            int cx,cy;
            uint8_t *p=data+header+((size_t)y*s->width+x)*16u;
            if(!avp_gpu_floor_valid_cell(wx,wy,s->map_width,s->map_height,
                                         &cx,&cy)){flat_write_absent_r777(p,job->bilinear);continue;}
            uint8_t flat=s->maze[((size_t)cy*s->map_width+(size_t)cx)*8u+
                                  (ceiling?4u:5u)];
            const AvpFlatMaterialR778 *m=&job->materials[flat];
            uint32_t slot=m->slot;
            if(slot>=AVP_WORLD_SCENE_PANELS){
                if(slot==AVP_FLAT_BAD_IMAGE_R778)return;
                flat_write_absent_r777(p,job->bilinear);continue;
            }
            uint32_t tw=m->width,th=m->height;
            double ux=wx-(double)cx,uy=wy-(double)cy;
            if(job->bilinear){
                double u=ux,v=uy;
                switch(m->rotation){
                case 1:u=uy;v=1.0-ux;break;
                case 2:u=1.0-ux;v=1.0-uy;break;
                case 3:u=1.0-uy;v=ux;break;
                default:break;
                }
                AvpGLBilinearR785 r;
                if(!avp_gl_bilinear_record_r785(&r,slot,tw,th,u,v,1,shade))return;
                memcpy(p,&r,sizeof(r));job->seen[slot]=1u;job->active++;continue;
            }
            int tx=(int)(ux*tw),ty=(int)(uy*th);
            if(m->rotation){
                int ox=tx,oy=ty;
                switch(m->rotation){
                case 1:tx=oy;ty=(int)th-1-ox;break;
                case 2:tx=(int)tw-1-ox;ty=(int)th-1-oy;break;
                case 3:tx=(int)tw-1-oy;ty=ox;break;
                default:break;
                }
            }
            /* Never upload an out-of-range texel address to the shader. */
            if(tx<0||ty<0||(uint32_t)tx>=tw||(uint32_t)ty>=th)return;
            flat_write(p,slot);flat_write(p+4u,(uint32_t)tx);
            flat_write(p+8u,(uint32_t)ty);flat_write(p+12u,(uint32_t)shade);
            job->seen[slot]=1u;
            job->active++;
        }
    }
    job->ok=1;
}
#if !defined(_WIN32)
static void *avp_flat_projection_thread(void *opaque)
{
    avp_flat_projection_band((AvpFlatProjectionBand*)opaque);
    return NULL;
}
#endif
static int flat_projection_build_impl(const AvpWorldScenePacket *s,
                                  AvpVkFlatProjection *out, uint8_t *used_slots,int bilinear)
{
    size_t bytes;uint8_t *data;uint8_t seen[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
    uint32_t active=0u,slots=0u;
    if(!out||out->data||out->bytes||out->pixels||out->source_pixels||
       out->source_slots || !s || !avp_world_scene_complete(s) ||
       !s->width||!s->height||!s->maze||
       s->width>AVP_WORLD_SCENE_MAX_WIDTH||
       s->height>AVP_WORLD_SCENE_MAX_HEIGHT ||
       s->map_width>AVP_WORLD_SCENE_MAX_MAP_DIM||
       s->map_height>AVP_WORLD_SCENE_MAX_MAP_DIM ||
       s->maze_capacity<(size_t)s->map_width*s->map_height*8u ||
       !isfinite(s->camera_x)||!isfinite(s->camera_y)||
       !isfinite(s->forward_x)||!isfinite(s->forward_y)||
       !isfinite(s->right_x)||!isfinite(s->right_y)||
       !isfinite(s->focal)||s->focal<=0.0||
       !isfinite(s->stereo_shift)||!isfinite(s->editor_pitch) ||
       (bilinear?(!(s->filter_mask&(1u<<AVP_FILTER_GEOMETRY))||s->filter_mode!=AVP_TEXFILTER_BILINEAR||s->anisotropic_taps>1u):
        ((s->filter_mask&(1u<<AVP_FILTER_GEOMETRY)) && (s->filter_mode||s->anisotropic_taps>1u))))return 0;
    const size_t header=bilinear?0u:AVP_VK_FLAT_HEADER_BYTES;
    if((uint64_t)s->width*s->height*AVP_VK_FLAT_PIXEL_BYTES+
       header>AVP_VK_FLAT_MAX_BYTES)return 0;
    bytes=header+(size_t)s->width*s->height*16u;
    data=(uint8_t*)malloc(bytes);
    if(!data)return 0;
    if(!bilinear){
    flat_write(data,AVP_VK_FLAT_MAGIC);
    flat_write(data+4u,AVP_VK_FLAT_VERSION);
    flat_write(data+8u,s->width);flat_write(data+12u,s->height);
    flat_write(data+16u,AVP_VK_FLAT_PIXEL_BYTES);
    flat_write(data+20u,AVP_VK_FLAT_HEADER_BYTES);
    flat_write(data+28u,0u);
    }
    /* Match the existing shared source-world worker policy. A failed worker
     * launch runs its row band inline; all started workers are joined before
     * checking results or disposing the tape. */
    AvpFlatMaterialR778 materials[256];
    flat_materials_r778(s,materials);
    AvpFlatProjectionBand jobs[4]={{0}};
    unsigned n=1u;
#if !defined(_WIN32)
    pthread_t threads[4];
    int started[4]={0};
    if((uint64_t)s->width*s->height>=262144u)n=4u;
    const char *override=getenv("AVP_HYBRID_SOURCE_THREADS");
    if(override&&strcmp(override,"1")==0)n=1u;
    else if(override&&strcmp(override,"4")==0)n=4u;
    if(s->height<n)n=1u;
#endif
    for(unsigned i=0u;i<n;i++){
        jobs[i].scene=s;jobs[i].data=data;jobs[i].materials=materials;jobs[i].bilinear=bilinear;
        jobs[i].y0=(uint32_t)((uint64_t)i*s->height/n);
        jobs[i].y1=(uint32_t)((uint64_t)(i+1u)*s->height/n);
    }
#if !defined(_WIN32)
    for(unsigned i=1u;i<n;i++){
        if(pthread_create(&threads[i],NULL,avp_flat_projection_thread,&jobs[i])==0)
            started[i]=1;
        else avp_flat_projection_band(&jobs[i]);
    }
#endif
    avp_flat_projection_band(&jobs[0]);
#if !defined(_WIN32)
    for(unsigned i=1u;i<n;i++)if(started[i])
        (void)pthread_join(threads[i],NULL);
#endif
    for(unsigned i=0u;i<n;i++){
        if(!jobs[i].ok)goto fail;
        active+=jobs[i].active;
        for(uint32_t slot=0u;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++)
            if(jobs[i].seen[slot]&&!seen[slot]){seen[slot]=1u;slots++;}
    }
    if(!bilinear)flat_write(data+24u,active);
    out->data=data;out->bytes=bytes;
    out->pixels=s->width*s->height;
    out->source_pixels=active;out->source_slots=slots;
    /* Merge into the caller mask only after successful construction. */
    if(used_slots)for(uint32_t slot=0u;slot<AVP_WORLD_SCENE_IMAGE_SLOTS;slot++)
        if(seen[slot])used_slots[slot]=1u;
    return 1;
fail:
    free(data);return 0;
}

int avp_vk_flat_projection_build_with_slots(const AvpWorldScenePacket *s,AvpVkFlatProjection *out,uint8_t *used_slots)
{
    return flat_projection_build_impl(s,out,used_slots,0);
}
int avp_gl_flat_bilinear_build_r785(const AvpWorldScenePacket *s,AvpGLFlatBilinearR785 *out)
{
    AvpVkFlatProjection temp={0};
    if(!out||out->records||out->count||out->source_pixels||out->source_slots||
       !flat_projection_build_impl(s,&temp,NULL,1))return 0;
    out->records=(AvpGLBilinearR785*)temp.data;out->count=temp.pixels;
    out->source_pixels=temp.source_pixels;out->source_slots=temp.source_slots;
    return 1;
}
void avp_gl_flat_bilinear_dispose_r785(AvpGLFlatBilinearR785 *out)
{
    if(out){free(out->records);memset(out,0,sizeof(*out));}
}
int avp_vk_flat_projection_build(const AvpWorldScenePacket *s, AvpVkFlatProjection *out)
{
    return avp_vk_flat_projection_build_with_slots(s,out,NULL);
}
