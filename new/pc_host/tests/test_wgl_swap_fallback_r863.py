#!/usr/bin/env python3
"""ROM/SDK-free test of real WGL swap function using Win32 function stubs.

Extracts the production function verbatim; does NOT prove native Windows WGL
or compilation of the complete Windows executable.
"""
import pathlib
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
source = (root / 'src/pc_gl_wgl_r721.h').read_text()
start = source.index('static int avp_gl_native_swap(')
end = source.index('static int avp_gl_native_interval(', start)
function = source[start:end]
assert 'GetLastError()' in function
assert 'avp_gl_native_hide(g)' in function
assert 'SwapBuffers(g->dc)' in function

harness = r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#define SW_SHOWNOACTIVATE 4
#define DWORD unsigned long
typedef struct AvpGLPresent { void *child, *dc; int active; } AvpGLPresent;
static unsigned shown, swaps, hidden, fail;
static int IsWindowVisible(void *child){return child && shown;}
static void ShowWindow(void *child,int how){assert(child);assert(how==SW_SHOWNOACTIVATE);shown=1;}
static int SwapBuffers(void *dc){assert(dc);++swaps;return !fail;}
static DWORD GetLastError(void){return 1234;}
static void avp_gl_native_hide(AvpGLPresent *g){++hidden;shown=0;g->active=0;}
''' + function + r'''
int main(void){
    AvpGLPresent v={0};
    assert(avp_gl_native_swap(&v)==0);
    assert(swaps==0 && shown==0);
    v.child=&v;v.dc=&v;v.active=1;
    assert(avp_gl_native_swap(&v)==1);
    assert(swaps==1 && shown==1 && v.active==1);
    fail=1;
    assert(avp_gl_native_swap(&v)==0);
    assert(swaps==2 && shown==0 && v.active==0 && hidden==1);
    fail=0;v.active=1;
    assert(avp_gl_native_swap(&v)==1);
    assert(swaps==3 && shown==1 && v.active==1);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='avp_r863_wgl_') as tmp:
    src=pathlib.Path(tmp)/'wgl.c'
    src.write_text(harness)
    for cc in ('gcc','clang'):
        exe=pathlib.Path(tmp)/cc
        subprocess.run([cc,'-std=c11','-O2','-Wall','-Wextra','-Werror',str(src),'-o',str(exe)],check=True)
        proc=subprocess.run([str(exe)],capture_output=True,text=True,check=True)
        assert 'SwapBuffers failed (Win32=1234)' in proc.stderr
        print(f'PASS {cc}: WGL swap success, error reporting, child hide, recovery')
