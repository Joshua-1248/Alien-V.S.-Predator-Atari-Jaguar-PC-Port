#include "jaguar/avp_gpu/thermal_vision.h"
#include "player.h"
#include "jaguar/avp_gpu/host_distance.h"
#include <float.h>
#include <math.h>
#include <string.h>
#include "vision_palettes_r612.h"

/* R612: immutable exact palettes for the existing optimized paths only. */
static const u32 *background_palette_r612(unsigned style)
{
    return style==AVP_VISION_ENHANCED_THERMAL?avp_bg_thermal_r612:avp_bg_em_r612;
}
static const u32 *actor_palette_r612(unsigned style)
{
    return style==AVP_VISION_ENHANCED_THERMAL?avp_actor_thermal_r612:
           style==AVP_VISION_ENHANCED_INFRARED?avp_actor_ir_r612:avp_actor_em_r612;
}
#if defined(__SSE2__)
#include <emmintrin.h>
#endif

int avp_thermal_is_mode(int enabled,int species,unsigned cloak_state,
                        u16 vmode,u16 xfade)
{
    /* RE39 R162: the ORIGINAL retail table words are correct, but R161
     * misnamed their on-screen output. The user's three same-scene screenshots
     * show blue Thermal at {RGB16, X_FADE=0x26f8}; applying the Jaguar
     * X_FADE modifier to the third (unmodified) screenshot reproduces the
     * blue frame's pixel-word distribution. No original filter is changed. */
    return enabled && species==PT_PREDATOR && cloak_state==2u &&
           vmode==0x06c7u && xfade==0x26f8u;
}
int avp_electromagnetic_is_mode(int enabled,int species,unsigned cloak_state,
                         u16 vmode,u16 xfade)
{
    /* RE39 R162: the pink/yellow Electromagnetic screenshot is the RGB16
     * {0x06c7,0x9558} output. R161's {RGB24,0x8880} predicate selected the
     * GREEN Night Vision screenshot instead. Both now share the original
     * 320-word RGB16 compositor, with separate palettes and enable flags. */
    return enabled && species==PT_PREDATOR && cloak_state==2u &&
           vmode==0x06c7u && xfade==0x9558u;
}
int avp_infrared_is_mode(int enabled,int species,unsigned cloak_state,
                        u16 vmode,u16 xfade)
{
    /* R164: retail RDB.DTA final entry; screenshot-identified pink/yellow
     * Infrared, NOT RGB24 Night Vision or blue Thermal. */
    return enabled && species==PT_PREDATOR && cloak_state==2u &&
           vmode==0x06c7u && xfade==0x8880u;
}
int avp_predator_vision_style_ex(int thermal_enabled,int electromagnetic_enabled,
                                int infrared_enabled,int species,unsigned cloak_state,
                                u16 vmode,u16 xfade)
{
    if(avp_thermal_is_mode(thermal_enabled,species,cloak_state,vmode,xfade))
        return AVP_VISION_ENHANCED_THERMAL;
    if(avp_electromagnetic_is_mode(electromagnetic_enabled,species,cloak_state,vmode,xfade))
        return AVP_VISION_ENHANCED_ELECTROMAGNETIC;
    if(avp_infrared_is_mode(infrared_enabled,species,cloak_state,vmode,xfade))
        return AVP_VISION_ENHANCED_INFRARED;
    return AVP_VISION_ORIGINAL;
}
int avp_predator_vision_style(int thermal_enabled,int electromagnetic_enabled,
                             int species,unsigned cloak_state,u16 vmode,u16 xfade)
{
    return avp_predator_vision_style_ex(thermal_enabled,electromagnetic_enabled,0,
                                       species,cloak_state,vmode,xfade);
}

/* RE39 R170: scenery-only Predator enhancement. Thermal backgrounds now
 * retain their original Jaguar filtering even when this toggle is enabled;
 * only Electromagnetic and Infrared backgrounds are enhanced. Living-actor
 * heat LUTs and the three independent actor toggles remain unaffected. */
int avp_predator_background_style(int enabled,int species,unsigned cloak_state,
                                   u16 vmode,u16 xfade)
{
    if(!enabled)return AVP_VISION_ORIGINAL;
    return avp_predator_vision_style_ex(0,1,1,species,cloak_state,
                                        vmode,xfade);
}
static unsigned avp_pred_bg_clamp(int v)
{
    return v<=0?0u:v>=255?255u:(unsigned)v;
}
u32 avp_predator_background_color(unsigned style,u32 original,
                                   unsigned native_x,unsigned native_y)
{
    const unsigned r=(original>>16)&255u,g=(original>>8)&255u,b=original&255u;
    const unsigned luma=(54u*r+183u*g+19u*b+128u)/256u;
    unsigned level,red,green,blue;
    switch(style){
    case AVP_VISION_ENHANCED_THERMAL:
        /* R169: subtle blue-only brightness lift, +12 on the 8-bit blue
         * channel over R168. Preserve red/green and luma-driven texture
         * contrast, without introducing new noise or affecting actors. */
        level=avp_pred_bg_clamp(20+(int)(luma*108u/100u));
        red=3u+(level*7u)/100u;
        green=18u+(level*30u)/100u;
        blue=70u+(level*68u)/100u;
        break;
    case AVP_VISION_ENHANCED_ELECTROMAGNETIC:
        {
            /* RE39 R170: scenery-only blue-black / violet / magenta contrast,
             * calibrated against the user's supplied reference photograph.
             * Original texture luminance determines the color; unlike R166/167
             * there is NO position-dependent noise or splotch pattern. Dark
             * surfaces remain blue-black while edges and lit texture details
             * can reach luminous violet/fuchsia. Do not affect actor spectra. */
            static const struct {unsigned i,r,g,b;} stops[]={
                {0u,2u,0u,6u}, {30u,4u,0u,29u},
                {65u,10u,0u,71u}, {100u,26u,0u,127u},
                {135u,55u,0u,183u}, {170u,103u,0u,220u},
                {205u,163u,8u,247u}, {234u,209u,26u,251u},
                {255u,243u,57u,255u}
            };
            unsigned k;
            /* Bias the low end toward black while opening up mid/high
             * contrast, rather than washing every surface bright purple. */
            level=luma<=35u?0u:avp_pred_bg_clamp((int)((luma-35u)*255u/180u));
            for(k=1u;k<sizeof(stops)/sizeof(stops[0]);k++)
                if(level<=stops[k].i)break;
            if(k>=sizeof(stops)/sizeof(stops[0]))k=(unsigned)(sizeof(stops)/sizeof(stops[0])-1u);
            {
                const unsigned span=stops[k].i-stops[k-1u].i;
                const unsigned offset=level-stops[k-1u].i;
                red=(stops[k-1u].r*(span-offset)+stops[k].r*offset+span/2u)/span;
                green=(stops[k-1u].g*(span-offset)+stops[k].g*offset+span/2u)/span;
                blue=(stops[k-1u].b*(span-offset)+stops[k].b*offset+span/2u)/span;
            }
            (void)native_x;(void)native_y;
            break;
        }
    case AVP_VISION_ENHANCED_INFRARED:
        {
            /* R174: keep Infrared scenery cooler/purpler through the lower and
             * middle range, so the scene reads with "purple farther, red/pink
             * nearer" emphasis. Because there is no true depth pass for static
             * scenery here, use the framebuffer's own brightness as the cue:
             * ordinary/darker walls and floors remain violet, while brighter
             * surfaces climb into pink/red-magenta later in the curve. No
             * positional patterning or actor-spectrum changes. */
            static const struct {unsigned i,r,g,b;} stops[]={
                {0u,6u,1u,34u}, {40u,20u,2u,70u},
                {80u,60u,5u,128u}, {115u,110u,8u,162u},
                {145u,165u,14u,176u}, {170u,214u,26u,164u},
                {195u,240u,48u,150u}, {225u,252u,82u,145u},
                {255u,255u,120u,150u}
            };
            unsigned k;
            level=luma;
            for(k=1u;k<sizeof(stops)/sizeof(stops[0]);k++)
                if(level<=stops[k].i)break;
            if(k>=sizeof(stops)/sizeof(stops[0]))k=(unsigned)(sizeof(stops)/sizeof(stops[0])-1u);
            {
                const unsigned span=stops[k].i-stops[k-1u].i;
                const unsigned offset=level-stops[k-1u].i;
                red=(stops[k-1u].r*(span-offset)+stops[k].r*offset+span/2u)/span;
                green=(stops[k-1u].g*(span-offset)+stops[k].g*offset+span/2u)/span;
                blue=(stops[k-1u].b*(span-offset)+stops[k].b*offset+span/2u)/span;
            }
            (void)native_x;(void)native_y;
            break;
        }
    default:return original;
    }
    return (avp_pred_bg_clamp((int)red)<<16)|
           (avp_pred_bg_clamp((int)green)<<8)|avp_pred_bg_clamp((int)blue);
}
void avp_predator_background_composite_rgb16(u32 *scene,const u32 *mask,
                                   unsigned width,unsigned height,unsigned style)
{
    if(!scene||!mask||!width||!height||
       style<AVP_VISION_ENHANCED_THERMAL||style>AVP_VISION_ENHANCED_INFRARED)return;
    /* Match the Jaguar RGB16 output: a sampled line-buffer word occupies a
     * contiguous output span. Masking the SOURCE sample avoids coloring HUD,
     * weapons, pickups, projectiles, or actor sprites at any host resolution.
     * Inverse bounds and source columns are independent of Y: compute once. */
    unsigned bounds[321],samples[320];
    for(unsigned i=0;i<=320u;i++)
        bounds[i]=(unsigned)(((uint64_t)i*width+319u)/320u);
    for(unsigned i=0;i<320u;i++){
        unsigned sx=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
        samples[i]=sx<width?sx:width-1u;
    }
    for(unsigned y=0;y<height;y++){
        u32 *row=scene+(size_t)y*width;
        const u32 *protect=mask+(size_t)y*width;
        const unsigned native_y=(unsigned)(((uint64_t)y*228u)/height);
        for(unsigned i=0;i<320u;i++){
            const unsigned x0=bounds[i],x1=bounds[i+1u];
            if(x0==x1||protect[samples[i]])continue;
            const u32 ink=avp_predator_background_color(style,row[x0],i,native_y);
            for(unsigned x=x0;x<x1;x++)row[x]=ink;
        }
    }
}
/* R587: exact luma palette for sampled depth-independent scenery.
 * The foreground mask sample and x0 color sample are intentionally distinct. */
