#ifndef AVP_PC_SELECT_BRIEFING_INPUT_R897_H
#define AVP_PC_SELECT_BRIEFING_INPUT_R897_H
#include <stdint.h>
/* Host pad snapshots are refreshed by every frontend VBlank. The Jaguar
 * joy_cur mirror only changes when the original readpad() executes. */
typedef struct AvpPcBriefingInputR897 {
    uint32_t held;
    int active, skipped;
} AvpPcBriefingInputR897;
static inline void avp_pc_briefing_begin_r897(AvpPcBriefingInputR897 *s,
        uint32_t pad, uint32_t mask)
{
    *s=(AvpPcBriefingInputR897){(~pad)&mask,1,0};
}
static inline int avp_pc_briefing_poll_r897(AvpPcBriefingInputR897 *s,
        uint32_t pad, uint32_t mask, int menu_open)
{
    if(!s->active || s->skipped)return 0;
    if(menu_open){s->held=mask;return 0;}
    const uint32_t down=(~pad)&mask;
    const int fresh=!!(down&~s->held);
    s->held=down;
    if(fresh)s->skipped=1;
    return fresh;
}
#endif
