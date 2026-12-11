/* Optional original AMP loop, with per-mode binding callbacks supplied by the
 * multiplayer library.  The normal UpdateAMPs entry is unchanged.  Keeping
 * the callback implementation outside amp.c avoids cross-archive link order
 * dependencies and preserves single-player when multiplayer is disabled. */
/* These are the exact native death modes whose final invocation only
 * calculates score, clears the grid and changes the AMP to static/acid.
 * Earlier animation frames, initial death pain and all AI remain scoped
 * to the normal target. */
int avp_mp_amp_native_barrel_score_due(const AvpAmp *a)
{
    return a->energy<=0 && (a->mode==amp_drum_start_mode || a->mode==amp_drum_live_mode);
}
int avp_mp_amp_native_egg_score_due(const AvpAmp *a)
{
    if(a->creature!=AC_EGG || a->energy>0)return 0;
    /* eggwait only destroys on its non-opening branch. wait_hug can
     * instead release a facehugger when EGGOPEN is set. Do not consume
     * credit on those earlier/alternate native frames. */
    if(a->mode==eggwait)return avp_prototype_actor_group_r884()==1||a->energy>=a->ldir;
    if(a->mode==wait_hug_mode)return !(a->flags&(1u<<AMP_EGGOPEN));
    return a->mode==egg_open_mode || a->mode==egg_open2_mode || a->mode==amp_used_egg;
}
int avp_mp_amp_native_death_score_due(const AvpAmp *a)
{
    if(avp_mp_amp_native_barrel_score_due(a) || avp_mp_amp_native_egg_score_due(a))return 1;
    if(a->mode!=amp_alien_dead && a->mode!=amp_pred_dead)return 0;
    if(a->mode==amp_pred_dead && april_death_active_r893(a))return april_death_score_due_r893(a);
    if(a->mode==amp_pred_dead && !(a->flags&(1u<<AMP_ALTFRAME)))return 0;
    const s16 *frames=(const s16*)a->aux_ptr;
    return !frames || frames[(unsigned)a->timer]<0;
}
int avp_mp_amp_native_update_scoped(void *ctx,
            int (*enter)(void *, const AvpAmp *, unsigned),
            int (*leave)(void *),
            int (*acid)(void *, const AvpAmp *),int local_acid_audio)
{
    int ok=1;
    if(!ctx || !enter || !leave || !acid || amp_update_active ||
       amp_data!=level1amps || amps_at!=level1amps)return 0;
    /* This is the original UpdateAMPs prologue, preserved byte-for-byte
     * in the single-player function above; it runs ONCE per level. */
    if(marine_pulse_id && --marine_pulse_time==0){
        StopLoop(marine_pulse_id);marine_pulse_id=0;
    }
    if(marine_flame_id && --marine_flame_time==0){
        StopLoop(marine_flame_id);marine_flame_id=0;
    }
    entime=(u16)((entime+1u)&7u);explo1=0;
    amp_update_active=1;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        AvpAmp *a=&amp_data[i];
        cur_amp_no=(u16)(i+1u);
        if(a->host_static || !a->mode)continue;
        if(host_enemies_frozen && hostile_amp_type(a))continue;
        /* Acid is a floor hazard, not a creature selecting a single enemy
         * target. Sample every living player in this bound world on the
         * original tick, independent of target lock or line of sight. The
         * one original ALTFRAME bit still controls the one-shot acid cue. */
        if(a->mode==amp_acid){
            int contacts;
            if(entime!=0)a->oldenergy=a->energy;
            contacts=acid(ctx,a);
            if(contacts<0){ok=0;break;}
            if(contacts){
                /* The original pooled ACIDX sound is shared by ALL local
                 * viewports. The opted-in multiplayer visitor instead
                 * emits private, per-actor entry cues. This leaves the
                 * original single-player amp_acid() completely intact. */
                if(!local_acid_audio && !(a->flags&(1u<<AMP_ALTFRAME)))
                    amp_sfx(AVP_FX_ACIDX);
                a->flags|=(u16)(1u<<AMP_ALTFRAME);
            }else a->flags&=(u16)~(1u<<AMP_ALTFRAME);
            continue;
        }
        /* Multiplayer-only callback contract: 1 = bind living target,
         * 2 = no living target (skip this enemy mode), 0 = real error.
         * Without the skip, a lone dead player in one of several worlds
         * faults the entire co-op session on the next AMP update. */
        int target_state=enter(ctx,a,i);
        if(target_state==2)continue;
        if(target_state!=1){ok=0;break;}
        /* These two instructions are the original AMP.S per-actor body. */
        const int april=avp_prototype_actor_group_r884()==1 && a->creature<=AC_ACRAWL && !(a->flags&(1u<<AMP_PLAYER));
        if(!april && entime!=0)a->oldenergy=a->energy;
        AvpAmpModeFn fn=a->mode;
        fn(a);
        if(april)a->oldenergy=a->energy;
        if(!leave(ctx)){ok=0;break;}
    }
    amp_update_active=0;
    return ok;
}