void avp_predator_background_sampled_luma_r587(u32 *scene,const u32 *mask,
                                   unsigned width,unsigned height,unsigned style)
{
    if(!scene||!mask||!width||!height)return;
    if(width<320u||height<64u||
       (style!=AVP_VISION_ENHANCED_THERMAL&&style!=AVP_VISION_ENHANCED_ELECTROMAGNETIC)){
        avp_predator_background_composite_rgb16(scene,mask,width,height,style);return;
    }
    unsigned bounds[321],samples[320];
    for(unsigned i=0;i<=320u;i++)bounds[i]=(unsigned)(((uint64_t)i*width+319u)/320u);
    for(unsigned i=0;i<320u;i++)samples[i]=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
    const u32 *lut=background_palette_r612(style);
    for(unsigned y=0;y<height;y++){
        u32 *row=scene+(size_t)y*width;
        const u32 *protect=mask+(size_t)y*width;
        for(unsigned i=0;i<320u;i++){
            if(protect[samples[i]])continue;
            const unsigned x0=bounds[i],x1=bounds[i+1u];
            const u32 c=row[x0];
            const unsigned luma=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
            const u32 ink=lut[luma];
            for(unsigned x=x0;x<x1;x++)row[x]=ink;
        }
    }
}
/* RE39 R175: Infrared background is a genuine distance-based presentation
 * enhancement. The previous R172-R174 color curves used source luminance as
 * a stand-in for proximity, so BRIGHT distant walls became pink and DARK near
 * walls stayed violet. The renderer already knows each wall's perpendicular
 * distance and each floor/ceiling row's projected distance: use those instead.
 * No new static noise, tiling, simulation, or actor changes are introduced. */
u32 avp_predator_infrared_background_depth_color(u32 original,double distance)
{
    const unsigned r=(original>>16)&255u,g=(original>>8)&255u,b=original&255u;
    const unsigned luma=(54u*r+183u*g+19u*b+128u)/256u;
    /* RE39 R176: calibrate scenery to the LEFT HALF of the new thermal photo.
     * Its cold ground is dark blue-violet, not the bright pink that R175
     * covered most near-floor rows with. Nearby walls can still become warm
     * magenta; distant walls are decidedly cooler. Preserve texture contrast
     * WITHIN each distance band; do not use luma as a stand-in for depth. */
    const unsigned near_r=122u+(luma*116u)/255u;
    const unsigned near_g=11u+(luma*44u)/255u;
    const unsigned near_b=97u+(luma*59u)/255u;
    const unsigned far_r=6u+(luma*46u)/255u;
    const unsigned far_g=7u+(luma*12u)/255u;
    const unsigned far_b=56u+(luma*99u)/255u;
    double t;
    unsigned weight;
    if(!isfinite(distance) || distance<0.0)distance=128.0;
    /* <=1 cell: magenta/pink; from 1 to 5 cells, fade to blue-violet.
     * R175's 2..8-cell warm range reached too far into the scene. */
    t=(distance-1.0)/4.0;
    if(t<0.0)t=0.0;
    if(t>1.0)t=1.0;
    t=t*t*(3.0-2.0*t); /* smoothstep; no sudden color boundary */
    weight=(unsigned)(t*256.0+0.5);
    if(weight>256u)weight=256u;
    return (((near_r*(256u-weight)+far_r*weight+128u)/256u)<<16)|
           (((near_g*(256u-weight)+far_g*weight+128u)/256u)<<8)|
            ((near_b*(256u-weight)+far_b*weight+128u)/256u);
}
void avp_predator_infrared_background_composite_depth_rgb16(
    u32 *scene,const u32 *mask,const float *wall_depth,
    unsigned width,unsigned height,int draw_distance_mode)
{
    unsigned bounds[321],samples[320];
    if(!scene||!mask||!width||!height)return;
    if((size_t)width>SIZE_MAX/(size_t)height)return;
    /* Preserve Jaguar 320-word RGB16 resampling and the established
     * sprite/HUD/weapon/pickup mask, exactly as in the older compositor. */
    for(unsigned i=0;i<=320u;i++)
        bounds[i]=(unsigned)(((uint64_t)i*width+319u)/320u);
    for(unsigned i=0;i<320u;i++){
        const unsigned sx=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
        samples[i]=sx<width?sx:width-1u;
    }
    for(unsigned y=0;y<height;y++){
        u32 *row=scene+(size_t)y*width;
        const u32 *protect=mask+(size_t)y*width;
        const float *walls=wall_depth?wall_depth+(size_t)y*width:NULL;
        double flat_dist;
        const double retail_row=((double)y+0.5)*228.0/(double)height;
        if(!avp_host_flat_row_depth(retail_row,draw_distance_mode,&flat_dist))
            flat_dist=avp_host_ray_limit(draw_distance_mode);
        /* The reference's ground and ambient surfaces remain cool even at
         * close range: a nearby FLOOR is not a nearby warm body. Retain the
         * projected geometric distance, with a presentation-only 4-cell
         * ambient offset on flats. WALL depths below override this offset. */
        flat_dist+=4.0;
        for(unsigned i=0;i<320u;i++){
            const unsigned x0=bounds[i],x1=bounds[i+1u];
            const unsigned sx=samples[i];
            double d=flat_dist;
            if(x0==x1||protect[sx])continue;
            /* FLT_MAX denotes a pixel not covered by a wall, in which case
             * projected ceiling/floor distance is authoritative. */
            if(walls && walls[sx]>0.0f && walls[sx]<FLT_MAX*0.5f)
                d=(double)walls[sx];
            const u32 ink=avp_predator_infrared_background_depth_color(row[x0],d);
            for(unsigned x=x0;x<x1;x++)row[x]=ink;
        }
    }
}

void avp_predator_background_mark_scaled_overlay(u32 *mask,unsigned stride,
                                   unsigned width,unsigned height,
                                   const u32 *before,const u32 *after)
{
    if(!mask||!before||!after||!stride||!width||!height)return;
    /* The native 320x228 HUD compositor expands each altered texel over
     * inverse nearest-neighbor bounds, exactly like overlay_scale_composite. */
    for(unsigned ny=0;ny<228u;ny++){
        const unsigned y0=(unsigned)(((uint64_t)ny*height+227u)/228u);
        const unsigned y1=(unsigned)(((uint64_t)(ny+1u)*height+227u)/228u);
        if(y0==y1)continue;
        for(unsigned nx=0;nx<320u;nx++){
            if(before[(size_t)ny*320u+nx]==after[(size_t)ny*320u+nx])continue;
            const unsigned x0=(unsigned)(((uint64_t)nx*width+319u)/320u);
            const unsigned x1=(unsigned)(((uint64_t)(nx+1u)*width+319u)/320u);
            for(unsigned y=y0;y<y1;y++)
                for(unsigned x=x0;x<x1;x++)mask[(size_t)y*stride+x]=1u;
        }
    }
}

