#ifndef AVP_GL_REPLAY_R800_H
#define AVP_GL_REPLAY_R800_H
/* Exact acceleration of a binary64 repeated-add sequence. Within one
 * normal, signed binade, binary64 values form a uniform integer grid.
 * The first rounded addition resolves a possible half-grid tie to even;
 * subsequent additions have the same grid increment. Sterbenz subtraction
 * gives that increment exactly, and an interior endpoint fits on the same
 * grid. Reject powers-of-two endpoints, non-normal values, and binade
 * crossings. Never substitute approximate direct projection at a boundary.
 * Try the remaining run first, then halve until a provable chunk fits. */
#define AVP_GL_REPLAY_GLSL_R800 \
 "uint replay_grid(double v){uvec2 q=unpackDouble2x32(v);uint k=q.y&0xfff00000u;return ((k&0x7ff00000u)==0u||(k&0x7ff00000u)==0x7ff00000u||((q.y&0xfffffu)==0u&&q.x==0u))?0u:k;}" \
 "double replay(double start,double step,int x){precise double v=start;int left=x;while(left>0){double before=v;v+=step;left--;if(left==0)break;precise double next=v+step;if(next==v){v=next;break;}uint grid=replay_grid(v);if(grid==0u||replay_grid(before)!=grid||replay_grid(next)!=grid)continue;precise double inc=next-v;int n=left;while(n>1){precise double shift=inc*double(n);precise double end=v+shift;if(replay_grid(end)==grid){v=end;left-=n;break;}n/=2;}if(n==1){v=next;left--;}}return v;}"
#endif
