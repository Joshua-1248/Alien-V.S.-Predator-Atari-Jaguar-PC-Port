#ifndef AVP_MICRO_MAZE_INTERP_FAST_H
#define AVP_MICRO_MAZE_INTERP_FAST_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
/* Unchanged door pairs need no interpolation. All other bytes are copied
 * exactly and changed pairs use the same arithmetic as the existing path. */
static inline void avp_micro_maze_interp(uint8_t *dst,const uint8_t *cur,
    const uint8_t *prev,size_t bytes,double alpha)
{
    memcpy(dst,cur,bytes);
    /* Door motion is usually sparse. Compare complete 32-cell blocks
     * first; a changed non-door byte merely selects the slow block. */
    size_t block=0;
    while(block<bytes){
        const size_t remaining=bytes-block;
        const size_t len=remaining<256u?remaining:256u;
        if(memcmp(cur+block,prev+block,len)==0){block+=len;continue;}
        const size_t end=block+len;
        for(size_t o=block;o+8u<=end;o+=8u){
        uint16_t a,b;
        memcpy(&a,cur+o+6u,sizeof a);memcpy(&b,prev+o+6u,sizeof b);
        if(a==b)continue;
        for(unsigned k=6u;k<8u;k++){
            double q=(double)prev[o+k]+((double)cur[o+k]-(double)prev[o+k])*alpha;
            if(q<0.0)q=0.0;
            if(q>255.0)q=255.0;
            dst[o+k]=(uint8_t)(q+0.5);
        }
        }
        block=end;
    }
}
/* Return the read-only source directly if the interpolation cannot change
 * any byte. Callers consume the view synchronously during rendering. */
static inline const uint8_t *avp_micro_maze_view(uint8_t *scratch,
    const uint8_t *cur,const uint8_t *prev,size_t bytes,double alpha)
{
    if(alpha==1.0 || memcmp(cur,prev,bytes)==0)return cur;
    avp_micro_maze_interp(scratch,cur,prev,bytes,alpha);
    return scratch;
}
#endif
