#ifndef AVP_SPRITE_DEPTH_R619_H
#define AVP_SPRITE_DEPTH_R619_H
#include <float.h>
#include <stddef.h>
#include "jaguar/avp_gpu/maze2_occlusion.h"
/* Both axes are clipped before use; use_occlusion validates dimensions. */
static inline const float *avp_sprite_depth_r619(const AvpMaze2Occlusion *o,int use_occlusion,int micro)
{
#if defined(__linux__)
    return micro && use_occlusion ? o->depth : NULL;
#else
    (void)o;(void)use_occlusion;(void)micro;return NULL;
#endif
}
static inline int avp_sprite_blocked_r619(const float *direct,const AvpMaze2Occlusion *o,
    int use_occlusion,unsigned width,int x,int y,float object_depth)
{
    if(direct){
        const float d=direct[(size_t)y*width+(unsigned)x];
        return d!=FLT_MAX && object_depth>=d;
    }
    return use_occlusion && avp_gpu_maze2_occlusion_blocks(o,x,y,object_depth);
}
#endif
