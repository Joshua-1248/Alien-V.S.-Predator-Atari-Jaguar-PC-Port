/* Exact differential against R777 projection with per-pixel material checks. */
#define main r355_main
#include "../../../tests/test_pc_vulkan_flat_projection_r355.cpp"
#undef main
#include <chrono>
extern "C" int r777_flat_build(const AvpWorldScenePacket *,AvpVkFlatProjection *,uint8_t *);
static void scene(AvpWorldScenePacket &s,unsigned w,unsigned h){
    assert(avp_world_scene_init(&s,w,h));
    s.map_width=s.map_height=16;
    s.maze=(uint8_t*)calloc(256,8);assert(s.maze);s.maze_capacity=2048;
    for(unsigned i=0;i<256;i++){s.maze[i*8+4]=1+i%4;s.maze[i*8+5]=1+(i/4)%4;}
    for(auto &i:s.flat_image)i=AVP_WORLD_SCENE_INVALID_SLOT;
    for(unsigned i=1;i<=4;i++){s.flat_image[i]=i;s.image[i]={16+i,16+i,i%2?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8};}
    s.camera_x=s.camera_y=7.5;s.forward_x=1;s.right_y=1;s.focal=w*0.5;
    for(unsigned x=0;x<w;x++)s.columns[x].ready=1;
}
static uint64_t compare_scene(AvpWorldScenePacket &s){
    AvpVkFlatProjection a={},b={};uint8_t sa[AVP_WORLD_SCENE_IMAGE_SLOTS]={},sb[AVP_WORLD_SCENE_IMAGE_SLOTS]={};
    sa[0]=sb[0]=1;
    int ra=r777_flat_build(&s,&a,sa),rb=avp_vk_flat_projection_build_with_slots(&s,&b,sb);
    assert(ra==rb&&!memcmp(sa,sb,sizeof sa));
    if(ra){assert(a.bytes==b.bytes&&a.pixels==b.pixels&&a.source_pixels==b.source_pixels&&a.source_slots==b.source_slots);assert(!memcmp(a.data,b.data,a.bytes));assert(avp_vk_flat_projection_validate(b.data,b.bytes,&s));}
    else assert(!a.data&&!b.data);
    uint64_t bytes=b.bytes;avp_vk_flat_projection_dispose(&a);avp_vk_flat_projection_dispose(&b);return bytes;
}
int main(int argc,char **argv){
    assert(r355_main(argc,argv)==0);
    uint64_t bytes=0;unsigned cases=0;
    const unsigned dims[][2]={{1,1},{7,2},{31,3},{33,17},{64,48},{319,241},{640,480},{1920,1080},{2560,1440}};
    for(auto &d:dims){AvpWorldScenePacket s={};scene(s,d[0],d[1]);
        for(unsigned v=0;v<12;v++){
            s.camera_x=v==0?-100.0:7.5+v*0.04;s.camera_y=7.5;
            s.forward_x=cos(v*0.37);s.forward_y=sin(v*0.37);s.right_x=-s.forward_y;s.right_y=s.forward_x;
            s.stereo_shift=v%3*0.07;s.editor_world_only=v%2;s.editor_pitch=(int(v)-6)*0.04;
            s.draw_distance_mode=v%4;s.fog_distance_mode=v%4;s.disable_fog=v%3==0;
            s.flat_image[3]=v%2?3:AVP_WORLD_SCENE_INVALID_SLOT;s.flat_rotation[2]=v%4;
            for(const char *threads:{"1","4"}){setenv("AVP_HYBRID_SOURCE_THREADS",threads,1);bytes+=compare_scene(s);cases++;}
        }
        s.image[1].width=0;bytes+=compare_scene(s);cases++;
        avp_world_scene_destroy(&s);
    }
    for(unsigned v=0;v<24;v++){
        AvpWorldScenePacket s={};scene(s,127,91);
        s.flat_image[255]=1;s.flat_rotation[255]=(uint8_t)(v%8);
        for(unsigned i=0;i<256;i++){s.maze[i*8+4]=255;s.maze[i*8+5]=255;}
        if(v%3==1)s.image[1].height=31;
        if(v%3==2)s.image[1].encoding=AVP_WORLD_IMAGE_ABSENT;
        if(v>=8 && v<16)s.image[1].width=0;
        if(v>=16)s.image[1].width=8193;
        if(v%5==0)s.camera_x=-100.0; // malformed but never sampled
        if(v%7==0)s.flat_image[255]=AVP_WORLD_SCENE_INVALID_SLOT;
        for(const char *threads:{"1","4"}){setenv("AVP_HYBRID_SOURCE_THREADS",threads,1);bytes+=compare_scene(s);cases++;}
        avp_world_scene_destroy(&s);
    }
    printf("R778 %u exact projection cases; %llu wire bytes compared\n",cases,(unsigned long long)bytes);
    AvpWorldScenePacket s={};scene(s,1920,1080);setenv("AVP_HYBRID_SOURCE_THREADS","1",1);
    for(unsigned variant=0;variant<2;variant++){
        s.camera_x=variant?-100.0:7.5;double ms[2]={};
        for(unsigned i=0;i<24;i++)for(unsigned j=0;j<2;j++){
            unsigned k=(i+j)%2;AvpVkFlatProjection f={};auto start=std::chrono::steady_clock::now();
            assert((k?avp_vk_flat_projection_build_with_slots:r777_flat_build)(&s,&f,nullptr));
            ms[k]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();avp_vk_flat_projection_dispose(&f);
        }
        printf("1080p %s baseline %.3f ms current %.3f ms (24 alternating calls)\n",variant?"off-map":"mixed",ms[0]/24,ms[1]/24);
    }
    avp_world_scene_destroy(&s);return 0;
}
