/* R717: independently authored differential test for the source texture packer. */
#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "jaguar/avp_gpu/world_scene_packet.h"
static uint32_t rng=0xb21fac04u;
static uint32_t random_word(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (double)t.tv_sec+t.tv_nsec*1e-9;}
static void run(unsigned w,unsigned h,unsigned offset,int cry,int alpha,int bench)
{
    size_t n=(size_t)w*h;
    /* Vary input alignment; exact allocation ends expose SIMD tail overreads
     * under ASan. uint16_t/uint32_t pointers retain natural alignment. */
    uint8_t *rgb=malloc(n*3u+offset),*a=malloc(n+offset);
    uint16_t *c=malloc((n+offset)*sizeof(*c));
    uint32_t *d=malloc((n+offset+1u)*sizeof(*d));
    assert(rgb&&a&&c&&d);
    AvpGpuRgbImage image={(int)w,(int)h,rgb+offset,cry?c+offset:NULL,alpha?a+offset:NULL};
    for(size_t i=0;i<n*3u;i++)image.rgb[i]=(uint8_t)random_word();
    for(size_t i=0;i<n;i++){a[offset+i]=(uint8_t)random_word();c[offset+i]=(uint16_t)random_word();}
    uint32_t *out=d+offset; AvpWorldImageEncoding enc=AVP_WORLD_IMAGE_ABSENT;
    out[n]=0x12345678u;
    assert(avp_world_scene_pack_image(&image,out,n,&enc));
    assert(enc==(cry?AVP_WORLD_IMAGE_CRY16_ALPHA8:AVP_WORLD_IMAGE_RGB8_ALPHA8));
    for(size_t i=0;i<n;i++){
        uint32_t op=alpha?a[offset+i]:255u;
        uint32_t expected=cry?((uint32_t)c[offset+i]|op<<16):
            (op<<24|(uint32_t)image.rgb[i*3u]<<16|(uint32_t)image.rgb[i*3u+1u]<<8|image.rgb[i*3u+2u]);
        assert(out[i]==expected);
    }
    assert(out[n]==0x12345678u);
    if(!bench){enc=AVP_WORLD_IMAGE_ABSENT;assert(!avp_world_scene_pack_image(&image,out,n-1u,&enc));assert(enc==AVP_WORLD_IMAGE_ABSENT);}
    else{
        const unsigned repeats=120u; double start=now();
        for(unsigned i=0;i<repeats;i++)assert(avp_world_scene_pack_image(&image,out,n,&enc));
        printf("%s %s %ux%u: %.6f ms/call\n",cry?"CRY":"RGB",alpha?"alpha":"opaque",w,h,(now()-start)*1000.0/repeats);
    }
    free(rgb);free(a);free(c);free(d);
}
int main(int argc,char **argv){(void)argv;
    if(argc==1){
        unsigned cases=0;
        for(unsigned n=1;n<=129u;n++)for(unsigned offset=0;offset<16u;offset++)for(int cry=0;cry<=1;cry++)for(int alpha=0;alpha<=1;alpha++){run(n,1,offset,cry,alpha,0);cases++;}
        const unsigned sizes[][2]={{31,29},{320,240},{512,512},{1024,1024},{1254,1254}};
        for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);i++)for(int cry=0;cry<=1;cry++)for(int alpha=0;alpha<=1;alpha++){run(sizes[i][0],sizes[i][1],3,cry,alpha,0);cases++;}
        uint8_t rgb[3]={0};uint32_t out=0x12345678u;AvpWorldImageEncoding enc=AVP_WORLD_IMAGE_ABSENT;
        AvpGpuRgbImage bad={0,1,rgb,NULL,NULL};
        assert(!avp_world_scene_pack_image(&bad,&out,1,&enc));bad.width=-1;assert(!avp_world_scene_pack_image(&bad,&out,1,&enc));bad.width=8193;assert(!avp_world_scene_pack_image(&bad,&out,1,&enc));bad.width=1;bad.rgb=NULL;assert(!avp_world_scene_pack_image(&bad,&out,1,&enc));bad.rgb=rgb;assert(!avp_world_scene_pack_image(&bad,NULL,1,&enc));assert(!avp_world_scene_pack_image(&bad,&out,1,NULL));assert(!avp_world_scene_pack_image(NULL,&out,1,&enc));assert(out==0x12345678u&&enc==AVP_WORLD_IMAGE_ABSENT);
        printf("PASS %u source packing cases plus invalid inputs\n",cases);
    }else for(int cry=0;cry<=1;cry++)for(int alpha=0;alpha<=1;alpha++)run(1024,1024,3,cry,alpha,1);
    return 0;
}
