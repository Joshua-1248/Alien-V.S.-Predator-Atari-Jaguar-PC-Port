#ifndef AVP_EARLY_LEVELS_R880_H
#define AVP_EARLY_LEVELS_R880_H
#include "prototype_levels_r873.h"
static inline const char *avp_early_directory_r880(int group){return group==2?"1993-08-18":group==3?"1993-10-13":"1994-04-08";}
static inline int avp_early_load_r880(const char *root,int group,unsigned char *maze,unsigned char *lut,unsigned *dim,uint32_t start[3]){
    if(!root||(group!=2&&group!=3))return 0;
    char path[4096];int n=snprintf(path,sizeof(path),"%s/%s/levels/level_01",root,avp_early_directory_r880(group));
    unsigned char idx[28];unsigned d=group==2?64u:8u;
    if(n<0||(size_t)n>=sizeof(path)||!avp_proto_read_r873(path,"level_r880.avpi",idx,sizeof(idx))||memcmp(idx,"AVP2",4)||avp_proto_be16_r873(idx+4)!=d||avp_proto_be16_r873(idx+6)!=d)return 0;
    if(!avp_proto_crc_read_r873(path,"maze_r880.bin",maze,8+d*d*8,avp_proto_be32_r873(idx+20))||!avp_proto_crc_read_r873(path,"materials_r880.bin",lut,512,avp_proto_be32_r873(idx+24)))return 0;
    if(avp_proto_be16_r873(maze)!=d||avp_proto_be16_r873(maze+2)!=d)return 0;
    for(unsigned i=0;i<3;i++)start[i]=avp_proto_be32_r873(idx+8+4*i);
    if(start[0]>=d*65536u||start[1]>=d*65536u)return 0;
    for(unsigned c=0;c<d*d;c++)for(unsigned f=0;f<6;f++){unsigned raw=maze[8+c*8+f];if(raw&&lut[raw+(f>=4?256:0)]>=63)return 0;}
    *dim=d;return 1;
}
#endif
