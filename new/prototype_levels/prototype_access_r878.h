#ifndef AVP_PROTOTYPE_ACCESS_R878_H
#define AVP_PROTOTYPE_ACCESS_R878_H
#include <stdint.h>
/* April 1994 ROM $80b42e/$80b4c4/$80afec. Two independent 0..10
 * credentials: even code -> lower; odd code -> upper. Host-only state,
 * captured alongside each existing native actor and world snapshot. */
typedef struct AvpAprilAccessR878 {uint8_t lower,upper;} AvpAprilAccessR878;
int avp_april_access_active_r878(void);
/* Exact collection: 0 retail, 1 April, 2 August, 3 October. */
int avp_prototype_group_r883(void);
enum AvpPrototypeActorChoiceR884 { AVP_ACTORS_MATCH_R884=0, AVP_ACTORS_RETAIL_R884=1, AVP_ACTORS_APRIL_R884=2, AVP_ACTORS_CHOICES_R884=3 };
void avp_prototype_actor_request_r884(int choice);
int avp_prototype_actor_request_get_r884(void);
void avp_prototype_actor_begin_r884(void);
int avp_prototype_actor_group_r884(void);
void avp_april_access_mode_r878(int enabled);
void avp_april_access_reset_r878(void);
AvpAprilAccessR878 avp_april_access_get_r878(void);
int avp_april_access_valid_r878(AvpAprilAccessR878 value);
int avp_april_access_set_r878(AvpAprilAccessR878 value);
void avp_april_access_adjust_r878(int lower_delta,int upper_delta);
unsigned avp_april_access_need_r878(unsigned code);
int avp_april_access_allows_r878(AvpAprilAccessR878 value,unsigned code);
unsigned avp_april_access_display_r878(void);
/* Route planner uses an explicit tagged credential, not process-global access. */
static inline unsigned avp_april_access_route_r878(AvpAprilAccessR878 v){return 0x10000u|((unsigned)v.upper<<8)|v.lower;}
static inline int avp_april_route_allows_r878(unsigned value,unsigned code){
    if(!(value&0x10000u))return code<=value;
    return avp_april_access_allows_r878((AvpAprilAccessR878){(uint8_t)value,(uint8_t)(value>>8)},code);
}
#endif
