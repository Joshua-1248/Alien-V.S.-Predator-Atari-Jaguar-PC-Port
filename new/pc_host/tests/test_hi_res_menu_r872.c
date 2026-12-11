/* Production PNG loader and shared presentation compositor. */
#include "../src/pc_hi_res_menu_r872.h"
#include <assert.h>
int main(int argc,char **argv){
    assert(argc==2);AvpPcMenuR872 *m=calloc(1,sizeof *m);assert(m);
    avp_pc_menu_load_r872(m,argv[1]);assert(m->loaded==2);
    assert(m->image[239-205].width==640&&m->image[239-205].height==480);
    uint32_t *src=calloc(320u*254u,4),*dst=calloc(800u*480u,4);assert(src&&dst);
    for(size_t i=0;i<320u*254u;i++)src[i]=0x123456;
    AvpJaguarFramebuffer fb={0};fb.pixels=src;fb.width=320;fb.height=254;
    assert(!avp_pc_menu_scale_r872(m,&fb,dst,800,480,80,0,640,480));
    m->capture.count=1;m->capture.layer[0]=(AvpMenuLayerR872){0,239,16,0,14,320,240,320,240};
    m->capture.ink[14*320+1]=1;
    assert(avp_pc_menu_scale_r872(m,&fb,dst,800,480,80,0,640,480));
    assert(dst[79]==0&&dst[720]==0);assert(dst[80]==0x010203&&dst[81]==0x040506);
    assert(dst[82]==0x123456&&dst[83]==0x123456);
    m->capture.layer[1]=(AvpMenuLayerR872){1,2,16,0,14,320,240,320,240};m->capture.count=2;
    assert(avp_pc_menu_scale_r872(m,&fb,dst,800,480,80,0,640,480));assert(dst[80]==0x123456);
    m->file[1][2]=209;assert(avp_pc_menu_scale_r872(m,&fb,dst,800,480,80,0,640,480));assert(dst[80]==0x112233);
    m->capture.layer[1].brightness=8;assert(avp_pc_menu_scale_r872(m,&fb,dst,800,480,80,0,640,480));assert(dst[80]==0x081119);
    avp_pc_menu_destroy_r872(m);free(m);free(src);free(dst);puts("PASS menu PNG loader, sub-native-pixel detail, native ink, partial fallback, overlap, brightness, letterbox");return 0;
}
