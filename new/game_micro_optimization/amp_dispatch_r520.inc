/* Empty slots have no mode; test that first so no second field load is
 * needed on an empty slot. No changes to original CURAMPNO writes, slot
 * order, freeze/energy semantics or callback-visible state. */
for(unsigned i=0;i<host_amp_capacity;i++){
    AvpAmp *a=&amp_data[i];cur_amp_no=(u16)(i+1u);
#if defined(__clang__) || defined(AVP_R520_TEST_MODE_FIRST)
    if(!a->mode || a->host_static)continue;
#else
    if(a->host_static || !a->mode)continue;
#endif
    if(host_enemies_frozen && hostile_amp_type(a))continue;
    const int april=avp_prototype_actor_group_r884()==1 && a->creature<=AC_ACRAWL && !(a->flags&(1u<<AMP_PLAYER));
    if(!april && entime!=0)a->oldenergy=a->energy;
    AvpAmpModeFn fn=a->mode;fn(a);
    if(april)a->oldenergy=a->energy;
}
