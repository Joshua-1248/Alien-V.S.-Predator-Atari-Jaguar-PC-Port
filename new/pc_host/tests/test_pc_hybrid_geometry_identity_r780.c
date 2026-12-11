/* R780: identity must never permit stale geometry after invalidation,
 * allocation changes or uncertified/debug submissions. */
#undef NDEBUG
#include "pc/pc_hybrid_stream_policy.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    const size_t n=2560u*1440u*16u+32u;
    assert(avp_hybrid_stream_geometry_identity(1,1,n,n));
    assert(avp_hybrid_stream_geometry_identity(UINT64_MAX-1,UINT64_MAX-1,n,n));
    assert(!avp_hybrid_stream_geometry_identity(0,0,n,n));
    assert(!avp_hybrid_stream_geometry_identity(1,0,n,n));
    assert(!avp_hybrid_stream_geometry_identity(0,1,n,n));
    assert(!avp_hybrid_stream_geometry_identity(1,2,n,n));
    assert(!avp_hybrid_stream_geometry_identity(2,1,n,n));
    assert(!avp_hybrid_stream_geometry_identity(1,1,n,n-16));
    assert(!avp_hybrid_stream_geometry_identity(1,1,0,0));
    assert(!avp_hybrid_stream_geometry_identity(1,1,AVP_HYBRID_GEOMETRY_MAX_BYTES+1u,AVP_HYBRID_GEOMETRY_MAX_BYTES+1u));
    puts("R780 geometry identity: 10 checks PASS");return 0;
}
