#ifndef AVP_PC_POPUP_MESSAGE_COLOR_H
#define AVP_PC_POPUP_MESSAGE_COLOR_H

#include "player.h"
#include <stdint.h>

/* PC presentation only. Original HUD_MSG command bytes control which
 * lines are illuminated at a given 10-Hz tick. The viewing character
 * determines the illuminated ink, independently in every multiplayer view.
 * Do not change the Jaguar message commands, pickup logic, or timing. */
static inline uint32_t avp_pc_popup_ink_for_species(int viewing_type)
{
    switch(viewing_type){
    case PT_ALIEN:    return 0x00b860ffu; /* purple */
    case PT_PREDATOR: return 0x00ffff00u; /* yellow */
    case PT_HUMAN:    return 0x0000ff00u; /* green */
    default:          return 0x00ffffffu; /* invalid type: readable fallback */
    }
}

/* Retail $D7B8/$D7D4/$D7DA inspect the three message-control bytes
 * individually (not as RGB). Each byte enables the corresponding 1bpp
 * Object Processor line by clearing its offscreen YPOS bit. The existing
 * PC species-specific ink is independent of this visibility mask.
 * source_control is msg_info >> 8, as returned by avp_hudmsg_rgb24(). */
static inline int avp_pc_popup_line_visible(uint32_t source_control,unsigned line)
{
    return line<3u && ((source_control>>(16u-8u*line))&255u)!=0u;
}

/* Zero-control original HUD_MSG steps are genuine blink/blank intervals. */
static inline uint32_t avp_pc_popup_ink_for_step(
    int viewing_type,uint32_t source_ink)
{
    return source_ink?avp_pc_popup_ink_for_species(viewing_type):0u;
}

#endif
