/* April enemy projectile flight: $80f5ea (disc), $80f85a (fire/bolt).
 * Use shared AMP slots, collision, damage modifiers and presentation.
 * Retail/player projectiles continue through their existing modes. */
static int april_npc_projectile_r887(const AvpAmp *a)
{
    return avp_prototype_actor_group_r884()==1 && !(a->flags&(1u<<AMP_PLAYER));
}
static void april_projectile_tick_r887(AvpAmp *a)
{
    const int disc=a->creature==AC_SMART;
    discflag=1;
    if(!disc&&a->timer>0&&--a->timer){a->animseq=AS_HIDDEN;a->animframe=0;return;}
    a->animseq=AS_STAND;
    if(disc)a->animframe=(u16)((a->animframe+1u)&3u);
    else if(a->animframe<6u)++a->animframe;
    a->xpos=(s32)(((u32)a->xpos+(u32)a->xvector)&0x00fffe00u);
    a->ypos=(s32)(((u32)a->ypos+(u32)a->yvector)&0x00fffe00u);
    const AvpRuntimeOps *o=avp_runtime_ops();
    const u8 height=disc?20:80;
    int blocked=o->safe_pos?o->safe_pos(o->user,a->xpos,a->ypos,height,20)!=AVP_COLL_SAFE:SafePos(height,a->xpos,a->ypos,20)!=AVP_COLL_SAFE;
    if(blocked||(!a->xvector&&!a->yvector)){release_amp(a);discflag=0;return;}
    if(!host_attacks_disabled&&within_player(a,disc?90:60)){
        player_energy=AVP_NEW_DAMAGE_RESULT(player_energy,amp_word_add(player_energy,-enemy_projectile_damage(a,20)));
        release_amp(a);discflag=0;return;
    }
    AvpAmp *v=collmap_amp(a);
    if(v&&abs32diff(a->xpos,v->xpos)<=0xb400u&&abs32diff(a->ypos,v->ypos)<=0xb400u){
        v->energy=amp_word_add(v->energy,-enemy_projectile_damage(a,10));
        release_amp(a);discflag=0;
    }
}
