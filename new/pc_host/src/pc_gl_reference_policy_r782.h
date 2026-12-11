/* R782: CPU presentation is a reference/fallback, not a prerequisite for
 * a certified OpenGL source-world draw. No change to the source-world
 * capture, CPU depth/actor buffers, or initial GL readback contract. */
#ifndef AVP_GL_REFERENCE_POLICY_R782_H
#define AVP_GL_REFERENCE_POLICY_R782_H
#include <string.h>
/* R860: Both GLX and WGL use the same certified source-world reference
 * policy. Windows keeps its R859 default until the user explicitly selects
 * 0; the first GPU frame and explicit validation still force the CPU oracle.
 * Do not create a Windows-specific compositor or bypass failed-frame recovery.
 * Only the exact strings 0 and 1 override the platform default. */
static inline const char *avp_gl_cpu_reference_preference_r860(
    const char *configured, int reference_by_default)
{
    if(configured && (!strcmp(configured,"0") || !strcmp(configured,"1")))
        return configured;
    return reference_by_default ? "1" : NULL;
}

typedef struct {
    int check_readback;
    int prepare_before_draw;
} AvpGLReferencePlanR782;
static inline AvpGLReferencePlanR782 avp_gl_reference_plan_r782(
    int pending, unsigned frames, const char *verify, const char *keep_reference,
    const char *full_audit)
{
    const int audit=full_audit && !strcmp(full_audit,"1");
    const int check=pending && (!frames || (verify && !strcmp(verify,"1")) || audit);
    const int keep=keep_reference && !strcmp(keep_reference,"1");
    return (AvpGLReferencePlanR782){check, !pending || check || keep};
}
#endif
