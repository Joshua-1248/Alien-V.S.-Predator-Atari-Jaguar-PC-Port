/* Exercise actual projected AMP initializer and profile table, including
 * the spawn path used by dynamically hatched facehuggers. */
#include <assert.h>
#include <stdio.h>
#include "../../../src/game/amp.c"
int main(void){
    static const int retail[6]={30,300,50,20,20,30};
    avp_amp_bind_retail_source_templates_and_random();
    unsigned checks=0;
    for(int group=0;group<4;group++)for(int choice=0;choice<3;choice++){
        avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();
        int expected=group!=0 && choice!=AVP_ACTORS_RETAIL_R884 && (group==1||choice==AVP_ACTORS_APRIL_R884);
        for(unsigned d=0;d<6;d++){
            AvpAmpPlacement p={0x123,0x456,(u16)d};
            apply_template(&amp_data[0],&p);
            assert(amp_data[0].energy==(expected?100:retail[d]));
            assert(amp_data[0].oldenergy==amp_data[0].energy);
            if(d==3)assert(amp_data[0].ldir==(expected?100:20));
            if(d==0||d==2)assert(amp_data[0].xpos==(group?0x12300:0x18000));
            assert((avp_prototype_actor_template_r884(d,&retail_source_templates[d])!=&retail_source_templates[d])==expected);
            checks++;
        }
        assert(avp_prototype_actor_template_r884(11,&retail_source_templates[11])==&retail_source_templates[11]);
        assert(avp_prototype_group_r883()==group);
        avp_prototype_actor_request_r884(choice==1?2:1);
        assert(avp_marine_base_health_r883()==(expected?100:50)); /* no mid-world mutation */
    }
    avp_april_access_mode_r878(1);avp_prototype_actor_request_r884(1);InitAMPs();
    AvpAmpPlacement q={0x123,0x456,35};apply_template(&amp_data[0],&q);assert(amp_data[0].energy==30&&amp_data[0].xvector==1);
    avp_prototype_actor_request_r884(2);InitAMPs();apply_template(&amp_data[0],&q);assert(amp_data[0].energy==100&&amp_data[0].xvector==1);
    avp_prototype_actor_request_r884(99);assert(avp_prototype_actor_request_get_r884()==0);
    printf("PASS: %u shared AMP profile cases across four level collections; retail isolation, native coordinates, separate templates, deferred selection and invalid setting fallback\n",checks);return 0;
}
