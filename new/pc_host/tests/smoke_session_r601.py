#!/usr/bin/env python3
import ctypes as C, os, time, subprocess, pathlib, sys, shutil, re, tempfile, argparse
ap=argparse.ArgumentParser();ap.add_argument('--exe',required=True);ap.add_argument('--rom',required=True);ap.add_argument('--display',required=True);ap.add_argument('--work',required=True);a=ap.parse_args()
w=pathlib.Path(a.work);w.mkdir(exist_ok=True);(w/'data').mkdir(exist_ok=True);exe=w/'avp_pc';shutil.copy2(a.exe,exe)
settings=w/'settings.cfg';rom=str(pathlib.Path(a.rom).resolve());env=dict(os.environ,DISPLAY=a.display,XDG_DATA_HOME=str(w/'data'),HOME=str(w),SDL_AUDIODRIVER='dummy');game=None;logs=[]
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
 cfg='debug_mode_immediate_in_game='+str(int(debug))+'\nvideo.window_width=640\nvideo.window_height=456\nvideo.presentation_hz=60\nenhancement.remember_automap=true\nlocal_multiplayer.enabled=true\nlocal_multiplayer.players=2\n';settings.write_text(cfg)
 log=w/(tag+'.log');log.unlink(missing_ok=True);logstream=open(w/(tag+'.stdout'),'w');game=subprocess.Popen([str(exe),'--rom',rom,'--log',str(log),*extra],cwd=w,env=env,stdout=logstream,stderr=subprocess.STDOUT);logs.append(log)
 wait('Creating native PC video',timeout=20);time.sleep(1);focus()
def stop():
 global game
 if game and game.poll() is None:game.terminate();game.wait(timeout=10)
 logstream.close();game=None
F5=0xffc2;F9=0xffc6;F12=0xffc9;UP=0xff52;DOWN=0xff54;ENTER=0xff0d
# NOTE F5=0xffc2, F9=0xffc6, F12=0xffc9
try:
 start('same_process',True);wait('First simulation tick complete');time.sleep(.5);press(F5);wait('Quicksave captured and stored on disk');save=w/'data'/'avp-jaguar'/'avp_quickstate.bin';assert save.exists();original=save.read_bytes()
 press(F9);wait('Quickload restored game CPU/maze state',1);print('PASS gameplay F9',flush=True)
 press(ord('p'));time.sleep(.4);press(F9);wait('Quickload restored game CPU/maze state',2);print('PASS paused F9',flush=True)
 press(F12)
 for _ in range(6):press(DOWN)
 press(ENTER);press(UP);press(UP);press(ENTER)
 wait('Session ended; gameplay and host presentation cleared');wait('Retail frontend: translated NewTitle');wait_menu();assert save.read_bytes()==original;print('PASS Return To Main Menu and disk save retained',flush=True)
 # Request F9 at the actual title selector (no new game selection).
 press(F9);wait('Quickload restored game CPU/maze state',3);wait('Entering main loop',2);print('PASS main menu F9 same session',flush=True)
 # Return again, then wait for actual menu and start a new campaign via original UI if available.
 press(F12)
 for _ in range(6):press(DOWN)
 press(ENTER);press(UP);press(UP);press(ENTER);wait('Session ended; gameplay and host presentation cleared',2);wait_menu(2);press(0xffbf);press(F9);wait('Quickload restored game CPU/maze state',4);print('PASS F2 setup F9',flush=True)
 # A new campaign after a return must reset the simulation clock, not reload the save.
 press(F12)
 for _ in range(6):press(DOWN)
 press(ENTER);press(UP);press(UP);press(ENTER);wait('Session ended; gameplay and host presentation cleared',3);wait_menu(3)
 time.sleep(.8)
 for _ in range(35):
  if log.read_text(errors='replace').count('First simulation tick complete.')>=2:break
  press(ENTER,.13);time.sleep(.45)
 wait('First simulation tick complete',2,timeout=20)
 assert save.read_bytes()==original;print('PASS fresh campaign starts at tick zero after return',flush=True)
 press(F9);wait('Quickload restored game CPU/maze state',5);print('PASS preserved save after new campaign',flush=True);stop()
 start('cold',False);press(F9);wait('Quickload restored game CPU/maze state',timeout=25);wait('Entering main loop');assert save.read_bytes()==original;print('PASS cold boot disk F9',flush=True);stop()
 start('multiplayer',True,['--mp-combattest-2']);wait('Entering main loop');time.sleep(1);press(F9);wait('Quickload restored game CPU/maze state',timeout=25);wait('Entering main loop',2);print('PASS multiplayer -> single-player quickload',flush=True);stop()
 # Missing save must not launch a campaign from the title.
 save.unlink();start('no_save',False);press(F9);wait('Retail frontend: translated NewTitle');time.sleep(2);assert 'Entering main loop' not in log.read_text();print('PASS missing save remains in frontend',flush=True);stop()
 start('no_save_mp',True,['--mp-combattest-2']);wait('Entering main loop');time.sleep(.8);press(F9);time.sleep(.8);assert 'Session ended;' not in log.read_text();assert 'multiplayer retained.' in (w/'no_save_mp.stdout').read_text();print('PASS missing save leaves active multiplayer intact',flush=True);stop()
finally:
 if game:stop()
 xv.terminate();xv.wait()
