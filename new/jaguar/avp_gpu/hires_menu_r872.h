#ifndef AVP_HIRES_MENU_R872_H
#define AVP_HIRES_MENU_R872_H
#include <stdint.h>
/* Render-thread capture of presentation-only art rectangles. The native
 * frontend still draws every original pixel and owns every menu decision.
 * Coordinates include the 14-row PC staging aperture. */
#define AVP_MENU_TITLE_R872 239u
#define AVP_MENU_WIDTH_R872 320u
#define AVP_MENU_HEIGHT_R872 254u
typedef struct AvpMenuLayerR872 {
    unsigned mode,role,brightness;
    int x,y,w,h;
    double source_w,source_h; /* full source image projected extent */
} AvpMenuLayerR872;
typedef struct AvpMenuCaptureR872 {
    AvpMenuLayerR872 layer[3];
    unsigned count;
    unsigned char ink[AVP_MENU_WIDTH_R872*AVP_MENU_HEIGHT_R872];
    int ink_active;
} AvpMenuCaptureR872;
#endif
