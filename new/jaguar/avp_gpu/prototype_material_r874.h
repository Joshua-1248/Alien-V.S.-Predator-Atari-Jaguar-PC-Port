#ifndef AVP_PROTOTYPE_MATERIAL_R874_H
#define AVP_PROTOTYPE_MATERIAL_R874_H
#include "jaguar/avp_gpu/state.h"
/* A renderer-local namespace: no global override, no retail level alias.
 * Raw map bytes are retained; the recovered material mapping is borrowed
 * for the lifetime of the native gameplay session. */
static inline int avp_material_lookup_r874(const AvpAvpGpuState *s,u8 code,unsigned flat,unsigned l,unsigned *file){
    if(l<1u||l>12u)return 0;
    unsigned n=s->host_prototype_material_r874[(l-1u)*512u+(unsigned)code+256u*flat];
    if(n>=63u)return 0;
    if(file)*file=n;
    return 1;
}
static inline int avp_material_wall_texture_file_r874(const AvpAvpGpuState *s,unsigned l,u8 code,unsigned *file){
    return s&&s->host_prototype_material_r874?avp_material_lookup_r874(s,code,0,l,file):avp_gpu_wall_texture_file(l,code,file);
}
static inline int avp_material_flat_texture_file_r874(const AvpAvpGpuState *s,unsigned l,u8 code,unsigned *file){
    return s&&s->host_prototype_material_r874?avp_material_lookup_r874(s,code,1,l,file):avp_gpu_flat_texture_file(l,code,file);
}
static inline int avp_material_wall_notice_index_r874(const AvpAvpGpuState *s,unsigned l,u8 code,unsigned *file){
    return s&&s->host_prototype_material_r874?0:avp_gpu_wall_notice_index(l,code,file);
}
/* April ROM 0x1028: texture IDs paired with native NONE resources 64..76.
 * Alias those thirteen records into the shared renderer's pair slots 74..86. */
static inline int avp_april_window_slot_r889(unsigned id,unsigned *file){
    static const unsigned ids[13]={58,50,51,38,10,11,29,0,30,20,37,18,1};
    for(unsigned i=0;i<13u;i++)if(ids[i]==id){if(file)*file=74u+i;return 1;}
    return 0;
}
static inline int avp_material_wall_window_pair_file_r874(const AvpAvpGpuState *s,unsigned l,u8 code,unsigned *file){
    if(s&&s->host_prototype_material_r874){
        unsigned id,type=(code>>3)&15u;
        return s->host_prototype_group_r889==1u&&(type==3u||type==4u||type==6u||(type>=9u&&type<=11u)||type>=13u)&&avp_material_lookup_r874(s,code,0,l,&id)&&avp_april_window_slot_r889(id,file);
    }
    return avp_gpu_wall_window_pair_file(l,code,file);
}
static inline unsigned avp_material_flat_texture_rotation_r874(const AvpAvpGpuState *s,unsigned l,u8 code){
    return s&&s->host_prototype_material_r874?0u:avp_gpu_flat_texture_rotation(l,code);
}
/* Select geometry from the same art bank as the active texture. A missing
 * HD image or mask never overrides original early-prototype geometry.
 * April and retail use their native signed-pair tables when this returns NULL. */
static inline const AvpHiresApertureR869 *avp_material_aperture_r890(const AvpAvpGpuState *s,unsigned id){
    if(!s||id>=74u)return NULL;
    if(s->host_world_tex_enabled&&*s->host_world_tex_enabled&&s->host_world_tex&&
       s->host_world_tex[id].rgb&&s->host_world_tex[id].width>0&&s->host_world_tex[id].height>0&&
       s->host_world_apertures_r869&&s->host_world_apertures_r869[id].width&&s->host_world_apertures_r869[id].edges)
        return &s->host_world_apertures_r869[id];
    if(s->host_prototype_material_r874&&(s->host_prototype_group_r889==2u||s->host_prototype_group_r889==3u)&&
       s->panel_tex[id].rgb&&s->host_native_apertures_r890&&s->host_native_apertures_r890[id].width&&s->host_native_apertures_r890[id].edges)
        return &s->host_native_apertures_r890[id];
    return NULL;
}
#endif
