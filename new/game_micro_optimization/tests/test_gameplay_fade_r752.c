#define _POSIX_C_SOURCE 200809L
#undef NDEBUG
#include "../gameplay_fade_r750.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static u32 rng=0x5abc1379;
static u32 rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static u8 q[131072];
static void old(const u32 *s,u32 *d,size_t n,u16 mod,const u8 *table,size_t len,int black){
    if(black){memset(d,0,n*4);return;}
    if(!mod||!table||len<131072u){memcpy(d,s,n*4);return;}
    if(n<1024u){for(size_t i=0;i<n;i++)d[i]=avp_jaguar_rmw_xrgb8888(s[i],mod,table,len);return;}
    AvpR577Clut map;avp_r577_clut_init(&map,mod);
    u32 *lut=avp_gameplay_fade_lut_r751(n,&map);
    if(lut){for(size_t i=0;i<n;i++)d[i]=lut[avp_micro_damage_base(s[i],table)];free(lut);}
    else avp_gameplay_fade_span_r750(s,d,n,table,&map);
}
static unsigned cases;static unsigned long long words;
static void check(const u32 *s,u32 *a,u32 *b,size_t n,u16 mod,const u8 *table,size_t len,int black){
    a[0]=b[0]=0xdeadbeef;a[n+1]=b[n+1]=0x17badc00;
    old(s,a+1,n,mod,table,len,black);
    avp_gameplay_fade_serial_r750(s,b+1,n,mod,table,len,black);
    assert(!memcmp(a,b,(n+2)*4));
    if(mod&&table&&len>=131072u&&!black){AvpR577Clut map;avp_r577_clut_init(&map,mod);size_t split=n/3;
        avp_gameplay_fade_span_r750(s,b+1,split,table,&map);
        avp_gameplay_fade_span_r750(s+split,b+1+split,n-split,table,&map);
        assert(!memcmp(a,b,(n+2)*4));}
    cases++;words+=n+2;
}
static double ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.+t.tv_nsec/1e6;}
__attribute__((noinline)) static void run(int fast,const u32 *s,u32 *d,size_t n,u16 mod,int black){if(fast)avp_gameplay_fade_serial_r750(s,d,n,mod,q,sizeof q,black);else old(s,d,n,mod,q,sizeof q,black);}
int main(int argc,char **argv){(void)argv;for(size_t i=0;i<sizeof q;i++)q[i]=(u8)rnd();
    const size_t max=2560u*1440u;u32 *s=malloc((max+2)*4),*a=malloc((max+2)*4),*b=malloc((max+2)*4),*saved=malloc((max+2)*4);assert(s&&a&&b&&saved);
    for(size_t i=0;i<max+2;i++)s[i]=i%17?rnd():0;
    memcpy(saved,s,(max+2)*4);
    if(argc>1){const size_t sizes[]={320u*228u,960u*720u,1920u*1080u,max};
        for(unsigned k=0;k<4;k++)for(unsigned kind=0;kind<3;kind++){
            size_t n=sizes[k];u16 mod=kind==0?0x00f0:0;int black=kind==2;unsigned reps=k==0?10:3;double t[2][5];
            for(unsigned r=0;r<5;r++)for(unsigned j=0;j<2;j++){unsigned fast=(r+j)&1;double begin=ms();for(unsigned i=0;i<reps;i++)run(fast,s+1,fast?b:a,n,mod,black);t[fast][r]=(ms()-begin)/reps;}
            assert(!memcmp(a,b,n*4));for(unsigned f=0;f<2;f++)for(unsigned i=0;i<5;i++)for(unsigned j=i+1;j<5;j++)if(t[f][i]>t[f][j]){double v=t[f][i];t[f][i]=t[f][j];t[f][j]=v;}
            printf("%zu %s old=%.4f new=%.4f ms\n",n,kind==0?"modifier":kind==1?"copy":"black",t[0][2],t[1][2]);}
    }else{
        s[1]=0;s[2]=0xff000000;s[3]=0xdeadadad;s[4]=0x1234ff34;s[5]=0x123434ff;saved[1]=s[1];saved[2]=s[2];saved[3]=s[3];saved[4]=s[4];saved[5]=s[5];
        for(unsigned mod=0;mod<65536;mod++)check(s+1,a,b,17,(u16)mod,q,sizeof q,0);
        for(unsigned i=0;i<2200;i++){size_t n=rnd()%4097;u16 mod=(u16)rnd();const u8 *table=i%11==0?NULL:q;size_t len=i%13==0?131071:sizeof q;check(s+1,a,b,n,mod,table,len,i%7==0);}
        const size_t sizes[]={0,1,1023,1024,1025,262143,262144,262145,320u*228u,960u*720u,1920u*1080u,max};
        for(unsigned k=0;k<sizeof sizes/sizeof *sizes;k++)for(unsigned i=0;i<6;i++)check(s+1,a,b,sizes[k],i==0?0:(u16)(0x8880u+i),i==3?NULL:q,i==4?131071:sizeof q,i==5);
        /* Exhaust every 24-bit RGB value (including ties/black), with odd alpha. */
        {assert(!memcmp(s,saved,(max+2)*4));const size_t block=65536; AvpR577Clut map;avp_r577_clut_init(&map,0x98a0);u32 *lut=avp_gameplay_fade_lut_r751(262144,&map);assert(lut);
         u32 *identity=malloc(65536u*4);assert(identity);for(unsigned j=0;j<65536u;j++)identity[j]=j;
         for(unsigned page=0;page<256;page++){
            for(size_t i=0;i<block;i++)s[i]=0xa5000000u|((u32)page<<16)|(u32)i;
            avp_gameplay_fade_span_r751(s,b+1,block,q,&map,lut);
            avp_gameplay_fade_span_r751(s,a+1,block,q,&map,identity);
            for(size_t i=0;i<block;i++){assert(s[i]==(0xa5000000u|((u32)page<<16)|(u32)i));assert(a[i+1]==avp_jaguar_rgb_to_cry_qconv((u8)page,(u8)(i>>8),(u8)i,q,sizeof q));assert(b[i+1]==avp_jaguar_rmw_xrgb8888(s[i],0x98a0,q,sizeof q));}
         }free(identity);free(lut);memcpy(s,saved,(max+2)*4);puts("PASS exhaustive 16,777,216 RGB colors");}
        for(unsigned k=0;k<64;k++){
            u16 m=(u16)rnd();AvpR577Clut map;avp_r577_clut_init(&map,m);
            u32 *lut=avp_gameplay_fade_lut_r751(262144,&map);assert(lut);
            for(unsigned i=0;i<65536;i++){u8 r,g,b;avp_jaguar_cry16_to_rgb(avp_jaguar_rmw_blend_cry((u16)i,m),&r,&g,&b);assert(lut[i]==((u32)r<<16| (u32)g<<8|b));}
            free(lut);
        }
        assert(!avp_gameplay_fade_lut_r751(262143,NULL));
        assert(!memcmp(s,saved,(max+2)*4));printf("PASS %u differential cases, %llu output/guard words; immutable source\n",cases,words);
    }free(s);free(a);free(b);free(saved);return 0;
}
