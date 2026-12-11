/* PC-only cheat: immediately despawn hostile AMP records from the currently
 * bound level. Do not invoke any death state: in particular Queen death would
 * advance the campaign, and generator death would damage the player.
 * Original gameplay never calls this without an explicit cheat action. */
unsigned avp_amp_dev_clear_enemies(void)
{
    u8 removed[AVP_NUM_AMPS]={0};
    unsigned n=0;
    int had_generator=0;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        AvpAmp *a=&amp_data[i];
        if((!a->mode&&!a->host_static) || (a->flags&(1u<<AMP_PLAYER)))continue;
        if(!hostile_amp_type(a))continue;
        if(a->creature==AC_GEN)had_generator=1;
        removed[i]=1u;
        release_amp(a);
        ++n;
    }
    /* Clear any remaining ownership entries belonging to despawned actors,
     * including a stale old movement cell. Never erase another actor, item,
     * static geometry or a $ffff map sentinel. */
    for(unsigned i=0;i<AVP_AMP_GRID_W*AVP_AMP_GRID_H;i++){
        const u16 owner=collmap[i];
        if(owner>0u && owner<=AVP_NUM_AMPS && removed[owner-1u])
            collmap[i]=0u;
    }
    for(unsigned i=0;i<sizeof(objmap);i+=2u){
        const unsigned owner=((unsigned)objmap[i]<<8)|objmap[i+1u];
        if(owner>0u && owner<=AVP_NUM_AMPS && removed[owner-1u])
            objmap[i]=objmap[i+1u]=0u;
    }
    if(n){
        /* These IDs are used only by enemy Marine firing loops. Stop the
         * voices now, rather than letting disembodied fire continue. */
        if(marine_pulse_id)StopLoop(marine_pulse_id);
        if(marine_flame_id)StopLoop(marine_flame_id);
        marine_pulse_id=marine_flame_id=0;
        marine_pulse_time=marine_flame_time=0;
    }
    if(had_generator){ngens=0;KillAlar();}
    return n;
}


/* PC-only hazard removal: no death state, blast, hit, score or pickup event.
 * Operates only on the active/bound level, just like Clear Enemies. The
 * Predator-ship electric pyramids are AC_AQSHIELD, maintained by AC_GEN.
 * Release their generators too, or the shields can be recreated. Original
 * death/Generator code is deliberately bypassed (it can damage the player).
 * An Alien's completed death may be a live acid puddle: remove only this
 * explicit mode, never a living Alien or one still playing its death sprite. */
unsigned avp_amp_dev_clear_hazards(void)
{
    u8 removed[AVP_NUM_AMPS]={0};
    unsigned n=0;
    int had_generator=0;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        AvpAmp *a=&amp_data[i];
        if((!a->mode&&!a->host_static) || (a->flags&(1u<<AMP_PLAYER)))continue;
        /* Retail templates 20 (DRUM) and 22 (GAS) both use drum_def.
         * The actual flamethrower ammo is template 15 (CAN/AC_CAN). */
        const int barrel=a->creature==AC_DRUM && (a->astype==20 || a->astype==22);
        if(!barrel && a->creature!=AC_AQSHIELD && a->creature!=AC_GEN &&
           !avp_amp_is_acid_puddle(a))continue;
        if(a->creature==AC_GEN)had_generator=1;
        removed[i]=1u;
        release_amp(a);
        ++n;
    }
    /* Scrub only grid entries owned by removed hazards; never clear an
     * unrelated occupant, item, map sentinel or a surviving enemy. */
    for(unsigned i=0;i<AVP_AMP_GRID_W*AVP_AMP_GRID_H;i++){
        const u16 owner=collmap[i];
        if(owner>0u && owner<=AVP_NUM_AMPS && removed[owner-1u])
            collmap[i]=0u;
    }
    for(unsigned i=0;i<sizeof(objmap);i+=2u){
        const unsigned owner=((unsigned)objmap[i]<<8)|objmap[i+1u];
        if(owner>0u && owner<=AVP_NUM_AMPS && removed[owner-1u])
            objmap[i]=objmap[i+1u]=0u;
    }
    if(had_generator){ngens=0;KillAlar();}
    return n;
}

/* Cheat kills use the authored death states, not free-slot deletion: corpse,
 * collision-grid, generators and queen progression remain coherent. */
unsigned avp_amp_dev_kill_enemies(int type)
{
    unsigned killed=0;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        AvpAmp *a=&amp_data[i];
        if(!a->mode||a->host_static||(a->flags&(1u<<AMP_DEAD))||a->energy<=0)continue;
        if(a->flags&(1u<<AMP_PLAYER))continue;
        if(type>=0 && a->creature!=(u16)type)continue;
        switch(a->creature){
        case AC_EGG:
            /* AMP.S's own destroyed-egg path: retains the visible dead egg,
             * clears its solid grid cell and prevents future Facehugger spawn.
             * This is a cheat, not a weapon hit, so award no score. */
            a->energy=0;
            a->flags&=(u16)~(1u<<AMP_PHIT);
            make_dead_egg(a);
            ++killed;
            break;
        case AC_ALIEN:case AC_ACRAWL:case AC_HUMAN:case AC_PREDATOR:case AC_FACEHUG:
            a->energy=0;host_dev_death=1;amp_begin_death(a);host_dev_death=0;
            ++killed;break;
        case AC_GEN:
            a->energy=0;
            /* Natural generator death releases its associated shield. */
            if(a->mode==genmode)genmode(a);
            ++killed;
            break;
        case AC_AQUEEN:
            a->energy=0;queen_dead_begin(a);++killed;break;
        default:break; /* Pickups, hazards and projectiles are not enemies. */
        }
    }
    return killed;
}

