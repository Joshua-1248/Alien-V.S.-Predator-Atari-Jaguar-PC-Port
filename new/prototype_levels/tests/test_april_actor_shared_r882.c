/* Test the actual generated shared AMP implementation, not a duplicate
 * spawn routine. The original retail centering must remain unchanged. */
#include <assert.h>
#include <stdio.h>
#include "../../../src/game/amp.c"
#include "../april_actor_placement_r882.h"
u32 x_pos,y_pos,fire_distance,ccn_xsave,ccn_ysave;
s16 cur_level=1,num_cocoons,game_over,key_lock;
u8 acs_level;
u16 invisflag;
s32 score;
s16 player_type,player_energy,use_cocoon;
AvpCocoonState cocoon_data[AVP_MAX_COCOONS];
void place_grid(void){}
void MakeCocoon(u32 x,u32 y){(void)x;(void)y;}
int LineOfSight(const AvpXY *a,const AvpXY *b){(void)a;(void)b;return 0;}
u16 avp_random(void){return 0;}
s32 sin_d0(u16 a){(void)a;return 0;}
s32 cos_d0(u16 a){(void)a;return 0x4000;}
int main(int argc,char **argv){
    assert(argc==2);AvpProtoLevelR873 *p=malloc(sizeof *p);assert(p);
    avp_amp_bind_retail_source_templates_and_random();unsigned total=0;
    for(unsigned l=1;l<=12;l++){assert(avp_proto_load_april_r873(argv[1],l,p));for(unsigned k=0;k<3;k++){
        avp_april_access_mode_r878(1);InitAMPs();reset_free_list();
        player_type=k==0?PT_ALIEN:k==1?PT_HUMAN:PT_PREDATOR;
        AvpAmpPlacement list[AVP_NUM_AMPS+1];unsigned n=0;
        for(unsigned i=0;i<p->actor_count[k];i++)if(avp_april_actor_placement_r882(p->actors[k]+6*i,&list[n]))n++;
        list[n]=(AvpAmpPlacement){-1,0,0};const AvpAmpPlacement *cursor=list;next_creature(&cursor);
        assert(cursor==list+n);
        for(unsigned i=0;i<n;i++){AvpAmp *a=&amp_data[i];assert((u32)a->xpos==(u32)(u16)list[i].x*256u);assert((u32)a->ypos==(u32)(u16)list[i].y*256u);assert(a->astype==list[i].def);if(list[i].def==35){assert(a->creature==AC_ALIEN&&a->mode==chase_player&&a->xvector==1);}total++;}
    }}
    avp_april_access_mode_r878(0);InitAMPs();AvpAmpPlacement q={0x123,0x456,35};apply_template(&amp_data[0],&q);assert(amp_data[0].xpos==0x18000&&amp_data[0].ypos==0x48000);assert(amp_data[0].xvector==1);free(p);assert(total==920);printf("PASS: %u real shared AMP placements, original fractions and bite family; retail centering unchanged\n",total);return 0;
}
