#include "prototype_access_r878.h"
static int active;
static AvpAprilAccessR878 access;
int avp_april_access_active_r878(void){return active!=0;}
int avp_prototype_group_r883(void){return active;}
void avp_april_access_mode_r878(int enabled){if(enabled<0||enabled>3)enabled=0;if(active!=enabled){active=enabled;avp_april_access_reset_r878();}}
void avp_april_access_reset_r878(void){access=(AvpAprilAccessR878){0,0};}
AvpAprilAccessR878 avp_april_access_get_r878(void){return access;}
int avp_april_access_valid_r878(AvpAprilAccessR878 v){return v.upper<=99u&&v.lower<=99u;}
int avp_april_access_set_r878(AvpAprilAccessR878 v){if(!avp_april_access_valid_r878(v))return 0;access=v;return 1;}
static uint8_t adjusted(uint8_t value,int delta){if(delta>0 && delta>10-(int)value)return value;if(delta<-(int)value)return value;return (uint8_t)((int)value+delta);}
void avp_april_access_adjust_r878(int lower_delta,int upper_delta){if(active){access.upper=adjusted(access.upper,upper_delta);access.lower=adjusted(access.lower,lower_delta);}}
unsigned avp_april_access_need_r878(unsigned code){return code/2u+(code&1u);}
int avp_april_access_allows_r878(AvpAprilAccessR878 v,unsigned code){return avp_april_access_valid_r878(v)&&avp_april_access_need_r878(code)<=((code&1u)?v.upper:v.lower);}
unsigned avp_april_access_display_r878(void){return access.upper<access.lower?access.upper:access.lower;}

/* New campaign latch: never mix definitions in a running world. */
static int actor_requested_r884, actor_session_r884;
void avp_prototype_actor_request_r884(int choice){actor_requested_r884=choice>=0&&choice<AVP_ACTORS_CHOICES_R884?choice:0;}
int avp_prototype_actor_request_get_r884(void){return actor_requested_r884;}
void avp_prototype_actor_begin_r884(void){actor_session_r884=actor_requested_r884;}
int avp_prototype_actor_group_r884(void){if(!active||actor_session_r884==AVP_ACTORS_RETAIL_R884)return 0;return actor_session_r884==AVP_ACTORS_APRIL_R884?1:active;}
