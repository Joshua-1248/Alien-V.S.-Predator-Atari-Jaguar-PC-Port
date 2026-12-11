/* Exercise both native and replacement profiles through the shared material
 * resolver and the actual world packet, using different silhouettes. */
#include "../../jaguar/avp_gpu/prototype_material_r874.h"
#include "jaguar/avp_gpu/world_scene_packet.h"
#include "jaguar/avp_gpu/maze2_column.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);abort();}}while(0)
int main(void){
    AvpAvpGpuState *s=calloc(1,sizeof *s);AvpWorldScenePacket *p=calloc(1,sizeof *p);
    unsigned char lut[12*512]={0},rgb[3]={1,2,3},maze[8]={0};
    AvpGpuRgbImage hi[74]={0};AvpHiresApertureR869 native[74]={0},hd[74]={0};
    float nedge[2]={-30,30},hedge[2]={-12,18};int enabled=0;
    CHECK(s&&p);CHECK(avp_world_scene_init(p,64,48));
    s->host_world_tex=hi;s->host_world_tex_enabled=&enabled;s->host_world_apertures_r869=hd;s->host_native_apertures_r890=native;
    for(unsigned group=0;group<4;group++)for(unsigned slot=0;slot<74;slot++){
        s->host_prototype_material_r874=group?lut:NULL;s->host_prototype_group_r889=group;
        s->panel_tex[slot]=(AvpGpuRgbImage){128,128,rgb,NULL,NULL};
        for(enabled=0;enabled<=1;enabled++)for(unsigned image=0;image<=1;image++)for(unsigned mask=0;mask<=1;mask++)for(unsigned original=0;original<=1;original++){
            hi[slot]=image?(AvpGpuRgbImage){512,512,rgb,NULL,NULL}:(AvpGpuRgbImage){0};
            hd[slot]=mask?(AvpHiresApertureR869){1,hedge,0}:(AvpHiresApertureR869){0};
            native[slot]=original?(AvpHiresApertureR869){1,nedge,0}:(AvpHiresApertureR869){0};
            const AvpHiresApertureR869 *expected=enabled&&image&&mask?&hd[slot]:group>=2&&original?&native[slot]:NULL;
            const AvpHiresApertureR869 *got=avp_material_aperture_r890(s,slot);
            CHECK(got==expected);
            CHECK(avp_world_scene_begin(p,s,maze,1,1,1,.5,.5,1,0,0,1,32));
            CHECK(p->aperture_r869[slot]==expected);
            CHECK(p->image[slot].width==(enabled&&image?512u:128u));
            AvpHiresLayoutR869 g;
            CHECK(avp_hr_layout_r869(got,3u<<3,0,.5,&g)==!!expected);
            if(expected){CHECK(g.visibility==2);CHECK(g.count==2);CHECK(g.lo==expected->edges[0]);CHECK(g.hi==expected->edges[1]);}
        }
        s->panel_tex[slot]=(AvpGpuRgbImage){0};hi[slot]=(AvpGpuRgbImage){0};hd[slot]=(AvpHiresApertureR869){0};native[slot]=(AvpHiresApertureR869){0};
    }
    CHECK(!avp_material_aperture_r890(NULL,0));CHECK(!avp_material_aperture_r890(s,74));
    avp_world_scene_destroy(p);free(p);free(s);printf("PASS: 4736 bank/slot/toggle/image/mask/native combinations; %u assertions\n",checks);return 0;
}
