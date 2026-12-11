/* April 8 1994 Beta attack routines. Included in the shared AMP compilation
 * view after the retail handlers' forward declarations and common helpers.
 * Original $80f332: eight crawler frames, one damage per in-range tick,
 * then a 20-tick close-range delay. Original $80fa1c: Marine crouch list,
 * ten damage on the terminator. Host audio and damage/LOS modifiers retained.
 * The approach, movement and other attack modes remain compatibility paths. */
static const s16 april_crawler_frames_r885[]={0,1,2,3,3,2,1,0,-1};
static const s16 april_marine_frames_r885[]={0,1,2,2,3,2,1,0,-1};
static int april_crawler_contact_r885(const AvpAmp *a)
{
    /* $80f0f0 masks the actor coordinate (not the player's) to 1/128 cell. */
    AvpAmp quantized=*a;
    quantized.xpos=(s32)((u32)a->xpos&0x00fffe00u);
    quantized.ypos=(s32)((u32)a->ypos&0x00fffe00u);
    return amp_contact_in_range(&quantized,65);
}
static void april_crawler_attack_r885(AvpAmp *a)
{
    unsigned i=(unsigned)(u16)a->ldir;
    a->mode=amp_crawlfight;
    if(i>=8u){a->mode=chase_player;a->animframe=0;a->animseq=AS_STAND;a->timer=20;a->ldir=0;return;}
    a->animframe=(u16)april_crawler_frames_r885[i];a->ldir=(s16)(i+1u);
    if(!host_attacks_disabled && april_crawler_contact_r885(a))
        player_energy=AVP_NEW_DAMAGE_RESULT(player_energy,amp_word_add(player_energy,-enemy_actor_damage(a,1)));
}
