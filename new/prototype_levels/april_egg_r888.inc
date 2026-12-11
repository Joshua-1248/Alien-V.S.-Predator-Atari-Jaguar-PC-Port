/* April $80ffa0: proximity-only reversible egg animation. No hatch or
 * damage-triggered opening. Shared actor pool/rendering. Original dead
 * mode $80fd18 is a no-op; use native static corpse and clear the cell. */
static void april_egg_tick_r888(AvpAmp *a)
{
    amp_setgrid(a);
    if(a->energy<=0){
        a->energy=0;
        a->flags&=(u16)~((1u<<AMP_KILLABLE)|(1u<<AMP_EGGOPEN));
        amp_cleargrid_c(a);a->animframe=5;a->astype=56;set_static(a);
        /* $80fb6e adds the egg entry (30) without retail honor rules. */
        score=(s32)((u32)score+30u);
        return;
    }
    AvpAmp q=*a;
    q.xpos=(s32)((u32)a->xpos&0x00fffe00u);
    q.ypos=(s32)((u32)a->ypos&0x00fffe00u);
    if((a->flags&(1u<<AMP_EGGOPEN))||amp_in_range(&q,128)){
        if(a->animframe<4)++a->animframe;
    }else if(a->animframe>0)--a->animframe;
}
