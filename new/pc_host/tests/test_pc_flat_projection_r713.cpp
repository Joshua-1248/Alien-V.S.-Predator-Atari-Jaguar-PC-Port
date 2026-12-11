/* R713: compare every output byte with the R712 translation unit compiled
 * under renamed exports. No game assets or external code required. */
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "pc/pc_vulkan_flat_projection.h"
int avp_r712_flat_build(const AvpWorldScenePacket *,AvpVkFlatProjection *);
}
#include "jaguar/avp_gpu/projection.hpp"
extern "C" int avp_gpu_retail_flat_intensity_delta(double d){return avp::retail_flat_intensity_delta(d);}
static void scene_init(AvpWorldScenePacket &s,unsigned w,unsigned h){
    assert(avp_world_scene_init(&s,w,h));
    s.map_width=s.map_height=32;
    s.maze_capacity=32*32*8;
    s.maze=(uint8_t*)calloc(1,s.maze_capacity);assert(s.maze);
    for(unsigned i=0;i<32*32;i++){
        s.maze[i*8+4]=(uint8_t)(1+i%5);
        s.maze[i*8+5]=(uint8_t)(1+(i/32)%5);
    }
    for(auto &i:s.flat_image)i=AVP_WORLD_SCENE_INVALID_SLOT;
    for(unsigned i=1;i<=4;i++){
        s.flat_image[i]=10+i;
        s.image[10+i]={i==2?32u:17u,i==2?8u:17u,i%2?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8};
    }
    s.camera_x=15.75;s.camera_y=16.25;s.focal=w*0.5;
    s.forward_x=1;s.right_y=1;
    for(unsigned x=0;x<w;x++)s.columns[x].ready=1;
}
static void compare(AvpWorldScenePacket &s){
    AvpVkFlatProjection a{},b{},c{};
    int old=avp_r712_flat_build(&s,&a);
    setenv("AVP_HYBRID_SOURCE_THREADS","1",1);int serial=avp_vk_flat_projection_build(&s,&b);
    setenv("AVP_HYBRID_SOURCE_THREADS","4",1);int multi=avp_vk_flat_projection_build(&s,&c);
    assert(old==serial&&old==multi);
    if(old){
        assert(a.bytes==b.bytes&&a.bytes==c.bytes&&a.pixels==b.pixels&&a.pixels==c.pixels);
        assert(a.source_slots==b.source_slots&&a.source_slots==c.source_slots);
        assert(a.source_pixels==b.source_pixels&&a.source_pixels==c.source_pixels);
        assert(!memcmp(a.data,b.data,a.bytes)&&!memcmp(a.data,c.data,a.bytes));
        assert(avp_vk_flat_projection_validate(c.data,c.bytes,&s));
    }else assert(!a.data&&!b.data&&!c.data&&!a.bytes&&!b.bytes&&!c.bytes);
    avp_vk_flat_projection_dispose(&a);avp_vk_flat_projection_dispose(&b);avp_vk_flat_projection_dispose(&c);
}
static double measure(AvpWorldScenePacket &s,int mode){
    setenv("AVP_HYBRID_SOURCE_THREADS",mode==4?"4":"1",1);
    auto fn=mode==0?avp_r712_flat_build:avp_vk_flat_projection_build;
    double sum=0;
    for(int i=0;i<24;i++){
        AvpVkFlatProjection f{};
        auto t=std::chrono::steady_clock::now();assert(fn(&s,&f));
        auto end=std::chrono::steady_clock::now();
        avp_vk_flat_projection_dispose(&f);
        if(i>=4)sum+=std::chrono::duration<double,std::milli>(end-t).count();
    }
    return sum/20;
}
int main(){
    unsigned cases=0;uint64_t pixels=0;
    const unsigned dims[][2]={{1,1},{31,3},{64,48},{319,229},{513,515},{640,480},{1920,1080}};
    for(auto &d:dims){
        AvpWorldScenePacket s{};scene_init(s,d[0],d[1]);
        for(unsigned i=0;i<16;i++){
            double angle=i*0.39269908169872414;
            s.forward_x=cos(angle);s.forward_y=sin(angle);s.right_x=-sin(angle);s.right_y=cos(angle);
            s.draw_distance_mode=i%5;s.fog_distance_mode=i%4;s.disable_fog=i%3==0;
            s.editor_world_only=i%2;s.editor_pitch=(int(i%5)-2)*.08;s.stereo_shift=(int(i%3)-1)*.11;
            s.camera_x=i%4==0?.125:15.75;s.camera_y=i%5==0?31.875:16.25;
            for(unsigned j=1;j<=4;j++)s.flat_rotation[j]=(i+j)%4;
            compare(s);cases++;pixels+=(uint64_t)d[0]*d[1];
        }
        s.camera_x=s.camera_y=15.5;s.forward_x=1;s.forward_y=0;s.right_x=0;s.right_y=1;
        s.image[11].width=0;compare(s);cases++;s.image[11].width=17;
        s.image[12].encoding=(AvpWorldImageEncoding)99;compare(s);cases++;
        avp_world_scene_destroy(&s);
    }
    printf("R713 differential %u cases; %llu valid-input destination pixels per implementation PASS\n",cases,(unsigned long long)pixels);
    AvpWorldScenePacket s{};scene_init(s,1920,1080);s.draw_distance_mode=4;
    double old=measure(s,0),serial=measure(s,1),parallel=measure(s,4);
    printf("1080p 20 measured calls each: R712 %.3f ms, R713 serial %.3f ms, R713 four workers %.3f ms\n",old,serial,parallel);
    avp_world_scene_destroy(&s);
}
