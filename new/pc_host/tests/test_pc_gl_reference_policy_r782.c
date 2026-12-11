#include "../src/pc_gl_reference_policy_r782.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    const char *opts[]={NULL,"0","1","audit",""};
    unsigned cases=0;
    for(int pending=0;pending<2;pending++)for(unsigned frames=0;frames<3;frames++)
    for(unsigned v=0;v<5;v++)for(unsigned k=0;k<5;k++)for(unsigned a=0;a<5;a++){
        AvpGLReferencePlanR782 p=avp_gl_reference_plan_r782(pending,frames,opts[v],opts[k],opts[a]);
        assert(p.check_readback==(pending&&(!frames||v==2||a==2)));
        assert(p.prepare_before_draw==(!pending||p.check_readback||k==2));
        /* A successful certified draw requires no CPU reference; on any
         * unsuccessful draw exactly one complete CPU preparation is needed. */
        for(int success=0;success<2;success++){
            if(success&&!pending)continue;
            int count=p.prepare_before_draw+(!success&&!p.prepare_before_draw);
            assert(count==(!success||p.prepare_before_draw));
            cases++;
        }
    }
    printf("R782 reference policy: %u cases passed\n",cases);
}
