/* April $80f524 / $80f93c / $80f6a6: frame-triggered enemy launches.
 * $80b56e uses a different normalization from the retail Vector helper.
 * Preserve the original overflow-driven register shifts for April shots. */
static void april_vector_r887(const AvpXY *from,const AvpXY *to,s32 *vx,s32 *vy)
{
    u32 x=(u32)to->x-(u32)from->x,y=(u32)to->y-(u32)from->y;
    int nx=!!(x&0x80000000u),ny=!!(y&0x80000000u);
    if(!(x|y)){*vx=0x4000;*vy=0;return;}
    if(nx)x=0u-x;
    if(ny)y=0u-y;
    while(!(x&0xc0000000u)&&!(y&0xc0000000u)){x<<=1;y<<=1;}
    u32 xx=x>>16,yy=y>>16,den=(u16)((((xx*xx+yy*yy)>>16)&0xffffu)+0x3000u);
    u16 qx=(u16)((x>>2)/den),qy=(u16)((y>>2)/den);
    *vx=nx?-(s32)qx:(s32)qx;*vy=ny?-(s32)qy:(s32)qy;
}
static s32 april_projectile_component_r887(s32 v,unsigned speed)
{
    s32 p=(s32)amp_word_signed((u16)v)*(s32)speed;
    s32 q=p>=0?p/16384:-((-p+16383)/16384);
    return q*512;
}
static void april_launch_r887(AvpAmp *a,u16 kind,unsigned speed,s16 yoff,unsigned count,unsigned delay)
{
    if(host_attacks_disabled)return;
    AvpXY from={a->xpos,a->ypos},to={(s32)x_pos,(s32)y_pos};s32 vx,vy;
    april_vector_r887(&from,&to,&vx,&vy);
    vx=april_projectile_component_r887(vx,speed);vy=april_projectile_component_r887(vy,speed);
    for(unsigned i=0;i<count&&free_count;i++){
        AvpAmp *p=amp_req();
        /* Original $80e5d0 clobbers D0/D1 with zero-based slot and
         * slot*48 on each subsequent flame allocation. */
        if(kind==AC_FIRE&&i){vx=(s32)(amp_number(p)-1u);vy=vx*48;}
        p->xpos=(s32)(((u32)a->xpos+(u32)vx)&0x00ffffffu);
        p->ypos=(s32)(((u32)a->ypos+(u32)vy)&0x00ffffffu);
        p->creature=kind;p->animseq=AS_STAND;p->animframe=0;p->yoffset=yoff;
        p->xvel=(s16)amp_number(a);p->yvel=(s16)avp_reset_counter;
        p->mode=kind==AC_SMART?pre_discmove:pre_flame_on;
        p->timer=(s32)(delay+i);p->xvector=vx;p->yvector=vy;p->flags=0;p->host_static=0;
        discflag=1;
    }
}
