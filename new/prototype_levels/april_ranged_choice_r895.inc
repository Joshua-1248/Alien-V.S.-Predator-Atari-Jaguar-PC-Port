/* April $80e97c..$80eb2a: ranged decisions after close-combat preflight.
 * Keep beam and RNG reads separate, including the unconditional roar gate.
 * Original flag bit 9 inhibits cloaking; host Predator records reserve the
 * same otherwise egg-specific bit. Its original producer is unresolved. */
enum AprilRangedChoiceR895 {R895_NONE,R895_ROAR,R895_BOLT,R895_CLOAK,R895_DISC,R895_FLAME,R895_CROUCH};
static int april_ranged_range_r895(const AvpAmp *a)
{
    AvpAmp q=*a;
    q.xpos=(s32)((u32)a->xpos&0x00fffe00u);
    q.ypos=(s32)((u32)a->ypos&0x00fffe00u);
    return amp_in_range(&q,768);
}
static int april_ranged_choice_r895(const AvpAmp *a,int projectile_busy,
        u32 (*beam)(void),u16 (*random_word)(void),int (*los)(const AvpAmp *))
{
    if(projectile_busy)return R895_NONE;
    if(a->creature==AC_PREDATOR){
        if(a->animseq==AS_HIDDEN)return R895_NONE;
        if((beam()&31u)==2u)return R895_ROAR;
        if(!april_ranged_range_r895(a))return R895_NONE;
        if((random_word()&7u)!=2u||!los(a))return R895_NONE;
        switch(random_word()&3u){
        case 0:return R895_BOLT;
        case 1:return (a->flags&0x0200u)?R895_NONE:R895_CLOAK;
        default:return R895_DISC;
        }
    }
    if(a->creature!=AC_HUMAN||!april_ranged_range_r895(a))return R895_NONE;
    if((beam()&7u)!=2u||!los(a))return R895_NONE;
    return (beam()&1u)?R895_FLAME:R895_CROUCH;
}
static unsigned april_beam_reads_r895;
static u32 april_beam_r895(void)
{
    if(beam_weapon_sample)return beam_weapon_sample();
    return april_beam_reads_r895++?amp_weapon_beam():beam_counter;
}
static int april_ranged_dispatch_r895(AvpAmp *a)
{
    april_beam_reads_r895=0;
    switch(april_ranged_choice_r895(a,discflag,april_beam_r895,avp_random,amp_los_clear)){
    case R895_ROAR:a->mode=amp_roar;a->animseq=AS_FIGHT2;a->timer=0;amp_sfx(AVP_FX_EDITR);amp_roar(a);return 1;
    case R895_BOLT:a->timer=0;a->animframe=0;amp_sfx(AVP_FX_MOTOR);amp_laser(a);return 1;
    case R895_CLOAK:amp_invisible(a);return 1;
    case R895_DISC:a->timer=0;a->animframe=0;amp_sfx(AVP_FX_DISK1);amp_disc_prepare(a);return 1;
    case R895_FLAME:a->animframe=0;amp_launchfire(a);return 1;
    case R895_CROUCH:a->animframe=0;a->animseq=AS_FIGHT1;a->timer=0;a->mode=amp_crouch_fire;amp_marine_loop_sfx(0);amp_crouch_fire(a);return 1;
    default:return 0;
    }
}
