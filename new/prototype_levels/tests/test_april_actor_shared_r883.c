/* Test the actual generated shared AMP implementation, not a duplicate
 * spawn routine. The original retail centering must remain unchanged. */
#include <assert.h>
#include <stdio.h>
#include "../../../src/game/amp.c"
#include "../april_actor_placement_r882.h"
int main(int argc,char **argv){
    assert(argc==2);cur_level=1;AvpProtoLevelR873 *p=malloc(sizeof *p);assert(p);
    avp_amp_bind_retail_source_templates_and_random();unsigned total=0,health=0;
    for(unsigned l=1;l<=12;l++){assert(avp_proto_load_april_r873(argv[1],l,p));for(unsigned k=0;k<3;k++){
        avp_april_access_mode_r878(1);InitAMPs();reset_free_list();
        player_type=k==0?PT_ALIEN:k==1?PT_HUMAN:PT_PREDATOR;
        AvpAmpPlacement list[AVP_NUM_AMPS+1];unsigned n=0;
        for(unsigned i=0;i<p->actor_count[k];i++)if(avp_april_actor_placement_r882(p->actors[k]+6*i,&list[n]))n++;
        list[n]=(AvpAmpPlacement){-1,0,0};const AvpAmpPlacement *cursor=list;next_creature(&cursor);
        assert(cursor==list+n);
        for(unsigned i=0;i<n;i++){AvpAmp *a=&amp_data[i];assert((u32)a->xpos==(u32)(u16)list[i].x*256u);assert((u32)a->ypos==(u32)(u16)list[i].y*256u);assert(a->astype==list[i].def);if(avp_april_enemy_def_r883(list[i].def)){assert(a->energy==100&&a->oldenergy==100);if(a->creature==AC_EGG)assert(a->ldir==100);health++;}if(list[i].def==35){assert(a->creature==AC_ALIEN&&a->mode==chase_player&&a->xvector==1);}total++;}
    }}
    static const int retail_health[6]={30,300,50,20,20,30};
    for(int group=0;group<4;group++){
        avp_april_access_mode_r878(group);assert(avp_prototype_group_r883()==group);
        for(unsigned d=0;d<6;d++){
            InitAMPs();AvpAmpPlacement v={0x123,0x456,(u16)d};
            apply_template(&amp_data[0],&v);assert(amp_data[0].energy==(group==1?100:retail_health[d]));
            assert(amp_data[0].energy==amp_data[0].oldenergy);
        }
    }
    avp_april_access_mode_r878(1);InitAMPs();AvpAmpPlacement egg={0x123,0x456,3};
    avp_amp_set_enemy_stat(AVP_STAT_EGG,AVP_STAT_HEALTH,8);apply_template(&amp_data[0],&egg);
    assert(amp_data[0].energy==200&&amp_data[0].oldenergy==200&&amp_data[0].ldir==200);
    avp_amp_set_enemy_stat(AVP_STAT_EGG,AVP_STAT_HEALTH,4);
    InitAMPs();AvpAmpPlacement marine={0x123,0x456,2};apply_template(&amp_data[0],&marine);
    amp_data[0].energy=90;amp_stunned_start(&amp_data[0]);assert(amp_data[0].timer==5);
    amp_data[0].energy=50;amp_stunned_start(&amp_data[0]);assert(amp_data[0].timer==25);
    avp_april_access_mode_r878(0);InitAMPs();AvpAmpPlacement q={0x123,0x456,35};apply_template(&amp_data[0],&q);assert(amp_data[0].xpos==0x18000&&amp_data[0].ypos==0x48000);assert(amp_data[0].xvector==1);free(p);assert(total==920);printf("PASS: %u real shared AMP placements, original fractions and bite family; retail centering unchanged\n",total);printf("PASS: %u April enemy HP initializations, six enemy families across four collections, egg modifier and Marine stun baseline\n",health);return 0;
}
