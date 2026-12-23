//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define NUM_LIGHTS 16

typedef struct {
    /* 0x00 */ VECTOR position;
    /* 0x10 */ CVECTOR color; // cd: is it on?
    /* 0x14 */ CVECTOR skyTop;
    /* 0x18 */ CVECTOR skyBottom;
    /* 0x1C */ s32 range;  // where the light fades out, in units of 1024
    /* 0x20 */ s32 radius; // where it starts to fade
} WorldLight;              // size: 0x24

extern WorldLight g_WorldLights[NUM_LIGHTS];
extern MATRIX g_WorldLightColor;
extern CVECTOR g_WorldSkyTop;
extern CVECTOR g_WorldSkyBottom;
extern POLY_G4 g_WorldSky[2];
extern DR_MODE g_WorldSkyModes[2];

s32 WmGetDistanceBetweenPoints(VECTOR* a, VECTOR* b);
void WmCreateSkyboxOverlayRenderBuffers(void);

#define MIX(from, to) ((distance * (from) + closeness * (to)) / range)
#define MIX_LIGHT(from, to) (distance * (from) / range + closeness * (to) * 7 / range)
#define SET_SKY_COLOR(first, second, from, to)                                                                         \
    color = MIX(from, to);                                                                                             \
    if (color > 255) {                                                                                                 \
        color = 255;                                                                                                   \
    }                                                                                                                  \
    sky->first = sky->second = color

// Colours the models and the sky near a light
void WmUpdateLightingFromPoints(VECTOR* position) {
    MATRIX m;
    WorldLight* light;
    POLY_G4* sky;
    s32 buffer;
    s32 isLit;
    s32 isInside;
    s32 distance;
    s32 closeness;
    s32 range;
    u32 color;
    s32 i;

    isLit = 0;
    isInside = 0;
    buffer = WmGetCurrRenderBufferId();
    sky = &g_WorldSky[buffer];
    for (i = 0; i < NUM_LIGHTS; i++) {
        light = &g_WorldLights[i];
        if (light->color.cd) {
            distance = WmGetDistanceBetweenPoints(position, &light->position) - (light->radius << 10);
            if (distance < 0) {
                distance = 0;
                isInside = 1;
            }
            range = light->range << 10;
            if (distance < range) {
                closeness = range - distance;
                m.m[0][0] = MIX_LIGHT(g_WorldLightColor.m[0][0], light->color.r);
                m.m[1][0] = MIX_LIGHT(g_WorldLightColor.m[1][0], light->color.g);
                m.m[2][0] = MIX_LIGHT(g_WorldLightColor.m[2][0], light->color.b);
                SetColorMatrix(&m);
                isLit = 1;
                SET_SKY_COLOR(r0, r1, g_WorldSkyTop.r, light->skyTop.r);
                SET_SKY_COLOR(g0, g1, g_WorldSkyTop.g, light->skyTop.g);
                SET_SKY_COLOR(b0, b1, g_WorldSkyTop.b, light->skyTop.b);
                SET_SKY_COLOR(r2, r3, g_WorldSkyBottom.r, light->skyBottom.r);
                SET_SKY_COLOR(g2, g3, g_WorldSkyBottom.g, light->skyBottom.g);
                SET_SKY_COLOR(b2, b3, g_WorldSkyBottom.b, light->skyBottom.b);
            }
        }
    }
    if (!isLit) {
        SetColorMatrix(&g_WorldLightColor);
        WmCreateSkyboxOverlayRenderBuffers();
    }
    SetDrawMode(&g_WorldSkyModes[buffer], 0, isLit ? !isInside : 0, 0, NULL);
}
