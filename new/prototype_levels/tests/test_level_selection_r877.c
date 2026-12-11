#include "../level_selection_r877.h"
#include "../../multiplayer/local_mp_retail_maps.h"
#include <assert.h>
#include <string.h>
int main(void){
    unsigned id=1; char label[80];
    for(unsigned i=2;i<=15;i++){id=avp_select_cycle_r877(id,1,1,0);assert(id==i);}
    for(unsigned i=17;i<=28;i++){id=avp_select_cycle_r877(id,1,1,0);assert(id==i);assert(avp_select_native_r877(id)==i-16);}
    assert(avp_select_cycle_r877(28,1,1,0)==1);
    assert(avp_select_cycle_r877(1,-1,1,0)==28);
    assert(avp_select_cycle_r877(17,-1,1,0)==15);
    assert(avp_select_cycle_r877(17,-1,1,1)==16);
    assert(avp_select_cycle_r877(1,-1,0,1)==16);
    assert(avp_select_cycle_r877(15,1,0,0)==1);
    assert(avp_select_native_r877(16)==0 && avp_select_native_r877(29)==1 && avp_select_native_r877(30)==1);
    avp_select_label_r877(17,label,sizeof label);assert(!strcmp(label,"April 8 1994 Beta - Level 01"));
    assert(avp_select_cycle_r877(28,1,7,0)==29);
    assert(avp_select_cycle_r877(29,1,7,0)==30);
    assert(avp_select_cycle_r877(30,1,7,0)==1);
    assert(avp_select_cycle_r877(1,-1,7,0)==30);
    assert(avp_select_cycle_r877(15,1,2,0)==29);
    assert(avp_select_cycle_r877(15,1,4,0)==30);
    assert(avp_select_cycle_r877(29,1,2,0)==1);
    assert(avp_select_group_r880(29)==2&&avp_select_group_r880(30)==3);
    AvpMpRetailMaps store={0}; AvpMpRetailMapSource src[15]={0}; uint8_t maps[15][16]={{0}};
    for(unsigned i=0;i<15;i++){maps[i][1]=maps[i][3]=1;src[i]=(AvpMpRetailMapSource){87+i,maps[i],sizeof maps[i],1,1};}
    assert(avp_mp_retail_maps_init_count_r877(&store,src,12,12));
    assert(!avp_mp_retail_maps_acquire(&store,0,13));assert(!avp_mp_retail_maps_acquire(&store,0,15));
    AvpMpRetailMap *m=avp_mp_retail_maps_acquire(&store,0,12);assert(m);assert(avp_mp_retail_maps_release(&store,0,12,m));assert(avp_mp_retail_maps_destroy(&store));
    assert(avp_mp_retail_maps_init(&store,src,15));m=avp_mp_retail_maps_acquire(&store,0,15);assert(m);assert(avp_mp_retail_maps_release(&store,0,15,m));assert(avp_mp_retail_maps_destroy(&store));
    assert(avp_mp_retail_maps_init_count_r877(&store,src,1,1));
    assert(!avp_mp_retail_maps_acquire(&store,0,2));m=avp_mp_retail_maps_acquire(&store,0,1);assert(m);assert(avp_mp_retail_maps_release(&store,0,1,m));assert(avp_mp_retail_maps_destroy(&store));
    puts("PASS: all four collections, wrapping, labels, distinct 1/12/15-map catalogs and bounds");return 0;
}
