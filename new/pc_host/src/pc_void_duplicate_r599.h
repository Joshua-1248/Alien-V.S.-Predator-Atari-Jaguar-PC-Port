#ifndef AVP_PC_VOID_DUPLICATE_R599_H
#define AVP_PC_VOID_DUPLICATE_R599_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
/* No saved frame allocation: the previous successful direct upload is in
 * the other MIT-SHM slot, which is never written by the server.  The timer
 * is a repaint safety net, not a limit on changed frames. */
typedef struct AvpVoidDuplicateR599 {
    uint64_t submitted_ns;
    int valid;
} AvpVoidDuplicateR599;
static inline void avp_void_duplicate_reset_r599(AvpVoidDuplicateR599 *s)
{ s->valid=0;s->submitted_ns=0; }
static inline void avp_void_duplicate_note_r599(AvpVoidDuplicateR599 *s,uint64_t now)
{ s->valid=1;s->submitted_ns=now; }
static inline int avp_void_duplicate_skip_r599(const AvpVoidDuplicateR599 *s,
    uint64_t now,const void *current,const void *previous,size_t bytes)
{
    if(!s->valid||!current||!previous||current==previous||!bytes||
       now<s->submitted_ns||now-s->submitted_ns>=100000000ull)return 0;
    return memcmp(current,previous,bytes)==0;
}
#endif
