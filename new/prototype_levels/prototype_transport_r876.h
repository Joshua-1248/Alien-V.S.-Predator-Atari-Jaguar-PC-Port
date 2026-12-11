#ifndef AVP_PROTOTYPE_TRANSPORT_R876_H
#define AVP_PROTOTYPE_TRANSPORT_R876_H
#include <stdint.h>
#include <stddef.h>
/* April 8 1994, raw ROM offsets 0x935c..0x93e0, 0x1450..0x14bf.
 * The elevator panel selects a perpendicular marker (first side xor 1,
 * then xor 3). A zero canonical door byte is required. No level +/- rule. */
static inline int avp_april_lift_marker_r876(const uint8_t *maze,size_t bytes,unsigned cell,unsigned side,unsigned *marker){
    if(!maze||!marker||side>3u||cell>=4096u||bytes<32768u)return 0;
    const unsigned base=cell*8u;
    unsigned s=side^1u;
    if(maze[base+s]!=0x40u){s^=2u;if(maze[base+s]!=0x40u)return 0;}
    const unsigned x=cell%64u,y=cell/64u;
    if((s==2u&&x==63u)||(s==3u&&y==63u))return 0;
    static const unsigned door[4]={6u,7u,14u,519u};
    if(maze[base+door[s]])return 0;
    *marker=base+s;return 1;
}
/* All five native airlock interlock records; generated values checked against
 * the original ROM pointer table by the accompanying audit. */
typedef struct AvpAprilInterlockR876 {unsigned level,door,count;uint16_t required[2];} AvpAprilInterlockR876;
static const AvpAprilInterlockR876 avp_april_interlocks_r876[]={
    {1,30751,2,{28191,28726}}, {5,1063,1,{3623,0}},
    {11,13511,1,{10951,0}}, {12,1207,2,{1742,3767}},
    {12,1742,2,{1207,3767}}
};
static inline unsigned avp_april_door_offset_r876(unsigned cell,unsigned side){
    static const unsigned door[4]={6u,7u,14u,519u};
    if(cell>=4096u||side>3u||(side==2u&&cell%64u==63u)||(side==3u&&cell/64u==63u))return 32768u;
    return cell*8u+door[side];
}
#endif
