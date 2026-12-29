//! PSYQ=3.5 O=1 G=8 COMM=true
#include "guide.h"
#include <libgte.h>
#include <libetc.h>

extern u8* g_Wipe2D;
extern u8* g_Wipe3D;
extern s16 g_WipeState;
s16 g_WipeAngleX, g_WipeAngleY, g_WipeAngleZ;
extern VECTOR g_WipeTranslation;

void GuideLog(const char* format, ...);

void GuideInitWipeBuffers(u8* buffer) {
    GuideLog("wipe_sp address %08X => ", g_Wipe2D);
    g_Wipe2D = buffer;
    g_Wipe3D = buffer;
    g_WipeState = 1;
    GuideLog("2D = %08X  ", g_Wipe2D);
    GuideLog("3D = %08X\n", g_Wipe3D);
}

void GuideSetWipeQuad(SVECTOR* v, s32 left, s32 top, s32 right, s32 bottom) {
    v[0].vx = left;
    v[0].vy = top;
    v[0].vz = 0;
    v[1].vx = right;
    v[1].vy = top;
    v[1].vz = 0;
    v[2].vx = left;
    v[2].vy = bottom;
    v[2].vz = 0;
    v[3].vx = right;
    v[3].vy = bottom;
    v[3].vz = 0;
}

void GuideResetWipeView(void) {
    SetGeomOffset(0, 0);
    SetGeomScreen(512);
    g_WipeAngleX = 0;
    g_WipeAngleY = 0;
    g_WipeAngleZ = 0;
    g_WipeTranslation.vx = 0;
    g_WipeTranslation.vy = 0;
    g_WipeTranslation.vz = 512;
    VSync(0);
}
