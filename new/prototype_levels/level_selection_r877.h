#ifndef AVP_LEVEL_SELECTION_R877_H
#define AVP_LEVEL_SELECTION_R877_H
#include <stdio.h>
#define AVP_SELECT_RETAIL_COUNT_R877 15u
#define AVP_SELECT_CUSTOM_R877 16u
#define AVP_SELECT_APRIL_FIRST_R877 17u
#define AVP_SELECT_APRIL_COUNT_R877 12u
#define AVP_SELECT_APRIL_LAST_R877 28u
static inline int avp_select_is_april_r877(unsigned id){return id>=17u&&id<=28u;}
#define AVP_SELECT_ALPHA_R880 29u
#define AVP_SELECT_OCTOBER_R880 30u
static inline int avp_select_group_r880(unsigned id){return avp_select_is_april_r877(id)?1:id==29u?2:id==30u?3:0;}
static inline int avp_select_available_r880(unsigned id,int mask){int g=avp_select_group_r880(id);return !g||(mask&(1<<(g-1)));}
static inline unsigned avp_select_native_r877(unsigned id){return avp_select_is_april_r877(id)?id-16u:id==29u||id==30u?1u:id>=1u&&id<=15u?id:0u;}
static inline unsigned avp_select_cycle_r877(unsigned id,int dir,int april,int custom){
    const unsigned max=april?30u:custom?16u:15u;
    if(!id||id>max)id=1u;
    do{id=dir<0?(id==1u?max:id-1u):(id==max?1u:id+1u);}while((!custom&&id==16u)||!avp_select_available_r880(id,april));
    return id;
}
static inline void avp_select_label_r877(unsigned id,char *out,size_t n){
    if(avp_select_is_april_r877(id))snprintf(out,n,"April 8 1994 Beta - Level %02u",id-16u);
    else if(id==29u)snprintf(out,n,"August 18 1993 Alpha - Level 01");
    else if(id==30u)snprintf(out,n,"October 13 1993 Beta - Level 01");
    else if(id==16u)snprintf(out,n,"<Custom Map>");
    else snprintf(out,n,"Retail - Level %02u",id);
}
#endif
