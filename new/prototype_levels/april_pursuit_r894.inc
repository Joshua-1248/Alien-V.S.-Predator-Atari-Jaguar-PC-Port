/* April ROM $80e776..$80e89c, $80f0f0 and $80fbb6.
 * Only the preflight for mobile enemies: movement, collision and later
 * attack selection still use the shared host paths. The optional activation
 * distance modifier is retained. Original SafePos preflight is not yet
 * reconstructed; normal shared movement still validates collision. */
static int april_mobile_r894(const AvpAmp *a)
{
    return avp_prototype_actor_group_r884()==1 && a->creature<=AC_ACRAWL && a->creature!=AC_EGG && !(a->flags&(1u<<AMP_PLAYER));
}
static int april_pursuit_preflight_r894(AvpAmp *a)
{
    if(host_enemy_activation_distance!=4u){
        AvpAmp q=*a;
        q.xpos=(s32)((u32)a->xpos&0x00fffe00u);
        q.ypos=(s32)((u32)a->ypos&0x00fffe00u);
        if(!amp_in_range(&q,(u16)(1152u*(host_enemy_activation_distance+1u))))return 0;
    }
    if(a->creature==AC_HUMAN){
        a->timer=(s32)(((u16)a->timer+1u)&1u);
        if(a->timer)return 0;
    }
    if((a->creature==AC_HUMAN||a->creature==AC_PREDATOR||a->creature==AC_ALIEN)&&a->energy<a->oldenergy){
        amp_recoil(a);return 0;
    }
    return 1;
}
