#include "../../pc_host/src/pc_void_duplicate_r599.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    AvpVoidDuplicateR599 s={0};
    uint32_t a[17]={0}, b[17]={0};
    assert(!avp_void_duplicate_skip_r599(&s,1,a,b,sizeof a));
    avp_void_duplicate_note_r599(&s,1000);
    assert(avp_void_duplicate_skip_r599(&s,1001,a,b,sizeof a));
    assert(!avp_void_duplicate_skip_r599(&s,999,a,b,sizeof a));
    assert(!avp_void_duplicate_skip_r599(&s,100001000,a,b,sizeof a));
    assert(avp_void_duplicate_skip_r599(&s,100000999,a,b,sizeof a));
    assert(!avp_void_duplicate_skip_r599(&s,1001,a,a,sizeof a));
    assert(!avp_void_duplicate_skip_r599(&s,1001,a,NULL,sizeof a));
    assert(!avp_void_duplicate_skip_r599(&s,1001,a,b,0));
    for(unsigned i=0;i<17;i++)for(unsigned bit=0;bit<32;bit++){
        b[i]=1u<<bit;
        assert(!avp_void_duplicate_skip_r599(&s,1001,a,b,sizeof a));
        b[i]=0;
    }
    avp_void_duplicate_reset_r599(&s);
    assert(!avp_void_duplicate_skip_r599(&s,1001,a,b,sizeof a));
    puts("PASS duplicate exact comparison, all 544 single-bit changes, heartbeat and invalidation");
}
