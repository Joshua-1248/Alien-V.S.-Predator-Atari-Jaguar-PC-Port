#include "amp_neighbor_r522.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
static uint16_t grid[4096];
/* Model the live-owner and placement-exclusion rules of amp_grid_nonzero.
 * Slots 1..768 have separate life and cell state. An exclusion marker is
 * passable only on an authored floor inside the bound maze. */
static struct { unsigned x,y; int mode,host_static; } slots[768];
static unsigned char floors[4096];
static unsigned maze_width=64,maze_height=64;
static int maze_bound=1;
static uint32_t state=0x12345678;
static uint32_t rng(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static int refgrid(int x,int y){
    if(x<0||y<0||x>=64||y>=64)return 1;
    uint16_t n=grid[(unsigned)y*64u+(unsigned)x];
    if(!n)return 0;
    if(n==65535)return !maze_bound||(unsigned)x>=maze_width||(unsigned)y>=maze_height||!floors[(unsigned)y*64u+(unsigned)x];
    if(n>768)return 1;
    return (slots[n-1].mode||slots[n-1].host_static)&&slots[n-1].x==(unsigned)x&&slots[n-1].y==(unsigned)y;
}
static int ref(int32_t px,int32_t py,int dx,int dy,int queen){int x=(int)((uint32_t)px>>16),y=(int)((uint32_t)py>>16);uint16_t fx=(uint16_t)px,fy=(uint16_t)py;int nx=0,ny=0;if(queen)return 0;if(dx<0)nx=fx<16384;else if(dx>0)nx=fx>49151;if(dy<0)ny=fy<16384;else if(dy>0)ny=fy>49151;if(dx&&nx&&refgrid(x+dx,y))return 1;if(dy&&ny&&refgrid(x,y+dy))return 1;if(dx&&dy&&nx&&ny&&refgrid(x+dx,y+dy))return 1;return 0;}
struct input{int32_t x,y;int dx,dy,q;};
static struct input inputs[65536];
static int oldpair(struct input a){return ref(a.x,a.y,a.dx,0,a.q)||ref(a.x,a.y,a.dx,a.dy,a.q);}
static int newpair(struct input a){return ref(a.x,a.y,a.dx,0,a.q)||avp_amp_after_x_clear_r522(refgrid,a.x,a.y,a.dx,a.dy,a.q);}
static uint64_t ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;}
static volatile unsigned sink;
static void bench(int density){for(unsigned i=0;i<4096;i++)grid[i]=(rng()%100<(unsigned)density)?(uint16_t)(1+rng()%65535):0;for(unsigned i=0;i<65536;i++)inputs[i]=(struct input){(int32_t)(rng()&0x3fffff),(int32_t)(rng()&0x3fffff),rng()&1?1:-1,rng()&1?1:-1,0};for(int r=0;r<5;r++){uint64_t elapsed[2];unsigned sums[2];for(int j=0;j<2;j++){int k=(r+j)&1;unsigned sum=0;uint64_t t=ns();for(int repeat=0;repeat<64;repeat++)for(unsigned i=0;i<65536;i++)sum+=(unsigned)(k?newpair(inputs[i]):oldpair(inputs[i]));elapsed[k]=ns()-t;sums[k]=sum;sink=sum;}if(sums[0]!=sums[1])exit(2);printf("density=%d round=%d old_ns=%" PRIu64 " new_ns=%" PRIu64 " ratio=%.4f checksum=%u\n",density,r,elapsed[0],elapsed[1],(double)elapsed[0]/elapsed[1],sums[0]);}}
int main(int argc,char **argv){(void)argv;unsigned long long cases=0;
/* These fixtures distinguish the faulty raw nonzero rule from live occupancy. */
struct input corner={(31<<16)|65535,(31<<16)|65535,1,1,0};
for(unsigned which=0;which<2;which++){
 unsigned cell=(32u*64u)+31u+which;
 for(unsigned kind=0;kind<8;kind++){
  memset(grid,0,sizeof grid); memset(floors,0,sizeof floors); memset(slots,0,sizeof slots);
  maze_bound=1;maze_width=maze_height=64;
  int expect=0;
  switch(kind){
    case 0:grid[cell]=65535;floors[cell]=1;break;
    case 1:grid[cell]=65535;expect=1;break;
    case 2:grid[cell]=1;break;
    case 3:grid[cell]=1;slots[0].mode=1;slots[0].x=2;slots[0].y=3;break;
    case 4:grid[cell]=1;slots[0].mode=1;slots[0].x=31+which;slots[0].y=32;expect=1;break;
    case 5:grid[cell]=1;slots[0].host_static=1;slots[0].x=31+which;slots[0].y=32;expect=1;break;
    case 6:grid[cell]=769;expect=1;break;
    case 7:grid[cell]=65535;floors[cell]=1;maze_bound=0;expect=1;break;
  }
  if(oldpair(corner)!=expect||newpair(corner)!=expect)return 3;
  cases++;
 }
}
memset(grid,0,sizeof grid);maze_bound=1;const unsigned fractions[]={0,1,16383,16384,16385,49150,49151,49152,65534,65535};const unsigned cells[]={0,1,31,62,63,64,65535};for(unsigned mask=0;mask<8;mask++)for(unsigned xi=0;xi<7;xi++)for(unsigned yi=0;yi<7;yi++)for(unsigned f=0;f<10;f++)for(unsigned g=0;g<10;g++)for(int dx=-1;dx<=1;dx+=2)for(int dy=-1;dy<=1;dy+=2)for(int q=0;q<2;q++){int x=(int)cells[xi],y=(int)cells[yi];int xx[3]={x+dx,x,x+dx}, yy[3]={y,y+dy,y+dy};for(int k=0;k<3;k++)if((unsigned)xx[k]<64&&(unsigned)yy[k]<64)grid[yy[k]*64+xx[k]]=(mask&(1u<<k))?65535:0;struct input a={(int32_t)((cells[xi]<<16)|fractions[f]),(int32_t)((cells[yi]<<16)|fractions[g]),dx,dy,q};if(oldpair(a)!=newpair(a))return 1;cases++;}for(unsigned i=0;i<1000000;i++){unsigned cell=rng()%4096,slot=rng()%768;grid[cell]=(uint16_t)(rng()%5==0?65535:rng()%900);floors[cell]=(unsigned char)(rng()&1);slots[slot].x=cell%64;slots[slot].y=cell/64;slots[slot].mode=(int)(rng()&1);slots[slot].host_static=(int)(rng()&1);maze_bound=(rng()&31)!=0;maze_width=32+(rng()%33);maze_height=32+(rng()%33);struct input a={(int32_t)(rng()&0x7fffff),(int32_t)(rng()&0x7fffff),rng()&1?1:-1,rng()&1?1:-1,(rng()&31)==0};if(oldpair(a)!=newpair(a))return 1;cases++;}printf("PASS %llu pursuit occupancy comparisons\n",cases);if(argc>1){bench(2);bench(10);bench(40);}return 0;}
