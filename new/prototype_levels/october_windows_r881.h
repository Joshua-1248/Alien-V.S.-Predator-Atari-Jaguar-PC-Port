#ifndef AVP_OCTOBER_WINDOWS_R881_H
#define AVP_OCTOBER_WINDOWS_R881_H
/* October 13 1993 ROM 0x38e4..0x3924: a single scene-wide opening
 * flag toggles on the controller B edge. The opening value moves by four
 * per update and saturates at 0/52. Publish to the existing canonical
 * shared maze door bytes, not a second renderer or simulation. */
#define AVP_OCTOBER_WINDOW_MAX_R881 52u
static inline unsigned avp_october_window_step_r881(unsigned value,int opening){
    if(opening)return value>=48u?52u:value+4u;
    return value<=4u?0u:value-4u;
}
static inline unsigned avp_october_windows_publish_r881(unsigned char *maze,unsigned w,unsigned h,unsigned value){
    if(!maze||w!=8u||h!=8u||value>52u)return 0;
    unsigned changed=0;
    for(unsigned c=0;c<w*h;c++)for(unsigned f=0;f<2;f++){
        unsigned char *cell=maze+c*8u;
        if((cell[f]&127u)!=32u)continue;
        changed+=cell[6u+f]!=value;cell[6u+f]=(unsigned char)value;
    }
    return changed;
}
#endif
