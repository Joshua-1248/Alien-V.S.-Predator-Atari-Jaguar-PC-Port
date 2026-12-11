/* R871: instant attack delivery without locking the weapon pose.
 * Advance authored recovery frames and motion while filling in attack
 * events on ticks that do not already deliver a native attack. */
if(host_rapid_fire && cur_def && wep_animptr && !wep_desel && !mp_equip_phase && cur_wepno>0 && cur_wepno<=num_weps && cur_wepno<=6){
    for(unsigned ra=0;ra<cur_def->action_count;ra++){
        const AvpWepCmd *start=cur_def->actions[ra],*delivery=NULL,*after=NULL,*sound=NULL;
        int belongs=0,looping=0,passed=0;
        if(!start)continue;
        for(const AvpWepCmd *c=start;;c++){
            if(c==wep_animptr){belongs=1;passed=after!=NULL;}
            if(c->op==AVP_WC_END_ANIM)break;
            if(!after){
                if(c->op==AVP_WC_SOUND||c->op==AVP_WC_SOUND_ALT)sound=c;
                if(c->op==AVP_WC_WAIT_FIRE)looping=1;
                if(c->op==AVP_WC_FIRE||c->op==AVP_WC_PROJECTILE)delivery=c;
                if(delivery&&c->op==AVP_WC_END_FRAME)after=c+1;
            }
        }
        if(!belongs||!delivery||!after)continue; /* e.g. invisibility/medpak */
        if(new_wepno||!wep_fire||ammo_info[cur_wepno-1].cur<=wep_low){
            /* Cancel undelivered windup; otherwise finish native recovery. */
            if(!passed){
                if(looping&&wepfxID&&wepfxID!=(u32)-1)StopLoop(wepfxID);
                wepfxID=0;wait_state=0;wep_animptr=NULL;a1st_time=1;frame0();
            }
            if(wait_state){wait_state=0;a1st_time=1;}
            break;
        }
        if(!passed){
            /* Immediately reach the actual native attack frame. */
            do{a1st_time=1;if(!play_frame(&wep_animptr))break;}while(wep_animptr!=after);
        }else if(looping && wait_state){
            /* Native automatic loop, with no extra fire delay. */
            wep_animptr=wait_ptr;a1st_time=1;
            (void)play_frame(&wep_animptr);
        }else{
            /* Play the next original frame rather than holding the pose.
             * Skip animation hold timers while rapid fire is active. */
            a1st_time=1;
            if(!play_frame(&wep_animptr)){
                wep_animptr=NULL;wait_state=0;frame0();
            }
        }
        if(!fire_damage){
            const AvpWepCmd *next=delivery+1;
            if(sound&&!looping)execute_cmd(&next,sound);
            execute_cmd(&next,delivery);
        }
        SwingPos();wep_x+=wep_xvel;wep_y+=wep_yvel;
        return;
    }
}
