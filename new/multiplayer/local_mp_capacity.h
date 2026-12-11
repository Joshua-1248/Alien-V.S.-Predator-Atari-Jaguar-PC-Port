#ifndef AVP_NEW_LOCAL_MP_CAPACITY_H
#define AVP_NEW_LOCAL_MP_CAPACITY_H
#include <stdint.h>
/* PC-only roster; human viewports and input seats stay separate. */
#define AVP_LOCAL_MP_MAX_PLAYERS 4u
#define AVP_LOCAL_MP_MAX_BOTS 64u
#define AVP_LOCAL_MP_MAX_ACTORS (AVP_LOCAL_MP_MAX_PLAYERS+AVP_LOCAL_MP_MAX_BOTS)
#define AVP_MP_CORPSE_LIMIT 128u
/* Supported x86-64 GCC/Clang (including MinGW-w64) toolchains. All mask
 * arithmetic, including complements and low-N masks, must stay wide. */
#if !defined(__SIZEOF_INT128__) || __SIZEOF_INT128__ != 16
#error "PC multiplayer requires a compiler with a 128-bit integer type"
#endif
#if AVP_LOCAL_MP_MAX_ACTORS >= 128u
#error "Actor mask capacity exceeded"
#endif
typedef __uint128_t AvpMpActorMask;
#define AVP_MP_ACTOR_BIT(slot) (((AvpMpActorMask)1u) << (slot))
#define AVP_MP_ACTOR_VALID_MASK (AVP_MP_ACTOR_BIT(AVP_LOCAL_MP_MAX_ACTORS)-(AvpMpActorMask)1u)
static inline unsigned avp_mp_actor_mask_count(AvpMpActorMask mask)
{
    return (unsigned)(__builtin_popcountll((uint64_t)mask)+
                      __builtin_popcountll((uint64_t)(mask>>64u)));
}
#endif
