/* Reuse retail overlay fixture and exercise the actual raster paths. */
#define main r535_test_main
#include "test_fp_coverage_r535.c"
#undef main
s16 sprite_rescale=128;
static unsigned long long checks,covered_count,collision_count;
static void weapon(unsigned w,unsigned h,int wide,int linear,int micro,unsigned phase){
    size_t n=(size_t)w*h;u32 *base=malloc(n*4),*tag=malloc(n*4),*reference=malloc(n*4),*mask=malloc(n*4),*heat=malloc(n*4);assert(base&&tag&&reference&&mask&&heat);
    AvpJaguarFramebuffer a={w,h,base},b={w,h,tag},c={w,h,reference};
    state.host_game_micro_optimization=micro;state.host_filter_mode=linear?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;state.host_filter_mask=1u<<AVP_FILTER_WEAPONS;
    /* First pass gives a known opaque-color collision field. Second pass
     * paints on the same field; the tagged pass must detect every write. */
    for(size_t i=0;i<n;i++)base[i]=0x506070u;
    if(wide)overlay_first_person_wide(&state,&a,phase,0);else overlay_first_person_scaled(&state,&a,phase,0);
    for(size_t i=0;i<n;i++){tag[i]=base[i];reference[i]=base[i];mask[i]=(i%7==0);heat[i]=0x81506070u;}
    avp_vision_coverage_begin(tag,n);
    if(wide){overlay_first_person_wide(&state,&b,phase,0);overlay_first_person_wide(&state,&c,phase,0);}else{overlay_first_person_scaled(&state,&b,phase,0);overlay_first_person_scaled(&state,&c,phase,0);}
    for(size_t i=0;i<n;i++){
        assert((tag[i]&0xffffffu)==reference[i]);
        const unsigned hit=(tag[i]>>24)!=255u;
        if(reference[i]!=base[i])assert(hit);
        if(hit){covered_count++;if(reference[i]==base[i])collision_count++;}
        else assert(reference[i]==base[i]);
        /* Independent expected mask encoded in otherwise unused top bit. */
        reference[i]|=hit?0x80000000u:0u;
    }
    avp_vision_coverage_finish_r593(tag,mask,heat,n,1);
    for(size_t i=0;i<n;i++){unsigned hit=reference[i]>>31;assert(tag[i]==(reference[i]&0xffffff));assert(mask[i]==(unsigned)(hit||i%7==0));assert(heat[i]==(hit?0u:0x81506070u));}checks+=n;
    free(base);free(tag);free(reference);free(mask);free(heat);
}
static void actor(unsigned w,unsigned h,int replacement,int linear,int living){
    size_t n=(size_t)w*h;u32 *scene=malloc(n*4),*mask=malloc(n*4),*heat=malloc(n*4);assert(scene&&mask&&heat);
    /* Synthetic one-column AAF, two opaque texels and one transparent. */
    u8 aaf[]={0,1,0,0,0,0,0,8,0,1,0,4,255,2,0,1,0,0,0,1};
    const PcSpriteChoice ch={.aaf=0};state.aaf[0]=aaf;state.aaf_size[0]=sizeof aaf;
    k_cry_rgb[1]=0x506070u;AvpAmp a={0};a.creature=living?AC_ALIEN:AC_SPARK1;a.animseq=AS_STAND;a.xpos=32768;
    u8 pix[]={0x50,0x60,0x70,0x50,0x60,0x70,0x50,0x60,0x70},alpha[]={255,0,255};
    AvpGpuRgbImage im={0};im.width=1;im.height=3;im.rgb=pix;im.alpha=alpha;
    for(size_t i=0;i<n;i++){scene[i]=0x506070;heat[i]=0x81506070u;mask[i]=99;}
    AvpJaguarFramebuffer fb={w,h,scene};state.host_filter_mode=linear?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;state.host_filter_mask=255u;
    avp_vision_coverage_begin(scene,n);
    int ok=replacement?draw_amp_sprite_replacement(&state,&fb,&a,ch,&im,0,0,1,0,0,1,w*.5,NULL,NULL,heat,AVP_VISION_ENHANCED_THERMAL,AVP_FILTER_PROPS):draw_amp_sprite_filtered(&state,&fb,&a,ch,0,0,1,0,0,1,w*.5,NULL,NULL,heat,AVP_VISION_ENHANCED_THERMAL);
    assert(ok);size_t hits=0;for(size_t i=0;i<n;i++){assert((scene[i]&0xffffffu)==0x506070u);if((scene[i]>>24)!=255u){hits++;if(!living)assert(heat[i]==0);}else assert(heat[i]==0x81506070u);}
    assert(hits&&hits<n);avp_vision_coverage_finish_r593(scene,mask,NULL,n,0);size_t marked=0;for(size_t i=0;i<n;i++){assert(scene[i]==0x506070u);marked+=mask[i];}assert(marked==hits);covered_count+=hits;collision_count+=hits;checks+=n;free(scene);free(mask);free(heat);
}
static void png_weapon(unsigned w,unsigned h,int linear){
    const size_t n=(size_t)w*h;u32 *scene=malloc(n*4),*heat=malloc(n*4);assert(scene&&heat);
    /* Arbitrary replacement size and three alpha levels. All source RGB
     * equals the background, even at bilinear edges. */
    u8 pixels[3*12],alpha[12];for(unsigned i=0;i<12;i++){pixels[i*3]=0x50;pixels[i*3+1]=0x60;pixels[i*3+2]=0x70;alpha[i]=(i%3==0)?0:(i%3==1)?128:255;}
    AvpGpuRgbImage im={0};im.width=3;im.height=4;im.rgb=pixels;im.alpha=alpha;
    for(size_t i=0;i<n;i++){scene[i]=0x506070;heat[i]=0x81506070;}
    AvpJaguarFramebuffer fb={w,h,scene};state.host_filter_mask=1u<<AVP_FILTER_WEAPONS;state.host_filter_mode=linear?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;
    avp_vision_coverage_begin(scene,n);assert(draw_fp_rgba_wide(&state,&fb,&im,110,120,140,90));
    size_t hits=0;for(size_t i=0;i<n;i++){assert((scene[i]&0xffffffu)==0x506070);hits+=(scene[i]>>24)!=255u;}
    avp_vision_coverage_finish_r593(scene,NULL,heat,n,1);size_t cleared=0;for(size_t i=0;i<n;i++){assert(scene[i]==0x506070);cleared+=heat[i]==0;}assert(cleared==hits&&hits&&hits<n);
    covered_count+=hits;collision_count+=hits;checks+=n;free(scene);free(heat);
}
int main(int argc,char **argv){assert(argc==2);memset(empty,255,sizeof empty);for(int id=0;id<25;id++){AvpFpOverlayDesc d;assert(avp_gpu_fp_overlay_desc(id,&d));load(argv[1],d.file,d.palette_file,208);}for(int id=0;id<5;id++){AvpFpUseOverlayDesc d;assert(avp_gpu_fp_use_overlay_desc(id,&d));load(argv[1],d.file,d.palette_file,16);}
    const unsigned sizes[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
    for(unsigned k=0;k<4;k++)for(int linear=0;linear<2;linear++){
        for(int id=0;id<25;id++){pose=(AvpFirstPersonOverlayState){0};pose.overlay_visible=1;pose.overlay_id=id;pose.swing_enabled=1;pose.swing_x=id%7-3;pose.swing_y=id%5-2;weapon(sizes[k][0],sizes[k][1],k>=2,linear,1,0);}
        for(int id=0;id<5;id++){pose=(AvpFirstPersonOverlayState){0};pose.use1_visible=1;pose.use1_id=id;weapon(sizes[k][0],sizes[k][1],k>=2,linear,0,0);}
        for(int rep=0;rep<2;rep++)for(int living=0;living<2;living++)actor(sizes[k][0],sizes[k][1],rep,linear,living);
        if(k>=2)png_weapon(sizes[k][0],sizes[k][1],linear);
    }
    assert(covered_count&&collision_count);printf("PASS %llu framebuffer pixels, %llu covered writes, %llu identical RGB collisions\n",checks,covered_count,collision_count);return 0;}
