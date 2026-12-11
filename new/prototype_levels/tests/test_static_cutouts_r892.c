/* Real mask PNG and shared software layout / GPU span coverage regression. */
#define main old_sweep_main_r891
#include "test_render_sweep_r891.c"
#undef main
static void mask_coverage(AvpGpuRgbImage *im,AvpHiresApertureR869 *p){
    unsigned w=(unsigned)im->width,h=(unsigned)im->height;
    unsigned max=0;
    for(unsigned x=0;x<w;x++){
        unsigned n=0;int prev=0;
        for(unsigned y=0;y<h;y++){int hole=im->alpha[(size_t)y*w+x]<128;if(hole&&!prev)n++;prev=hole;}
        if(n>max)max=n;
    }
    CHECK(max==6);CHECK(p->runs_r892==max);
    for(unsigned type=3;type<=15;type++){
        if(!avp_hr_static_cutout_r892(type))continue;
        for(unsigned ref=0;ref<2;ref++)for(unsigned x=0;x<w;x++){
            double tc=(x+.5)/w;unsigned sx=type==13?x:ref?w-1-x:x;
            unsigned wall=type*8u+ref*128u;AvpHiresLayoutR869 g;
            CHECK(avp_hr_layout_r869(p,wall,0,tc,&g));
            int absent=type==13&&(ref?tc<.5:tc>=.5);
            CHECK(g.count<=AVP_HR_MAX_RUNS_R892+1u);
            if(absent){CHECK(g.visibility==1&&g.count==0);continue;}
            for(unsigned y=0;y<h;y++){
                int covered=0;
                for(unsigned k=0;k<g.count;k++)covered+=y>=(unsigned)avp_hr_edge_r869(0,h,g.spans[k].top)&&y<(unsigned)avp_hr_edge_r869(0,h,g.spans[k].bottom);
                CHECK(covered==(im->alpha[(size_t)y*w+sx]>=128));
            }
        }
    }
}
static void packet_coverage(AvpGpuRgbImage *im,AvpHiresApertureR869 *profile,int ref){
    const unsigned w=(unsigned)im->width,h=(unsigned)im->height;
    AvpAvpGpuState *s=calloc(1,sizeof *s);CHECK(s);
    unsigned char lut[12*512],maze[8]={0};memset(lut,255,sizeof lut);unsigned wall=24u+(ref?128u:0u);lut[wall]=41;lut[1]=1;
    AvpGpuRgbImage hd[74]={0};AvpHiresApertureR869 profiles[74]={0};int enabled=1;
    uint8_t *pixel=malloc(128u*128u*3u);CHECK(pixel);memset(pixel,77,128u*128u*3u);s->panel_tex[1]=(AvpGpuRgbImage){128,128,pixel,NULL,NULL};s->panel_tex[41]=s->panel_tex[1];
    hd[41]=*im;hd[41].alpha=NULL;profiles[41]=*profile;
    s->host_world_tex=hd;s->host_world_apertures_r869=profiles;s->host_world_tex_enabled=&enabled;
    s->host_prototype_material_r874=lut;s->host_prototype_group_r889=1;
    AvpWorldScenePacket p={0};CHECK(avp_world_scene_init(&p,w,h));CHECK(avp_world_scene_begin(&p,s,maze,1,1,1,.5,.5,1,0,0,1,32));
    /* Front image spans exactly the framebuffer; back wall is half as tall.
     * Check clip envelope plus the real front spans, never alpha compositing. */
    double dist=128.0/228.0;int y0,y1,back0,back1;
    CHECK(avp_gpu_maze2_centered_wall_bounds(h,avp_gpu_maze2_project_wall_height(dist,h),&y0,&y1));CHECK(y0==0&&y1==(int)h);
    CHECK(avp_gpu_maze2_centered_wall_bounds(h,avp_gpu_maze2_project_wall_height(dist*2,h),&back0,&back1));
    for(unsigned x=0;x<w;x++){
        double tc=(x+.5)/w;PcRayHit hit={dist,tc,(u8)wall,0,1,1,0,(int)h AVP_R428_FRESH_DEPTH_INIT};int lo=0,hi=(int)h;
        AvpHiresLayoutR869 g;CHECK(pc_hr_layout_r869(s,1,wall,0,tc,&g));
        CHECK(avp_world_scene_hit(&p,x,dist,tc,wall,0,1,!g.visibility,0,h));
        if(g.visibility){CHECK(pc_portal_aperture(s,1,&hit,h,&lo,&hi));CHECK(avp_world_scene_hit(&p,x,dist*2,tc,1,0,1,1,lo,hi));}
        avp_world_scene_end_column(&p,x,dist);
    }
    AvpVkWallLayers layers={0};AvpGLSpanCommandsR792 gl={0};CHECK(avp_vk_wall_layers_build(&p,&layers));CHECK(avp_gl_span_commands_r792(&p,&gl));CHECK(layers.span_count==gl.count);
    for(unsigned i=0;i<layers.span_count;i++){
        const AvpVkWallLayerSpan *a=&layers.spans[i];const AvpGLSpanR792 *b=&gl.spans[i];
        CHECK(a->column==b->column&&a->source_slot==b->slot&&a->top==b->top&&a->bottom==b->bottom);
        CHECK(a->source_x==(b->xpair&65535u)&&a->source_x==(b->xpair>>16));
    }
    for(unsigned x=0;x<w;x++)for(unsigned y=0;y<h;y++){
        unsigned sx=ref?w-1-x:x,slot,tx,ty;int shade;
        int visible=avp_vk_wall_layers_lookup(&layers,x,y,&slot,&tx,&ty,&shade);
        int solid=im->alpha[(size_t)y*w+sx]>=128;
        if(solid){CHECK(visible&&slot==41&&tx==sx&&ty==y);}
        else if((int)y>=back0&&(int)y<back1){CHECK(visible&&slot==1);}
        else CHECK(!visible);
    }
    /* Run the real software draw code, in both near-first depth and
     * painter order. Compare final depth ownership AND point-sampled RGB. */
    AvpJaguarFramebuffer fb={w,h,calloc((size_t)w*h,sizeof(u32))};
    AvpMaze2Occlusion depth={0};CHECK(fb.pixels);CHECK(avp_gpu_maze2_occlusion_ensure(&depth,w,h));
    for(unsigned order=0;order<2;order++){
        memset(fb.pixels,0,(size_t)w*h*sizeof(u32));avp_gpu_maze2_occlusion_clear(&depth);
        for(unsigned x=0;x<w;x++){
            double tc=(x+.5)/w;PcRayHit front={dist,tc,(u8)wall,0,1,1,0,(int)h AVP_R428_FRESH_DEPTH_INIT};
            PcRayHit back={dist*2,tc,1,0,1,1,0,(int)h AVP_R428_FRESH_DEPTH_INIT};
            AvpHiresLayoutR869 g;CHECK(pc_hr_layout_r869(s,1,wall,0,tc,&g));
            if(g.visibility)CHECK(pc_portal_aperture(s,1,&front,h,&back.clip_lo,&back.clip_hi));
            if(order&&g.visibility)draw_hit_column(s,&fb,x,&back,1,0,&depth);
            draw_hit_column(s,&fb,x,&front,1,g.visibility!=0,&depth);
            if(!order&&g.visibility)draw_hit_column(s,&fb,x,&back,1,0,&depth);
        }
        for(unsigned x=0;x<w;x++)for(unsigned y=0;y<h;y++){
            unsigned sx=ref?w-1-x:x;size_t at=(size_t)y*w+x;const uint8_t *color=im->rgb+((size_t)y*w+sx)*3u;
            if(im->alpha[(size_t)y*w+sx]>=128){CHECK(depth.depth[at]==(float)dist);CHECK(fb.pixels[at]==rgb(color[0],color[1],color[2]));}
            else if((int)y>=back0&&(int)y<back1){CHECK(depth.depth[at]==(float)(dist*2));CHECK(fb.pixels[at]==rgb(77,77,77));}
            else {CHECK(depth.depth[at]==FLT_MAX);CHECK(!fb.pixels[at]);}
        }
    }
    avp_gpu_maze2_occlusion_destroy(&depth);free(fb.pixels);free(pixel);
    printf("PASS: reflection %d, %u GPU spans, %u rows, two software draw orders\n",ref,layers.span_count,layers.row_count);
    avp_gl_span_commands_dispose_r792(&gl);avp_vk_wall_layers_dispose(&layers);avp_world_scene_destroy(&p);free(s);
}
int main(int argc,char **argv){
    CHECK(argc==2);AvpGpuRgbImage im={0};CHECK(avp_pc_hi_res_read_png(argv[1],&im));CHECK(im.alpha);
    AvpHiresApertureR869 p={0};CHECK(!avp_hr_explicit_profile_r870(&p,im.rgb,im.alpha,im.width,im.height));
    CHECK(avp_hr_explicit_static_profile_r892(&p,im.rgb,im.alpha,im.width,im.height));
    mask_coverage(&im,&p);packet_coverage(&im,&p,0);packet_coverage(&im,&p,1);
    /* Moving masks and overcomplex cutouts are rejected without discarding a valid profile. */
    AvpHiresLayoutR869 g;CHECK(!avp_hr_layout_r869(&p,4u*8u,0,.5,&g));
    uint8_t alpha[19],rgb[57]={0};for(unsigned i=0;i<19;i++)alpha[i]=(i&1)?255:0;
    float *old=p.edges;CHECK(!avp_hr_explicit_static_profile_r892(&p,rgb,alpha,1,19));CHECK(p.edges==old);
    free(p.edges);free(im.rgb);free(im.alpha);printf("PASS: real resin PNG, full/half/reflected layouts and back-wall occlusion; %llu assertions\n",checks);return 0;
}
