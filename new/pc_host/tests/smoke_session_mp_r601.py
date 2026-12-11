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
 start('no_save_mp',True,['--mp-combattest-2']);wait('Entering main loop');time.sleep(.8);press(F9);time.sleep(.8);assert 'Session ended;' not in log.read_text();assert 'multiplayer retained.' in (w/'no_save_mp.stdout').read_text();print('PASS missing save leaves active multiplayer intact',flush=True)
 press(F12)
 for _ in range(6):press(DOWN)
 press(ENTER);press(UP);press(UP);press(ENTER)
 wait('Session ended; gameplay and host presentation cleared');wait_menu();print('PASS multiplayer Return To Main Menu',flush=True);stop()
finally:
 if game:stop()
 xv.terminate();xv.wait()