int avp_thermal_is_living(const AvpAmp *a)
{
    if(!a || a->animseq==AS_HIDDEN || a->animseq==AS_DEATH ||
       (a->flags&(1u<<AMP_DEAD)))return 0;
    switch(a->creature){
    case AC_HUMAN:case AC_PREDATOR:case AC_ALIEN:case AC_ACRAWL:
    case AC_AQUEEN:case AC_FACEHUG:case AC_EGG:case AC_COCOON:
        return 1;
    default:return 0;
    }
}
unsigned avp_thermal_intensity(const AvpAmp *a,double distance,u32 source_rgb)
{
    double temp,transmittance,texture,reading;
    unsigned r=(source_rgb>>16)&255u,g=(source_rgb>>8)&255u,b=source_rgb&255u;
    if(!avp_thermal_is_living(a) || !isfinite(distance))return 0u;
    /* Fictional species do not have measured emissivity or body temperature.
     * These are a deliberately gameplay-friendly heat palette and range
     * attenuation, NOT a radiometric sensor or a true temperature readout.
     * Body-shaped shading comes from original AAF sprite texel brightness.
     * Distance reduces contrast via atmospheric attenuation; it is NOT a
     * distance-squared brightness law for thermal radiance. */
    switch(a->creature){
    case AC_HUMAN:temp=244.0;break;
    case AC_PREDATOR:temp=234.0;break;
    case AC_AQUEEN:temp=210.0;break;
    case AC_ALIEN:case AC_ACRAWL:temp=196.0;break;
    case AC_FACEHUG:temp=202.0;break;
    case AC_EGG:temp=135.0;break;
    case AC_COCOON:temp=145.0;break;
    default:return 0u;
    }
    if(distance<1.0)distance=1.0;
    /* Short in-game hallways barely attenuate; long Sub-Level corridors and
     * optional extended draw distances gradually cool the apparent signal. */
    transmittance=exp(-0.075*(distance-1.0));
    texture=0.80+0.20*((0.299*r+0.587*g+0.114*b)/255.0);
    reading=18.0+(temp*texture-18.0)*transmittance;
    if(reading>254.0)reading=254.0;
    if(reading<1.0)reading=1.0;
    return (unsigned)(reading+0.5);
}

/* R163: distance affects apparent heat contrast, not the object's physical
 * temperature. R162 rendered nearby bright texels yellow and mid-distance
 * texels RED because red sat in the MIDDLE of the palette. Consequently
 * retreating targets appeared to heat up. For the cinematic presentation,
 * preserve source-texel detail and fade the apparent signal towards the
 * blue/cyan end as the target recedes. Only the blue Thermal enhancement
 * calls this function; Electromagnetic retains its exact R162 behavior. */
unsigned avp_thermal_heat_intensity(const AvpAmp *a,double distance,u32 source_rgb)
{
    double apparent,luma,texture,transmittance,signal;
    const unsigned r=(source_rgb>>16)&255u;
    const unsigned g=(source_rgb>>8)&255u;
    const unsigned b=source_rgb&255u;
    if(!avp_thermal_is_living(a) || !isfinite(distance))return 0u;
    /* Fictional species' temperatures are artistic values, not real
     * temperature readings. Tint depends on the original AAF sprite texel:
     * light areas have more apparent heat, shaded parts can remain cool. */
    switch(a->creature){
    case AC_HUMAN:apparent=247.0;break;
    case AC_PREDATOR:apparent=235.0;break;
    case AC_AQUEEN:apparent=227.0;break;
    case AC_ALIEN:case AC_ACRAWL:apparent=224.0;break;
    case AC_FACEHUG:apparent=230.0;break;
    case AC_EGG:apparent=137.0;break;
    case AC_COCOON:apparent=164.0;break;
    default:return 0u;
    }
    if(distance<1.0)distance=1.0;
    /* Source texture is sampled as decoded CRY RGB. The square root keeps
     * shape detail but allows genuinely dark texels to stay blue/green. */
    luma=(0.299*r+0.587*g+0.114*b)/255.0;
    texture=0.34+0.66*sqrt(luma);
    /* Close actors reach orange/red. At long corridor distance the same
     * texels lose contrast through atmospheric attenuation; a far-away
     * silhouette can no longer sit in the red peak. A short flat near-field
     * prevents arbitrary tint changes during small melee movements. */
    transmittance=exp(-0.21*fmax(0.0,distance-3.5));
    signal=5.0+(apparent*texture-5.0)*transmittance;
    if(signal>254.0)signal=254.0;
    if(signal<1.0)signal=1.0;
    return (unsigned)(signal+0.5);
}
u32 avp_thermal_heat_palette(unsigned intensity)
{
    /* R163 movie-art-inspired Thermal color map. Chromatic progression is
     * monotonic in its warmest region: navy -> blue -> cyan -> green ->
     * yellow -> orange -> RED at the top. R162 had red BEFORE orange/yellow,
     * so lowering the heat intensity with distance made distant actors red.
     * Geometry, weapons, and HUD remain rendered through original filters. */
    static const struct {unsigned i,r,g,b;} stops[]={
        {0,5,17,59}, {30,8,55,148}, {58,11,125,218},
        {83,35,211,234}, {109,26,179,103}, {137,131,207,36},
        {161,237,215,24}, {184,255,144,15}, {208,252,72,12},
        {232,240,24,18}, {255,255,37,26}};
    unsigned k;
    if(intensity>255u)intensity=255u;
    for(k=1;k<sizeof(stops)/sizeof(stops[0]);k++)if(intensity<=stops[k].i)break;
    if(k>=sizeof(stops)/sizeof(stops[0]))return 0x00ff251a;
    {
        const unsigned range=stops[k].i-stops[k-1].i;
        const unsigned t=intensity-stops[k-1].i;
        unsigned r=(stops[k-1].r*(range-t)+stops[k].r*t+range/2u)/range;
        unsigned g=(stops[k-1].g*(range-t)+stops[k].g*t+range/2u)/range;
        unsigned b=(stops[k-1].b*(range-t)+stops[k].b*t+range/2u)/range;
        return (r<<16)|(g<<8)|b;
    }
}
u32 avp_infrared_palette(unsigned intensity)
{
    /* RE39 R171: retune Infrared against the newer reference. Preserve the
     * cooler purple/magenta cloth/shadow separation from R165, but push hotter
     * texels farther into yellow/orange with a slight warm-white tendency at
     * the brightest end. No distance logic or actor detection changes here. */
    static const struct { unsigned i,r,g,b; } stops[]={
        {0,6,6,58}, {36,18,10,116}, {68,52,13,170},
        {96,112,14,170}, {123,171,20,157}, {147,198,26,140},
        {171,221,45,119}, {194,240,88,74}, {219,250,165,56},
        {240,255,221,76}, {255,255,240,128}};
    unsigned k;
    if(intensity>255u)intensity=255u;
    for(k=1;k<sizeof(stops)/sizeof(stops[0]);k++)if(intensity<=stops[k].i)break;
    if(k>=sizeof(stops)/sizeof(stops[0]))return 0x00ffe450;
    {
        const unsigned range=stops[k].i-stops[k-1].i;
        const unsigned t=intensity-stops[k-1].i;
        const unsigned r=(stops[k-1].r*(range-t)+stops[k].r*t+range/2u)/range;
        const unsigned g=(stops[k-1].g*(range-t)+stops[k].g*t+range/2u)/range;
        const unsigned b=(stops[k-1].b*(range-t)+stops[k].b*t+range/2u)/range;
        return (r<<16)|(g<<8)|b;
    }
}
u32 avp_thermal_palette(unsigned intensity)
{
    /* Electromagnetic false color: cool navy -> blue -> cyan -> yellow -> orange ->
     * red -> pale-white hot points. No world geometry is ever recolored. */
    static const struct { unsigned i,r,g,b; } stops[]={
        {0,10,15,38},{45,20,58,151},{96,25,180,208},
        {138,240,221,83},{183,255,108,31},{226,255,29,19},
        {255,255,236,204}};
    unsigned k;
    if(intensity>255u)intensity=255u;
    for(k=1;k<sizeof(stops)/sizeof(stops[0]);++k)if(intensity<=stops[k].i)break;
    if(k>=sizeof(stops)/sizeof(stops[0]))return 0x00ffeccc; /* unreachable */
    {
        const unsigned range=stops[k].i-stops[k-1].i;
        const unsigned t=intensity-stops[k-1].i;
        const unsigned r=(stops[k-1].r*(range-t)+stops[k].r*t+range/2u)/range;
        const unsigned g=(stops[k-1].g*(range-t)+stops[k].g*t+range/2u)/range;
        const unsigned b=(stops[k-1].b*(range-t)+stops[k].b*t+range/2u)/range;
        return (r<<16)|(g<<8)|b;
    }
}
u32 avp_thermal_record(unsigned intensity,u32 original_color)
{
    if(!intensity)return 0u;
    if(intensity>254u)intensity=254u;
    return ((intensity+1u)<<24)|(original_color&0xffffffu);
}
void avp_thermal_remove_covered(u32 *records,const u32 *scene,size_t count)
{
    size_t i;
    if(!records||!scene)return;
    for(i=0;i<count;i++)if(records[i] &&
        (records[i]&0xffffffu)!=(scene[i]&0xffffffu))records[i]=0u;
}
void avp_thermal_composite(const u32 *records,u32 *scene,size_t count)
{
    size_t i;
    if(!records||!scene)return;
    for(i=0;i<count;i++)if(records[i])
        scene[i]=avp_thermal_palette((records[i]>>24)-1u);
}

