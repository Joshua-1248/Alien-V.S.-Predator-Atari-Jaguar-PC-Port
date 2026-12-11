/* Independently authored exact-cache fixture; no ROM or graphics required. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include "jaguar/avp_gpu/state.h"
#include "../src/pc_vulkan_layered_frame.c"
static void release_frame(AvpVkLayeredFrame *f){
    for(unsigned s=0;s<AVP_WORLD_SCENE_IMAGE_SLOTS;s++){
        free(f->owned_words[s]);avp_packed_art_release(f->shared_art[s]);
    }
    memset(f,0,sizeof(*f));
}
static void compare(AvpVkLayeredFrame *f,AvpVkPackedArtCache *c,unsigned slot,AvpGpuRgbImage *im){
    AvpWorldGpuStaging st={0};size_t n=(size_t)im->width*im->height;
    assert(avp_layer_pack_art(f,&st,c,slot,im,n*4,NULL,AVP_PACKED_ART_CAP));
    uint32_t *expected=malloc(n*4);AvpWorldImageEncoding enc;assert(expected);
    assert(avp_world_scene_pack_image(im,expected,n,&enc));
    assert(f->pixels[slot].width==(unsigned)im->width&&f->pixels[slot].height==(unsigned)im->height&&f->pixels[slot].encoding==(unsigned)enc);
    assert(!memcmp(f->pixels[slot].words,expected,n*4));free(expected);avp_world_gpu_staging_dispose(&st);
}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(int argc,char **argv){
    (void)argv;
    const size_t n=1024u*1024u;uint8_t *rgb=malloc(n*3),*alpha=malloc(n),*other=malloc(n*3);uint16_t *cry=malloc(n*2);
    assert(rgb&&alpha&&other&&cry);for(size_t i=0;i<n;i++){rgb[i*3]=(uint8_t)i;rgb[i*3+1]=(uint8_t)(i>>3);rgb[i*3+2]=(uint8_t)(i>>7);alpha[i]=(uint8_t)(i>>5);cry[i]=(uint16_t)(i*73u);}memcpy(other,rgb,n*3);
    AvpVkPackedArtCache c={0};AvpVkLayeredFrame a={0},b={0};
    if(argc==1){
        unsigned cases=0;
        for(unsigned format=0;format<2;format++)for(unsigned masked=0;masked<2;masked++)for(unsigned w=1;w<40;w++){
            AvpGpuRgbImage im={.width=(int)w,.height=17,.rgb=rgb,.cry16=format?cry:NULL,.alpha=masked?alpha:NULL};
            size_t count=(size_t)w*17;unsigned slot=w%AVP_WORLD_SCENE_IMAGE_SLOTS;
            avp_vk_packed_art_cache_dispose(&c);compare(&a,&c,slot,&im);assert(c.misses==1&&c.hits==0);assert(a.shared_art[slot]);
            uint32_t old=a.pixels[slot].words[count-1];im.rgb=other;compare(&b,&c,slot,&im);assert(c.hits==1&&b.pixels[slot].words==a.pixels[slot].words);release_frame(&b);cases++;
            if(format)cry[count-1]^=0xff;else other[(count-1)*3]^=0xff;
            compare(&b,&c,slot,&im);assert(c.misses==2&&b.pixels[slot].words!=a.pixels[slot].words);assert(a.pixels[slot].words[count-1]==old);release_frame(&a);release_frame(&b);cases++;
            if(format)cry[count-1]^=0xff;else other[(count-1)*3]^=0xff;
            compare(&a,&c,slot,&im);release_frame(&a);
            if(masked){alpha[count-1]^=0xff;compare(&a,&c,slot,&im);release_frame(&a);alpha[count-1]^=0xff;cases++;}
            im.alpha=masked?NULL:alpha;compare(&a,&c,slot,&im);release_frame(&a);cases++;
            im.width=17;im.height=(int)w;compare(&a,&c,slot,&im);avp_vk_packed_art_cache_dispose(&c);assert(!c.retained_bytes);assert(a.pixels[slot].words);release_frame(&a);cases++;
        }
        AvpGpuRgbImage im={.width=1024,.height=1024,.rgb=rgb,.alpha=alpha};
        for(unsigned slot=0;slot<12;slot++){compare(&a,&c,slot,&im);assert(c.retained_bytes<=AVP_PACKED_ART_CAP);if(slot>=8)assert(!a.shared_art[slot]&&a.owned_words[slot]);release_frame(&a);cases++;}
        assert(c.pressure_bypasses==5);
        avp_vk_packed_art_cache_dispose(&c);assert(!c.retained_bytes);
        /* R820: 12 x 1024 RGBA source textures exceed the historical cache
         * (96 MiB raw+packed) but must remain exact and resident across frames
         * in the direct path. Test the actual direct acquisition API. */
        AvpAvpGpuState *state=calloc(1,sizeof(*state));assert(state);
        AvpWorldScenePacket scene={0};uint8_t selected[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};
        uint32_t ids[12];
        for(unsigned k=0;k<12;k++){
            state->panel_tex[k]=im;
            scene.image[k].width=1024;scene.image[k].height=1024;
            scene.image[k].encoding=AVP_WORLD_IMAGE_RGB8_ALPHA8;selected[k]=1;
        }
        assert(avp_gl_direct_art_r792(&scene,state,selected,&a,&c));
        assert(c.retained_bytes>AVP_PACKED_ART_CAP&&c.retained_bytes<=AVP_DIRECT_PACKED_ART_CAP_R820&&c.misses==12&&!c.pressure_bypasses);
        for(unsigned k=0;k<12;k++){ids[k]=avp_gl_direct_art_id_r798(&a,k);assert(ids[k]);}
        avp_vk_layered_frame_dispose(&a);
        assert(avp_gl_direct_art_r792(&scene,state,selected,&b,&c));
        assert(c.hits==12&&c.misses==12&&!c.pressure_bypasses);
        for(unsigned k=0;k<12;k++)assert(avp_gl_direct_art_id_r798(&b,k)==ids[k]);
        avp_vk_layered_frame_dispose(&b);avp_vk_packed_art_cache_dispose(&c);free(state);
        puts("R820 direct art: 12 large sources, 12 second-frame exact cache hits, 48 MiB repacking avoided; old 64 MiB budget unchanged");
        /* Tiny logical budget: visible entries are never evicted; a live
         * frame survives hidden eviction, and a fresh allocation gets a new ID. */
        AvpGpuRgbImage small={.width=16,.height=16,.rgb=rgb};
        compare(&a,&c,0,&small);compare(&b,&c,1,&small);
        a.validated_build=b.validated_build=1;
        const uint32_t old_id=avp_vk_layered_frame_art_id_r775(&b,1);assert(old_id);
        const size_t one=c.entries[0]->bytes;uint8_t used[AVP_WORLD_SCENE_IMAGE_SLOTS]={1};
        uint32_t saved=b.pixels[1].words[15];
        avp_packed_art_make_room_r775(&c,used,one,2*one);
        assert(c.entries[0]&&!c.entries[1]&&c.retained_bytes==one&&c.hidden_evictions==1);
        assert(b.pixels[1].words[15]==saved&&avp_vk_layered_frame_art_id_r775(&b,1)==old_id);
        avp_packed_art_make_room_r775(&c,used,one,one);
        assert(c.entries[0]&&c.retained_bytes==one&&c.hidden_evictions==1);
        release_frame(&b);compare(&b,&c,1,&small);b.validated_build=1;
        assert(avp_vk_layered_frame_art_id_r775(&b,1)!=old_id);
        avp_vk_packed_art_cache_dispose(&c);assert(a.pixels[0].words&&b.pixels[1].words);
        release_frame(&a);release_frame(&b);
        /* R776: deliberately make the higher numbered slot older. */
        compare(&a,&c,0,&small);release_frame(&a);
        compare(&a,&c,1,&small);release_frame(&a);
        compare(&a,&c,2,&small);release_frame(&a);
        uint8_t recent[AVP_WORLD_SCENE_IMAGE_SLOTS]={1,1,0};
        avp_packed_art_age_r776(&c,recent);avp_packed_art_age_r776(&c,recent);
        recent[1]=0;avp_packed_art_age_r776(&c,recent);
        assert(c.hidden_age[2]==3&&c.hidden_age[1]==1);
        assert(!avp_packed_art_make_room_r775(&c,recent,3*one,3*one));
        assert(c.entries[0]&&c.entries[1]&&c.entries[2]&&!c.hidden_evictions);
        assert(avp_packed_art_make_room_r775(&c,recent,one,3*one));
        assert(c.entries[0]&&c.entries[1]&&!c.entries[2]&&c.hidden_evictions==1);
        c.hidden_age[1]=UINT32_MAX;avp_packed_art_age_r776(&c,recent);
        assert(c.hidden_age[1]==UINT32_MAX);
        recent[1]=1;avp_packed_art_age_r776(&c,recent);assert(!c.hidden_age[1]);
        avp_vk_packed_art_cache_dispose(&c);
        puts("R776 age-based eviction, non-destructive impossible admission, saturation PASS");
        puts("R775 hidden-cache budget, visible priority, lifetime and non-recycling IDs PASS");
        printf("PASS %u exact packed-art cache cases (mutation, dimensions, alpha, lifetime, cap)\n",cases);
    }
    for(unsigned format=0;format<2;format++)for(unsigned masked=0;masked<2;masked++){
        AvpGpuRgbImage im={.width=1024,.height=1024,.rgb=rgb,.cry16=format?cry:NULL,.alpha=masked?alpha:NULL};AvpWorldGpuStaging st={0};
        compare(&a,&c,0,&im);release_frame(&a);
        double start=now();for(unsigned i=0;i<120;i++){assert(avp_layer_pack_art(&a,&st,NULL,0,&im,n*4,NULL,AVP_PACKED_ART_CAP));release_frame(&a);}double base=(now()-start)*1000/120;
        start=now();for(unsigned i=0;i<120;i++){assert(avp_layer_pack_art(&a,&st,&c,0,&im,n*4,NULL,AVP_PACKED_ART_CAP));release_frame(&a);}double cached=(now()-start)*1000/120;
        printf("%s %s uncached %.6f ms cached %.6f ms hits %llu packed bytes avoided %llu retained %zu\n",format?"CRY":"RGB",masked?"alpha":"opaque",base,cached,(unsigned long long)c.hits,(unsigned long long)c.packed_bytes_avoided,c.retained_bytes);
        assert(c.hits==120);avp_vk_packed_art_cache_dispose(&c);avp_world_gpu_staging_dispose(&st);
    }
    free(rgb);free(alpha);free(other);free(cry);return 0;
}
