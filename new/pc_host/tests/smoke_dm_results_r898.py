#!/usr/bin/env python3
"""Native timed deathmatch: show announcement before a persistent tally."""
import argparse,os,pathlib,shutil,subprocess,time
from Xlib import X,XK,display
from Xlib.ext import xtest
from PIL import ImageGrab
p=argparse.ArgumentParser();p.add_argument('--exe',required=True);p.add_argument('--rom',required=True);p.add_argument('--work',required=True);p.add_argument('--display',default=':220');a=p.parse_args()
w=pathlib.Path(a.work).resolve();w.mkdir(parents=True,exist_ok=True);shutil.copy2(a.exe,w/'avp_pc')
(w/'settings.cfg').write_text('debug_mode_immediate_in_game=1\nvideo.window_width=640\nvideo.window_height=456\nlocal_multiplayer.enabled=true\nlocal_multiplayer.players=2\nlocal_multiplayer.game_mode=1\nlocal_multiplayer.dm_score_limit=0\nlocal_multiplayer.dm_time_limit=1\nlocal_multiplayer.dm_movement_speed=4\n')
(w/'Xauthority').touch();os.environ['XAUTHORITY']=str(w/'Xauthority');env=dict(os.environ,DISPLAY=a.display,HOME=str(w),XDG_DATA_HOME=str(w/'data'))
xv=subprocess.Popen(['Xvfb',a.display,'-screen','0','800x600x24','-nolisten','tcp','-ac'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);proc=None
try:
 for _ in range(50):
  try:d=display.Display(a.display);break
  except Exception:time.sleep(.1)
 else:raise RuntimeError('display unavailable')
 with (w/'stdout.log').open('w') as f:
  proc=subprocess.Popen([str(w/'avp_pc'),'--rom',str(pathlib.Path(a.rom).resolve()),'--mp-combattest-2','--log',str(w/'game.log')],cwd=w,env=env,stdout=f,stderr=subprocess.STDOUT)
  deadline=time.monotonic()+115
  while time.monotonic()<deadline and proc.poll() is None:
   if 'Deathmatch complete after' in (w/'stdout.log').read_text(errors='replace'):break
   time.sleep(.1)
  else:raise RuntimeError('no match completion')
  time.sleep(.3);ImageGrab.grab(xdisplay=a.display).save(w/'announcement.png')
  wins=d.screen().root.query_tree().children;wins[-1].set_input_focus(X.RevertToParent,X.CurrentTime);d.sync()
  def tap(key):
   k=d.keysym_to_keycode(XK.string_to_keysym(key));xtest.fake_input(d,X.KeyPress,k);d.sync();time.sleep(.08);xtest.fake_input(d,X.KeyRelease,k);d.sync()
  tap('Return');time.sleep(4.5);ImageGrab.grab(xdisplay=a.display).save(w/'tally.png');assert proc.poll() is None
  time.sleep(2);ImageGrab.grab(xdisplay=a.display).save(w/'persistent.png');assert proc.poll() is None
  tap('Return');time.sleep(2);ImageGrab.grab(xdisplay=a.display).save(w/'dismissed.png')
  print('Captured timed match announcement, tally, persistent tally and dismissal; inspect screenshots for UI verification.')
finally:
 if proc and proc.poll() is None:proc.terminate();proc.wait(timeout=10)
 xv.terminate();xv.wait(timeout=10)
