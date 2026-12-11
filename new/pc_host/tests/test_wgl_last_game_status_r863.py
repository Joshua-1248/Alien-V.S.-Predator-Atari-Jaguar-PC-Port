#!/usr/bin/env python3
"""ROM-free unit test extracting Windows renderer-status expression from F12.

Compiles that production expression under GCC/Clang, but does not test a
Windows GPU or complete game binary.
"""
from pathlib import Path
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
s=(root/'src/pc_video_x11.c').read_text()
anchor=s.index('v->cfg.show_fps?"CPU: disable Show FPS for WGL"')
start=s.rfind('(',0,anchor)
end=s.index('):\n#endif',anchor)+1
expression=s[start:end]
assert 'v->menu_open&&v->gl_direct_last_play_result==1' in expression
assert 'v->cfg.show_fps?' in expression
harness='''
#include <assert.h>
#include <string.h>
typedef struct {int show_fps;} Cfg;
typedef struct {int frames;} GLWorld;
typedef struct {Cfg cfg; int gl_direct_last_gameplay, gl_direct_last_play_result;
    int gl_hud_compat_last_r821,menu_open;GLWorld gl_world;} AvpPcVideo;
static const char *status(const AvpPcVideo *v){return '''+expression+''';}
int main(void){
    AvpPcVideo v={0};
    assert(!strcmp(status(&v),"CPU world + GL present"));
    v.gl_world.frames=2;
    assert(!strcmp(status(&v),"hybrid CPU+GPU"));
    v.gl_direct_last_gameplay=1;
    assert(!strcmp(status(&v),"direct GPU gameplay"));
    v.gl_direct_last_gameplay=0;v.gl_direct_last_play_result=1;v.menu_open=1;
    assert(!strcmp(status(&v),"CPU menu; last game GPU"));
    v.gl_hud_compat_last_r821=1;
    assert(!strcmp(status(&v),"CPU menu; last GPU + CPU HUD"));
    v.cfg.show_fps=1;
    assert(!strcmp(status(&v),"CPU: disable Show FPS for WGL"));
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='avp_r863_status_') as t:
    source=Path(t)/'status.c';source.write_text(harness)
    for cc in ('gcc','clang'):
        exe=Path(t)/cc
        subprocess.run([cc,'-std=c11','-O2','-Wall','-Wextra','-Werror',str(source),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
        print(f'PASS {cc}: Windows last GPU session, CPU menu, FPS guard, fallback label')
