/* Opt-in Queen score, at the original final death frame. Each regenerated
 * life has its own death sequence; regeneration itself never awards points. */
static int host_queen_kill_score;
static void (*host_queen_score_hook)(void *,AvpAmp *);
static void *host_queen_score_user;
void avp_amp_set_queen_kill_score(int enabled){host_queen_kill_score=enabled!=0;}
void avp_amp_set_queen_score_hook(void (*hook)(void *,AvpAmp *),void *user)
{host_queen_score_hook=hook;host_queen_score_user=user;}
static void host_queen_death_score(AvpAmp *a)
{
    if(!host_queen_kill_score)return;
    /* Scale before native honor modifiers and zero clamp, including MP. */
    const int saved_half=host_queen_score_half;
    host_queen_score_half=queen_respawns==1;
    if(host_queen_score_hook)host_queen_score_hook(host_queen_score_user,a);
    else do_score(a);
    host_queen_score_half=saved_half;
}
