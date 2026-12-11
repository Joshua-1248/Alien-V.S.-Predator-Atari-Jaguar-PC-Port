#!/usr/bin/env python3
import ctypes as C, os, time, subprocess, pathlib, sys, shutil, re, tempfile, argparse
ap=argparse.ArgumentParser();ap.add_argument('--exe',required=True);ap.add_argument('--rom',required=True);ap.add_argument('--display',required=True);ap.add_argument('--work',required=True);a=ap.parse_args()
w=pathlib.Path(a.work);w.mkdir(exist_ok=True);(w/'data').mkdir(exist_ok=True);exe=w/'avp_pc';shutil.copy2(a.exe,exe)
settings=w/'settings.cfg';rom=str(pathlib.Path(a.rom).resolve());env=dict(os.environ,DISPLAY=a.display,XDG_DATA_HOME=str(w/'data'),HOME=str(w),SDL_AUDIODRIVER='dummy',AVP_BOT_PLAYTEST_TRACE='1');game=None;logs=[]
xv=subprocess.Popen(['Xvfb',a.display,'-screen','0','800x600x24','-nolisten','tcp'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
x=C.CDLL('libX11.so.6');xt=C.CDLL('libXtst.so.6');x.XOpenDisplay.argtypes=[C.c_char_p];x.XOpenDisplay.restype=C.c_void_p;x.XDefaultRootWindow.argtypes=[C.c_void_p];x.XDefaultRootWindow.restype=C.c_ulong;x.XQueryTree.argtypes=[C.c_void_p,C.c_ulong,C.POINTER(C.c_ulong),C.POINTER(C.c_ulong),C.POINTER(C.POINTER(C.c_ulong)),C.POINTER(C.c_uint)];x.XSetInputFocus.argtypes=[C.c_void_p,C.c_ulong,C.c_int,C.c_ulong];x.XKeysymToKeycode.argtypes=[C.c_void_p,C.c_ulong];x.XKeysymToKeycode.restype=C.c_uint;x.XFlush.argtypes=[C.c_void_p];x.XFree.argtypes=[C.c_void_p];xt.XTestFakeKeyEvent.argtypes=[C.c_void_p,C.c_uint,C.c_int,C.c_ulong]
time.sleep(.6);dp=x.XOpenDisplay(a.display.encode());assert dp

def press(k, hold=.075):
 c=x.XKeysymToKeycode(dp,k);assert c;xt.XTestFakeKeyEvent(dp,c,1,0);x.XFlush(dp);time.sleep(hold);xt.XTestFakeKeyEvent(dp,c,0,0);x.XFlush(dp);time.sleep(.12)
def focus():
 root=x.XDefaultRootWindow(dp);rr=C.c_ulong();pr=C.c_ulong();ch=C.POINTER(C.c_ulong)();n=C.c_uint();assert x.XQueryTree(dp,root,C.byref(rr),C.byref(pr),C.byref(ch),C.byref(n)) and n.value;x.XSetInputFocus(dp,ch[n.value-1],1,0);x.XFlush(dp);x.XFree(ch);time.sleep(.15)
def wait(pattern,count=1,timeout=20):
 t=time.monotonic()+timeout
 while time.monotonic()<t:
  if game.poll() is not None: raise AssertionError('game exited '+str(game.returncode)+' '+log.read_text(errors='replace')[-2000:])
  if len(re.findall(pattern,log.read_text(errors='replace') if log.exists() else ''))>=count:return
  time.sleep(.1)
 raise AssertionError('missing '+pattern+' count '+str(count)+' '+log.read_text(errors='replace')[-2500:])
def wait_menu(count=1,timeout=5):
 t=time.monotonic()+timeout
 while time.monotonic()<t:
  if game.poll() is not None:raise AssertionError('game exited before menu')
  if (w/(log.stem+'.stdout')).read_text(errors='replace').count('R601: retail main menu entered.')>=count:return
  time.sleep(.05)
 raise AssertionError('retail selector not reached')
def start(tag,debug,extra=()):
 global game,log,logstream
 cfg='debug_mode_immediate_in_game='+str(int(debug))+'\nvideo.window_width=320\nvideo.window_height=240\nvideo.presentation_hz=60\nenhancement.remember_automap=true\nlocal_multiplayer.enabled=true\nlocal_multiplayer.players=4\nlocal_multiplayer.bot_count=64\nlocal_multiplayer.game_mode=1\nlocal_multiplayer.dm_level=3\n';settings.write_text(cfg)
 log=w/(tag+'.log');log.unlink(missing_ok=True);logstream=open(w/(tag+'.stdout'),'w');game=subprocess.Popen([str(exe),'--rom',rom,'--log',str(log),*extra],cwd=w,env=env,stdout=logstream,stderr=subprocess.STDOUT);logs.append(log)
 wait('Creating native PC video',timeout=20);time.sleep(1);focus()
def stop():
 global game
 if game and game.poll() is None:game.terminate();game.wait(timeout=10)
 logstream.close();game=None
F5=0xffc2;F9=0xffc6;F12=0xffc9;UP=0xff52;DOWN=0xff54;ENTER=0xff0d
# NOTE F5=0xffc2, F9=0xffc6, F12=0xffc9

def counts(pattern,stdout=False):
 return len(re.findall(pattern,(w/(log.stem+'.stdout') if stdout else log).read_text(errors='replace')))
def wait_stdout(pattern,count=1,timeout=20):
 t=time.monotonic()+timeout
 while time.monotonic()<t:
  assert game.poll() is None, 'game exited'
  if counts(pattern,True)>=count:return
  time.sleep(.05)
 raise AssertionError('missing stdout '+pattern+' '+(w/(log.stem+'.stdout')).read_text(errors='replace')[-1600:])
def ret():
 n=counts('Session ended;');m=counts('R601: retail main menu entered.',True)
 press(F12)
 for _ in range(6):press(DOWN)
 press(ENTER);press(UP);press(UP);press(ENTER)
 wait('Session ended;',n+1);wait_menu(m+1);time.sleep(.3)
 print('PASS actual main menu return',n+1,flush=True)
def mp(mode):
 n=counts('MP original tick 1:',True); d=counts('Deathmatch mode:',True)
 press(0xffbf);time.sleep(.15)
 if mode=='coop':
  for _ in range(8):press(DOWN)
  press(0xff53);
  press(0xffbf);press(0xffbf)
 press(UP);press(ENTER);wait_stdout('MP original tick 1:',n+1,30);
 assert counts('Deathmatch mode:',True)==d+(mode=='dm'), 'wrong mode'
 wait_stdout(r'BOTSTATE tick=5 p=68 bot=1',n+1,60)
 states=re.findall(r'BOTSTATE tick=5 p=(\d+) bot=(\d+) level=(\d+)',(w/(log.stem+'.stdout')).read_text())[-68:]
 assert len(states)==68 and {int(i) for i,b,l in states if b=='1' and int(l)>0}==set(range(5,69)),states
 print('PASS '+mode+' starts from F2 and ticks reset; 64 live bot slots on tick 5',flush=True)
def solo(species,direction):
 n=counts('First simulation tick complete');c=counts('Campaign entry:');
 press(ENTER,.13);time.sleep(2.0)
 if direction:press(direction,.15);time.sleep(1.2)
 for _ in range(25):
  if counts('First simulation tick complete')>n:break
  press(ENTER,.13);time.sleep(.4)
 wait('First simulation tick complete',n+1,20)
 entries=re.findall(r'Campaign entry: species (\d+) level (\d+)',log.read_text())
 print('solo actual entry',entries[-1], 'expected',species,flush=True)
 assert len(entries)==c+1 and int(entries[-1][0])==species,entries
 time.sleep(.4);print('PASS solo species',species,'ticks reset',flush=True)
try:
 start('chain',True);wait('First simulation tick complete');print('PASS initial Marine',flush=True);press(F5);wait('Quicksave captured and stored on disk');save=w/'data'/'avp-jaguar'/'avp_quickstate.bin';original=save.read_bytes()
 ret();mp('dm');ret();solo(8,0xff53);ret();mp('coop');ret();solo(0,0xff51);ret();assert save.read_bytes()==original;press(F9);wait('Quickload restored game CPU/maze state');print('PASS saved campaign preserved after complete transition chain',flush=True)
finally:
 if game:stop()
 xv.terminate();xv.wait()
