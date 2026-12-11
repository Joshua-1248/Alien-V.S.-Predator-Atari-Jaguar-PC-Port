/* Native AAF projection capture versus the Software rasterizer. */
#define _GNU_SOURCE
#ifndef R793_RENDERER
#define R793_RENDERER "../software_renderer.c"
#endif
#include R793_RENDERER
#include <assert.h>
#include <time.h>
s16 sprite_rescale=128;
static void be16(u8 *p,unsigned x){p[0]=(u8)(x>>8);p[1]=(u8)x;}
static size_t make_sprite(u8 *d,unsigned v){
    unsigned nc=v%4==0?1:v%4==1?3:v%4==2?64:96;
    unsigned used=10+nc*2;
    memset(d,0,65536);d[1]=1;d[7]=8;d[8]=(u8)(int8_t)(-(int)nc/2);d[9]=(u8)(int8_t)(-(int)nc/2+(int)nc);
    for(unsigned x=0;x<nc;x++){
        if((x+v)%13==0)continue;
        int top=v%7==0?-128:-80+(int)((x*3+v)%53),bottom=v%7==0?127:30+(int)((x+v)%43);
        if((x+v)%17==0)bottom=top;
        be16(d+10+x*2,used-8);d[used]=(u8)(int8_t)top;d[used+1]=(u8)(int8_t)bottom;used+=2;
        for(int y=top;y<bottom;y++){
            unsigned p=(unsigned)(x*5113u+(unsigned)(y+128)*1793u+v*113u)&65535u;
            if((x+(unsigned)(y+128)+v)%7==0)p=0;
            else if((x+(unsigned)(y+128)+v)%23==0)p=1;
            be16(d+used,p);used+=2;
        }
    }assert(used<65536);return used;
}
typedef struct Fixture {AvpJaguarFramebuffer *fb;const double *z;const AvpMaze2Occlusion *oc;size_t spans,mip_images;} Fixture;
static int emit(void *opaque,int x0,int x1,int y0,int y1,int top,unsigned rows,const uint8_t *src,double origin,double scale,double forward){
    Fixture *f=opaque;f->spans++;
    for(int y=y0;y<y1;y++){
        int row=(int)floor(((double)y+.5-origin)/scale)-top;
        if(row<0||(unsigned)row>=rows)continue;
        u16 cry=pc_be16(src+row*2);if(!cry)continue;
        for(int x=x0;x<x1;x++){
            size_t i=(size_t)y*f->fb->width+x;
            if(f->z&&forward>=f->z[x])continue;
            if(f->oc&&(float)forward>=f->oc->depth[i])continue;
            f->fb->pixels[i]=k_cry_rgb[cry];
        }
    }
    return 1;
}
static int emit_image(void *opaque,int x0,int x1,int y0,int y1,const AvpGpuRgbImage *im,
    int left,int right,int top,int bottom,double cx,double oy,double sx,double sy,double forward,int mirror,int bilinear){
    Fixture *f=opaque;f->spans++;if(im->width<right-left||im->height<bottom-top)f->mip_images++;
    for(int x=x0;x<x1;x++){
        if(f->z&&forward>=f->z[x])continue;
        double u=(((double)x+.5-cx)/sx-left)/(right-left);if(mirror)u=1.-u;
        for(int y=y0;y<y1;y++){
            size_t at=(size_t)y*f->fb->width+x;
            if(f->oc&&(float)forward>=f->oc->depth[at])continue;
            double v=(((double)y+.5-oy)/sy-top)/(bottom-top);
            unsigned al;uint32_t c=avp_filter_sample_prepared(im,NULL,u,v,(AvpFilterPlan){0,1,(unsigned)bilinear,0,0},0,0,k_cry_rgb,&al);
            f->fb->pixels[at]=avp_gpu_hires_alpha_blend(f->fb->pixels[at],c,al);
        }
    }
    return 1;
}
int main(void){
    ensure_cry_rgb_table();AvpAvpGpuState *s=calloc(1,sizeof *s);u8 *aaf=malloc(65536);assert(s&&aaf);
    const unsigned dims[][2]={{320,228},{853,607},{1280,720}};
    const double range[]={0.055,0.21,0.9,2.2,7.5,14.0};size_t count=0,spans=0,writes=0,filtered=0,images=0,replacement=0,mip_pixels=0,mip_images=0;
    u8 *qconv=malloc(131072u);assert(qconv);for(unsigned i=0;i<131072u;i++)qconv[i]=(u8)(i*37u+(i>>8));
    for(unsigned k=0;k<3;k++){
        unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h;
        u32 *a=malloc(n*4),*b=malloc(n*4);float *depth=malloc(n*4);double *z=malloc(w*sizeof *z);assert(a&&b&&depth&&z);
        AvpJaguarFramebuffer fa={w,h,a},fb={w,h,b},virtual_fb={w,h,NULL};AvpMaze2Occlusion oc={w,h,depth};
        for(unsigned v=0;v<60;v++){
            AvpAmp actor={0};actor.creature=v%2?AC_ALIEN:AC_HUMAN;actor.animseq=AS_RUN;
            actor.xpos=(s32)(range[v%6]*65536);actor.ypos=(s32)((double)actor.xpos*((int)(v%7)-3)*0.19);actor.yoffset=(s16)((int)(v%9)-4)*20;actor.angle=(u16)(v*7717u);sprite_rescale=(s16)(48+(v%4)*112);
            PcSpriteChoice ch=sprite_choice(&actor,0,0);assert(ch.aaf>=0&&ch.aaf<63);s->aaf[ch.aaf]=aaf;s->aaf_size[ch.aaf]=make_sprite(aaf,v);
            for(size_t i=0;i<n;i++){a[i]=b[i]=k_cry_rgb[(u16)(i*53u+v)];depth[i]=(v%4&&i%11<3)?0.05f:FLT_MAX;}
            for(unsigned x=0;x<w;x++)z[x]=v%4&&x%13<4?0.05:50.0;
            s->host_game_micro_optimization=0;draw_amp_sprite(s,&fa,&actor,0,0,1,0,0,1,w*.5,z,&oc,NULL,0);
            Fixture f={&fb,z,&oc,0};AvpActorCaptureR793 cap={emit,&f,0};
            draw_amp_sprite_capture_r793(s,&virtual_fb,&actor,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0,&cap);
            assert(!cap.failed);if(memcmp(a,b,n*4)){for(size_t i=0;i<n;i++)if(a[i]!=b[i]){fprintf(stderr,"capture mismatch %ux%u case %u pixel %zu: %x %x\n",w,h,v,i,a[i],b[i]);break;}return 1;}
            count+=n;spans+=f.spans;for(size_t i=0;i<n;i++)writes+=b[i]!=k_cry_rgb[(u16)(i*53u+v)];
            if(v%3==1){
                for(size_t i=0;i<n;i++)a[i]=b[i]=k_cry_rgb[(u16)(i*53u+v)];
                s->host_filter_mode=AVP_TEXFILTER_BILINEAR;s->host_filter_mask=1u<<AVP_FILTER_ENEMIES;
                draw_amp_sprite(s,&fa,&actor,0,0,1,0,0,1,w*.5,z,&oc,NULL,0);
                f.spans=0;cap=(AvpActorCaptureR793){emit,&f,0,emit_image};
                draw_amp_sprite_capture_r793(s,&virtual_fb,&actor,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0,&cap);
                assert(!cap.failed);assert(!memcmp(a,b,n*4));filtered+=n;images+=f.spans;
                /* Match native mip source selection with and without the original QCONV. */
                for(unsigned conv=0;conv<2;conv++){
                    s->qconv=conv?qconv:NULL;s->qconv_size=conv?131072u:0u;
                    for(size_t i=0;i<n;i++)a[i]=b[i]=k_cry_rgb[(u16)(i*53u+v)];
                    s->host_filter_mode=AVP_TEXFILTER_NEAREST_MIP;
                    draw_amp_sprite(s,&fa,&actor,0,0,1,0,0,1,w*.5,z,&oc,NULL,0);
                    f.spans=f.mip_images=0;cap=(AvpActorCaptureR793){emit,&f,0,emit_image};
                    draw_amp_sprite_capture_r793(s,&virtual_fb,&actor,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0,&cap);
                    assert(!cap.failed);assert(!memcmp(a,b,n*4));mip_pixels+=n;mip_images+=f.mip_images;
                }
                s->qconv=NULL;s->qconv_size=0;s->host_filter_mode=AVP_TEXFILTER_BILINEAR;
                int left,right,top,bottom;
                if(aaf_frame_bounds(aaf,s->aaf_size[ch.aaf],0,&left,&right,&top,&bottom)){
                    AvpGpuRgbImage im={2*(right-left),2*(bottom-top),NULL,NULL,NULL};size_t tn=(size_t)im.width*im.height;
                    im.rgb=malloc(tn*3);im.alpha=malloc(tn);assert(im.rgb&&im.alpha);
                    for(size_t i=0;i<tn;i++){im.rgb[3*i]=(u8)(i*53);im.rgb[3*i+1]=(u8)(i*31);im.rgb[3*i+2]=(u8)(i*17);im.alpha[i]=i%7==0?0:i%3==0?255:(u8)(i*13);}
                    for(unsigned mode=0;mode<2;mode++){
                        for(size_t i=0;i<n;i++)a[i]=b[i]=k_cry_rgb[(u16)(i*53u+v)];
                        s->host_filter_mask=mode?1u<<AVP_FILTER_ENEMIES:0;
                        assert(draw_amp_sprite_replacement_r797(s,&fa,&actor,ch,&im,0,0,1,0,0,1,w*.5,z,&oc,NULL,0,AVP_FILTER_ENEMIES,NULL));
                        f.spans=0;cap=(AvpActorCaptureR793){emit,&f,0,emit_image};
                        assert(draw_amp_sprite_replacement_r797(s,&virtual_fb,&actor,ch,&im,0,0,1,0,0,1,w*.5,NULL,NULL,NULL,0,AVP_FILTER_ENEMIES,&cap));
                        assert(!cap.failed);assert(!memcmp(a,b,n*4));replacement+=n;images+=f.spans;
                    }free(im.rgb);free(im.alpha);
                }
                s->host_filter_mode=0;s->host_filter_mask=0;
            }
        }free(a);free(b);free(depth);free(z);
    }printf("PASS native AAF capture: %zu RGB comparisons, %zu source columns, %zu changed pixels\n",count,spans,writes);printf("PASS R797 source image capture: %zu native filtered pixels, %zu replacement pixels, %zu callbacks\n",filtered,replacement,images);printf("PASS R800 native mip capture: %zu pixel comparisons, %zu lower-level image callbacks\n",mip_pixels,mip_images);assert(writes&&spans&&images&&mip_images);avp_filter_image_destroy(&s->host_aaf_sprite_scratch.mip_chain);free(qconv);free(s);free(aaf);return 0;
}
