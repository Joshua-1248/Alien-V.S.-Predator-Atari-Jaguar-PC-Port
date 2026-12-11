#ifndef AVP_LOCAL_MP_WORLD_PRESENTATION_H
#define AVP_LOCAL_MP_WORLD_PRESENTATION_H
#include "amp.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* PC-only, world-owned preceding tick. No renderer allocation is required
 * for a headless bot or a world without a human viewport. */
typedef struct AvpMpWorldPresentationHistory {
    s32 x[AVP_NUM_AMPS], y[AVP_NUM_AMPS];
    u16 angle[AVP_NUM_AMPS];
    u32 generation[AVP_NUM_AMPS];
    u8 maze[64u*64u*8u];
    size_t maze_size;
    uint64_t tick;
    unsigned level, width, height;
} AvpMpWorldPresentationHistory;

static inline void avp_mp_world_presentation_capture(
    AvpMpWorldPresentationHistory *h, const AvpAmp *amps,
    const u32 *generation, const u8 *maze, unsigned width, unsigned height,
    unsigned level, uint64_t tick)
{
    h->tick=0;
    if(!amps || !generation || !maze || !width || width>64u ||
       !height || height>64u || !level || !tick)return;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        h->x[i]=amps[i].xpos; h->y[i]=amps[i].ypos;
        h->angle[i]=amps[i].angle; h->generation[i]=generation[i];
    }
    h->maze_size=(size_t)width*height*8u;
    memcpy(h->maze,maze,h->maze_size);
    h->level=level; h->width=width; h->height=height; h->tick=tick;
}

static inline int avp_mp_world_presentation_matches(
    const AvpMpWorldPresentationHistory *h,unsigned level,unsigned width,
    unsigned height,uint64_t tick)
{
    return h && tick && h->tick==tick && h->level==level &&
        width && width<=64u && height && height<=64u &&
        h->width==width && h->height==height &&
        h->maze_size==(size_t)width*height*8u;
}
#endif
