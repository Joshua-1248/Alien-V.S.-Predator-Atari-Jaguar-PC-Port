#ifndef AVP_PROTOTYPE_RUNTIME_R875_H
#define AVP_PROTOTYPE_RUNTIME_R875_H
/* Native retail gameplay adapter. Data is session-owned; no preview renderer,
 * no alternate player loop, no prototype addresses executed on the host. */
#include "prototype_levels_r873.h"
#include "april_actor_placement_r882.h"
#include "early_levels_r880.h"
#include "avp_resources.h"
#include "levels.h"
#include "amp.h"
#include "doors.h"
#include "player.h"
#include "prototype_transport_r876.h"
#include "april_panels_r877.h"
extern void avp_doors_set_april_prototype_r876(int enabled);
#define AVP_APRIL_LEVELS 12u
typedef struct AvpAprilRuntimeR877 {
    int active;
    AvpProtoLevelR873 *raw;
    AvpLevelInfo levels[AVP_APRIL_LEVELS];
    AvpDoorLevelMeta meta[AVP_APRIL_LEVELS];
    AvpDoorInterlockEntry interlocks[AVP_APRIL_LEVELS][2];
    AvpDoorAccessEntry access[AVP_APRIL_LEVELS][156];
    AvpDoorExitEntry exits[AVP_APRIL_LEVELS][103];
    AvpAmpPlacement actors[AVP_APRIL_LEVELS][AVP_NUM_AMPS+1];
    u8 materials[AVP_APRIL_LEVELS*512];
    unsigned imported,unresolved;
} AvpAprilRuntimeR877;
static AvpAprilRuntimeR877 april_r875;
static const AvpAmpPlacement april_empty_actors_r875[]={{-1,0,0}};
static const AvpAmpRandomEntry april_empty_random_r875[]={{-1,0}};
static void april_bind_r877(void);
static int april_stage_r875(const char *root,unsigned species,AvpMazeCandidate *maps,unsigned *count){
    AvpProtoLevelR873 *raw=calloc(AVP_APRIL_LEVELS,sizeof(*raw));
    if(!raw)return 0;
    AvpMazeCandidate next[AVP_APRIL_LEVELS]={0};
    const unsigned group=species==PT_ALIEN?0u:species==PT_PREDATOR?2u:1u;
    for(unsigned l=0;l<AVP_APRIL_LEVELS;l++){
        AvpProtoLevelR873 *p=raw+l;
        if(!avp_proto_load_april_r873(root,l+1,p)||p->exit_count>103||p->access_count>156||p->actor_count[group]>AVP_NUM_AMPS)goto fail;
        next[l]=(AvpMazeCandidate){87u+l,0,64,64,malloc(sizeof(p->maze)),sizeof(p->maze)};
        if(!next[l].decoded)goto fail;
        memcpy(next[l].decoded,p->maze,sizeof(p->maze));
        /* 0x80 is reflected empty wall, not an authored solid face. */
        for(unsigned c=0;c<4096;c++)for(unsigned f=0;f<4;f++)if(next[l].decoded[8+c*8+f]==128)next[l].decoded[8+c*8+f]=0;
        memcpy(april_r875.materials+l*512,p->lut,512);
        april_r875.levels[l]=(AvpLevelInfo){(u16)(77+l),p->start_x,p->start_y,p->start_angle};
        for(unsigned n=0;n<p->exit_count;n++){
            const u8 *r=p->exits+8*n;unsigned o=avp_proto_be16_r873(r),x=avp_proto_be16_r873(r+2),y=avp_proto_be16_r873(r+4),dest=avp_proto_be16_r873(r+6);
            if(o>=32768u||(o&7u)>3u||x>=64||y>=64||dest<1||dest>12)goto fail;
            april_r875.exits[l][n]=(AvpDoorExitEntry){(u16)o,(u16)x,(u16)y,(u16)dest};
        }
        for(unsigned n=0;n<p->access_count;n++){
            const u8 *r=p->access+4*n;unsigned o=avp_proto_be16_r873(r);if(o>=32768u||(o&7u)<6u)goto fail;
            april_r875.access[l][n]=(AvpDoorAccessEntry){(u16)o,(s16)avp_proto_be16_r873(r+2)};
        }
        april_r875.meta[l]=(AvpDoorLevelMeta){april_r875.access[l],p->access_count,april_r875.exits[l],p->exit_count,NULL,0};
        unsigned ni=0;
        for(unsigned n=0;n<sizeof(avp_april_interlocks_r876)/sizeof(avp_april_interlocks_r876[0]);n++){
            const AvpAprilInterlockR876 *a=&avp_april_interlocks_r876[n];
            if(a->level!=l+1u)continue;
            if(ni>=2u)goto fail;
            april_r875.interlocks[l][ni++]=(AvpDoorInterlockEntry){(u16)a->door,a->required,a->count};
        }
        april_r875.meta[l].interlocks=april_r875.interlocks[l];
        april_r875.meta[l].interlock_count=ni;
        unsigned used=0;
        for(unsigned n=0;n<p->actor_count[group];n++){
            const u8 *r=p->actors[group]+6*n;
            if(!avp_april_actor_placement_r882(r,&april_r875.actors[l][used])){april_r875.unresolved++;continue;}
            used++;april_r875.imported++;
        }
        april_r875.actors[l][used]=(AvpAmpPlacement){-1,0,0};
    }
    avp_resources_free_mazes(maps,*count);memcpy(maps,next,sizeof(next));*count=AVP_APRIL_LEVELS;
    april_r875.raw=raw;april_r875.active=1;
    april_bind_r877();return 1;
fail:for(unsigned i=0;i<AVP_APRIL_LEVELS;i++)free(next[i].decoded);free(raw);return 0;
}
static unsigned prototype_count_r880(void){return april_r875.active==1?12u:april_r875.active?1u:15u;}
static int early_stage_r880(const char *root,int group,AvpMazeCandidate *maps,unsigned *count){
    unsigned char *maze=malloc(AVP_PROTO_MAZE_BYTES);unsigned dim=0;uint32_t start[3];
    if(!maze)return 0;
    memset(april_r875.materials,255,sizeof(april_r875.materials));
    if(!avp_early_load_r880(root,group,maze,april_r875.materials,&dim,start)){free(maze);return 0;}
    avp_resources_free_mazes(maps,*count);maps[0]=(AvpMazeCandidate){87u,0,dim,dim,maze,8u+dim*dim*8u};*count=1;
    april_r875.levels[0]=(AvpLevelInfo){77,start[0],start[1],start[2]};
    april_r875.actors[0][0]=(AvpAmpPlacement){-1,0,0};april_r875.active=group;april_bind_r877();return 1;
}
static void april_bind_r877(void){
    avp_doors_set_april_prototype_r876(april_r875.active);
    avp_levels_set_table(april_r875.levels,prototype_count_r880());
    avp_doors_bind_level_meta(april_r875.meta,prototype_count_r880());
    for(unsigned l=1;l<=AVP_MAX_LEVEL;l++){
        for(unsigned k=0;k<4;k++)avp_amp_bind_level_list(k,l,(k==AVP_AMP_LIST_COMMON&&l<=prototype_count_r880())?april_r875.actors[l-1]:april_empty_actors_r875);
        for(unsigned k=0;k<3;k++)avp_amp_bind_random_list(k,l,april_empty_random_r875);
    }
}
static void april_panels_r875(unsigned level){(void)avp_april_bind_panels_r877(april_r875.materials,level);if(april_r875.active>1)avp_doors_bind_panel_ids(NULL);}
#endif
