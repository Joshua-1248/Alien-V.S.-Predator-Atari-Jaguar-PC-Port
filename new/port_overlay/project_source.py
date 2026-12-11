#!/usr/bin/env python3
"""Make a disposable PC compilation view. Never write to original source paths."""
import argparse, hashlib, json, os, shutil, importlib.util
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
_gate_spec = importlib.util.spec_from_file_location('project_damage_gate', ROOT/'new/cheats/project_damage_gate.py')
_gate = importlib.util.module_from_spec(_gate_spec)
_gate_spec.loader.exec_module(_gate)
_collision_spec = importlib.util.spec_from_file_location("project_player_collision", ROOT/"new/gameplay_fidelity/project_player_collision.py")
_collision = importlib.util.module_from_spec(_collision_spec)
_collision_spec.loader.exec_module(_collision)
_health_spec = importlib.util.spec_from_file_location("project_enemy_health", ROOT/"new/gameplay_enhancements/project_enemy_health.py")
_health = importlib.util.module_from_spec(_health_spec)
_health_spec.loader.exec_module(_health)
_stats_spec = importlib.util.spec_from_file_location("project_enemy_stats", ROOT/"new/gameplay_modifiers/project_enemy_stats.py")
_stats = importlib.util.module_from_spec(_stats_spec)
_stats_spec.loader.exec_module(_stats)
_dispatch_spec = importlib.util.spec_from_file_location("project_amp_dispatch", ROOT/"new/game_micro_optimization/project_amp_dispatch.py")
_dispatch = importlib.util.module_from_spec(_dispatch_spec)
_dispatch_spec.loader.exec_module(_dispatch)
DIRECTORIES = ('src','include','new','tests','third_party','cmake','tools','scripts','docs')
def digest(data): return hashlib.sha256(data).hexdigest()
def load(): return json.loads((HERE/'manifest.json').read_text())
def replay(path, data, delta):
    if delta['path'] != path or digest(data) != delta['base_sha256']:
        raise ValueError('Incorrect original source for '+path)
    lines=data.decode('utf-8').splitlines(keepends=True)
    out=[]; pos=0
    for edit in delta['edits']:
        start,end=edit['start'],edit['end']
        if not pos <= start <= end <= len(lines): raise ValueError('Invalid edit range: '+path)
        out.extend(lines[pos:start]);out.append(edit['replacement']);pos=end
    out.extend(lines[pos:]);result=''.join(out).encode('utf-8')
    if digest(result)!=delta['output_sha256']: raise ValueError('Incorrect projected source hash: '+path)
    return result

def verify():
    m=load(); outputs={}
    for path, sha in m['reference_sha256'].items():
        data=(ROOT/path).read_bytes()
        if digest(data)!=sha: raise ValueError('Original source changed: '+path)
        if path in m['deltas']:
            delta=json.loads((HERE/m['deltas'][path]).read_text())
            outputs[path]=replay(path,data,delta)
    if not set(m['deltas'])<=set(m['reference_sha256']): raise ValueError('Unknown delta target')
    return outputs

