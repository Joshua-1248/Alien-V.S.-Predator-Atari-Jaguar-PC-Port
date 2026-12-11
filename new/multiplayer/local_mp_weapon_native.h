#ifndef AVP_LOCAL_MP_WEAPON_NATIVE_H
#define AVP_LOCAL_MP_WEAPON_NATIVE_H

#include "mazescrn.h"
#include "collectables.h"
#include "weapons.h"
#include <stdint.h>

/* First-person MAZESCRN.S weapon-script state only. These mutable values
 * belong to a player, unlike original host display buffers, runtime output
 * callbacks, or shared audio voices. See the audit before using for gameplay.
 */
#define AVP_MP_WEAPON_FIELDS(X) \
    X(s16, fire_damage) \
    X(u32, fire_distance) \
    X(u16, fire_width) \
    X(s16, num_weps) \
    X(s16, active_wep) \
    X(s16, wep_action) \
    X(s32, wep_x) \
    X(s32, wep_y) \
    X(s32, wep_xvel) \
    X(s32, wep_yvel) \
    X(s16, swing_x) \
    X(s16, swing_y) \
    X(s16, swing_max) \
    X(u8, swing_on) \
    X(u8, wait_state) \
    X(u8, wep_desel) \
    X(s16, hugkill) \
    X(s16, hug_recov) \
    X(s16, hug_throw) \
    X(s16, unstick_dir) \
    X(s16, invis_bright) \
    X(s16, medpak_bright) \
    X(s16, inwep_bright) \
    X(s16, outwep_bright) \
    X(s16, inwep_no) \
    X(s16, outwep_no) \
    X(s16, remove_wepno) \
    X(u8, mpak_maxed) \
    X(u8, mpak_time) \
    X(u8, mpak_state) \
    X(u32, medpak_ID) \
    X(u32, wepfxID) \
    X(s16, wep_low) \
    X(u16, a1st_time) \
    X(u8, mp_equip_phase) \
    X(s16, chase_vel) \
    X(s16, swing_angle) \
    X(s16, gunratemul) \
    X(const AvpWeaponDef *, cur_def) \
    X(const AvpWepCmd *, wep_animptr) \
    X(const AvpWepCmd *, wait_ptr) \
    X(u8, cur_action) \
    X(AvpAmp *, host_cocoon_target) \
    X(u8, host_cocoon_stage) \
    X(u32, host_cocoon_tick) \
    X(u32, host_cocoon_last_hit_tick) \
    X(s16, over_id) \
    X(s16, use1_id) \
    X(s16, use2_id) \
    X(u8, over_visible) \
    X(u8, use1_visible) \
    X(u8, use2_visible) \
    X(u8, cur_weps) \
    X(u8, old_weps) \
    X(s16, cur_wepno) \
    X(s16, new_wepno) \
    X(s16, medpak)

typedef struct AvpMpWeaponEngineState {
    uint32_t valid;
#define AVP_MP_DECLARE_WEAPON_FIELD(type, name) type name;
    AVP_MP_WEAPON_FIELDS(AVP_MP_DECLARE_WEAPON_FIELD)
#undef AVP_MP_DECLARE_WEAPON_FIELD
    AvpAmmoInfo ammo_info[6];
    unsigned pred_unlock_index;
} AvpMpWeaponEngineState;

/* Read only the active native melee action up to its next FIRE. A pointer
 * in move_in/move_out, idle, or the post-strike recovery cannot qualify.
 * Equality (not ordering) is used for pointers into different scripts. */
static inline unsigned avp_mp_melee_pending_fire(const AvpMpWeaponEngineState *w,
    s16 type)
{
    if(!w || !w->wep_animptr || w->wep_desel || w->mp_equip_phase ||
       w->hugkill || w->wait_state ||
       !((type==4 && w->cur_wepno>=1 && w->cur_wepno<=3) ||
         (type==8 && (w->cur_wepno==1 || w->cur_wepno==4))))return 0;
    const AvpWeaponDef *d=avp_weapon_def(type,w->cur_wepno);
    if(!d || w->cur_def!=d)return 0;
    for(unsigned a=0;a<d->action_count;a++){
        const AvpWepCmd *c=d->actions[a];
        if(!c)continue;
        unsigned found=0,ticks=w->a1st_time>1?w->a1st_time:1,delay=1;
        for(;c->op!=AVP_WC_END_ANIM;c++){
            if(c==w->wep_animptr)found=1;
            if(!found)continue;
            if(c->op==AVP_WC_FIRE)return ticks<=4?ticks:0;
            if(c->op==AVP_WC_WAIT_FIRE)return 0;
            if(c->op==AVP_WC_SET_TIME)delay=c->a>1?(unsigned)c->a:1;
            if(c->op==AVP_WC_END_FRAME){ticks+=delay;delay=1;}
        }
    }
    return 0;
}

/* These use the REAL original engine in this one process, serialized only.
 * Capture/restore never run weapon scripts or dispatch audio themselves.
 */
int avp_mp_weapon_native_valid(const AvpMpWeaponEngineState *source);
int avp_mp_weapon_native_capture(AvpMpWeaponEngineState *out);
int avp_mp_weapon_native_restore(const AvpMpWeaponEngineState *source);

typedef struct AvpMpWeaponScope {
    AvpMpWeaponEngineState original;
    int active;
} AvpMpWeaponScope;

int avp_mp_weapon_scope_enter(AvpMpWeaponScope *scope,
                               const AvpMpWeaponEngineState *weapon);
int avp_mp_weapon_scope_leave(AvpMpWeaponScope *scope,
                               AvpMpWeaponEngineState *weapon);

/* Feature-only original Predator availability private state bridge. */
unsigned avp_mp_weapons_native_get_index(void);
int avp_mp_weapons_native_set_index(unsigned index);

#endif
