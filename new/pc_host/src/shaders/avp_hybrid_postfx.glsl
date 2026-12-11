/* R779: GPU output-pixel effects, exactly in Software order:
 * reticle (foreground pass), vignette, scanlines. No CPU image effect pass. */
bool avp_reticle(uint x,uint y,out uint rgb)
{
    int u=int(avp_params.crosshair_unit);
    if(u==0)return false;
    int ax=abs(int(x)-avp_params.crosshair_x),ay=abs(int(y)-avp_params.crosshair_y);
    bool stem=(ax<=u&&ay>=2*u&&ay<=5*u)||(ay<=u&&ax>=2*u&&ax<=5*u);
    bool dot=ax<=u/2&&ay<=u/2;
    rgb=(ax==u||ay==u)?0x101010u:0xf0f0f0u;
    return stem||dot;
}
uint avp_vignette_rgb(uint rgb,uint x,uint y)
{
    uint strength=avp_params.vignette_strength;
    if(strength==0u)return rgb;
    uint w=avp_params.region_width,h=avp_params.region_height;
    uint dx=uint(abs(2*int(x)+1-int(w)))*1024u/w;
    uint dy=uint(abs(2*int(y)+1-int(h)))*1024u/h;
    uint r=dx*dx+dy*dy;
    uint t=r>=2100000u?255u:r<=400000u?0u:(r-400000u)*255u/1700000u;
    uint weight=(t*t*(765u-2u*t)+32512u)/65025u;
    uint brightness=256u-(weight*strength+50u)/100u;
    return (((rgb&0x00ff00ffu)*brightness>>8u)&0x00ff00ffu)|
           (((rgb&0x0000ff00u)*brightness>>8u)&0x0000ff00u);
}
uint avp_postfx_rgb(uint rgb,uint x,uint y)
{
    return avp_scan_rgb(avp_vignette_rgb(rgb,x,y),x,y);
}
