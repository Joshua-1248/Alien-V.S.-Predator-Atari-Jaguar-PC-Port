#include "jaguar/avp_gpu/presentation_interp.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    size_t cases=0;
    for(unsigned i=0;i<avp_presentation_rate_count();i++){
        const u64 p=avp_presentation_host_frame_period(avp_presentation_rate_at(i));
        const u64 deadline=1000000000ull;
        for(unsigned j=0;j<1000;j++){
            const u64 start=deadline+(j%7)*p/8;
            const u64 end=start+(j*p)/64;
            const u64 first=avp_presentation_next_display_deadline(deadline,start,p);
            const u64 next=avp_presentation_render_complete_r596(deadline,start,end,p);
            assert(next>end);
            if(end<first)assert(next==first);
            else{const u64 slack=p/4<500000ull?p/4:500000ull;assert(next-end>=slack);assert(next-end<=p+slack);}
            const u64 nearest=end+100000ull;
            assert(avp_presentation_sleep_budget(end,nearest,nearest,next,2000000ull)<=100000ull);
            cases++;
        }
    }
    assert(avp_presentation_render_complete_r596(UINT64_MAX-200u,UINT64_MAX-200u,UINT64_MAX-10u,100u)==UINT64_MAX);
    printf("PASS %zu presentation deadline cases over all 21 rates; missed slots, overload slack, unchanged on-time phase, simulation priority and overflow\n",cases);
}
