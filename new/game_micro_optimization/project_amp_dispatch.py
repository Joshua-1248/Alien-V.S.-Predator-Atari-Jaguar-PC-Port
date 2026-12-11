"""Install only the PC actor-dispatch seam in the disposable compilation view."""
def apply_amp_dispatch(path,data):
    if path != 'src/game/amp.c': return data
    s=data.decode('utf-8')
    old='''    for(unsigned i=0;i<host_amp_capacity;i++){
        AvpAmp *a=&amp_data[i];cur_amp_no=(u16)(i+1u);
        if(a->host_static || !a->mode) continue;
        if(host_enemies_frozen && hostile_amp_type(a))continue;
        /* Retail AMP.S $15524-$15534: BEQ skips the copy at phase zero. */
        if(entime!=0)a->oldenergy=a->energy;
        AvpAmpModeFn fn=a->mode;fn(a);
    }
'''
    if s.count(old)!=1: raise ValueError('Unexpected PC AMP dispatch seam')
    s=s.replace(old,'#include "../../new/game_micro_optimization/amp_dispatch_r520.inc"\n')
    range_old='static int amp_in_range(const AvpAmp *a,u16 pixels){u32 lim=(u32)pixels<<9;return abs32diff(a->xpos,(s32)x_pos)<=lim&&abs32diff(a->ypos,(s32)y_pos)<=lim;}'
    if s.count(range_old)!=1: raise ValueError('Unexpected PC AMP range seam')
    range_new='''#if defined(__clang__)
#include "../../new/game_micro_optimization/amp_range_r521.h"
static int amp_in_range(const AvpAmp *a,u16 pixels){u32 lim=(u32)pixels<<9;return avp_amp_axis_range_r521(a->xpos,(s32)x_pos,lim)&&avp_amp_axis_range_r521(a->ypos,(s32)y_pos,lim);}
#else
'''+range_old+'\n#endif'
    s=s.replace(range_old,range_new)
    old_neighbor='if(dy && !amp_neighbor_occupied(a,dx,dy)){' 
    if s.count(old_neighbor)!=1: raise ValueError('Unexpected pursuit diagonal seam')
    s=s.replace('static void amp_dims(', '#include "../../new/game_micro_optimization/amp_neighbor_r522.h"\nstatic void amp_dims(',1)
    s=s.replace(old_neighbor,'if(dy && !avp_amp_after_x_clear_r522(amp_grid_nonzero,a->xpos,a->ypos,dx,dy,a->creature==AC_AQUEEN)){')
    # R524: collmap_amp verifies both integer coordinates immediately before
    # the only projectile_pixels_hit call. Keep the original full-width test
    # if that precondition ever changes in the source projection.
    old_hit='return abs32diff(p->xpos,victim->xpos)<=lim && abs32diff(p->ypos,victim->ypos)<=lim;'
    cell_guard='if(((u32)victim->xpos>>16)!=gx || ((u32)victim->ypos>>16)!=gy)'
    if s.count(cell_guard)!=1 or s.count(old_hit)!=1 or s.count('projectile_pixels_hit(')!=2 or s.count('if(!v || !projectile_pixels_hit(p,v)) return NULL;')!=1:
        raise ValueError('Unexpected projectile range seam')
    s=s.replace('static int projectile_pixels_hit(', '#include "../../new/game_micro_optimization/amp_projectile_r524.h"\nstatic int projectile_pixels_hit(',1)
    s=s.replace(old_hit,'#if defined(__clang__)\n    return avp_amp_projectile_axis_r524(p->xpos,victim->xpos,lim) && avp_amp_projectile_axis_r524(p->ypos,victim->ypos,lim);\n#else\n    '+old_hit+'\n#endif')
    return s.encode('utf-8')
