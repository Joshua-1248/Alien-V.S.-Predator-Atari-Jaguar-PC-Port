/* Original April dispatch compares the loaded native panel resource number
 * against 9 (lift), 12/48 (duct), then does ordinary door processing.
 * Reuse the shared native level lifecycle via new_level/new_x/new_y. */
if(april_door_mode_r876==1){
    unsigned marker=0;
    if(file_id==9u){
        if(mp_dm_no_travel){avp_hudmsg_queue(avp_msg_jlift);lift_key=0;return;}
        if(avp_april_lift_marker_r876(maze_data,(size_t)maze_w*maze_h*CELL,
                                      (unsigned)(cell-maze_data)/8u,side,&marker)){
            if(apply_exit((u16)marker))host_exit_kind=AVP_DOORS_EXIT_LIFT;
        }else play(DSFX_FLUP1);
        lift_key=0;return;
    }
    if(file_id==12u||file_id==48u){
        if(!mp_dm_no_travel)(void)apply_exit((u16)(panelp-maze_data));
        lift_key=0;return;
    }
    /* Native -2 access records test their authored interlock even when the
     * door state is nonzero. They are not normal opening animations. */
    unsigned off=avp_april_door_offset_r876((unsigned)(cell-maze_data)/8u,side);
    const AvpDoorAccessEntry *entry=off<32768u?find_access((u16)off):NULL;
    if(entry&&entry->code==AVP_ACC_EXIT){
        if(mp_dm_no_travel){avp_hudmsg_queue(avp_msg_airlocked);lift_key=0;return;}
        (void)airlock_exit((u16)off,(u16)(panelp-maze_data));
        lift_key=0;return;
    }
}
