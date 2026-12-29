#ifndef GUIDE_LIGHT_H
#define GUIDE_LIGHT_H

#include <common.h>

typedef struct {
    s32 x, y, z;
    u8 r, g, b, pad;
} GuideLight;

typedef struct {
    s16 dqa;
    s32 dqb;
    u8 r, g, b;
} DisplayFog;

s32 GuideSetLight(s32 index, GuideLight* light);
void GuideSetLightMode(s32 mode);
void GsSetFogParam(DisplayFog* fog);

#endif
