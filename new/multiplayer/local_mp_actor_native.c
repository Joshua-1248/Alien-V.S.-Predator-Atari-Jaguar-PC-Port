#include "local_mp_actor_native.h"
#include "doors.h"
#include <string.h>

static int actor_scope_busy;

int avp_mp_actor_scope_active(void) { return actor_scope_busy!=0; }

/* Four globals were captured by earlier player-native snapshots and are now
 * also in MAZESCRN.S weapon snapshots. Keep them coherent as one transaction.
 */
static int aligned(const AvpMpActorNativeState *s)
{
    return s && s->player.cur_weps==s->weapon.cur_weps &&
        s->player.old_weps==s->weapon.old_weps &&
        s->player.cur_wepno==s->weapon.cur_wepno &&
        s->player.new_wepno==s->weapon.new_wepno;
}

int avp_mp_actor_native_valid(const AvpMpActorNativeState *state)
{
    return aligned(state) && avp_april_access_valid_r878(state->april_access) && state->access_level<=99u /* Deathmatch Marine clearance 99; no co-op change */ &&
        avp_mp_player_native_valid(&state->player) &&
        avp_mp_weapon_native_valid(&state->weapon) &&
        avp_mp_hudmsg_native_valid(&state->hudmsg) &&
        avp_mp_hudview_native_valid(&state->hudview);
}

int avp_mp_actor_native_capture(AvpMpActorNativeState *out)
{
    AvpMpActorNativeState state;
    memset(&state,0,sizeof(state)); /* stable padding for exact actor snapshots */
    if (!out || !avp_mp_player_native_capture(&state.player) ||
        !avp_mp_weapon_native_capture(&state.weapon) ||
        !avp_mp_hudmsg_native_capture(&state.hudmsg) ||
        !avp_mp_hudview_native_capture(&state.hudview) || !aligned(&state)) return 0;
    state.access_level=acs_level;
    state.april_access=avp_april_access_get_r878();
    *out=state;
    return 1;
}

int avp_mp_actor_native_restore(const AvpMpActorNativeState *in)
{
    /* Validate BOTH halves before mutating ANY original global.  This also
     * allows restoring a good host snapshot if a script left its current
     * machine state invalid, without trying to capture that invalid state. */
    if (!avp_mp_actor_native_valid(in)) return 0;
    if (!avp_mp_player_native_restore(&in->player)) return 0;
    if(!avp_mp_weapon_native_restore(&in->weapon) ||
       !avp_mp_hudmsg_native_restore(&in->hudmsg) ||
       !avp_mp_hudview_native_restore(&in->hudview))return 0;
    /* InitAccess() grants Aliens and Predators level 10 in original Jaguar
     * gameplay. Preserve that default during PC actor restoration as well;
     * door authorization separately enforces Marine-only card restrictions
     * even if an external save/MP path reintroduces stale credentials.
     * Marine levels, including PC Deathmatch level 99, are unchanged. */
    (void)avp_april_access_set_r878(in->april_access);
    acs_level=avp_april_access_active_r878()?(uint8_t)avp_april_access_display_r878():in->player.player_type==PT_HUMAN ? in->access_level : 10u;
    return 1;
}

int avp_mp_actor_scope_enter(AvpMpActorNativeScope *scope,
                              const AvpMpActorNativeState *actor)
{
    if (!scope || !actor || scope->active || actor_scope_busy ||
        !avp_mp_actor_native_capture(&scope->original)) return 0;
    if (!avp_mp_actor_native_restore(actor)) return 0;
    scope->active=1;
    actor_scope_busy=1;
    return 1;
}

int avp_mp_actor_scope_leave(AvpMpActorNativeScope *scope,
                              AvpMpActorNativeState *actor)
{
    AvpMpActorNativeState changed;
    int captured, restored;
    if (!scope || !actor || !scope->active || !actor_scope_busy) return 0;
    captured=avp_mp_actor_native_capture(&changed);
    restored=avp_mp_actor_native_restore(&scope->original);
    if (!restored) return 0;
    if (captured) {
        /* HUD records age in place; UseCocoon shifts them toward index 2.
         * Host-only identity is not part of the original global snapshot. */
        const int consumed=changed.hudview.num_cocoons+1==actor->hudview.num_cocoons;
        for(unsigned i=0;i<AVP_MAX_COCOONS;i++){
            if(consumed && i==0)continue;
            const unsigned j=consumed?i-1u:i;
            const AvpCocoonState *a=&actor->hudview.cocoon_data[j];
            const AvpCocoonState *b=&changed.hudview.cocoon_data[i];
            if(b->frame!=AVP_COCOON_EMPTY && a->frame!=AVP_COCOON_EMPTY &&
               a->level==b->level && a->x==b->x && a->y==b->y)
                changed.cocoon_refs[i]=actor->cocoon_refs[j];
        }
        *actor=changed;
    }
    scope->active=0;
    actor_scope_busy=0;
    return captured;
}
