/* The PC-only specialization must match the unchanged projected COLLIDE.S
 * routine over width 46, boundaries, every door flag and mutable geometry. */
#include "collision.h"
#include "doors.h"
#include "game_micro_optimization.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
u8 fullbits[256];
static u8 map[64*64*8], second[64*64*8];
static u32 state=0x9a518d23u;
static unsigned long count;
static u32 rnd(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static void check(u8 h,s32 x,s32 y,u16 w){avp_game_micro_opt_set(0);u8 a=SafePos(h,x,y,w);avp_game_micro_opt_set(1);u8 b=SafePos(h,x,y,w);if(a!=b){fprintf(stderr,"FAIL height=%u x=%08x y=%08x w=%u %u/%u\n",h,(u32)x,(u32)y,w,a,b);exit(1);}count++;}
static s32 coord(unsigned cell,unsigned f){return (s32)((cell<<16)|f);}
int main(void){
 static const unsigned f[]={0,1,23551,23552,23553,32767,32768,41982,41983,41984,65534,65535};
 /* Every width-46 fractional band boundary, all four directions, mirrored
  * wall numbers, varying flags and open bytes, including unusual fullbits[0]. */
 avp_collision_bind_maze(map,64,64);
 for(unsigned flags=0;flags<256;flags++)for(unsigned o=0;o<256;o++){
  unsigned x=1+rnd()%62,y=1+rnd()%62;u8*c=map+(y*64+x)*8;
  unsigned slot=rnd()%4,wall=1+rnd()%255;fullbits[wall]=(u8)flags;fullbits[0]=(u8)(flags&7);
  c[slot]=(u8)wall;c[6]=(u8)o;c[7]=(u8)o;c[14]=(u8)o;c[519]=(u8)o;
  for(unsigned j=0;j<sizeof f/sizeof*f;j++)check((u8)rnd(),coord(x,f[j]),coord(y,f[(j+flags+o)%12]),46);
  c[slot]=0;
 }
 for(unsigned layout=0;layout<4;layout++){
  for(unsigned i=0;i<256;i++)fullbits[i]=(u8)rnd();
  for(unsigned i=0;i<sizeof map;i++){map[i]=(u8)(layout==0?0:layout==1?(rnd()%8?0:rnd()):rnd());second[i]=(u8)rnd();}
  for(unsigned j=0;j<500000;j++){
   unsigned x=rnd()%66,y=rnd()%66,fx=(j&1)?f[rnd()%12]:rnd()&65535,fy=(j&2)?f[rnd()%12]:rnd()&65535;
   if(j%1000==0)avp_collision_bind_maze((j/1000)&1?second:map,64,64);
   check((u8)rnd(),coord(x,fx),coord(y,fy),j%13==0?(u16)rnd():46);
   map[rnd()%sizeof map]=(u8)rnd();second[rnd()%sizeof second]=(u8)rnd();fullbits[rnd()%256]=(u8)rnd();
  }
 }
 for(unsigned w=1;w<=64;w+=7){avp_collision_bind_maze(map,(u16)w,64);for(unsigned i=0;i<10000;i++)check((u8)rnd(),coord(rnd()%(w+2),rnd()&65535),coord(rnd()%66,rnd()&65535),46);}
 avp_collision_bind_maze(NULL,64,64);check(80,0x18000,0x18000,46);
 printf("R518 SafePos exact parity: %lu cases PASS\n",count);return 0;
}
