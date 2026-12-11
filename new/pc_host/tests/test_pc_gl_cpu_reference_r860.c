/* Test the actual shared R782 frame-policy used by GLX and WGL.
 * No WGL/GLX context required: this checks validated GPU-only final output,
 * first-frame parity, software fallback and explicit verification controls. */
#include <assert.h>
#include <stddef.h>
#include "../src/pc_gl_reference_policy_r782.h"

static void expect(int pending, unsigned frames, const char *verify,
                   const char *pref, const char *audit, int check, int cpu)
{
    AvpGLReferencePlanR782 p=avp_gl_reference_plan_r782(
        pending,frames,verify,pref,audit);
    assert(p.check_readback==check);
    assert(p.prepare_before_draw==cpu);
}

int main(void)
{
    /* WGL defaults to the preexisting CPU-reference behavior. */
    assert(!strcmp(avp_gl_cpu_reference_preference_r860(NULL,1),"1"));
    assert(!strcmp(avp_gl_cpu_reference_preference_r860("garbage",1),"1"));
    expect(1,0,NULL,avp_gl_cpu_reference_preference_r860(NULL,1),NULL,1,1);
    expect(1,3,NULL,avp_gl_cpu_reference_preference_r860(NULL,1),NULL,0,1);
    /* R860's opt-in: only AFTER first-frame parity can output be GPU-first. */
    const char *wgl_fast=avp_gl_cpu_reference_preference_r860("0",1);
    assert(!strcmp(wgl_fast,"0"));
    expect(1,0,NULL,wgl_fast,NULL,1,1);
    expect(1,1,NULL,wgl_fast,NULL,0,0);
    expect(1,100,NULL,wgl_fast,NULL,0,0);
    /* Always restore complete CPU output after an ineligible/failed frame. */
    expect(0,100,NULL,wgl_fast,NULL,0,1);
    /* Auditing, per-frame verification and explicit CPU reference win. */
    expect(1,100,"1",wgl_fast,NULL,1,1);
    expect(1,100,NULL,wgl_fast,"1",1,1);
    expect(1,100,NULL,"1",NULL,0,1);
    /* GLX default stays GPU-first after verification. */
    assert(avp_gl_cpu_reference_preference_r860(NULL,0)==NULL);
    assert(avp_gl_cpu_reference_preference_r860("unknown",0)==NULL);
    expect(1,0,NULL,avp_gl_cpu_reference_preference_r860(NULL,0),NULL,1,1);
    expect(1,5,NULL,avp_gl_cpu_reference_preference_r860(NULL,0),NULL,0,0);
    return 0;
}