def project(dest):
    dest=dest.resolve()
    if dest==ROOT or dest in ROOT.parents or any(ROOT/d in dest.parents or dest==ROOT/d for d in DIRECTORIES):
        raise ValueError('Projection must be outside the protected source directories')
    outputs=verify(); dest.mkdir(parents=True,exist_ok=True)
    marker=dest/'.avp_generated_projection'
    if not marker.exists() and any(dest.iterdir()): raise ValueError('Refusing to reuse non-projection directory')
    marker.write_text('Disposable AVP PC compilation view; edit new/ at source root, not here.\n')
    files={p.relative_to(ROOT).as_posix():p for name in DIRECTORIES for p in (ROOT/name).rglob('*') if p.is_file() and '__pycache__' not in p.parts and p.suffix!='.pyc'}
    files.update({p.name:p for p in ROOT.iterdir() if p.is_file() and (p.suffix in ('.md','.txt','.json','.plist','.csv','.tsv','.patch','.log','.exit','.sh') or p.name in ('.gitignore','.gitattributes','LICENSE','COPYING'))})
    files['CMakeLists.txt']=HERE/'port_build.cmake'
    for name,p in sorted(files.items()):
        data=outputs[name] if name in outputs else p.read_bytes(); target=dest/name
        data=_gate.apply_damage_gate(name,data)
        data=_collision.apply_collision_fidelity(name,data)
        data=_health.apply_enemy_health(name,data)
        data=_stats.apply_enemy_stats(name,data)
        data=_dispatch.apply_amp_dispatch(name,data)
        if name == 'src/game/amp.c':
            # The original April placement loader stores full 8.8 coordinates.
            # Retail's cell-centering rule must not discard these fractions.
            seam=b'if(a->creature==AC_HUMAN||a->creature==AC_ALIEN){a->xpos='
            if data.count(seam)!=1: raise ValueError('April actor position seam changed')
            data=b'#include "../../new/prototype_levels/prototype_access_r878.h"\n'+data.replace(seam,b'if(!avp_april_access_active_r878()&&(a->creature==AC_HUMAN||a->creature==AC_ALIEN)){a->xpos=')
            # R884: separate actor profile selection, latched at campaign start.
            template=b't=&bound_templates[p->def];'
            init=b'void InitAMPs(void)\n{'
            stun=b'    if(enemy_stat(AVP_STAT_MARINE,AVP_STAT_HEALTH)!=4u){\n        int maxhp=avp_stat_scale(50,enemy_stat(AVP_STAT_MARINE,AVP_STAT_HEALTH));'
            if any(data.count(x)!=1 for x in (template,init,stun)): raise ValueError('Actor profile seam changed')
            data=b'#include "../../new/prototype_levels/april_actor_stats_r883.h"\n'+data.replace(template,b't=avp_prototype_actor_template_r884(p->def,&bound_templates[p->def]);').replace(init,init+b'\n    avp_prototype_actor_begin_r884();').replace(stun,b'    if(avp_prototype_actor_group_r884()==1||enemy_stat(AVP_STAT_MARINE,AVP_STAT_HEALTH)!=4u){\n        int maxhp=avp_stat_scale(avp_marine_base_health_r883(),enemy_stat(AVP_STAT_MARINE,AVP_STAT_HEALTH));')
            # R885: separate ROM-backed attack timing for April actors, independent
            # of the map collection. Existing shared damage/animation pipeline.
            def attack_seam(old,new):
                nonlocal data
                if data.count(old)!=1: raise ValueError('April attack seam changed: '+str(old))
                data=data.replace(old,new)
            attack_seam(b'static void amp_crouch_fire(AvpAmp *a)\n{',b'#include "../../new/prototype_levels/april_actor_attacks_r885.inc"\nstatic void amp_crouch_fire(AvpAmp *a)\n{')
            attack_seam(b'    if(crouch_frames[(unsigned)a->timer]<0){',b'    const s16 *frames=avp_prototype_actor_group_r884()==1?april_marine_frames_r885:crouch_frames;\n    if(frames[(unsigned)a->timer]<0){')
            attack_seam(b'-enemy_actor_damage(a,100)));\n        a->timer=0;return;',b'-enemy_actor_damage(a,avp_prototype_actor_group_r884()==1?10:100)));\n        a->timer=0;return;')
            attack_seam(b'a->animframe=(u16)crouch_frames[(unsigned)a->timer++];',b'a->animframe=(u16)frames[(unsigned)a->timer++];')
            attack_seam(b'    amp_apply_fight_frame(a,fight_crawl,70,chase_player);',b'    if(avp_prototype_actor_group_r884()==1){april_crawler_attack_r885(a);return;}\n    amp_apply_fight_frame(a,fight_crawl,70,chase_player);')
            attack_seam(b'if(a->creature==AC_ACRAWL)close=70;',b'if(a->creature==AC_ACRAWL)close=avp_prototype_actor_group_r884()==1?65:70;')
            # R886: native melee tables and wait/strike sequencing in shared AMP.
            attack_seam(b'static void amp_handalien(AvpAmp *a)\n{',b'#include "../../new/prototype_levels/april_melee_r886.inc"\nstatic void amp_handalien(AvpAmp *a)\n{')
            for mode,pred,handler in (('amp_handalien',0,'wait'),('amp_handpred',1,'wait'),('amp_alien_clfight',0,'fight'),('amp_pred_clfight',1,'fight')):
                old=('static void '+mode+'(AvpAmp *a)\n{').encode()
                attack_seam(old,old+('\n    if(avp_prototype_actor_group_r884()==1){april_melee_'+handler+'_r886(a,'+str(pred)+');return;}').encode())
            attack_seam(b'if(allow_combat && amp_contact_in_range(a,close) && amp_los_clear(a)){',b'if(avp_prototype_actor_group_r884()==1&&(a->creature==AC_ALIEN||a->creature==AC_PREDATOR))close=50;\n    if(allow_combat && (avp_prototype_actor_group_r884()==1&&(a->creature==AC_ALIEN||a->creature==AC_PREDATOR)?april_melee_range_r886(a,close):amp_contact_in_range(a,close)) && amp_los_clear(a)){')
            attack_seam(b'a->timer=4;a->angle=0;amp_sfx(AVP_FX_ASHRI);amp_handalien(a);',b'a->timer=avp_prototype_actor_group_r884()==1?0:4;a->angle=0;amp_sfx(AVP_FX_ASHRI);amp_handalien(a);')


            # R887: original April enemy ranged attack timing and projectile travel.
            attack_seam(b'static void disc_kill2(AvpAmp *a)',b'#include "../../new/prototype_levels/april_projectiles_r887.inc"\nstatic void disc_kill2(AvpAmp *a)')
            for mode in ('discmove','flame_on'):
                old=('void '+mode+'(AvpAmp *a)\n{').encode()
                attack_seam(old,old+b'\n    if(april_npc_projectile_r887(a)){april_projectile_tick_r887(a);return;}')
            attack_seam(b'static void amp_disc_prepare(AvpAmp *a)\n{',b'#include "../../new/prototype_levels/april_ranged_launch_r887.inc"\nstatic void amp_disc_prepare(AvpAmp *a)\n{\n    if(avp_prototype_actor_group_r884()==1){\n        a->mode=amp_disc_prepare;a->animseq=AS_FIGHT4;\n        if(++a->animframe==4)april_launch_r887(a,AC_SMART,20,0,1,0);\n        if(a->animframe==6){a->mode=chase_player;a->animseq=AS_RUN;a->animframe=0;}\n        return;\n    }')
            attack_seam(b'static void amp_laser(AvpAmp *a)\n{',b'static void amp_laser(AvpAmp *a)\n{\n    if(avp_prototype_actor_group_r884()==1){\n        a->mode=amp_laser;a->animseq=AS_FIGHT3;\n        if(a->animframe==3){april_launch_r887(a,AC_BOLT,24,20,1,3);a->mode=chase_player;a->animseq=AS_STAND;a->animframe=0;}\n        else ++a->animframe;\n        return;\n    }')
            attack_seam(b'static void amp_launchfire(AvpAmp *a)\n{',b'static void amp_launchfire(AvpAmp *a)\n{\n    if(avp_prototype_actor_group_r884()==1){\n        a->mode=amp_launchfire;a->animseq=AS_FIGHT2;\n        if(++a->animframe==2){april_launch_r887(a,AC_FIRE,12,0,4,1);amp_marine_loop_sfx(1);a->mode=amp_marine_recoil;}\n        return;\n    }')
            attack_seam(b'if(r==0){amp_sfx(AVP_FX_MOTOR);a->timer=0;amp_laser(a);}',b'if(r==0){amp_sfx(AVP_FX_MOTOR);a->timer=0;if(avp_prototype_actor_group_r884()==1)a->animframe=0;amp_laser(a);}')
            attack_seam(b'else {amp_sfx(AVP_FX_DISK1);a->mode=amp_disc_prepare;a->animseq=AS_FIGHT4;a->animframe=0;}',b'else {amp_sfx(AVP_FX_DISK1);a->mode=amp_disc_prepare;a->animseq=AS_FIGHT4;a->animframe=0;if(avp_prototype_actor_group_r884()==1)amp_disc_prepare(a);}')

            # R888: April eggs are reversible proximity animations, not hatch spawners.
            attack_seam(b'void eggwait(AvpAmp *a){AvpXY from,to;',b'#include "../../new/prototype_levels/april_egg_r888.inc"\nvoid eggwait(AvpAmp *a){AvpXY from,to;if(a&&avp_prototype_actor_group_r884()==1){april_egg_tick_r888(a);return;}')
            attack_seam(b'case 4:return amp_start_hug_mode;',b'case 4:return avp_prototype_actor_group_r884()==1?chase_player:amp_start_hug_mode;')
            attack_seam(b'if(avp_prototype_actor_group_r884()==1&&(a->creature==AC_ALIEN||a->creature==AC_PREDATOR))close=50;',b'if(avp_prototype_actor_group_r884()==1&&(a->creature==AC_ALIEN||a->creature==AC_PREDATOR||a->creature==AC_FACEHUG))close=50;')
            attack_seam(b'avp_prototype_actor_group_r884()==1&&(a->creature==AC_ALIEN||a->creature==AC_PREDATOR)?april_melee_range_r886',b'avp_prototype_actor_group_r884()==1&&(a->creature==AC_ALIEN||a->creature==AC_PREDATOR||a->creature==AC_FACEHUG)?april_melee_range_r886')

            # R893: April living-enemy death frames, score and no retail acid.
            attack_seam(b'static void amp_begin_death(AvpAmp *a)\n{',b'#include "../../new/prototype_levels/april_death_r893.inc"\nstatic void amp_begin_death(AvpAmp *a)\n{\n    if(april_death_active_r893(a)){april_death_begin_r893(a);return;}')
            attack_seam(b'static void amp_pred_dead(AvpAmp *a)\n{',b'static void amp_pred_dead(AvpAmp *a)\n{\n    if(april_death_active_r893(a)){april_death_tick_r893(a);return;}')


            # R894: April pursuit preflight; shared movement and dispatch.
            attack_seam(b'static void amp_chase_target(AvpAmp *a,s32 tx,s32 ty,int allow_combat)\n{',b'#include "../../new/prototype_levels/april_pursuit_r894.inc"\nstatic void amp_chase_target(AvpAmp *a,s32 tx,s32 ty,int allow_combat)\n{')
            attack_seam(b'    if(host_enemy_activation_distance!=4u &&\n       !amp_in_range(a,',b'    if(april_mobile_r894(a)){if(!april_pursuit_preflight_r894(a))return;}else{\n    if(host_enemy_activation_distance!=4u &&\n       !amp_in_range(a,')
            attack_seam(b'    if(host_attacks_disabled)allow_combat=0;',b'    }\n    if(host_attacks_disabled)allow_combat=0;')
            attack_seam(b'a->animseq=AS_KNOCKBACK;a->animframe=0;a->timer=2;a->mode=amp_recover;',b'a->animseq=AS_KNOCKBACK;a->animframe=0;a->timer=(avp_prototype_actor_group_r884()==1&&(a->creature==AC_HUMAN||a->creature==AC_PREDATOR||a->creature==AC_ALIEN))?5:2;a->mode=amp_recover;')
            attack_seam(b'avp_prototype_actor_group_r884()==1&&(a->creature==AC_ALIEN||a->creature==AC_PREDATOR||a->creature==AC_FACEHUG)?april_melee_range_r886',b'april_mobile_r894(a)?april_melee_range_r886')


            # R895: original April ranged selection and roar sequence.
            attack_seam(b'static int amp_ranged_predator(AvpAmp *a)\n{',b'#include "../../new/prototype_levels/april_ranged_choice_r895.inc"\nstatic int amp_ranged_predator(AvpAmp *a)\n{\n    if(avp_prototype_actor_group_r884()==1)return april_ranged_dispatch_r895(a);')
            attack_seam(b'static int amp_ranged_human(AvpAmp *a)\n{',b'static int amp_ranged_human(AvpAmp *a)\n{\n    if(avp_prototype_actor_group_r884()==1)return april_ranged_dispatch_r895(a);')
            attack_seam(b'if(allow_combat && a->creature==AC_HUMAN && !(a->flags&(1u<<AMP_PHIT)) && invisflag)',b'if(allow_combat && !april_mobile_r894(a) && a->creature==AC_HUMAN && !(a->flags&(1u<<AMP_PHIT)) && invisflag)')
            attack_seam(b'    s16 f=roar_frames[(unsigned)a->timer];a->mode=amp_roar;',b'    static const s16 april_roar[]={0,1,2,3,4,5,2,1,1,0,0,0,-1};\n    const int april=avp_prototype_actor_group_r884()==1;\n    s16 f=(april?april_roar:roar_frames)[(unsigned)a->timer];a->mode=amp_roar;')

            # R896: original April cloak/decloak frames and return to pursuit.
            attack_seam(b'static void amp_invisible_frames(AvpAmp *a)\n{',b'#include "../../new/prototype_levels/april_cloak_r896.inc"\nstatic void amp_invisible_frames(AvpAmp *a)\n{\n    if(avp_prototype_actor_group_r884()==1){april_cloak_tick_r896(a,0);return;}')
            attack_seam(b'    amp_sfx(AVP_FX_OUT2);a->timer=0;a->mode=amp_appear_frames;amp_appear_frames(a);',b'    if(avp_prototype_actor_group_r884()!=1)amp_sfx(AVP_FX_OUT2);\n    a->timer=0;a->mode=amp_appear_frames;amp_appear_frames(a);')
            attack_seam(b'static void amp_appear_frames(AvpAmp *a)\n{',b'static void amp_appear_frames(AvpAmp *a)\n{\n    if(avp_prototype_actor_group_r884()==1){april_cloak_tick_r896(a,1);return;}')

            # Keep the one-owner collision grid intact when cheat actors overlap it.
            data=b'#define AVP_CHEAT_STACK_R902 (1u<<14)\n'+data
            attack_seam(b'    collmap[y*AVP_AMP_GRID_W+x]=(u16)n;',
                        b'    if((a->flags&AVP_CHEAT_STACK_R902)&&collmap[y*AVP_AMP_GRID_W+x])return;\n    collmap[y*AVP_AMP_GRID_W+x]=(u16)n;')
            attack_seam(b'    if(x<AVP_AMP_GRID_W && y<AVP_AMP_GRID_H)\n        collmap[y*AVP_AMP_GRID_W+x]=0;',
                        b'    if(x<AVP_AMP_GRID_W && y<AVP_AMP_GRID_H &&\n       (!(a->flags&AVP_CHEAT_STACK_R902)||collmap[y*AVP_AMP_GRID_W+x]==amp_number(a)))\n        collmap[y*AVP_AMP_GRID_W+x]=0;')
            
            # R898: host-only spawned Queens use the native combat path but
            # must not trigger the authored boss-room retreat or campaign ending.
            data=b'#define AVP_CHEAT_QUEEN_R898 (1u<<13)\n'+data
            attack_seam(b'    host_queen_death_score(a);',b'    if(a->flags&AVP_CHEAT_QUEEN_R898){amp_cleargrid_c(a);set_static(a);return;}\n    host_queen_death_score(a);')
            attack_seam(b'if(queen_trigger(1)){a->mode=queen_reverse_mode;return;}',b'if(!(a->flags&AVP_CHEAT_QUEEN_R898)&&queen_trigger(1)){a->mode=queen_reverse_mode;return;}')
            attack_seam(b'            persistent_health_restore(a,p);',b'            persistent_health_restore(a,p);\n            if(a->creature==AC_AQUEEN&&a->astype==50&&(a->flags&AVP_CHEAT_QUEEN_R898)&&a->energy>0)lockxxx(a);')

        target.parent.mkdir(parents=True,exist_ok=True)
        if not target.is_file() or target.read_bytes()!=data: target.write_bytes(data)
        os.chmod(target,p.stat().st_mode & 0o777)
    for p in dest.rglob('*'):
        if p.is_file() and p!=marker and p.relative_to(dest).as_posix() not in files: p.unlink()
    print(f'PASS: {len(load()["reference_sha256"])} pristine original files; {len(outputs)} exact compatibility delta replays; {len(files)} projected files')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path);args=parser.parse_args()
    if args.output: project(args.output)
    else: print(f'PASS: {len(verify())} compatibility delta replays')
