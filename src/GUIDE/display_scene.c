//! PSYQ=4.0
#include "display.h"
#include "guide.h"

typedef struct {
    s32 x, y, z;
    u8 r, g, b, pad;
} GuideLight;

typedef struct {
    s16 dqa;
    s32 dqb;
    u8 r, g, b;
} DisplayFog;

typedef struct {
    u32 vertices, vertexCount;
    u32 normals, normalCount;
    u32 primitives, primitiveCount;
    s32 scale;
} TmdObject;

void SetDQA(s32 a);
void SetDQB(s32 b);

void GuideSetNearClip(s32 distance) { g_NearClip = distance; }

// Puts the origin at the center of the screen.
void GuideInitBuffers(void) {
    g_ScreenCenter.x = g_ScreenWidth / 2;
    g_ScreenCenter.y = g_ScreenHeight / 2;
    GsSetDrawBuffOffset();
    g_NearClip = 10;
    g_LightMode = 0;
    g_FarClip = 0x3FFF;
}

void GsMapModelingData(u32* model) {
    s32 i;
    s32 count;
    TmdObject* objects;

    if (!(*model & 1)) {
        *model++ |= 1;
        count = *model++;
        objects = (TmdObject*)model;
        for (i = 0; i < count; i++) {
            objects[i].vertices += (u32)objects;
            objects[i].normals += (u32)objects;
            objects[i].primitives += (u32)objects;
        }
    }
}

void GuideSetProjection(s32 distance) { SetGeomScreen(distance); }

s32 GuideSetLight(s32 index, GuideLight* light) {
    s32 r = light->r;
    s32 g = light->g;
    s32 b = light->b;
    MATRIX directions = g_LightMatrix;
    MATRIX colors;
    s32 length;

    GuideGetLightColors(&colors);
    length = SquareRoot0(light->x * light->x + light->y * light->y + light->z * light->z);
    if (length == 0) {
        return -1;
    }
    switch (index) {
    case 0:
        directions.m[0][0] = -light->x * 4096 / length;
        directions.m[0][1] = -light->y * 4096 / length;
        directions.m[0][2] = -light->z * 4096 / length;
        colors.m[0][0] = r * 4096 / 255;
        colors.m[1][0] = g * 4096 / 255;
        colors.m[2][0] = b * 4096 / 255;
        break;
    case 1:
        directions.m[1][0] = -light->x * 4096 / length;
        directions.m[1][1] = -light->y * 4096 / length;
        directions.m[1][2] = -light->z * 4096 / length;
        colors.m[0][1] = r * 4096 / 255;
        colors.m[1][1] = g * 4096 / 255;
        colors.m[2][1] = b * 4096 / 255;
        break;
    case 2:
        directions.m[2][0] = -light->x * 4096 / length;
        directions.m[2][1] = -light->y * 4096 / length;
        directions.m[2][2] = -light->z * 4096 / length;
        colors.m[0][2] = r * 4096 / 255;
        colors.m[1][2] = g * 4096 / 255;
        colors.m[2][2] = b * 4096 / 255;
        break;
    }
    g_LightMatrix = directions;
    GuideSetLightColors(&colors);
    return 0;
}

void GuideSetLightColors(MATRIX* colors) {
    g_LightColorMatrix = *colors;
    SetColorMatrix(colors);
}

void GuideGetLightColors(MATRIX* colors) { *colors = g_LightColorMatrix; }

void GuideSetLightMode(s32 mode) {
    switch (mode) {
    case 0:
        g_LightMode = 0;
        break;
    case 1:
        g_LightMode = 1;
        break;
    case 2:
        g_LightMode = 2;
        break;
    case 3:
        g_LightMode = 3;
        break;
    default:
        printf("not supported light mode %d\n", mode);
        break;
    }
}

void GsSetFogParam(DisplayFog* fog) {
    SetDQA(fog->dqa);
    SetDQB(fog->dqb);
    SetFarColor(fog->r, fog->g, fog->b);
}

// 4096 is full brightness.
void GuideSetAmbient(s32 r, s32 g, s32 b) { SetBackColor(r >> 4, g >> 4, b >> 4); }

void GuideInitGeometry(void) {
    InitGeom();
    SetFarColor(0, 0, 0);
    SetGeomOffset(0, 0);
    g_DrawOffset.x = g_DrawOffset.y = 0;
}
