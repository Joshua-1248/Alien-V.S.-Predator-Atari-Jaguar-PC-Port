#include "jaguar/avp_gpu/presentation_interp.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    const AvpPresentationPose start={0x60000u,0x60000u,0xffff0000u};
    AvpPresentationPose end=start,shown;

    for(int step=0;step<=3;step++){
        const u32 travel=0x4200u*(unsigned)(step+1);
        end.x=start.x+travel;
        end.y=start.y-travel;
        end.angle=0x00004000u;

        for(int continuous=0;continuous<=1;continuous++){
            assert(avp_presentation_interpolate_player_pose(
                &start,&end,0.5,&shown,continuous,step));
            assert(shown.x==start.x+travel/2 && shown.y==start.y-travel/2);
        }
        assert(shown.angle==0xffffa000u);

        /* Normal-speed interpolation still snaps a displaced player. */
        if(travel>0x8000u){
            assert(!avp_presentation_interpolate_pose(&start,&end,0.5,&shown));
            assert(shown.x==end.x && shown.y==end.y);
        }
    }

    /* A large translation or forced angle remains a discontinuity at 4x. */
    end=start;
    end.x+=0x21000u;
    assert(!avp_presentation_interpolate_player_pose(&start,&end,0.5,&shown,1,3));
    assert(shown.x==end.x);
    end=start;
    end.angle+=0x40000000u;
    assert(!avp_presentation_interpolate_player_pose(&start,&end,0.5,&shown,1,3));
    assert(shown.angle==end.angle);
    puts("PASS 1x–4x camera interpolation; normal movement, wrap and snaps");
    return 0;
}