void avp_thermal_composite_rgb16(const u32 *records,u32 *scene,
                                 unsigned width,unsigned height)
{
    unsigned y,i,x;
    if(!records||!scene||!width||!height)return;
    /* VMODE RGB16 samples one source column per Jaguar line-buffer word.
     * Reuse that mapping exactly; a raw screen-space post effect would
     * misalign at wide or high-resolution host window sizes. */
    for(y=0;y<height;y++){
        const size_t row=(size_t)y*width;
        for(i=0;i<320u;i++){
            const unsigned sx=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
            const unsigned start=(unsigned)(((uint64_t)i*width+319u)/320u);
            const unsigned end=(unsigned)(((uint64_t)(i+1u)*width+319u)/320u);
            const u32 heat=records[row+(sx<width?sx:width-1u)];
            if(!heat)continue;
            const u32 color=avp_thermal_palette((heat>>24)-1u);
            for(x=start;x<end;x++)scene[row+x]=color;
        }
    }
}

void avp_thermal_composite_vmode(const u32 *records,u32 *scene,
                                 unsigned width,unsigned height,
                                 unsigned mode,unsigned style)
{
    unsigned words,y,i,x;
    if(!records || !scene || !width || !height || !style)return;
    if(mode!=6u && mode!=2u)return;
    words=mode==6u?320u:160u;
    for(y=0;y<height;y++){
        size_t row=(size_t)y*width;
        for(i=0;i<words;i++){
            const unsigned sx0=(unsigned)(((uint64_t)((mode==6u?2u:4u)*i+1u)*width)/640u);
            const u32 h0=records[row+(sx0<width?sx0:width-1u)];
            unsigned intensity,start,end;
            u32 color;
            if(!h0)continue;
            intensity=(h0>>24)-1u;
            if(mode==2u){
                /* RGB24 combines TWO adjacent source words in one output
                 * pixel. Keep this safe generic compositor for any RGB24
                 * caller; all three current enhancement targets use RGB16. */
                unsigned sx1=(unsigned)(((uint64_t)(4u*i+3u)*width)/640u);
                u32 h1=records[row+(sx1<width?sx1:width-1u)];
                if(!h1)continue;
                intensity=(intensity+((h1>>24)-1u)+1u)/2u;
            }
            color=style==AVP_VISION_ENHANCED_THERMAL?
                  avp_thermal_heat_palette(intensity):
                  style==AVP_VISION_ENHANCED_INFRARED?
                  avp_infrared_palette(intensity):avp_thermal_palette(intensity);
            start=(unsigned)(((uint64_t)i*width+words-1u)/words);
            end=(unsigned)(((uint64_t)(i+1u)*width+words-1u)/words);
            for(x=start;x<end;x++)scene[row+x]=color;
        }
    }
}

/* R536: apply the same palette and depth policies to the actual host pixel.
 * Masks and depth samples stay at the same coordinates as the scene. */
void avp_predator_background_composite_full(u32 *scene,const u32 *mask,const float *wall_depth,
                                  unsigned width,unsigned height,unsigned style,int draw_distance_mode)
{
    if(!scene||!mask||!width||!height||style<AVP_VISION_ENHANCED_THERMAL||
       style>AVP_VISION_ENHANCED_INFRARED||(size_t)width>SIZE_MAX/height)return;
    for(unsigned y=0;y<height;y++){
        const size_t row=(size_t)y*width;
        const unsigned ny=(unsigned)(((uint64_t)y*228u)/height);
        double flat_dist=0.0;
        if(style==AVP_VISION_ENHANCED_INFRARED){
            if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,draw_distance_mode,&flat_dist))
                flat_dist=avp_host_ray_limit(draw_distance_mode);
            flat_dist+=4.0;
        }
        for(unsigned x=0;x<width;x++){
            const size_t k=row+x;
            if(mask[k])continue;
            if(style==AVP_VISION_ENHANCED_INFRARED){
                double d=flat_dist;
                if(wall_depth&&wall_depth[k]>0.0f&&wall_depth[k]<FLT_MAX*0.5f)d=(double)wall_depth[k];
                scene[k]=avp_predator_infrared_background_depth_color(scene[k],d);
            }else scene[k]=avp_predator_background_color(style,scene[k],
                (unsigned)(((uint64_t)x*320u)/width),ny);
        }
    }
}
/* R588: exact endpoint palettes and row-constant flat weight. */
static unsigned infrared_weight_r588(double d)
{
    if(!isfinite(d)||d<0.0||d>=5.0)return 256u;
    if(d<=1.0)return 0u;
    double t=(d-1.0)/4.0;
    t=t*t*(3.0-2.0*t);
    return (unsigned)(t*256.0+0.5);
}
/* R590: sampled Infrared preserves mask/depth center and first-pixel color. */
void avp_predator_infrared_sampled_r590(u32 *scene,const u32 *mask,const float *wall_depth,
                                      unsigned width,unsigned height,int draw_distance_mode)
{
    if(!scene||!mask||!width||!height||(size_t)width>SIZE_MAX/height)return;
    if(width<320u||height<64u){
        avp_predator_infrared_background_composite_depth_rgb16(scene,mask,wall_depth,width,height,draw_distance_mode);
        return;
    }
    unsigned bounds[321],samples[320];
    for(unsigned i=0;i<=320u;i++)bounds[i]=(unsigned)(((uint64_t)i*width+319u)/320u);
    for(unsigned i=0;i<320u;i++)samples[i]=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
    const u32 *near=avp_ir_near_r612,*far=avp_ir_far_r612;
    for(unsigned y=0;y<height;y++){
        const size_t offset=(size_t)y*width;
        u32 *row=scene+offset;
        const u32 *protect=mask+offset;
        const float *walls=wall_depth?wall_depth+offset:NULL;
        double flat;
        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,draw_distance_mode,&flat))
            flat=avp_host_ray_limit(draw_distance_mode);
        const unsigned fw=infrared_weight_r588(flat+4.0);
        for(unsigned i=0;i<320u;i++){
            const unsigned sx=samples[i];
            if(protect[sx])continue;
            unsigned w=fw;
            if(walls&&walls[sx]>0.0f&&walls[sx]<FLT_MAX*0.5f)w=infrared_weight_r588((double)walls[sx]);
            const unsigned x0=bounds[i],x1=bounds[i+1u];
            const u32 c=row[x0];
            const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
            u32 ink;
            if(w==256u)ink=far[l];
            else if(!w)ink=near[l];
            else{
                const u32 a=near[l],b=far[l];
                const u32 rb=((a&0xff00ffu)*(256u-w)+(b&0xff00ffu)*w+0x00800080u)>>8;
                const u32 g=((a&0xff00u)*(256u-w)+(b&0xff00u)*w+0x8000u)>>8;
                ink=(rb&0xff00ffu)|(g&0xff00u);
            }
            for(unsigned x=x0;x<x1;x++)row[x]=ink;
        }
    }
}
/* R607: row partitions keep full-frame y/height for flat depth. Palette
 * is prepared once by the calling render thread, then read-only. */
