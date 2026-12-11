#ifndef AVP_LOCAL_MP_COCOON_RESPAWN_H
#define AVP_LOCAL_MP_COCOON_RESPAWN_H
#include "local_mp_respawn_policy.h"
#include "local_mp_native_context.h"
#include "local_mp_worlds.h"
#include "levels.h"
#include "maze.h"
#include "hud.h"
#include "player.h"

/* Persistent worlds do not reload xcocoons() after UseCocoon. Hatch the
 * exact consumed physical cocoon in the bound destination, using original
 * AMP cocoon() semantics. Never guess from another cocoon in the same cell.
 * A missing or ambiguous sprite must not invalidate a committed respawn. */
extern u32 avp_amp_slot_generation(unsigned slot);
static inline int avp_mp_hatch_cocoon_ref(const AvpCocoonState *c, AvpMpCocoonRef ref)
{
    if(!c || c->frame!=17 || c->level!=cur_level)return 0;
    const unsigned x=c->x>>16,y=c->y>>16;
    if(x>=AVP_AMP_GRID_W || y>=AVP_AMP_GRID_H)return 0;
    AvpAmp *match=NULL;
    if(ref.generation && (ref.slot>=AVP_NUM_AMPS ||
       avp_amp_slot_generation(ref.slot)!=ref.generation))return 0;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        if(ref.generation && i!=ref.slot)continue;
        AvpAmp *a=&amp_data[i];
        if(a->creature!=AC_COCOON || a->astype!=18 ||
           (!a->host_static && a->mode!=cocoon) || a->flags!=0 ||
           (u32)a->xpos!=c->x || (u32)a->ypos!=c->y)continue;
        if(match)return 0; /* ambiguous: preserve both */
        match=a;
    }
    if(!match)return 0;
    const unsigned slot=(unsigned)(match-amp_data)+1u;
    const unsigned grid=y*AVP_AMP_GRID_W+x;
    const unsigned obj=y*AVP_AMP_OBJ_ROW_BYTES+x*2u;
    const u16 collision_owner=collmap[grid];
    const unsigned object_owner=((unsigned)objmap[obj]<<8)|objmap[obj+1u];
    const u32 saved_x=x_pos,saved_y=y_pos;
    x_pos=(c->x&0xffff0000u)|0x8000u;
    y_pos=(c->y&0xffff0000u)|0x8000u;
    cocoon(match);
    x_pos=saved_x;y_pos=saved_y;
    /* Original hatch clears the entire cell's collision entry. A persistent
     * co-op cell can contain another actor: retain any unrelated ownership. */
    if(collision_owner!=slot)collmap[grid]=collision_owner;
    if(object_owner==slot)objmap[obj]=objmap[obj+1u]=0;
    return 1;
}

static inline int avp_mp_hatch_consumed_cocoon(const AvpCocoonState *c)
{
    return avp_mp_hatch_cocoon_ref(c,(AvpMpCocoonRef){0});
}

/* PC-only co-op transfer: the caller sets the normal non-reset join request.
 * No original HUD mutation or SFX until destination membership commits.
 * Return 0 for an uncommitted refusal, -1 for a post-commit fault (never retry).
 * Keep the position accepted by the normal join collision validation. */
static inline int avp_mp_cocoon_respawn_transfer(AvpMpSession *s,unsigned p,
                                               const AvpMpRespawnPlan *plan)
{
    const AvpMpActiveWorld *active;
    AvpMpActorNativeState *a;
    AvpMpNativeScope scope={0};
    if(!s || !plan || plan->kind!=AVP_MP_RESPAWN_COCOON ||
       p>=AVP_LOCAL_MP_MAX_ACTORS || !(a=s->player[p]) ||
       !avp_mp_actor_native_valid(a) || a->player.player_type!=PT_ALIEN ||
       a->player.player_energy>0)return 0;
    const AvpCocoonState *c=&a->hudview.cocoon_data[AVP_MAX_COCOONS-1];
    if(c->frame!=17 || (unsigned)c->level!=plan->target_level ||
       plan->target_level<1u || plan->target_level>15u ||
       (u32)plan->new_x!=((c->x&0xffff0000u)|0x8000u) ||
       (u32)plan->new_y!=((c->y&0xffff0000u)|0x8000u))return 0;
    active=avp_mp_session_player_world(s,p);
    if(!active || active->level==plan->target_level)return 0;
    if(!avp_mp_session_move(s,p,plan->target_level))return s->faulted?-1:0;
    active=avp_mp_session_player_world(s,p);
    a=s->player[p];
    if(!active || active->level!=plan->target_level || !a)return -1;
    AvpMpNativeWorld *w=active->context;
    if(!avp_mp_native_world_enter(&scope,w))return -1;
    if(!avp_mp_native_actor_enter(&scope,a)){
        (void)avp_mp_native_world_leave(&scope,w);return -1;
    }
    const s16 saved_level=new_level;
    const s32 saved_x=new_x,saved_y=new_y;
    const int ready=CheckCocoon();
    if(ready){
        const AvpCocoonState consumed=cocoon_data[AVP_MAX_COCOONS-1];
        UseCocoon();
        (void)avp_mp_hatch_cocoon_ref(&consumed,a->cocoon_refs[AVP_MAX_COCOONS-1]);
        x_vel=y_vel=0;player_dead=game_over=key_lock=0;
        use_cocoon=0;
        /* LoadLevel clears the native cocoon destination scratch fields. */
        ccn_xsave=ccn_ysave=0;
    }
    new_level=saved_level;new_x=saved_x;new_y=saved_y;
    const int actor_ok=avp_mp_native_actor_leave(&scope,a);
    const int world_ok=avp_mp_native_world_leave(&scope,w);
    return ready && actor_ok && world_ok ? 1 : -1;
}
#endif
