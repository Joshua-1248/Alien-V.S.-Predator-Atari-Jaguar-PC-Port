#include "../include/pc/pc_select_briefing_input_r897.h"
#include "joypad.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    const uint32_t mask=(1u<<FIRE_A)|(1u<<FIRE_B)|(1u<<FIRE_C);
    const uint32_t keys[]={1u<<FIRE_A,1u<<FIRE_B,1u<<FIRE_C};
    unsigned checks=0;
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++){
        AvpPcBriefingInputR897 s={0};
        assert(!avp_pc_briefing_poll_r897(&s,~keys[j],mask,0));
        avp_pc_briefing_begin_r897(&s,~keys[i],mask);
        for(unsigned k=0;k<70;k++)assert(!avp_pc_briefing_poll_r897(&s,~keys[i],mask,0));
        assert(!avp_pc_briefing_poll_r897(&s,UINT32_MAX,mask,0));
        assert(avp_pc_briefing_poll_r897(&s,~keys[j],mask,0));
        assert(s.skipped);
        assert(!avp_pc_briefing_poll_r897(&s,UINT32_MAX,mask,0));
        assert(!avp_pc_briefing_poll_r897(&s,~keys[j],mask,0));
        avp_pc_briefing_begin_r897(&s,UINT32_MAX,mask);
        assert(!avp_pc_briefing_poll_r897(&s,~keys[j],mask,1));
        assert(!avp_pc_briefing_poll_r897(&s,~keys[j],mask,0));
        assert(!avp_pc_briefing_poll_r897(&s,UINT32_MAX,mask,0));
        assert(avp_pc_briefing_poll_r897(&s,~keys[j],mask,0));
        checks+=80;
    }
    printf("PASS: %u host briefing edge, held-selection, menu isolation and reset checks\n",checks);
    return 0;
}
