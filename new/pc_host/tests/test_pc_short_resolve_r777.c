#define main r716_main
#include "test_pc_layer_resolve_r716.c"
#undef main
int main(void){
    unsigned cases=0;
    for(unsigned h=1;h<=5;h++)for(unsigned w=1;w<=65;w+=8)for(unsigned v=0;v<4;v++){
        AvpVkLayeredFrame f;setup(&f,w,h,v);
        uint8_t seen[AVP_WORLD_SCENE_IMAGE_SLOTS]={0};uint32_t active=0;
        AvpLayerResolveBand ref={0};ref.frame=&f;ref.y1=h;
        avp_layer_resolve_rows_legacy(&ref);assert(ref.ok);
        size_t n=(size_t)w*h*16;uint8_t *expected=malloc(n);assert(expected);memcpy(expected,f.geometry.data+32,n);
        memset(f.geometry.data+32,0xa5,n);setenv("AVP_HYBRID_SOURCE_THREADS","4",1);unsetenv("AVP_HYBRID_SOURCE_REPLAY");
        assert(avp_layer_resolve_all(&f,seen,&active));assert(!memcmp(expected,f.geometry.data+32,n));
        assert(active==ref.active&&f.masked_pixels==ref.masked&&f.wall_coverage_pixels==ref.covered);
        assert(!memcmp(seen,ref.visible,sizeof seen));assert(!memcmp(f.visible_bounds,ref.bounds,sizeof ref.bounds));
        free(expected);cleanup(&f);cases++;
    }
    printf("R777 %u forced-worker short-frame resolver cases PASS\n",cases);return 0;
}
