#ifndef AVP_APRIL_PANELS_R877_H
#define AVP_APRIL_PANELS_R877_H
#include "doors.h"
#include "levels.h"
#include "files.h"
#include <string.h>
static inline int avp_april_panel_info_r877(const u8 *materials,unsigned level,AvpDoorPanelIds *ids,u8 *list){
    if(!materials||level<1u||level>12u||!ids||!list)return 0;
    *ids=(AvpDoorPanelIds){0xff,0xff,0xff,0xff,0xff,0xff,0xff};
    const u8 *lut=materials+(level-1u)*512u;
    for(unsigned i=1;i<=AVP_MAX_PANELS;i++)list[i-1]=lut[i];
    if(level<=5)ids->wall2=12;else if(level<=10)ids->airduct1=48;
    return 1;
}
static inline int avp_april_bind_panels_r877(const u8 *materials,unsigned level){
    AvpDoorPanelIds ids;
    if(!avp_april_panel_info_r877(materials,level,&ids,panel_list))return 0;
    panel_pos=AVP_MAX_PANELS;avp_doors_bind_panel_ids(&ids);return 1;
}
#endif