/* Trigger the existing egg animation and release state, without the
 * proximity/LOS gate. Used, destroyed, cocoon and player records are excluded. */
unsigned avp_amp_dev_activate_eggs(void)
{
    unsigned n=0;
    for(unsigned i=0;i<host_amp_capacity;i++){
        AvpAmp *a=&amp_data[i];
        if(a->creature!=AC_EGG||a->energy<=0||a->host_static||
           (a->flags&((1u<<AMP_PLAYER)|(1u<<AMP_DEAD))))continue;
        if(avp_prototype_actor_group_r884()==1){
            /* April eggs never hatch; force the authored open pose instead. */
            if(a->mode==eggwait&&!(a->flags&(1u<<AMP_EGGOPEN))){a->flags|=1u<<AMP_EGGOPEN;++n;}
            continue;
        }
        if(a->mode==eggwait){a->mode=egg_open_mode;a->flags|=1u<<AMP_EGGOPEN;++n;}
        else if((a->mode==egg_open_mode||a->mode==egg_open2_mode||a->mode==wait_hug_mode)&&
                !(a->flags&(1u<<AMP_EGGOPEN))){a->flags|=1u<<AMP_EGGOPEN;++n;}
    }
    return n;
}

/* Position the actor on the view ray, inside the first tile it enters.
 * Taking the middle of the ray segment keeps it away from the crossed
 * boundary. A ray through a grid corner enters the diagonal tile. */
static int spawn_ray_position(u32 x,u32 y,u32 heading,int *cx,int *cy,
                              s32 *sx,s32 *sy)
{
    const s32 dx=cos_d0((u16)(heading>>16)),dy=-sin_d0((u16)(heading>>16));
    const u32 fx=x&65535u,fy=y&65535u;
    const u32 tx=dx>0?65536u-fx:fx,ty=dy>0?65536u-fy:fy;
    const u32 ax=(u32)(dx<0?-dx:dx),ay=(u32)(dy<0?-dy:dy);
    if(!ax&&!ay)return 0;

    const int cross_x=ax&&(!ay||(uint64_t)tx*ay<=(uint64_t)ty*ax);
    const int cross_y=ay&&(!ax||(uint64_t)ty*ax<=(uint64_t)tx*ay);
    *cx=(int)(x>>16)+(cross_x?(dx>0?1:-1):0);
    *cy=(int)(y>>16)+(cross_y?(dy>0?1:-1):0);
    if(*cx<0||*cy<0||*cx>=64||*cy>=64||
       *cx>=avp_collision_maze_width()||*cy>=avp_collision_maze_height())return 0;

    /* Ray parameters use a 16-bit fractional word. The wide multiplication
     * also covers nearly axial rays without overflowing at a distant edge. */
    const uint64_t entry=cross_x?((uint64_t)tx<<16)/ax:((uint64_t)ty<<16)/ay;
    const uint64_t out_x=ax?((uint64_t)(tx+(cross_x?65536u:0u))<<16)/ax:UINT64_MAX;
    const uint64_t out_y=ay?((uint64_t)(ty+(cross_y?65536u:0u))<<16)/ay:UINT64_MAX;
    const uint64_t exit=out_x<out_y?out_x:out_y;
    const s64 mid=(s64)(entry+(exit-entry)/2u);
    *sx=(s32)((s64)x+(dx*mid+(dx<0?-32768:32768))/65536);
    *sy=(s32)((s64)y+(dy*mid+(dy<0?-32768:32768))/65536);
    return ((u32)*sx>>16)==(unsigned)*cx && ((u32)*sy>>16)==(unsigned)*cy;
}

int avp_amp_dev_spawn_cell_r898(unsigned choice,u32 x,u32 y,u32 heading,int *cx,int *cy)
{
    s32 sx,sy;
    return choice<7u && cx && cy && spawn_ray_position(x,y,heading,cx,cy,&sx,&sy);
}

unsigned avp_amp_dev_spawn_enemy_r898(unsigned choice,u32 x,u32 y,u32 heading)
{
    static const u16 defs[]={0,5,2,1,4,3,50};
    int cx,cy;
    s32 sx,sy;
    if(choice>=7u||!free_count||!bound_templates||defs[choice]>=bound_template_count||
       !spawn_ray_position(x,y,heading,&cx,&cy,&sx,&sy))return 0;
    const unsigned cell=(unsigned)cy*AVP_AMP_GRID_W+(unsigned)cx;
    const u16 prior_owner=collmap[cell];
    AvpAmp *a=amp_req();*a=(AvpAmp){0};
    const AvpAmpPlacement p={(s16)((u32)sx>>8),(s16)((u32)sy>>8),defs[choice]};
    apply_template(a,&p);
    /* Native placed Alien/Marine templates center themselves in their tile.
     * This debug spawn has a more precise location from the player's ray. */
    a->xpos=sx;a->ypos=sy;
    a->flags|=AVP_CHEAT_STACK_R902;
    /* Template setup registers the new actor in the single-owner grid.
     * Restore any existing owner while keeping both actor records. */
    if(prior_owner)collmap[cell]=prior_owner;
    else amp_setgrid(a);
    /* A cheat-spawned Queen is awake, rather than waiting at the retail boss-room trigger. */
    if(choice==6u){a->flags|=AVP_CHEAT_QUEEN_R898;lockxxx(a);}
    return 1;
}
