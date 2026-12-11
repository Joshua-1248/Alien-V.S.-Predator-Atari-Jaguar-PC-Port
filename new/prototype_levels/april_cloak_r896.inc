/* April $80fbf2 / $80fc2c; ROM frame streams at $805958 / $80597c.
 * The native timer is a ROM pointer; represent its progress by an index.
 * Keep the existing AMP modes for snapshot and multiplayer compatibility.
 * Neither original routine touches the occupancy grid, random generator,
 * attack vectors, flags or sound hardware. Hidden returns to normal pursuit. */
static void april_cloak_tick_r896(AvpAmp *a,int appearing)
{
    static const s16 disappear[]={0,1,1,1,1,1,1,1,1,1,1,1,2,3,4,5,6,-1};
    static const s16 appear[]={6,5,4,3,2,0,-1};
    const s16 *frames=appearing?appear:disappear;
    const unsigned count=appearing?sizeof appear/sizeof *appear:sizeof disappear/sizeof *disappear;
    unsigned index=(unsigned)a->timer;
    a->mode=appearing?amp_appear_frames:amp_invisible_frames;
    a->animseq=AS_FIGHT1;
    /* Guard invalid saved host timer values, without reading past the table. */
    if(index>=count)index=count-1;
    a->timer=(s32)(index+1);
    if(frames[index]>=0){a->animframe=(u16)frames[index];return;}
    a->mode=chase_player;
    if(appearing){a->animframe=0;a->animseq=AS_RUN;}
    else a->animseq=AS_HIDDEN;
}