void avp_predator_infrared_prepare_r607(AvpInfraredPassR607 *pass)
{
    memcpy(pass->near_palette,avp_ir_near_r612,sizeof pass->near_palette);
    memcpy(pass->far_palette,avp_ir_far_r612,sizeof pass->far_palette);
}
void avp_predator_infrared_rows_r607(void *arg,unsigned first,unsigned last)
{
    const AvpInfraredPassR607 *pass=(const AvpInfraredPassR607*)arg;
    u32 *scene=pass->scene;
    const u32 *mask=pass->mask,*near=pass->near_palette,*far=pass->far_palette;
    const float *wall_depth=pass->wall_depth;
    const unsigned width=pass->width,height=pass->height;
    const int draw_distance_mode=pass->draw_distance_mode;
    for(unsigned y=first;y<last;y++){
        const size_t row=(size_t)y*width;
        double flat;
        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,draw_distance_mode,&flat))
            flat=avp_host_ray_limit(draw_distance_mode);
        const unsigned fw=infrared_weight_r588(flat+4.0);
        for(unsigned x=0;x<width;x++){
            /* Skip fully protected blocks without touching the scene/depth. */
            if(mask[row+x]){
                while(width-x>=8u && mask[row+x] && mask[row+x+1u] &&
                      mask[row+x+2u] && mask[row+x+3u] && mask[row+x+4u] &&
                      mask[row+x+5u] && mask[row+x+6u] && mask[row+x+7u])x+=8u;
                if(x==width)break;
                if(mask[row+x])continue;
            }
            const size_t k=row+x;
            unsigned w=fw;
            if(wall_depth&&wall_depth[k]>0.0f&&wall_depth[k]<FLT_MAX*0.5f)
                w=infrared_weight_r588((double)wall_depth[k]);
            const u32 c=scene[k];
            const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
            if(w==256u){scene[k]=far[l];continue;}
            if(!w){scene[k]=near[l];continue;}
            const u32 a=near[l],b=far[l];
            const u32 rb=((a&0xff00ffu)*(256u-w)+(b&0xff00ffu)*w+0x00800080u)>>8;
            const u32 g=((a&0xff00u)*(256u-w)+(b&0xff00u)*w+0x8000u)>>8;
            scene[k]=(rb&0xff00ffu)|(g&0xff00u);
        }
    }
}

#if defined(__SSE2__)
/* R608: four independent pixel weights, using the original double-precision
 * smoothstep. Invalid depth lanes take the original row's flat weight. */
static inline __m128i infrared_weights_r608(const float *depth,unsigned fw)
{
    if(!depth)return _mm_set1_epi32((int)fw);
    const __m128 d=_mm_loadu_ps(depth);
    const __m128 valid=_mm_and_ps(_mm_cmpgt_ps(d,_mm_setzero_ps()),
                                 _mm_cmplt_ps(d,_mm_set1_ps(FLT_MAX*0.5f)));
    const __m128 middle=_mm_and_ps(_mm_cmpgt_ps(d,_mm_set1_ps(1.0f)),_mm_cmplt_ps(d,_mm_set1_ps(5.0f)));
    if(!_mm_movemask_ps(middle)){
        const __m128i v=_mm_castps_si128(valid);
        const __m128i far=_mm_and_si128(_mm_castps_si128(_mm_cmpge_ps(d,_mm_set1_ps(5.0f))),_mm_set1_epi32(256));
        return _mm_or_si128(_mm_and_si128(v,far),_mm_andnot_si128(v,_mm_set1_epi32((int)fw)));
    }
    const __m128 safe=_mm_or_ps(_mm_and_ps(valid,d),_mm_andnot_ps(valid,_mm_set1_ps(1.0f)));
    const __m128d zero=_mm_setzero_pd(),one=_mm_set1_pd(1.0);
    __m128d a=_mm_mul_pd(_mm_sub_pd(_mm_cvtps_pd(safe),one),_mm_set1_pd(0.25));
    __m128d b=_mm_mul_pd(_mm_sub_pd(_mm_cvtps_pd(_mm_movehl_ps(safe,safe)),one),_mm_set1_pd(0.25));
    a=_mm_min_pd(one,_mm_max_pd(zero,a));b=_mm_min_pd(one,_mm_max_pd(zero,b));
    a=_mm_mul_pd(_mm_mul_pd(a,a),_mm_sub_pd(_mm_set1_pd(3.0),_mm_mul_pd(_mm_set1_pd(2.0),a)));
    b=_mm_mul_pd(_mm_mul_pd(b,b),_mm_sub_pd(_mm_set1_pd(3.0),_mm_mul_pd(_mm_set1_pd(2.0),b)));
    const __m128i wa=_mm_cvttpd_epi32(_mm_add_pd(_mm_mul_pd(a,_mm_set1_pd(256.0)),_mm_set1_pd(0.5)));
    const __m128i wb=_mm_cvttpd_epi32(_mm_add_pd(_mm_mul_pd(b,_mm_set1_pd(256.0)),_mm_set1_pd(0.5)));
    const __m128i w=_mm_unpacklo_epi64(wa,wb),v=_mm_castps_si128(valid);
    return _mm_or_si128(_mm_and_si128(v,w),_mm_andnot_si128(v,_mm_set1_epi32((int)fw)));
}
static inline u32 infrared_ink_r608(const u32 *near,const u32 *far,unsigned l,unsigned w)
{
    if(w==256u)return far[l];
    if(!w)return near[l];
    const u32 a=near[l],b=far[l];
    const u32 rb=((a&0xff00ffu)*(256u-w)+(b&0xff00ffu)*w+0x00800080u)>>8;
    const u32 g=((a&0xff00u)*(256u-w)+(b&0xff00u)*w+0x8000u)>>8;
    return (rb&0xff00ffu)|(g&0xff00u);
}
#endif
void avp_predator_infrared_rows_r608(void *arg,unsigned first,unsigned last)
{
#if defined(__SSE2__)
    const AvpInfraredPassR607 *p=arg;
    const unsigned width=p->width,height=p->height;
    const __m128i zero=_mm_setzero_si128(),byte=_mm_set1_epi32(255);
    for(unsigned y=first;y<last;y++){
        const size_t row=(size_t)y*width;
        double flat;
        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,p->draw_distance_mode,&flat))
            flat=avp_host_ray_limit(p->draw_distance_mode);
        const unsigned fw=infrared_weight_r588(flat+4.0);
        unsigned x=0;
        for(;width-x>=4u;x+=4u){
            const size_t k=row+x;
            const __m128i m=_mm_loadu_si128((const __m128i *)(const void *)(p->mask+k));
            unsigned hit=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(m,zero)));
            if(!hit)continue;
            if(hit==15u){
                const __m128i c=_mm_loadu_si128((const __m128i *)(const void *)(p->scene+k));
                const __m128i r=_mm_and_si128(_mm_srli_epi32(c,16),byte),g=_mm_and_si128(_mm_srli_epi32(c,8),byte),b=_mm_and_si128(c,byte);
                const __m128i l=_mm_srli_epi32(_mm_add_epi32(_mm_add_epi32(_mm_mullo_epi16(r,_mm_set1_epi16(54)),_mm_mullo_epi16(g,_mm_set1_epi16(183))),_mm_add_epi32(_mm_mullo_epi16(b,_mm_set1_epi16(19)),_mm_set1_epi32(128))),8);
                const __m128i w=infrared_weights_r608(p->wall_depth?p->wall_depth+k:NULL,fw);
                u32 ls[4],ws[4];_mm_storeu_si128((__m128i *)(void *)ls,l);_mm_storeu_si128((__m128i *)(void *)ws,w);
                for(unsigned j=0;j<4;j++)p->scene[k+j]=infrared_ink_r608(p->near_palette,p->far_palette,ls[j],ws[j]);
            }else while(hit){
                const unsigned j=(unsigned)__builtin_ctz(hit);hit&=hit-1u;
                const size_t i=k+j;unsigned w=fw;
                if(p->wall_depth&&p->wall_depth[i]>0.0f&&p->wall_depth[i]<FLT_MAX*0.5f)w=infrared_weight_r588((double)p->wall_depth[i]);
                const u32 c=p->scene[i];const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
                p->scene[i]=infrared_ink_r608(p->near_palette,p->far_palette,l,w);
            }
        }
        for(;x<width;x++){
            const size_t i=row+x;if(p->mask[i])continue;unsigned w=fw;
            if(p->wall_depth&&p->wall_depth[i]>0.0f&&p->wall_depth[i]<FLT_MAX*0.5f)w=infrared_weight_r588((double)p->wall_depth[i]);
            const u32 c=p->scene[i];const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
            p->scene[i]=infrared_ink_r608(p->near_palette,p->far_palette,l,w);
        }
    }
#else
    avp_predator_infrared_rows_r607(arg,first,last);
#endif
}

void avp_predator_infrared_full_r588(u32 *scene,const u32 *mask,const float *wall_depth,
                                    unsigned width,unsigned height,int draw_distance_mode)
{
    if(!scene||!mask||!width||!height||(size_t)width>SIZE_MAX/height)return;
    if(width<320u||height<64u){
        avp_predator_background_composite_full(scene,mask,wall_depth,width,height,
                                              AVP_VISION_ENHANCED_INFRARED,draw_distance_mode);
        return;
    }
    AvpInfraredPassR607 pass={.scene=scene,.mask=mask,.wall_depth=wall_depth,
        .width=width,.height=height,.draw_distance_mode=draw_distance_mode};
    avp_predator_infrared_prepare_r607(&pass);
    avp_predator_infrared_rows_r607(&pass,0,height);
}

