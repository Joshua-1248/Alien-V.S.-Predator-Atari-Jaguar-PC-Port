/* Exercise production ray capture and both shared point-sampled GPU span
 * encoders using original April maps, profiles and starts. Images are dummy
 * metadata, not framebuffer parity or a hardware GPU test. */
#include "../../jaguar/avp_gpu/software_renderer.c"
#include "../prototype_levels_r873.h"
#include "../../pc_host/src/pc_gl_span_commands_r792.h"
#include "../../pc_host/include/pc/pc_vulkan_wall_layers.h"
#include "../../pc_host/include/pc/pc_hi_res_textures.h"
#include <assert.h>
#include <stdio.h>
int avp_gpu_wall_texture_file(unsigned l,u8 w,unsigned *f){(void)l;(void)w;(void)f;return 0;}
int avp_gpu_flat_texture_file(unsigned l,u8 w,unsigned *f){return avp_gpu_wall_texture_file(l,w,f);}
int avp_gpu_wall_notice_index(unsigned l,u8 w,unsigned *f){return avp_gpu_wall_texture_file(l,w,f);}
int avp_gpu_wall_window_pair_file(unsigned l,u8 w,unsigned *f){return avp_gpu_wall_texture_file(l,w,f);}
unsigned avp_gpu_flat_texture_rotation(unsigned l,u8 w){(void)l;(void)w;return 0;}
int avp_gpu_retail_wall_intensity_delta(double d){(void)d;return 0;}
static unsigned long long checks,frames,spans,half_hits,near_skips;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);abort();}}while(0)
static void alpha_test(void){
    uint8_t rgb[12]={17,22,33,44,55,66,77,88,99,11,12,13},copy[12],maskrgb[12]={0};
    uint8_t alpha[4]={255,0,0,255};AvpGpuRgbImage art={2,2,rgb,NULL,malloc(4)};
    CHECK(art.alpha);memcpy(art.alpha,alpha,4);memcpy(copy,rgb,12);
    AvpHiresApertureR869 p={0};CHECK(!avp_pc_aperture_owns_coverage_r891(&art,&p));CHECK(art.alpha);
    CHECK(avp_hr_explicit_profile_r870(&p,maskrgb,alpha,2,2));
    CHECK(avp_pc_aperture_owns_coverage_r891(&art,&p));CHECK(!art.alpha);CHECK(!memcmp(rgb,copy,12));free(p.edges);
    /* A malformed multi-interval mask is not allowed to strip image alpha. */
    uint8_t bad[3]={0,255,0},brgb[9]={0};p=(AvpHiresApertureR869){0};art.alpha=malloc(4);CHECK(art.alpha);
    CHECK(!avp_hr_explicit_profile_r870(&p,brgb,bad,1,3));CHECK(!avp_pc_aperture_owns_coverage_r891(&art,&p));CHECK(art.alpha);free(art.alpha);
    CHECK((size_t)63*1254*1254*4<AVP_PC_HI_RES_MEMORY_LIMIT_R891);
}
static void uv_test(void){
    for(unsigned ref=0;ref<2;ref++)for(unsigned i=0;i<65536;i++){
        double tc=(i+.5)/65536.;int tx=(int)(tc*128),col;
        unsigned wall=104u+128u*ref;
        if(ref)tx=127-tx;
        int occupied=avp_gpu_maze2_singles_source_col(tx,ref,&col);
        CHECK(avp_hr_absent_single_r891(wall,tc)==!occupied);
        if(occupied){CHECK(fabs(avp_wall_filter_u_r891(tc,col,col,128,ref,13)-tc)<1e-12);
                     CHECK(fabs(avp_wall_filter_u_r891(tc,col,0,1254,ref,13)-tc)<1e-12);}
    }
}
static void frame(AvpAvpGpuState *s,AvpWorldScenePacket *p,const uint8_t *maze,unsigned level,unsigned xraw,unsigned yraw,unsigned angle){
    CHECK(avp_gpu_trace_world_rays(s,maze,64,64,xraw,yraw,angle,level,0,p->width,p->height,p));
    ++frames;
    int near=0;
    for(unsigned x=0;x<p->width;x++)for(unsigned i=0;i<p->columns[x].count;i++){
        const AvpWorldRayHit *h=&p->hits[(size_t)x*p->hit_capacity_per_column+i];
        CHECK(h->clip_lo<=h->clip_hi);CHECK(!avp_hr_absent_single_r891(h->wall,h->texture_fraction));
        CHECK(p->wall_image[h->wall]<63u);
        if(((h->wall>>3)&15)==13)half_hits++;
        if(avp_gpu_maze2_project_wall_height(h->distance,p->height)>32768)near=1;
    }
    /* Existing exact span encoder has a documented 32768-row limit. */
    if(near){++near_skips;return;}
    AvpVkWallLayers l={0};AvpGLSpanCommandsR792 c={0};
    CHECK(avp_vk_wall_layers_build(p,&l));CHECK(avp_gl_span_commands_r792(p,&c));
    CHECK(l.span_count==c.count);
    for(unsigned i=0;i<l.span_count;i++){
        const AvpVkWallLayerSpan *a=&l.spans[i];const AvpGLSpanR792 *b=&c.spans[i];
        CHECK(a->column==b->column);CHECK(a->source_slot==b->slot);CHECK(a->top==b->top);CHECK(a->bottom==b->bottom);
        CHECK(a->source_x==(b->xpair&65535u));CHECK(a->source_x==(b->xpair>>16));CHECK(b->xweight==0);
        ++spans;
    }
    avp_vk_wall_layers_dispose(&l);avp_gl_span_commands_dispose_r792(&c);
}
int main(int argc,char **argv){
    CHECK(argc==2);alpha_test();uv_test();AvpAvpGpuState *s=calloc(1,sizeof(*s));AvpProtoLevelR873 *m=malloc(sizeof(*m));
    CHECK(s&&m);uint8_t lut[12*512],pixel[3]={1,2,3},maze[32768];char path[4096];
    AvpGpuRgbImage hd[74]={0};AvpHiresApertureR869 masks[74]={0};float edges[13][256];int enabled=0;
    snprintf(path,sizeof path,"%s/1994-04-08/original_textures",argv[1]);
    CHECK(avp_proto_crc_read_r873(path,"window_pairs_r889.bin",&s->window_pairs[0][0],3328,0xa45f9604u));memset(s->window_pair_loaded,1,13);
    for(unsigned i=0;i<63;i++){s->panel_tex[i]=(AvpGpuRgbImage){128,128,pixel,NULL,NULL};hd[i]=(AvpGpuRgbImage){1254,1254,pixel,NULL,NULL};unsigned slot;if(avp_april_window_slot_r889(i,&slot)){for(unsigned j=0;j<256;j++)edges[slot-74][j]=(float)(int8_t)s->window_pairs[slot-74][j];masks[i]=(AvpHiresApertureR869){128,edges[slot-74],0};}}
    s->host_prototype_material_r874=lut;s->host_prototype_group_r889=1;s->host_world_tex=hd;s->host_world_tex_enabled=&enabled;s->host_widescreen_fov=1;
    for(unsigned l=1;l<=12;l++){
        CHECK(avp_proto_load_april_r873(argv[1],l,m));memcpy(lut+(l-1)*512,m->lut,512);memcpy(maze,m->maze+8,32768);
        for(unsigned c=0;c<4096;c++)for(unsigned f=0;f<4;f++)if(maze[c*8+f]==128)maze[c*8+f]=0;
        for(unsigned mode=0;mode<3;mode++){
            enabled=mode!=0;s->host_world_apertures_r869=mode==2?masks:NULL;
            AvpWorldScenePacket p={0};CHECK(avp_world_scene_init(&p,mode?640:320,mode?360:228));
            for(unsigned phase=0;phase<2;phase++){
                for(unsigned c=0;c<4096;c++){maze[c*8+6]=phase?32:m->maze[8+c*8+6];maze[c*8+7]=phase?32:m->maze[8+c*8+7];}
                for(unsigned a=0;a<8;a++)frame(s,&p,maze,l,m->start_x,m->start_y,m->start_angle+a*0x20000000u);
                /* Aim directly at at least one real authored face of each
                 * kind and reflection, from the current cell. */
                unsigned seen[32]={0};const uint32_t heading[4]={0x80000000u,0x40000000u,0,0xc0000000u};
                for(unsigned cell=0;cell<4096;cell++)for(unsigned f=0;f<4;f++){
                    unsigned wall=maze[cell*8+f],type=(wall>>3)&15u,key=type+((wall&128u)?16u:0u);
                    if(type<3||type==12||seen[key])continue;
                    seen[key]=1;
                    unsigned xx=(cell%64u)*65536u+32768u,yy=(cell/64u)*65536u+32768u;
                    frame(s,&p,maze,l,xx,yy,heading[f]);
                }
            }
            avp_world_scene_invalidate(&p);CHECK(!avp_world_scene_complete(&p));for(unsigned i=0;i<74;i++)CHECK(!p.aperture_r869[i]);avp_world_scene_destroy(&p);
        }
    }
    CHECK(half_hits>0);free(m);free(s);printf("PASS: %llu frames, %llu exact point span comparisons, %llu half-wall hits, %llu near-depth skips, %llu assertions\n",frames,spans,half_hits,near_skips,checks);return 0;
}
