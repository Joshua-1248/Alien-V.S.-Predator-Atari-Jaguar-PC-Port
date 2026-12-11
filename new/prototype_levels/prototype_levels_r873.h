#ifndef AVP_PROTOTYPE_LEVELS_R873_H
#define AVP_PROTOTYPE_LEVELS_R873_H
/* Read-only prototype pack preflight. No writes to retail state, no runtime
 * pointer rebinding. The native resources retain their original byte order.
 * Material lookup is the R80 research interpretation, not native proof. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <zlib.h>
#define AVP_PROTO_MAZE_BYTES 32776u
#define AVP_PROTO_PANEL_MAX 4096u
#define AVP_PROTO_RECORD_MAX 32768u
#define AVP_PROTO_INDEX_BYTES 62u
typedef struct AvpProtoLevelR873 {
    unsigned char maze[AVP_PROTO_MAZE_BYTES],descriptor[22],panels[AVP_PROTO_PANEL_MAX],lut[512];
    unsigned char exits[AVP_PROTO_RECORD_MAX],access[AVP_PROTO_RECORD_MAX],actors[3][AVP_PROTO_RECORD_MAX];
    unsigned level,panel_bytes,exit_count,access_count,actor_count[3],face_count;
    uint32_t start_x,start_y,start_angle;
} AvpProtoLevelR873;
static inline unsigned avp_proto_be16_r873(const unsigned char *p){return (unsigned)p[0]*256u+p[1];}
static inline uint32_t avp_proto_be32_r873(const unsigned char *p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static inline int avp_proto_read_r873(const char *base,const char *name,unsigned char *out,size_t len){
    char path[4096];int n=snprintf(path,sizeof(path),"%s/%s",base,name);if(n<0||(size_t)n>=sizeof(path))return 0;
    FILE *f=fopen(path,"rb");if(!f)return 0;
    int ok=fread(out,1,len,f)==len&&fgetc(f)==EOF&&!ferror(f);fclose(f);return ok;
}
static inline int avp_proto_crc_read_r873(const char *base,const char *name,unsigned char *out,unsigned len,uint32_t crc){
    return avp_proto_read_r873(base,name,out,len)&&(uint32_t)crc32(0,out,len)==crc;
}
static inline int avp_proto_load_april_r873(const char *root,unsigned level,AvpProtoLevelR873 *out){
    if(!root||!out||level<1u||level>12u)return 0;
    char path[4096];int n=snprintf(path,sizeof(path),"%s/1994-04-08/levels/level_%02u",root,level);if(n<0||(size_t)n>=sizeof(path))return 0;
    unsigned char idx[AVP_PROTO_INDEX_BYTES];
    if(!avp_proto_read_r873(path,"level.avpi",idx,sizeof(idx))||memcmp(idx,"AVP1",4)||avp_proto_be16_r873(idx+4)!=1||avp_proto_be16_r873(idx+6)!=level)return 0;
    AvpProtoLevelR873 *p=calloc(1,sizeof(*p));if(!p)return 0;
    p->level=level;p->panel_bytes=avp_proto_be16_r873(idx+24);p->exit_count=avp_proto_be16_r873(idx+26);p->access_count=avp_proto_be16_r873(idx+28);unsigned actors=avp_proto_be16_r873(idx+30);p->face_count=avp_proto_be32_r873(idx+32);
    if(p->panel_bytes>sizeof(p->panels)||p->exit_count>sizeof(p->exits)/8u||p->access_count>sizeof(p->access)/4u||p->face_count>4096u*6u)goto fail;
    if(!avp_proto_crc_read_r873(path,"maze_64x64_8byte_cells.bin",p->maze,sizeof(p->maze),avp_proto_be32_r873(idx+8))||
       !avp_proto_crc_read_r873(path,"level_descriptor_22_bytes.bin",p->descriptor,sizeof(p->descriptor),avp_proto_be32_r873(idx+12))||
       !avp_proto_crc_read_r873(path,"panel_list_native.bin",p->panels,p->panel_bytes,avp_proto_be32_r873(idx+16))||
       !avp_proto_crc_read_r873(path,"material_lut.bin",p->lut,sizeof(p->lut),avp_proto_be32_r873(idx+20)))goto fail;
    if(memcmp(p->maze,"\x00\x40\x00\x40\x00\x02\x00\x00",8)||avp_proto_be16_r873(p->descriptor)!=level+76u)goto fail;
    p->start_x=avp_proto_be32_r873(p->descriptor+2);p->start_y=avp_proto_be32_r873(p->descriptor+6);p->start_angle=avp_proto_be32_r873(p->descriptor+10);
    if(p->start_x>=64u*65536u||p->start_y>=64u*65536u)goto fail;
    unsigned faces=0;for(unsigned c=0;c<4096u;c++)for(unsigned f=0;f<6u;f++){
        unsigned raw=p->maze[8u+c*8u+f],id=p->lut[raw+(f>=4u?256u:0u)];
        if(raw==0u||(f<4u&&raw==128u))continue;
        if(id>=63u)goto fail;
        faces++;
    }
    if(faces!=p->face_count)goto fail;
    if(!avp_proto_crc_read_r873(path,"gameplay/exits_raw_records.bin",p->exits,p->exit_count*8u,avp_proto_be32_r873(idx+36))||
       !avp_proto_crc_read_r873(path,"gameplay/access_raw_records.bin",p->access,p->access_count*4u,avp_proto_be32_r873(idx+40)))goto fail;
    static const char *names[]={"gameplay/actors_alien_raw_records.bin","gameplay/actors_marine_raw_records.bin","gameplay/actors_predator_raw_records.bin"};
    unsigned total=0;for(unsigned i=0;i<3u;i++){p->actor_count[i]=avp_proto_be16_r873(idx+56u+i*2u);if(p->actor_count[i]>sizeof(p->actors[i])/6u||!avp_proto_crc_read_r873(path,names[i],p->actors[i],p->actor_count[i]*6u,avp_proto_be32_r873(idx+44u+i*4u)))goto fail;total+=p->actor_count[i];}
    if(total!=actors)goto fail;
    *out=*p;free(p);return 1;
fail:free(p);return 0;
}
static inline int avp_proto_check_r873(const char *root){
    AvpProtoLevelR873 *p=malloc(sizeof(*p));if(!p)return 2;
    unsigned faces=0,exits=0,access=0,actors=0;
    for(unsigned level=1;level<=12;level++){
        if(!avp_proto_load_april_r873(root,level,p)){fprintf(stderr,"Prototype level %02u: missing or invalid data\n",level);free(p);return 2;}
        unsigned count=p->actor_count[0]+p->actor_count[1]+p->actor_count[2];faces+=p->face_count;exits+=p->exit_count;access+=p->access_count;actors+=count;
        printf("April 1994 level %02u: maze %u, start %.5f %.5f, angle %08x; faces %u, exits %u, access %u, actors %u\n",level,level+76u,p->start_x/65536.0,p->start_y/65536.0,(unsigned)p->start_angle,p->face_count,p->exit_count,p->access_count,count);
    }
    char path[4096];int n=snprintf(path,sizeof(path),"%s/1993-08-18/levels/level_01",root);
    if(n<0||(size_t)n>=sizeof(path)||!avp_proto_read_r873(path,"aug_1993_original_map_block_32776.bin",p->maze,sizeof(p->maze))||memcmp(p->maze,"\x00\x00\x40\x00\x40\x00\x02\x00",8)||!avp_proto_read_r873(path,"aug_1993_64x64_cells_32768.bin",p->exits,32768)||memcmp(p->maze+8,p->exits,32768)){fprintf(stderr,"Alpha map candidate: missing or invalid data\n");free(p);return 2;}
    free(p);
    if(faces!=61838u||exits!=103u||access!=156u||actors!=927u)return 2;
    printf("PASS: 12 April levels, %u surfaces, %u exits, %u access records, %u actors; 1 Alpha candidate. Read-only preflight, not gameplay.\n",faces,exits,access,actors);return 0;
}
#endif