/* R584: full-resolution electromagnetic/thermal background palettes are
 * functions only of the rounded 8-bit luminance. A gray input (i,i,i)
 * produces exactly i because the coefficients sum to 256. Build the table
 * through the existing palette oracle; do not approximate its interpolation.
 * Infrared depth, actor spectra and native-width resampling stay unchanged. */
void avp_predator_background_composite_luma_r584(u32 *scene,const u32 *mask,
                                  unsigned width,unsigned height,unsigned style)
{
    if(!scene||!mask||!width||!height||(size_t)width>SIZE_MAX/height||
       (style!=AVP_VISION_ENHANCED_ELECTROMAGNETIC&&style!=AVP_VISION_ENHANCED_THERMAL))return;
    u32 lut[256];
    for(unsigned i=0;i<256u;i++)lut[i]=avp_predator_background_color(style,i*0x010101u,0,0);
    const size_t count=(size_t)width*height;
    for(size_t k=0;k<count;k++)if(!mask[k]){
        const u32 c=scene[k];
        const unsigned luma=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
        scene[k]=lut[luma];
    }
}
void avp_thermal_composite_full(const u32 *records,u32 *scene,size_t count,unsigned style)
{
    if(!records||!scene||style<AVP_VISION_ENHANCED_THERMAL||style>AVP_VISION_ENHANCED_INFRARED)return;
    for(size_t k=0;k<count;k++)if(records[k]){
        const unsigned i=(records[k]>>24)-1u;
        scene[k]=style==AVP_VISION_ENHANCED_THERMAL?avp_thermal_heat_palette(i):
                 style==AVP_VISION_ENHANCED_INFRARED?avp_infrared_palette(i):avp_thermal_palette(i);
    }
}

/* R585: each enhanced actor palette is a function of the record's high
 * byte alone. Build the exact colors through the existing palette oracle.
 * Skip empty frames and keep small spans on the original path. A nonzero
 * record with a zero high byte retains the original unsigned-underflow
 * behavior (palette clamps to intensity 255), not a transparent pixel. */
void avp_thermal_composite_lut_r585(const u32 *records,u32 *scene,size_t count,unsigned style)
{
    if(!records||!scene||style<AVP_VISION_ENHANCED_THERMAL||style>AVP_VISION_ENHANCED_INFRARED)return;
    if(count<4096u){avp_thermal_composite_full(records,scene,count,style);return;}
    size_t k=0;
    while(k<count&&!records[k])k++;
    if(k==count)return;
    u32 lut[256];
    u32 (*palette)(unsigned)=style==AVP_VISION_ENHANCED_THERMAL?avp_thermal_heat_palette:
                 style==AVP_VISION_ENHANCED_INFRARED?avp_infrared_palette:avp_thermal_palette;
    for(unsigned i=0;i<256u;i++)lut[i]=palette(i-1u);
    for(;k<count;k++){
        const u32 record=records[k];
        if(record)scene[k]=lut[record>>24];
    }
}

/* R595: skip empty blocks, retaining the exact palette and zero-byte behavior. */
void avp_thermal_composite_blocks_r595(const u32 *records,u32 *scene,size_t count,unsigned style)
{
#if defined(__SSE2__)
    if(!records||!scene||style<AVP_VISION_ENHANCED_THERMAL||style>AVP_VISION_ENHANCED_INFRARED)return;
    if(count<4096u){avp_thermal_composite_lut_r585(records,scene,count,style);return;}
    size_t k=0;
    const __m128i zero=_mm_setzero_si128();
    for(;count-k>=4u;k+=4u){
        const __m128i r=_mm_loadu_si128((const __m128i *)(const void *)(records+k));
        if(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(r,zero)))!=15)break;
    }
    if(count-k<4u){avp_thermal_composite_full(records+k,scene+k,count-k,style);return;}
    u32 lut[256];
    u32 (*palette)(unsigned)=style==AVP_VISION_ENHANCED_THERMAL?avp_thermal_heat_palette:
                 style==AVP_VISION_ENHANCED_INFRARED?avp_infrared_palette:avp_thermal_palette;
    for(unsigned i=0;i<256u;i++)lut[i]=palette(i-1u);
    for(;count-k>=4u;k+=4u){
        const __m128i r=_mm_loadu_si128((const __m128i *)(const void *)(records+k));
        unsigned hit=15u^(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(r,zero)));
        if(!hit)continue;
        if(hit==15u){
            scene[k]=lut[records[k]>>24];scene[k+1u]=lut[records[k+1u]>>24];scene[k+2u]=lut[records[k+2u]>>24];scene[k+3u]=lut[records[k+3u]>>24];
        }else while(hit){
            const unsigned lane=(unsigned)__builtin_ctz(hit);
            scene[k+lane]=lut[records[k+lane]>>24];hit&=hit-1u;
        }
    }
    for(;k<count;k++)if(records[k])scene[k]=lut[records[k]>>24];
#else
    avp_thermal_composite_lut_r585(records,scene,count,style);
#endif
}

/* R586: precompute the row-invariant 320-word RGB16 mapping once.
 * Construct the exact palette only if a sampled record is visible. */
void avp_thermal_composite_sampled_r586(const u32 *records,u32 *scene,
                                 unsigned width,unsigned height,unsigned mode,unsigned style)
{
    if(!records||!scene||!width||!height||!style)return;
    if(mode!=6u||width<320u||height<64u||style>AVP_VISION_ENHANCED_INFRARED){
        avp_thermal_composite_vmode(records,scene,width,height,mode,style);return;
    }
    unsigned samples[320],bounds[321];
    for(unsigned i=0;i<320u;i++)samples[i]=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
    for(unsigned i=0;i<=320u;i++)bounds[i]=(unsigned)(((uint64_t)i*width+319u)/320u);
    const u32 *lut=actor_palette_r612(style);
    for(unsigned y=0;y<height;y++){
        const size_t row=(size_t)y*width;
        for(unsigned i=0;i<320u;i++){
            const u32 record=records[row+samples[i]];
            if(!record)continue;
            const u32 color=lut[record>>24];
            for(unsigned x=bounds[i];x<bounds[i+1u];x++)scene[row+x]=color;
        }
    }
}

/* R596: classify four scenery protection words at once. The packed 16-bit
 * luma products sum to at most 65408, including rounding. All lanes have
 * independent low 16-bit words; high halves are zero. */
void avp_predator_background_blocks_r596(u32 *scene,const u32 *mask,
                                  unsigned width,unsigned height,unsigned style)
{
#if defined(__SSE2__)
    if(!scene||!mask||!width||!height||(size_t)width>SIZE_MAX/height||
       (style!=AVP_VISION_ENHANCED_ELECTROMAGNETIC&&style!=AVP_VISION_ENHANCED_THERMAL))return;
    const size_t count=(size_t)width*height;
    if(count<4096u){avp_predator_background_composite_luma_r584(scene,mask,width,height,style);return;}
    const __m128i zero=_mm_setzero_si128(), byte=_mm_set1_epi32(255);
    const __m128i rc=_mm_set1_epi32(54),gc=_mm_set1_epi32(183),bc=_mm_set1_epi32(19),round=_mm_set1_epi32(128);
    size_t k=0;
    for(;count-k>=4u;k+=4u){
        const __m128i m=_mm_loadu_si128((const __m128i *)(const void *)(mask+k));
        if(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(m,zero))))break;
    }
    if(k==count)return;
    u32 lut[256];
    for(unsigned i=0;i<256u;i++)lut[i]=avp_predator_background_color(style,i*0x010101u,0,0);
    for(;count-k>=4u;k+=4u){
        const __m128i m=_mm_loadu_si128((const __m128i *)(const void *)(mask+k));
        unsigned hit=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(m,zero)));
        if(!hit)continue;
        if(hit==15u){
            const __m128i c=_mm_loadu_si128((const __m128i *)(const void *)(scene+k));
            const __m128i a=_mm_mullo_epi16(_mm_and_si128(_mm_srli_epi32(c,16),byte),rc);
            const __m128i b=_mm_mullo_epi16(_mm_and_si128(_mm_srli_epi32(c,8),byte),gc);
            const __m128i d=_mm_mullo_epi16(_mm_and_si128(c,byte),bc);
            const __m128i l=_mm_srli_epi32(_mm_add_epi16(_mm_add_epi16(a,b),_mm_add_epi16(d,round)),8);
            u32 idx[4];_mm_storeu_si128((__m128i *)(void *)idx,l);
            scene[k]=lut[idx[0]];scene[k+1u]=lut[idx[1]];scene[k+2u]=lut[idx[2]];scene[k+3u]=lut[idx[3]];
        }else while(hit){
            const unsigned lane=(unsigned)__builtin_ctz(hit);const u32 c=scene[k+lane];
            const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
            scene[k+lane]=lut[l];hit&=hit-1u;
        }
    }
    for(;k<count;k++)if(!mask[k]){
        const u32 c=scene[k];const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8;
        scene[k]=lut[l];
    }
