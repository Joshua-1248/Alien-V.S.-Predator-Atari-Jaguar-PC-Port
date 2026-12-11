#include "jaguar/avp_gpu/jagpeg.hpp"
#include "jaguar/cry.h"
#include "jaguar/avp_gpu/native_cry_flat_row.h"
#include <cstdio>
#include <vector>
extern "C" int compare_host_flat(const uint8_t *payload,size_t size,unsigned quality,const uint8_t *native,unsigned pixels,const uint8_t *qconv){
    try {
        auto im=avp::decode_jagpeg(std::vector<uint8_t>(payload,payload+size),quality,true);
        if(im.rgb.size()!=size_t(pixels)*3u)return 1;
        unsigned bad=0,rgbbad=0;
        std::vector<u16> exact(pixels),decoded(pixels);
        for(unsigned i=0;i<pixels;i++){
            const u16 expected=(u16)((native[2*i]<<8)|native[2*i+1]);
            const u16 actual=avp_jaguar_rgb_to_cry_qconv(im.rgb[3*i],im.rgb[3*i+1],im.rgb[3*i+2],qconv,131072u);
            exact[i]=expected;decoded[i]=actual;
            bad+=expected!=actual;
            u8 r,g,b,x,y,z;
            avp_jaguar_cry16_to_rgb(expected,&r,&g,&b);avp_jaguar_cry16_to_rgb(actual,&x,&y,&z);
            rgbbad+=(r!=x||g!=y||b!=z);
        }
        std::printf("host comparison pixels=%u CRY_mismatch=%u RGB_mismatch=%u\n",pixels,bad,rgbbad);
        if(bad||rgbbad||im.width!=128||im.height!=128)return 1;
        // Exercise actual verified texels through the staged row producer,
        // not just the decoder. Each rotation visits every texel with each
        // of five intensity deltas, both positive and negative saturation.
        static u32 lut[65536];
        for(unsigned i=0;i<65536;i++)lut[i]=avp_native_cry_rgb((u16)i);
        AvpGpuRgbImage image={im.width,im.height,im.rgb.data(),decoded.data(),nullptr};
        AvpNativeFlatBinding bindings[256]={};
        bindings[1].image=&image;bindings[1].native_words=decoded.data();
        u8 maze[8]={0,0,0,0,1,1,0,0},valid[16],shades[256];
        u16 words[128];u32 rgb[128];
        AvpNativeCrySurface surf={rgb,words,valid,128};
        unsigned checks=0;
        for(unsigned rot=0;rot<4;rot++)for(int delta : {-300,-31,0,47,300}){
            bindings[1].rotation=rot;avp_gpu_host_flat_row_shades(shades,delta);
            for(unsigned y=0;y<128;y++){
                avp_native_cry_begin(&surf);
                if(!avp_native_cry_flat_row(&surf,0,128,maze,1,1,rot&1u,0.0,(y+0.5)/128.0,1.0/128.0,0.0,bindings,shades,lut,1))return 1;
                avp_native_cry_publish(&surf);
                for(unsigned x=0;x<128;x++){
                    unsigned tx=x,ty=y;
                    if(rot==1){tx=y;ty=127-x;}else if(rot==2){tx=127-x;ty=127-y;}else if(rot==3){tx=127-y;ty=x;}
                    const u16 raw=exact[ty*128+tx];
                    int value=(raw&255)+delta;if(value<0)value=0;if(value>255)value=255;
                    const u16 ref=(u16)((raw&0xff00u)|value);
                    if(!avp_native_cry_valid(&surf,x)||words[x]!=ref||rgb[x]!=lut[ref])return 1;
                    checks++;
                }
            }
        }
        std::printf("R550 retail flat producer checks=%u PASS\n",checks);
        return 0;
    } catch(...) {std::puts("host decode failed");return 1;}
}
