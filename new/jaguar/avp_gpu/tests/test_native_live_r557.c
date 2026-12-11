/* Exercise the actual production point floor/wall and HUD blend functions,
 * not just the isolated prototypes. Link with section GC (no game loop). */
#include "../software_renderer.c"
#include <assert.h>
static AvpR557Frame frame;
static AvpAvpGpuState state;
static u32 pixels[AVP_R557_COUNT],legacy[AVP_R557_COUNT];
static u16 texture[128*128];
static u8 texrgb[128*128*3],maze[8*16*16];
static float depth[AVP_R557_COUNT];
int main(void){
    ensure_cry_rgb_table();
    for(unsigned i=0;i<128u*128u;i++)texture[i]=(u16)(0x9a00u|(i&255u));
    AvpGpuRgbImage tex={128,128,texrgb,texture,NULL};
    AvpJaguarFramebuffer fb={0},old={0};fb.width=old.width=320;fb.height=old.height=228;fb.pixels=pixels;old.pixels=legacy;
    AvpFloorPass pass={0};pass.state=&state;pass.fb=&old;pass.maze=maze;pass.mw=16;pass.mh=16;
    pass.px=pass.py=8.5;pass.fx=1;pass.ry=1;pass.focal=160;pass.flat_tex[0]=&tex;
    unsigned nfloor=0,nwall=0;
    for(unsigned rotation=0;rotation<4;rotation++){
        memset(pixels,0,sizeof pixels);memset(legacy,0,sizeof legacy);pass.flat_rotation[0]=rotation;
        r557_surface=NULL;pass.fb=&old;avp_floor_rows(&pass,0,228);
        r557_surface=avp_r557_frame_begin(&frame,pixels);pass.fb=&fb;avp_floor_rows(&pass,0,228);
        for(size_t i=0;i<AVP_R557_COUNT;i++){
            assert(pixels[i]==legacy[i]);
            if(avp_native_cry_valid(r557_surface,i)){
                assert((frame.words[i]&0xff00u)==0x9a00u);assert(k_cry_rgb[frame.words[i]]==pixels[i]);nfloor++;
            }
        }
    }
    PcRayHit hit={0};hit.clip_lo=0;hit.clip_hi=228;hit.d=1;
    AvpMaze2Occlusion occ={0};occ.width=320;occ.height=228;occ.depth=depth;
    for(unsigned k=0;k<2;k++){
        const int height=k?93:192,base=20,shift=5,shade=-13;
        const unsigned x=44+k;
        for(size_t i=0;i<AVP_R557_COUNT;i++)depth[i]=1000;
        for(int y=base;y<base+height;y+=7)depth[(size_t)y*320+x]=0.5f;
        draw_wall_seg_shift(&state,&fb,&hit,x,base,base+height,base,height,&tex,11,shift,shade,&occ,1.0f);
        for(int y=base;y<base+height;y++)if((y-base)%7){
            const size_t at=(size_t)y*320+x;
            int row=((2*(y-base)+1)*128)/(2*height)+shift;if(row>127)row=127;
            u16 c=texture[row*128+11];int q=(c&255)-13;if(q<0)q=0;
            const u16 expected=(u16)((c&0xff00u)|q);
            assert(avp_native_cry_valid(r557_surface,at)&&frame.words[at]==expected);
            assert(pixels[at]==k_cry_rgb[expected]&&depth[at]==1.0f);nwall++;
        }
    }
    /* Explicit same-RGB legacy write must invalidate its native provenance. */
    avp_r557_store(r557_surface,0,0xa100,k_cry_rgb);avp_r557_store(r557_surface,1,0x9100,k_cry_rgb);
    avp_vision_coverage_begin(pixels,AVP_R557_COUNT);
    put(&fb,0,0,k_cry_rgb[0xa100]);avp_r557_resolve_rgb_writes(r557_surface);
    assert(!avp_native_cry_valid(r557_surface,0)&&avp_native_cry_valid(r557_surface,1));
    for(size_t i=0;i<AVP_R557_COUNT;i++)assert(!(pixels[i]&0xff000000u));
    /* Real HUD entry point uses the original word (not the RGB adapter). */
    unsigned nblend=0;
    for(unsigned i=0;i<65536u;i++){
        const u16 ink=(u16)(i^0x807fu);avp_r557_store(r557_surface,i,(u16)i,k_cry_rgb);
        hud_rmw_apply_native(&state,&fb,i,ink);
        const u16 expected=ink?avp_jaguar_rmw_blend_cry((u16)i,ink):(u16)i;
        assert(frame.words[i]==expected&&pixels[i]==k_cry_rgb[expected]);nblend++;
    }
    assert(nfloor>0&&nwall>0);r557_surface=NULL;
    printf("PASS: production floor RGB parity and native checks=%u; wall depth/CRY checks=%u; HUD CRY blends=%u; same-RGB invalidation and tag removal PASS\n",nfloor,nwall,nblend);
    return 0;
}