#else
    avp_predator_background_composite_luma_r584(scene,mask,width,height,style);
#endif
}

/* Integral 320-word spans: exact center and left-edge coordinates. */
#define AVP_R596_BACKGROUND(N) \
static void avp_predator_background_fixed_r596_span_##N(u32 *scene,const u32 *mask, \
                                   unsigned width,unsigned height,unsigned style) \
{ \
    const u32 *lut=background_palette_r612(style); \
    for(unsigned y=0;y<height;y++){ \
        u32 *row=scene+(size_t)y*width; \
        const u32 *protect=mask+(size_t)y*width; \
        for(unsigned i=0;i<320u;i++){ \
            if(protect[i*N+N/2u])continue; \
            const unsigned x0=i*N,x1=x0+N; \
            const u32 c=row[x0]; \
            const unsigned luma=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8; \
            const u32 ink=lut[luma]; \
            for(unsigned x=x0;x<x1;x++)row[x]=ink; \
        } \
    } \
}
AVP_R596_BACKGROUND(8u)
AVP_R596_BACKGROUND(12u)
#undef AVP_R596_BACKGROUND
void avp_predator_background_fixed_r596(u32 *scene,const u32 *mask,
                                   unsigned width,unsigned height,unsigned style)
{
    if(scene&&mask&&height>=64u&&(style==AVP_VISION_ENHANCED_THERMAL||style==AVP_VISION_ENHANCED_ELECTROMAGNETIC)&&width%320u==0u){
        switch(width/320u){
        case 8u: avp_predator_background_fixed_r596_span_8u(scene,mask,width,height,style);return;
        case 12u: avp_predator_background_fixed_r596_span_12u(scene,mask,width,height,style);return;
        }
    }
    avp_predator_background_sampled_luma_r587(scene,mask,width,height,style);
}

/* Integral 320-word spans: exact center and left-edge coordinates. */
#define AVP_R596_INFRARED(N) \
static void avp_predator_infrared_fixed_r596_span_##N(u32 *scene,const u32 *mask,const float *wall_depth, \
                                      unsigned width,unsigned height,int draw_distance_mode) \
{ \
    u32 near[256],far[256]; \
    int ready=0; \
    for(unsigned y=0;y<height;y++){ \
        const size_t offset=(size_t)y*width; \
        u32 *row=scene+offset; \
        const u32 *protect=mask+offset; \
        const float *walls=wall_depth?wall_depth+offset:NULL; \
        double flat; \
        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,draw_distance_mode,&flat)) \
            flat=avp_host_ray_limit(draw_distance_mode); \
        const unsigned fw=infrared_weight_r588(flat+4.0); \
        for(unsigned i=0;i<320u;i++){ \
            const unsigned sx=i*N+N/2u; \
            if(protect[sx])continue; \
            if(!ready){ \
                for(unsigned j=0;j<256u;j++){ \
                    near[j]=avp_predator_infrared_background_depth_color(j*0x010101u,1.0); \
                    far[j]=avp_predator_infrared_background_depth_color(j*0x010101u,5.0); \
                } \
                ready=1; \
            } \
            unsigned w=fw; \
            if(walls&&walls[sx]>0.0f&&walls[sx]<FLT_MAX*0.5f)w=infrared_weight_r588((double)walls[sx]); \
            const unsigned x0=i*N,x1=x0+N; \
            const u32 c=row[x0]; \
            const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8; \
            u32 ink; \
            if(w==256u)ink=far[l]; \
            else if(!w)ink=near[l]; \
            else{ \
                const u32 a=near[l],b=far[l]; \
                const u32 rb=((a&0xff00ffu)*(256u-w)+(b&0xff00ffu)*w+0x00800080u)>>8; \
                const u32 g=((a&0xff00u)*(256u-w)+(b&0xff00u)*w+0x8000u)>>8; \
                ink=(rb&0xff00ffu)|(g&0xff00u); \
            } \
            for(unsigned x=x0;x<x1;x++)row[x]=ink; \
        } \
    } \
}
AVP_R596_INFRARED(8u)
AVP_R596_INFRARED(12u)
#undef AVP_R596_INFRARED
void avp_predator_infrared_fixed_r596(u32 *scene,const u32 *mask,const float *wall_depth,
                                      unsigned width,unsigned height,int draw_distance_mode)
{
    if(scene&&mask&&height>=64u&&(size_t)width<=SIZE_MAX/height&&width%320u==0u){
        switch(width/320u){
        case 8u: avp_predator_infrared_fixed_r596_span_8u(scene,mask,wall_depth,width,height,draw_distance_mode);return;
        case 12u: avp_predator_infrared_fixed_r596_span_12u(scene,mask,wall_depth,width,height,draw_distance_mode);return;
        }
    }
    avp_predator_infrared_sampled_r590(scene,mask,wall_depth,width,height,draw_distance_mode);
}

/* R609: shared immutable palettes, disjoint complete rows, global y. */
#define AVP_R609_INFRARED(N) \
static void infrared_sampled_rows_##N(const AvpInfraredPassR607 *p,unsigned first,unsigned last) \
{ \
    u32 *scene=p->scene; \
    const u32 *mask=p->mask,*near=p->near_palette,*far=p->far_palette; \
    const float *wall_depth=p->wall_depth; \
    const unsigned width=p->width,height=p->height; \
    const int draw_distance_mode=p->draw_distance_mode; \
    for(unsigned y=first;y<last;y++){ \
        const size_t offset=(size_t)y*width; \
        u32 *row=scene+offset; \
        const u32 *protect=mask+offset; \
        const float *walls=wall_depth?wall_depth+offset:NULL; \
        double flat; \
        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,draw_distance_mode,&flat)) \
            flat=avp_host_ray_limit(draw_distance_mode); \
        const unsigned fw=infrared_weight_r588(flat+4.0); \
        for(unsigned i=0;i<320u;i++){ \
            const unsigned sx=i*N+N/2u; \
            if(protect[sx])continue; \
            unsigned w=fw; \
            if(walls&&walls[sx]>0.0f&&walls[sx]<FLT_MAX*0.5f)w=infrared_weight_r588((double)walls[sx]); \
            const unsigned x0=i*N,x1=x0+N; \
            const u32 c=row[x0]; \
            const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8; \
            u32 ink; \
            if(w==256u)ink=far[l]; \
            else if(!w)ink=near[l]; \
            else{ \
                const u32 a=near[l],b=far[l]; \
                const u32 rb=((a&0xff00ffu)*(256u-w)+(b&0xff00ffu)*w+0x00800080u)>>8; \
                const u32 g=((a&0xff00u)*(256u-w)+(b&0xff00u)*w+0x8000u)>>8; \
                ink=(rb&0xff00ffu)|(g&0xff00u); \
            } \
            for(unsigned x=x0;x<x1;x++)row[x]=ink; \
        } \
    } \
}
AVP_R609_INFRARED(8u)
AVP_R609_INFRARED(12u)
#undef AVP_R609_INFRARED
void avp_predator_infrared_sampled_rows_r609(void *arg,unsigned first,unsigned last)
{
    const AvpInfraredPassR607 *p=arg;
    if(p->width==2560u)infrared_sampled_rows_8u(p,first,last);
    else if(p->width==3840u)infrared_sampled_rows_12u(p,first,last);
}

