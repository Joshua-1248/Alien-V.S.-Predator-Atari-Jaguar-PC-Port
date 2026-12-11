/* Original April ROM's 13 NONE profiles and texture mapping must reach the
 * shared world packet. Exercise every framed map face, both texture modes,
 * early-build isolation and the actual retail lookup. */
#include "../prototype_levels_r873.h"
#include "../../jaguar/avp_gpu/prototype_material_r874.h"
#include "jaguar/avp_gpu/world_scene_packet.h"
#include "jaguar/avp_gpu/maze2_column.h"
#include <assert.h>
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL at line %d: %s\n",__LINE__,#x);abort();}}while(0)
static const unsigned ids[]={58,50,51,38,10,11,29,0,30,20,37,18,1};
int main(int argc,char **argv){
    CHECK(argc==3); FILE *rom=fopen(argv[1],"rb");CHECK(rom); unsigned char record[264],pair[13][256],mapping[52];
    CHECK(!fseek(rom,0x1028,SEEK_SET));CHECK(fread(mapping,1,sizeof mapping,rom)==sizeof mapping);
    for(unsigned i=0;i<13;i++){
        CHECK(avp_proto_be16_r873(mapping+4*i)==ids[i]);CHECK(avp_proto_be16_r873(mapping+4*i+2)==64+i);
        CHECK(!fseek(rom,0x17a0c0L+264L*i,SEEK_SET));CHECK(fread(record,1,sizeof record,rom)==sizeof record);
        CHECK(!memcmp(record,"NONE\0\0\1\0",8));memcpy(pair[i],record+8,256);
        for(unsigned x=0;x<128;x++){int a=(int)(int8_t)pair[i][2*x],b=(int)(int8_t)pair[i][2*x+1];CHECK(a>=-64&&b<=64&&a<=b);CHECK(avp_gpu_maze2_window_pair_transmits(pair[i],x)==(a<b));}
    }
    fclose(rom);char dir[4096];snprintf(dir,sizeof dir,"%s/1994-04-08/original_textures",argv[2]);unsigned char shipped[13][256];CHECK(avp_proto_crc_read_r873(dir,"window_pairs_r889.bin",&shipped[0][0],sizeof shipped,0xa45f9604u));CHECK(!memcmp(shipped,pair,sizeof pair));
    AvpAvpGpuState *s=calloc(1,sizeof *s);AvpWorldScenePacket *p=calloc(1,sizeof *p);AvpProtoLevelR873 *levels=calloc(12,sizeof *levels);unsigned char lut[12*512],rgb[3]={1,2,3};AvpGpuRgbImage hi[74]={0};AvpHiresApertureR869 ap[74]={0};float edges[2]={-30,30};int enabled=0;CHECK(s&&p&&levels);
    for(unsigned l=0;l<12;l++){CHECK(avp_proto_load_april_r873(argv[2],l+1,&levels[l]));memcpy(lut+l*512,levels[l].lut,512);}
    for(unsigned i=0;i<63;i++){s->panel_tex[i]=(AvpGpuRgbImage){128,128,rgb,NULL,NULL};hi[i]=(AvpGpuRgbImage){512,512,rgb,NULL,NULL};ap[i]=(AvpHiresApertureR869){1,edges,0};}
    s->host_prototype_material_r874=lut;s->host_prototype_group_r889=1;s->host_world_tex=hi;s->host_world_tex_enabled=&enabled;s->host_world_apertures_r869=ap;memcpy(s->window_pairs,pair,sizeof pair);memset(s->window_pair_loaded,1,13);
    CHECK(avp_world_scene_init(p,64,48));unsigned faces=0;
    for(enabled=0;enabled<=1;enabled++)for(unsigned l=0;l<12;l++){
        CHECK(avp_world_scene_begin(p,s,levels[l].maze+8,64,64,l+1,1.5,1.5,1,0,0,1,32));CHECK(!memcmp(p->window_pairs,pair,sizeof pair));
        for(unsigned i=0;i<4096;i++)for(unsigned f=0;f<4;f++){
            unsigned w=levels[l].maze[8+i*8+f],t=(w>>3)&15; if(!(t==3||t==4||t==6||(t>=9&&t<=11)||t>=13))continue;
            unsigned id=levels[l].lut[w],idx=0;while(idx<13&&ids[idx]!=id)idx++;CHECK(idx<13);CHECK(p->wall_image[w]==id);CHECK(p->wall_window_pair[w]==idx);CHECK(p->window_pair_loaded[idx]);CHECK(p->aperture_r869[id]==(enabled?&ap[id]:NULL));faces++;
        }
    }
    for(unsigned group=2;group<=3;group++){s->host_prototype_group_r889=group;for(unsigned w=0;w<256;w++)CHECK(!avp_material_wall_window_pair_file_r874(s,1,w,NULL));}
    s->host_prototype_material_r874=NULL;s->host_prototype_group_r889=0;for(unsigned l=1;l<=15;l++)for(unsigned w=0;w<256;w++){unsigned a=999,b=999;CHECK(avp_material_wall_window_pair_file_r874(s,l,w,&a)==avp_gpu_wall_window_pair_file(l,w,&b));CHECK(a==b);}
    avp_world_scene_destroy(p);free(p);free(s);free(levels);printf("PASS: 13 ROM profiles; %u framed face checks across both texture modes; %u assertions\n",faces,checks);return 0;
}
