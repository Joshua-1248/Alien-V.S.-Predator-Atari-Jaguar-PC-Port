#!/usr/bin/env python3
"""Xvfb live smoke: P2 emits native bot decisions while F12 owns human input."""
import argparse, os, pathlib, re, shutil, subprocess, time
from Xlib import X, XK, display
from Xlib.ext import xtest
ap=argparse.ArgumentParser();ap.add_argument('--exe',required=True);ap.add_argument('--rom',required=True);ap.add_argument('--work',required=True);ap.add_argument('--display',default=':197');a=ap.parse_args()
w=pathlib.Path(a.work).resolve();w.mkdir(parents=True,exist_ok=True);shutil.copy2(a.exe,w/'avp_pc')
(w/'settings.cfg').write_text('debug_mode_immediate_in_game=1\nvideo.window_width=640\nvideo.window_height=456\nlocal_multiplayer.enabled=true\nlocal_multiplayer.players=2\nlocal_multiplayer.player_1.bot_enabled=true\n')
env=dict(os.environ,DISPLAY=a.display,HOME=str(w),XDG_DATA_HOME=str(w/'data'),AVP_BOT_PLAYTEST_TRACE='1',AVP_BOT_TRACE_EVERY_TICK='1')
(w/'Xauthority').touch();os.environ['XAUTHORITY']=str(w/'Xauthority');env['XAUTHORITY']=str(w/'Xauthority')
xv=subprocess.Popen(['Xvfb',a.display,'-screen','0','800x600x24','-nolisten','tcp','-ac'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);p=None
try:
    for _ in range(50):
        try:d=display.Display(a.display);break
        except Exception:time.sleep(.1)
    else:raise RuntimeError('Xvfb display unavailable')
    with (w/'stdout.log').open('w') as f:
        p=subprocess.Popen([str(w/'avp_pc'),'--rom',str(pathlib.Path(a.rom).resolve()),'--mp-combattest-2','--log',str(w/'game.log')],cwd=w,env=env,stdout=f,stderr=subprocess.STDOUT)
        def log():return (w/'stdout.log').read_text(errors='replace')
        def traces():return [int(t) for t in re.findall(r'BOTTRACE tick=(\d+) p=2 ',log())]
        limit=time.monotonic()+25
        while len(traces())<4 and time.monotonic()<limit and p.poll() is None:time.sleep(.1)
        assert len(traces())>=4,log()[-3000:]
        wins=d.screen().root.query_tree().children;assert wins;wins[-1].set_input_focus(X.RevertToParent,X.CurrentTime);d.sync()
        def tap(key):
            k=d.keysym_to_keycode(XK.string_to_keysym(key));xtest.fake_input(d,X.KeyPress,k);d.sync();time.sleep(.1);xtest.fake_input(d,X.KeyRelease,k);d.sync();time.sleep(.2)
        tap('F12');time.sleep(.3);before=traces()[-1];time.sleep(2);after=traces()[-1];assert after>=before+5,(before,after,log()[-3000:])
        print('PASS F12 open: P2 bot decision ticks %d -> %d'%(before,after),flush=True)
        tap('F2');time.sleep(.4);before=traces()[-1];time.sleep(1.2);after=traces()[-1];assert after==before,(before,after);print('PASS F2 freezes bot decisions at tick %d'%after,flush=True)
        tap('F2');time.sleep(1.2);assert traces()[-1]>after;print('PASS F2 close resumes autonomous decisions',flush=True)
finally:
    if p and p.poll() is None:p.terminate();p.wait(timeout=10)
    xv.terminate();xv.wait(timeout=10)
