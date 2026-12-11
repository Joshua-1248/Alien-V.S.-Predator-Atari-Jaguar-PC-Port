#include "jaguar/avp_gpu/jagpeg.hpp"
#include "jaguar/cry.h"
#include <cstdio>
#include <vector>
#include <cstdlib>
#include "../native_cry_wall_column.h"
#include "jaguar/avp_gpu/notice_composite.h"
struct Art { int w=0,h=0; std::vector<u8> rgb; std::vector<u16> words; };
static Art art[74];
extern "C" int compare_host_wall(unsigned id,const uint8_t *payload,size_t size,unsigned quality,const uint8_t *native,unsigned pixels,const uint8_t *qconv){
    try {
        auto im=avp::decode_jagpeg(std::vector<uint8_t>(payload,payload+size),quality,true);
        if(im.rgb.size()!=size_t(pixels)*3u)return 1;
        unsigned bad=0;
        Art &a=art[id]; a.w=im.width;a.h=im.height;a.rgb=im.rgb;a.words.resize(pixels);
        for(unsigned i=0;i<pixels;i++){
            const u16 expected=(u16)((native[2*i]<<8)|native[2*i+1]);
            const u16 actual=avp_jaguar_rgb_to_cry_qconv(im.rgb[3*i],im.rgb[3*i+1],im.rgb[3*i+2],qconv,131072u);
            bad+=expected!=actual;a.words[i]=actual;
        }
        std::printf("host %dx%d pixels=%u CRY_mismatch=%u\n",im.width,im.height,pixels,bad);
        return bad!=0;
    } catch(...) {std::puts("host decode failed");return 1;}
}

static AvpGpuRgbImage image(Art &a){return {a.w,a.h,a.rgb.data(),a.words.data(),nullptr};}
extern "C" int check_notices(void){
    static const unsigned overlays[]={62,57,61,59,58,60,56,64,63,67,66,68,65};
    size_t checks=0,wallchecks=0;static u32 rgb[128];static u16 words[128];static u8 valid[16];
    AvpNativeCrySurface surf={rgb,words,valid,128};
    auto base=image(art[16]);
    for(unsigned i=0;i<18;i++){
        unsigned type=i<13?i:0;Art &letter=art[overlays[type]];auto l=image(letter);AvpGpuRgbImage n={};Art *num=i<13?nullptr:&art[69+i-13];if(num)n=image(*num);
        AvpGpuRgbImage out={};
        if(!avp_gpu_notice_composite(&base,&l,num?&n:nullptr,type==0?-16:0,&out)||!out.cry16)return 1;
        for(int y=0;y<128;y++)for(int x=0;x<128;x++){
            u16 ref=art[16].words[y*128+x];
            int lx=x-(128-letter.w)/2,ly=y-((128-letter.h)/2+(type==0?-16:0));
            if(lx>=0&&ly>=0&&lx<letter.w&&ly<letter.h)ref=letter.words[ly*letter.w+lx];
            if(num){int nx=x-(128-num->w)/2,ny=y-((128-num->h)/2+16);if(nx>=0&&ny>=0&&nx<num->w&&ny<num->h)ref=num->words[ny*num->w+nx];}
            if(out.cry16[y*128+x]!=ref)return 1;
            checks++;
        }
        for(unsigned x=0;x<128;x++){
            avp_native_cry_begin(&surf);
            if(!avp_native_cry_wall128(&surf,nullptr,1,0,0,128,0,128,out.cry16,x,0,-31,1,0))return 1;
            for(unsigned y=0;y<128;y++){u16 c=out.cry16[y*128+x];int v=(int)(c&255u)-31;if(v<0)v=0;if(!avp_native_cry_valid(&surf,y)||words[y]!=(u16)((c&0xff00u)|v))return 1;wallchecks++;}
        }
        free(out.rgb);free(out.cry16);
    }
    std::printf("R551 notice composition CRY checks=%zu staged notice wall checks=%zu PASS\n",checks,wallchecks);
    return 0;
}
