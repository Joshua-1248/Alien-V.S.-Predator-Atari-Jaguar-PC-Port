/* April $80e6e6..$80e772, $80fb12..$80fb86. Shared death dispatcher.
 * Resolve frames by creature, not a persisted ROM pointer. */
static const s16 april_death_pred_r893[]={0,1,2,3,4,5,-1};
static const s16 april_death_human_r893[]={0,1,2,-1};
static const s16 april_death_alien_r893[]={0,1,2,3,60};
static const s16 april_death_hug_r893[]={0,1,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,-1};
static const s16 *april_death_frames_r893(const AvpAmp *a,unsigned *n)
{
    switch(a->creature){
    case AC_PREDATOR:*n=sizeof april_death_pred_r893/sizeof(s16);return april_death_pred_r893;
    case AC_HUMAN:*n=sizeof april_death_human_r893/sizeof(s16);return april_death_human_r893;
    case AC_ALIEN:case AC_ACRAWL:*n=sizeof april_death_alien_r893/sizeof(s16);return april_death_alien_r893;
    case AC_FACEHUG:*n=sizeof april_death_hug_r893/sizeof(s16);return april_death_hug_r893;
    default:*n=0;return NULL;
    }
}
static int april_death_active_r893(const AvpAmp *a)
{
    unsigned n;
    return avp_prototype_actor_group_r884()==1 && april_death_frames_r893(a,&n)!=NULL;
}
static s16 april_death_frame_r893(const AvpAmp *a)
{
    unsigned n;const s16 *p=april_death_frames_r893(a,&n);
    return p&&(u32)a->timer<n?p[(unsigned)a->timer]:-1;
}
static inline int april_death_score_due_r893(const AvpAmp *a)
{
    s16 frame=april_death_frame_r893(a);
    return (a->flags&(1u<<AMP_ALTFRAME)) && (frame<0||frame==60);
}
static void april_death_tick_r893(AvpAmp *a)
{
    int old=(a->flags&(1u<<AMP_ALTFRAME))!=0;
    a->flags^=(u16)(1u<<AMP_ALTFRAME);
    if(!old)return;
    s16 frame=april_death_frame_r893(a);
    if(frame>=0)++a->timer;
    if(frame>=0&&frame!=60){a->animframe=(u16)frame;return;}
    if(frame==60){a->animseq=AS_HIDDEN;a->animframe=0;}
    /* Original unsigned word score table; no species or cloak multiplier.
     * Host cheat kills explicitly suppress the award. */
    static const u16 awards[]={1000,5000,500,30,90,600};
    if(!a->ldir && a->creature<sizeof awards/sizeof awards[0])
        score=(s32)((u32)score+awards[a->creature]);
    /* Host releases the grid on entry; don't erase a new occupant here. */
    a->flags&=(u16)~((1u<<AMP_KILLABLE)|(1u<<AMP_MOTION));
    set_static(a);
}
static void april_death_begin_r893(AvpAmp *a)
{
    a->energy=0;
    /* Host collision safety: original releases grid at end. */
    amp_cleargrid_c(a);
    a->flags|=(u16)(1u<<AMP_DEAD);
    a->flags&=(u16)~((1u<<AMP_KILLABLE)|(1u<<AMP_MOTION));
    a->animseq=AS_DEATH;a->timer=0;a->aux_ptr=NULL;
    /* ldir is unused in this nonmoving mode; retain cheat suppression. */
    a->ldir=(s16)!!host_dev_death;
    switch(a->creature){
    case AC_PREDATOR:a->astype=54;break;
    case AC_HUMAN:a->astype=53;break;
    case AC_FACEHUG:a->astype=55;a->yoffset=0;break;
    default:a->astype=52;break;
    }
    a->mode=amp_pred_dead;
    april_death_tick_r893(a);
}
