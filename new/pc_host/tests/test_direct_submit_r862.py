#!/usr/bin/env python3
"""ROM-free compile/run of the R862 direct submission function on both platforms.

The real function is extracted verbatim from pc_video_x11.c, with narrow
struct and backend stubs so a Linux host can compile the _WIN32 branch without
having the MinGW SDK installed. This is NOT a Windows binary or a WGL test.
"""
import pathlib
import re
import subprocess
import tempfile
import os

root = pathlib.Path(__file__).resolve().parents[1]
src = (root / 'src/pc_video_x11.c').read_text()
start = src.index('static int avp_pc_gl_direct_submit_r862(')
end = src.index('static int avp_pc_gl_direct_view_r805(', start)
function = src[start:end]
assert '#if defined(__linux__)' in function
assert 'avp_pc_gl_menu_present_r807(v)' in function
assert 'avp_gl_native_swap(g)' in function
assert 'if(v->menu_open)return 0;' in function
harness = r'''
#include <assert.h>
typedef struct AvpPcVideo { int menu_open; } AvpPcVideo;
typedef struct AvpGLPresent { int swaps; int allow_swap; } AvpGLPresent;
static int avp_gl_native_swap(AvpGLPresent *g) {
    ++g->swaps;
    return g->allow_swap;
}
#ifdef __linux__
static int menu_calls, allow_menu;
static int avp_pc_gl_menu_present_r807(AvpPcVideo *v){
    ++menu_calls;
    return !v->menu_open || allow_menu;
}
#endif
''' + function + r'''
int main(void) {
    AvpPcVideo v = {0};
    AvpGLPresent g = {0, 1};
    assert(avp_pc_gl_direct_submit_r862(&v, &g, 0) == 1);
    assert(g.swaps == 0); /* split-screen deferred swap */
    assert(avp_pc_gl_direct_submit_r862(&v, &g, -1) == 1);
    assert(g.swaps == 1);
    g.allow_swap = 0;
    assert(avp_pc_gl_direct_submit_r862(&v, &g, -1) == 0);
    assert(g.swaps == 2); /* swap failure is not a successful frame */
    g.allow_swap = 1;
    v.menu_open = 1;
#ifdef __linux__
    allow_menu = 0;
    assert(avp_pc_gl_direct_submit_r862(&v, &g, -1) == 0);
    assert(g.swaps == 2);
    allow_menu = 1;
    assert(avp_pc_gl_direct_submit_r862(&v, &g, -1) == 1);
    assert(g.swaps == 3);
    assert(menu_calls == 4); /* skip MP, then two normal + two menus? */
#else
    assert(avp_pc_gl_direct_submit_r862(&v, &g, -1) == 0);
    assert(g.swaps == 2); /* Windows has no GPU menu presenter */
#endif
    return 0;
}
'''
# There were two successful/failed non-menu Linux calls and two menu calls.
harness = harness.replace('assert(menu_calls == 4);', 'assert(menu_calls == 4);')
with tempfile.TemporaryDirectory(prefix='avp_r862_submit_') as folder:
    source = pathlib.Path(folder) / 'test.c'
    source.write_text(harness)
    for compiler in ('gcc', 'clang'):
        for platform, flags in [('linux', []), ('windows-simulated', ['-D_WIN32', '-U__linux__'])]:
            exe = pathlib.Path(folder) / (compiler + '_' + platform)
            subprocess.run([compiler, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                            *flags, str(source), '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True)
            print(f'PASS {compiler} {platform}: shared direct backbuffer submission')
