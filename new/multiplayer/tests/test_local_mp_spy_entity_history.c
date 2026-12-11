#include "local_mp_spy_entity_history.h"
#include "../../jaguar/avp_gpu/actor_interp_r571.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static u32 gens[AVP_NUM_AMPS];
static u32 generation(unsigned i){return gens[i];}
int main(void)
{
    AvpAvpGpuState *viewer=calloc(1,sizeof *viewer);
    AvpMpWorldPresentationHistory *world=calloc(2,sizeof *world);
    AvpAmp *live=calloc(AVP_NUM_AMPS,sizeof *live);
    u8 maze[64u*64u*8u]={0};
    AvpMpSpyEntityHistory saved;
    assert(viewer&&world&&live);
    viewer->have_prev_sim=1;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        viewer->amp_prev_x[i]=1000+(s32)i;
        viewer->amp_prev_y[i]=2000+(s32)i;
        viewer->amp_prev_angle[i]=(u16)(11u+i);
        viewer->amp_prev_generation[i]=100+i;
        live[i].xpos=3000+(s32)i; live[i].ypos=4000+(s32)i;
        live[i].angle=(u16)(22u+i); gens[i]=200+i;
    }
    maze[5]=31;
    avp_mp_world_presentation_capture(&world[0],live,gens,maze,64,64,3,8);
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        live[i].xpos+=2000; live[i].ypos+=2000; live[i].angle+=11;
    }
    maze[5]=63;
    avp_mp_world_presentation_capture(&world[1],live,gens,maze,64,64,4,8);
    assert(world[0].maze[5]==31 && world[1].maze[5]==63);
    assert(avp_mp_world_presentation_matches(&world[0],3,64,64,8));
    assert(!avp_mp_world_presentation_matches(&world[0],4,64,64,8));
    assert(!avp_mp_world_presentation_matches(&world[0],3,64,64,9));
    assert(!avp_mp_world_presentation_matches(&world[0],3,32,64,8));
    assert(!avp_mp_world_presentation_matches(NULL,3,64,64,8));
    avp_mp_spy_entities_begin(viewer,&world[0],1,live,generation,&saved);
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        assert(viewer->amp_prev_x[i]==3000+(s32)i);
        assert(viewer->amp_prev_y[i]==4000+(s32)i);
        assert(viewer->amp_prev_angle[i]==22u+i);
        assert(viewer->amp_prev_generation[i]==gens[i]);
        for(unsigned a=0;a<=4;a++){
            s32 x=avp_r571_actor_axis(viewer->amp_prev_x[i],live[i].xpos,a/4.0);
            s32 y=avp_r571_actor_axis(viewer->amp_prev_y[i],live[i].ypos,a/4.0);
            assert(x==3000+(s32)i+500*(s32)a);
            assert(y==4000+(s32)i+500*(s32)a);
        }
    }
    gens[25]++;
    assert(viewer->amp_prev_generation[25]!=generation(25));
    avp_mp_spy_entities_end(viewer,&saved);
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        assert(viewer->amp_prev_x[i]==1000+(s32)i);
        assert(viewer->amp_prev_y[i]==2000+(s32)i);
        assert(viewer->amp_prev_angle[i]==11u+i);
        assert(viewer->amp_prev_generation[i]==100u+i);
    }
    avp_mp_spy_entities_begin(viewer,&world[1],1,live,generation,&saved);
    assert(viewer->amp_prev_x[25]==5025);
    avp_mp_spy_entities_end(viewer,&saved);
    viewer->have_prev_sim=0;
    avp_mp_spy_entities_begin(viewer,&world[0],0,live,generation,&saved);
    assert(viewer->amp_prev_x[25]==5025);
    assert(viewer->amp_prev_generation[25]==generation(25));
    assert(viewer->have_prev_sim==1);
    avp_mp_spy_entities_end(viewer,&saved);
    assert(viewer->have_prev_sim==0);
    avp_mp_world_presentation_capture(&world[0],live,gens,maze,65,64,3,9);
    assert(!world[0].tick);
    /* Stamps correspond to the incoming committed session tick. A skipped
     * actor tick, cross-level transfer or same-level respawn invalidation
     * must select current weapon/damage rather than stale history. */
    unsigned stamp_cases=0;
    for(unsigned subject=0;subject<68;subject++){
        const AvpMpSpyPoseStamp stamp={8,1u+subject%15u};
        for(unsigned level=1;level<=15;level++)for(uint64_t tick=0;tick<=10;tick++){
            assert(avp_mp_spy_pose_matches(stamp,level,tick)==
                (tick==8 && level==stamp.level));
            stamp_cases++;
        }
        assert(!avp_mp_spy_pose_matches((AvpMpSpyPoseStamp){0,stamp.level},stamp.level,8));
    }
    printf("spy pose stamp: %u cases plus 68 respawn invalidations PASS\n",stamp_cases);
    free(live);free(world);free(viewer);
    puts("spy world history: all AMP slots, five interpolation phases, generations, doors, cross-level, stale tick, restore PASS");
    return 0;
}
