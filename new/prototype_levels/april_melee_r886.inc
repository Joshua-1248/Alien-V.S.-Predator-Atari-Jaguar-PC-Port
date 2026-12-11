/* April Beta $80f1da/$80f2b0 (Alien), $80f388/$80f460 (Predator).
 * Original frame lists $803dde, selection lists $803e34..$803e8e.
 * Execute through existing AMP modes; animation indices refer to the
 * compatibility artwork until the prototype sprite bank is reconstructed. */
static const s16 april_melee_bite_r886[]={0,1,2,2,1,0,-1};
static const s16 april_melee_swipe_r886[]={0,1,2,3,3,2,1,0,-1};
static const s16 april_melee_combi_r886[]={0,0,0,1,2,3,3,3,4,1,-1};
static const s16 april_melee_knife_r886[]={0,1,2,3,4,5,6,-1};
static const u8 april_alien_order_r886[]={0,1,2,0,1,1,2,1,0,2,1,0,0,1,0,2,1,0,2,2,1,0};
static const u8 april_pred_order_r886[]={0,1,1,0,0,1,1,1};
static int april_melee_range_r886(const AvpAmp *a,u16 range)
{
    AvpAmp q=*a;
    q.xpos=(s32)((u32)a->xpos&0x00fffe00u);
    q.ypos=(s32)((u32)a->ypos&0x00fffe00u);
    return amp_contact_in_range(&q,range);
}
static int april_melee_interrupt_r886(AvpAmp *a,int pred)
{
    if(a->energy<=0){a->energy=0;amp_begin_death(a);return 1;}
    if(pred&&a->energy<a->oldenergy){
        /* Original $80fbb6/$80fbd2: five updates, then pursuit. Use the
         * existing recovery mode and a visible compatibility hit pose. */
        amp_recoil(a);a->timer=5;return 1;
    }
    return 0;
}
static void april_melee_wait_r886(AvpAmp *a,int pred)
{
    a->mode=pred?amp_handpred:amp_handalien;
    a->animseq=AS_STAND;a->animframe=0;
    a->timer=amp_projectile_add(a->timer,1);
    if(a->timer!=12){
        if(april_melee_interrupt_r886(a,pred))return;
        if(!april_melee_range_r886(a,55)){a->mode=chase_player;a->animseq=AS_RUN;}
        return;
    }
    a->timer=0;a->ldir=0;a->aux_ptr=NULL;
    unsigned n=(unsigned)a->angle,act;
    if(pred){
        if(n>=sizeof april_pred_order_r886)n=0;
        act=april_pred_order_r886[n];a->animseq=act?AS_FIGHT6:AS_FIGHT5;
    }else{
        unsigned family=(unsigned)a->xvector;
        if(family>=1u&&family<=3u){n=0;act=family-1u;}
        else{if(n>=sizeof april_alien_order_r886)n=0;act=april_alien_order_r886[n];}
        a->animseq=(u16)(AS_FIGHT1+act);
    }
    a->angle=(u16)(n+1u);a->mode=pred?amp_pred_clfight:amp_alien_clfight;
}
static void april_melee_fight_r886(AvpAmp *a,int pred)
{
    if(april_melee_interrupt_r886(a,pred))return;
    const s16 *frames;unsigned count;
    if(pred){
        if(a->animseq==AS_FIGHT5){frames=april_melee_combi_r886;count=10;}
        else{frames=april_melee_knife_r886;count=7;}
    }else if(a->animseq==AS_FIGHT1){frames=april_melee_bite_r886;count=6;}
    else{frames=april_melee_swipe_r886;count=8;} /* both original attack 1 and 2 use this frame table */
    unsigned i=(unsigned)(u16)a->ldir;
    if(i>=count){a->animseq=AS_STAND;a->animframe=0;a->mode=pred?amp_handpred:amp_handalien;a->timer=0;a->ldir=0;return;}
    a->animframe=(u16)frames[i];a->ldir=(s16)(i+1u);
    if(!host_attacks_disabled&&april_melee_range_r886(a,50))
        player_energy=AVP_NEW_DAMAGE_RESULT(player_energy,amp_word_add(player_energy,-enemy_actor_damage(a,1)));
}
