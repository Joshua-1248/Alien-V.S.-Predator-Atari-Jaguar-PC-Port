/* Independently authored isolated CPU benchmark. Synthetic immutable source
 * tape with minimal structural metadata, not a real game scene or FPS test. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include "../src/pc_vulkan_layered_frame.c"
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void run(unsigned w,unsigned h,unsigned workers){
    AvpVkLayeredFrame f={0};size_t n=(size_t)w*h;
    f.layers.width=w;f.layers.height=h;f.validated_build=1;f.slots.used_count=2;
    f.geometry.bytes=32+n*16;f.geometry.data=calloc(1,f.geometry.bytes);
    f.flats.bytes=f.geometry.bytes;f.flats.data=calloc(1,1);f.layers.column_start=calloc(w+1,sizeof(*f.layers.column_start));
    f.cry_lut=f.owned_cry_lut=malloc(65536*4);uint32_t *world=malloc(n*4);assert(f.geometry.data&&f.cry_lut&&world&&f.flats.data&&f.layers.column_start);
    put32(f.geometry.data,AVP_VK_FLAT_MAGIC);put32(f.geometry.data+4,AVP_VK_FLAT_VERSION);
    put32(f.geometry.data+8,w);put32(f.geometry.data+12,h);put32(f.geometry.data+16,16);put32(f.geometry.data+20,32);
    for(unsigned s=0;s<2;s++){
        f.owned_words[s]=malloc(64*64*4);assert(f.owned_words[s]);
        f.pixels[s]=(AvpVkWallPixelSource){f.owned_words[s],64,64,s?AVP_WORLD_IMAGE_RGB8_ALPHA8:AVP_WORLD_IMAGE_CRY16_ALPHA8};
        for(unsigned i=0;i<4096;i++)f.owned_words[s][i]=(i*3571u&(s?0xffffffu:0xffffu))|(255u<<(s?24:16));
    }
    for(unsigned i=0;i<65536;i++)f.owned_cry_lut[i]=i*719u&0xffffffu;
    for(size_t i=0;i<n;i++){
        uint8_t *p=f.geometry.data+32+i*16;uint8_t alpha;
        if(i%4)memcpy(p,p-16,16);else{put32(p,(uint32_t)(i/4)%2);put32(p+4,(uint32_t)(i/4)%64);put32(p+8,(uint32_t)(i/256)%64);put32(p+12,0);}
        assert(read_ref(&f,p,&world[i],&alpha)&&alpha==255);
    }
    setenv("AVP_HYBRID_SOURCE_THREADS",workers==4?"4":"1",1);
    uint32_t errors;int reuse;
    assert(avp_vk_layered_frame_cached_world_matches(&f,world,w,w,h,&errors,&reuse)&&!errors&&!reuse);
    double t=now();for(unsigned i=0;i<30;i++)assert(avp_vk_layered_frame_validated_tape_matches_world(&f,world,w,w,h,&errors)&&!errors);
    double full=(now()-t)*1000/30;
    t=now();for(unsigned i=0;i<30;i++)assert(avp_vk_layered_frame_cached_world_matches(&f,world,w,w,h,&errors,&reuse)&&!errors&&reuse);
    double cached=(now()-t)*1000/30;
    printf("%ux%u, %u source workers: full %.3f ms, snapshot %.3f ms\n",w,h,workers,full,cached);
    free(world);free(f.geometry.data);free(f.flats.data);free(f.layers.column_start);free(f.owned_cry_lut);free(f.owned_words[0]);free(f.owned_words[1]);free(f.verified_world);
}
int main(void){run(1920,1080,1);run(1920,1080,4);run(2560,1440,1);run(2560,1440,4);return 0;}
