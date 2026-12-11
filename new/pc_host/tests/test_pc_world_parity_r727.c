/* Independently authored source-tape parity regression and microbenchmark. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <time.h>
#ifndef PARITY_SOURCE
#define PARITY_SOURCE "../src/pc_vulkan_layered_frame.c"
#endif
#include PARITY_SOURCE
static uint32_t rng=12345u;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void run(unsigned w,unsigned h,unsigned repeat,unsigned mode,int bench){
    AvpVkLayeredFrame f={0};unsigned pitch=w+3u;size_t n=(size_t)w*h;
    f.layers.width=w;f.layers.height=h;f.validated_build=1;
    f.geometry.bytes=32+n*16;f.geometry.data=calloc(1,f.geometry.bytes);
    f.cry_lut=f.owned_cry_lut=malloc(65536*4);uint32_t *world=calloc((size_t)pitch*h,4);assert(f.geometry.data&&f.cry_lut&&world);
    for(unsigned s=0;s<2;s++){
        f.owned_words[s]=malloc(64*64*4);assert(f.owned_words[s]);
        f.pixels[s]=(AvpVkWallPixelSource){f.owned_words[s],64,64,s?AVP_WORLD_IMAGE_RGB8_ALPHA8:AVP_WORLD_IMAGE_CRY16_ALPHA8};
        for(unsigned i=0;i<4096;i++)f.owned_words[s][i]=(next()&(s?0xffffffu:0xffffu))|(255u<<(s?24:16));
    }
    for(unsigned i=0;i<65536;i++)f.owned_cry_lut[i]=next()&0xffffffu;
    uint32_t errors=0;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        uint8_t *p=f.geometry.data+32+((size_t)y*w+x)*16;
        if(x%repeat)memcpy(p,p-16,16);else{
            uint32_t slot=mode==1?0u:mode==2?1u:mode==3?AVP_VK_FLAT_NO_IMAGE:next()%3u;
            if(slot==2)slot=AVP_VK_FLAT_NO_IMAGE;
            put32(p,slot);put32(p+4,next()%64);put32(p+8,next()%64);put32(p+12,(uint32_t)((int)(next()%511)-255));
        }
        uint8_t alpha;uint32_t rgb;assert(read_ref(&f,p,&rgb,&alpha));
        world[(size_t)y*pitch+x]=rgb|0xab000000u;
        if(!bench&&next()%7==0){world[(size_t)y*pitch+x]^=1;errors++;}
    }
    uint32_t actual;assert(avp_vk_layered_frame_validated_tape_matches_world(&f,world,pitch,w,h,&actual)==(errors==0));assert(actual==errors);
    if(bench){double t=now();for(unsigned i=0;i<12;i++)assert(avp_vk_layered_frame_validated_tape_matches_world(&f,world,pitch,w,h,&actual));printf("1080p repeat=%u mode=%u: %.3f ms/call\n",repeat,mode,(now()-t)*1000/12);}
    else{
        uint8_t *p=f.geometry.data+32+(n-1)*16;uint8_t saved[16];memcpy(saved,p,16);
        for(unsigned k=0;k<5;k++){
            put32(p,0);put32(p+4,0);put32(p+8,0);put32(p+12,0);
            uint32_t raw=f.owned_words[0][0];
            switch(k){case 0:put32(p,AVP_WORLD_SCENE_IMAGE_SLOTS);break;case 1:put32(p+4,64);break;case 2:put32(p+8,64);break;case 3:put32(p+12,256);break;case 4:f.owned_words[0][0]&=0xffffu;break;}
            assert(!avp_vk_layered_frame_validated_tape_matches_world(&f,world,pitch,w,h,&actual)&&actual==UINT32_MAX);f.owned_words[0][0]=raw;
        }
        memcpy(p,saved,16);
        f.geometry.bytes--;
        assert(!avp_vk_layered_frame_validated_tape_matches_world(&f,world,pitch,w,h,&actual)&&actual==UINT32_MAX);
        f.geometry.bytes++;
    }
    free(f.geometry.data);free(f.owned_cry_lut);free(world);free(f.owned_words[0]);free(f.owned_words[1]);
}
int main(int argc,char **argv){(void)argv;setenv("AVP_HYBRID_SOURCE_THREADS","1",1);if(argc>1){for(unsigned r=1;r<=4;r*=2)for(unsigned m=0;m<4;m++)run(1920,1080,r,m,1);return 0;}
    unsigned cases=0;const unsigned dims[][2]={{1,1},{2,3},{3,7},{31,65},{32,64},{33,65},{127,95},{640,480}};
    for(unsigned i=0;i<sizeof dims/sizeof dims[0];i++)for(unsigned r=1;r<=4;r++)for(unsigned m=0;m<4;m++){run(dims[i][0],dims[i][1],r,m,0);cases+=7;}
    setenv("AVP_HYBRID_SOURCE_THREADS","4",1);for(unsigned r=1;r<=4;r++)for(unsigned m=0;m<4;m++){run(640,480,r,m,0);cases+=7;}
    printf("PASS %u parity and malformed-source cases\n",cases);return 0;
}