#define AVP_R610_INFRARED(N) \
static void infrared_sampled_cached_rows_##N(const AvpInfraredPassR607 *p,unsigned first,unsigned last) \
{ \
    u32 *scene=p->scene; \
    const u32 *mask=p->mask,*near=p->near_palette,*far=p->far_palette; \
    const float *wall_depth=p->wall_depth; \
    const unsigned width=p->width,height=p->height; \
    const int draw_distance_mode=p->draw_distance_mode; \
    float cached_depth[320]={0}; \
    unsigned cached_weight[320]; \
    for(unsigned y=first;y<last;y++){ \
        const size_t offset=(size_t)y*width; \
        u32 *row=scene+offset; \
        const u32 *protect=mask+offset; \
        const float *walls=wall_depth?wall_depth+offset:NULL; \
        double flat; \
        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,draw_distance_mode,&flat)) \
            flat=avp_host_ray_limit(draw_distance_mode); \
        const unsigned fw=infrared_weight_r588(flat+4.0); \
        for(unsigned i=0;i<320u;i++){ \
            const unsigned sx=i*N+N/2u; \
            if(protect[sx])continue; \
            unsigned w=fw; \
            const float d=walls[sx]; \
            if(d>0.0f&&d<FLT_MAX*0.5f){ \
                if(d<=1.0f)w=0u; \
                else if(d>=5.0f)w=256u; \
                else if(d==cached_depth[i])w=cached_weight[i]; \
                else{ \
                    w=infrared_weight_r588((double)d); \
                    cached_depth[i]=d;cached_weight[i]=w; \
                } \
            } \
            const unsigned x0=i*N,x1=x0+N; \
            const u32 c=row[x0]; \
            const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8; \
            u32 ink; \
            if(w==256u)ink=far[l]; \
            else if(!w)ink=near[l]; \
            else{ \
                const u32 a=near[l],b=far[l]; \
                const u32 rb=((a&0xff00ffu)*(256u-w)+(b&0xff00ffu)*w+0x00800080u)>>8; \
                const u32 g=((a&0xff00u)*(256u-w)+(b&0xff00u)*w+0x8000u)>>8; \
                ink=(rb&0xff00ffu)|(g&0xff00u); \
            } \
            for(unsigned x=x0;x<x1;x++)row[x]=ink; \
        } \
    } \
}
AVP_R610_INFRARED(8u)
AVP_R610_INFRARED(12u)
#undef AVP_R610_INFRARED

/* R610 recovery: detect coherent projected wall columns with a bounded probe.
 * The probe only selects the kernel; exact per-column equality guards every hit. */
static int infrared_sampled_coherent_r610(const AvpInfraredPassR607 *p,unsigned first,unsigned last)
{
    if(!p->wall_depth||last-first<2u)return 0;
    const unsigned n=p->width/320u;
    const float *a=p->wall_depth+(size_t)first*p->width;
    const float *b=a+p->width;
    unsigned intermediate=0,matches=0;
    for(unsigned i=0;i<320u;i+=4u){
        const unsigned x=i*n+n/2u;
        const float d=a[x];
        if(d>1.0f&&d<5.0f){
            ++intermediate;
            if(d==b[x])++matches;
        }
    }
    return matches>=16u&&matches*4u>=intermediate*3u;
}
void avp_predator_infrared_sampled_rows_r610(void *arg,unsigned first,unsigned last)
{
    const AvpInfraredPassR607 *p=arg;
    if((p->width==2560u||p->width==3840u)&&infrared_sampled_coherent_r610(p,first,last)){
        if(p->width==2560u)infrared_sampled_cached_rows_8u(p,first,last);
        else infrared_sampled_cached_rows_12u(p,first,last);
    }else avp_predator_infrared_sampled_rows_r609(arg,first,last);
}

#define AVP_R611_INFRARED(N) \
static void infrared_sampled_endpoint_rows_##N(const AvpInfraredPassR607 *p,unsigned first,unsigned last) \
{ \
    u32 *scene=p->scene; \
    const u32 *mask=p->mask,*near=p->near_palette,*far=p->far_palette; \
    const float *wall_depth=p->wall_depth; \
    const unsigned width=p->width,height=p->height; \
    const int draw_distance_mode=p->draw_distance_mode; \
    for(unsigned y=first;y<last;y++){ \
        const size_t offset=(size_t)y*width; \
        u32 *row=scene+offset; \
        const u32 *protect=mask+offset; \
        const float *walls=wall_depth+offset; \
        double flat; \
        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/(double)height,draw_distance_mode,&flat)) \
            flat=avp_host_ray_limit(draw_distance_mode); \
        const unsigned fw=infrared_weight_r588(flat+4.0); \
        for(unsigned i=0;i<320u;i++){ \
            const unsigned sx=i*N+N/2u; \
            if(protect[sx])continue; \
            unsigned w=fw; \
            const float d=walls[sx]; \
            if(d>0.0f&&d<5.0f){ \
                w=d<=1.0f?0u:infrared_weight_r588((double)d); \
            }else if(d>=5.0f&&d<FLT_MAX*0.5f)w=256u; \
            const unsigned x0=i*N,x1=x0+N; \
            const u32 c=row[x0]; \
            const unsigned l=(54u*((c>>16)&255u)+183u*((c>>8)&255u)+19u*(c&255u)+128u)>>8; \
            u32 ink; \
            if(w==256u)ink=far[l]; \
            else if(!w)ink=near[l]; \
            else{ \
                const u32 a=near[l],b=far[l]; \
                const u32 rb=((a&0xff00ffu)*(256u-w)+(b&0xff00ffu)*w+0x00800080u)>>8; \
                const u32 g=((a&0xff00u)*(256u-w)+(b&0xff00u)*w+0x8000u)>>8; \
                ink=(rb&0xff00ffu)|(g&0xff00u); \
            } \
            for(unsigned x=x0;x<x1;x++)row[x]=ink; \
        } \
    } \
}
AVP_R611_INFRARED(8u)
#undef AVP_R611_INFRARED

/* R611: classify endpoint-heavy 2560-wide worker spans using the same
 * bounded two-row probe as R610. The original coherent selector retains
 * priority; 4K, absent depth, and noncoherent mixed spans use R610/R609.
 * This heuristic only selects a kernel; each output still uses exact depth. */
static unsigned infrared_sampled_select_r611(const AvpInfraredPassR607 *p,unsigned first,unsigned last)
{
    if(!p->wall_depth||last-first<2u)return 0u;
    const float *a=p->wall_depth+(size_t)first*p->width;
    const float *b=a+p->width;
    unsigned intermediate=0,matches=0,endpoints=0;
    for(unsigned i=0;i<320u;i+=4u){
        const unsigned x=i*8u+4u;
        const float d=a[x];
        if(d>1.0f&&d<5.0f){
            ++intermediate;
            if(d==b[x])++matches;
        }else if((d>0.0f&&d<=1.0f)||(d>=5.0f&&d<FLT_MAX*0.5f)){
            const float e=b[x];
            if((e>0.0f&&e<=1.0f)||(e>=5.0f&&e<FLT_MAX*0.5f))++endpoints;
        }
    }
    if(matches>=16u&&matches*4u>=intermediate*3u)return 1u;
    return endpoints>=60u?2u:0u;
}
void avp_predator_infrared_sampled_rows_r611(void *arg,unsigned first,unsigned last)
{
    const AvpInfraredPassR607 *p=arg;
    if(p->width!=2560u){avp_predator_infrared_sampled_rows_r610(arg,first,last);return;}
    switch(infrared_sampled_select_r611(p,first,last)){
    case 1u: infrared_sampled_cached_rows_8u(p,first,last);break;
    case 2u: infrared_sampled_endpoint_rows_8u(p,first,last);break;
    default: infrared_sampled_rows_8u(p,first,last);break;
    }
}

/* Integral 320-word spans: exact center and left-edge coordinates. */
#define AVP_R596_ACTOR(N) \
static void avp_thermal_composite_fixed_r596_span_##N(const u32 *records,u32 *scene, \
                                 unsigned width,unsigned height,unsigned style) \
{ \
    u32 lut[256]; \
    int ready=0; \
    for(unsigned y=0;y<height;y++){ \
        const size_t row=(size_t)y*width; \
        for(unsigned i=0;i<320u;i++){ \
            const u32 record=records[row+i*N+N/2u]; \
            if(!record)continue; \
            if(!ready){ \
                u32 (*palette)(unsigned)=style==AVP_VISION_ENHANCED_THERMAL?avp_thermal_heat_palette: \
                    style==AVP_VISION_ENHANCED_INFRARED?avp_infrared_palette:avp_thermal_palette; \
                for(unsigned j=0;j<256u;j++)lut[j]=palette(j-1u); \
                ready=1; \
            } \
            const u32 color=lut[record>>24]; \
            for(unsigned x=i*N;x<(i+1u)*N;x++)scene[row+x]=color; \
        } \
    } \
}
AVP_R596_ACTOR(8u)
AVP_R596_ACTOR(12u)
#undef AVP_R596_ACTOR
void avp_thermal_composite_fixed_r596(const u32 *records,u32 *scene,
                                 unsigned width,unsigned height,unsigned mode,unsigned style)
{
    if(records&&scene&&height>=64u&&mode==6u&&style&&style<=AVP_VISION_ENHANCED_INFRARED&&width%320u==0u){
        switch(width/320u){
        case 8u: avp_thermal_composite_fixed_r596_span_8u(records,scene,width,height,style);return;
        case 12u: avp_thermal_composite_fixed_r596_span_12u(records,scene,width,height,style);return;
        }
    }
    avp_thermal_composite_sampled_r586(records,scene,width,height,mode,style);
}
